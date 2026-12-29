"""Download and unpack the compilers and libraries the build needs.

    python scripts/setup-deps.py [--sdk TW|KW|RA3|RA3EP1|TT|all] [--no-rtm] [--cache DIR] [--dest DIR]
                                 [--keep-downloads|--delete-downloads] [--insecure]

Everything comes from archive.org, is checked against a pinned SHA-256 and is unpacked with what
Windows has. Nothing is installed: no elevation, no registry entries, nothing outside the
destination, the download cache and a temporary folder that is removed again.

    vc2005sp1   Visual C++ 2005 with Service Pack 1
    vc2005      its first release, which TW/KW's native libraries were compiled with
    psdk        the Platform SDK of Windows Server 2003 SP1
    xdk         the Windows headers and libraries of the Xbox 360 SDK 4929 (TW/KW)
    xdk-7645    the same of the Xbox 360 SDK 2.0.7645.0 (RA3)

A package that is already there is skipped, and an interrupted download continues where it stopped.
"""
import argparse
import ctypes
import hashlib
import http.client
import json
import mmap
import os
import re
import shutil
import ssl
import struct
import subprocess
import sys
import tempfile
import threading
import time
import urllib.request
from collections import defaultdict, namedtuple
from concurrent.futures import ThreadPoolExecutor, as_completed
from ctypes import wintypes
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SYSTEM = Path(os.environ.get('SystemRoot', r'C:\Windows')) / 'System32'
CURL = SYSTEM / 'curl.exe'

Archive = namedtuple('Archive', 'name url size sha256')
ARCHIVE_ORG = 'https://archive.org/download/'
VC_ISO = Archive(
    'VC.iso', ARCHIVE_ORG + 'vs80sp1-all-langs/VS2005EE/VC.iso',
    485089280, '5ae700d0285d94ec6df23828c7dc9f5634cd250363bed72e486916af22ff9545')
VC_SP1 = Archive(
    'vs80sp1-VC-kb926748.exe', ARCHIVE_ORG + 'vs80sp1-all-langs/SP1/ForExpress/'
    'vs80sp1-VC-kb926748-x86-intl_8b9a0172efad64774aa122f29e093ad2043b308d.exe',
    45624176, 'a959d1ea52674b5338473be32a1370f9ec80df84629a2ed3471aa911b42d9e50')
PSDK = Archive(
    'PSDK_Svr2003SP1_rtm.img', ARCHIVE_ORG + '5.2.3790.1830.15.-platform-sdk-svr-2003-sp-1-rtm/'
    '5.2.3790.1830.15.PlatformSDK_Svr2003SP1_rtm.img',
    414361600, '7ef138b07a8ed2e008371d8602900eb68e86ac2a832d16b53f462a9e64f24d53')
XDK_4929 = Archive(
    'XDKSetupXenon4929.exe', ARCHIVE_ORG + 'xdkcollection/2006/4929%20December/XDKSetupXenon4929.exe',
    622910408, 'e6fd3e459df04c1f551422556c34d927b2507f280eea1442786d86570f1efea4')
XDK_7645 = Archive(
    'XDKSetupXenon7645.exe', ARCHIVE_ORG + 'xdkcollection/2008/7645%20June/XDKSetupXenon7645.exe',
    780507392, 'ac7552f962d8db2d21af46073e0f9c6858afed805b52e6ae56e789790ee2e795')

# What to keep of each Xbox 360 SDK: a file's path in the SDK and its place in the package.
XDK_4929_FILES = [
    (r'XDK\\include\\win32\\([^\\]+)', r'include\\win32\\\1'),
    (r'XDK\\lib\\win32\\((?:d3d9|d3dx9|xgraphics)\.lib)', r'lib\\win32\\\1'),
    (r'XDK\\lib\\win32\\vs2005\\(xmaencoder\.lib)', r'lib\\win32\\vs2005\\\1'),
]
# The archive stamp predates the addition of xmaencoder.lib. Check the installed
# files too, including the headers pulled in by the graphics and math headers.
XDK_4929_REQUIRED = (
    'lib/win32/d3d9.lib', 'lib/win32/d3dx9.lib', 'lib/win32/xgraphics.lib',
    'lib/win32/vs2005/xmaencoder.lib',
) + tuple('include/win32/' + name for name in (
    'd3d9.h', 'd3d9caps.h', 'd3d9fftypes.h', 'd3d9gpu.h', 'd3d9types.h', 'd3d9xps.h',
    'd3dx9.h', 'd3dx9anim.h', 'd3dx9core.h', 'd3dx9effect.h', 'd3dx9math.h', 'd3dx9math.inl',
    'd3dx9mesh.h', 'd3dx9shader.h', 'd3dx9shape.h', 'd3dx9tex.h', 'd3dx9xof.h', 'dxfile.h',
    'xboxmath.h', 'xgraphics.h', 'xmaencoder.h', 'xmconvert.inl', 'xmmatrix.inl', 'xmmisc.inl', 'xmvector.inl',
))
XDK_7645_FILES = [(r'XDK\\include\\win32\\vs2005\\([^\\]+)', r'include\\win32\\\1'),
                  (r'XDK\\lib\\win32\\vs2005\\((?:d3d9|d3dx9|xgraphics|xmaencoder)\.lib)', r'lib\\win32\\vs2005\\\1')]

WORKERS = 10
SEGMENT = 4 << 20
BLOCK = 1 << 20
TRIES = 6
BROKEN = (OSError, http.client.HTTPException)  # what a lost connection raises
SSL_CONTEXT = None
INSECURE = False
USE_CURL = False


# Downloads

def build_ssl_context(insecure=False):
    """TLS context for urllib: honours Windows' ROOT and CA certificate stores even when
    SSL_CERT_FILE is overridden."""
    ctx = ssl.create_default_context()
    if insecure:
        ctx.check_hostname = False
        ctx.verify_mode = ssl.CERT_NONE
        return ctx
    pems = []
    for store in ('ROOT', 'CA'):
        try:
            for cert, encoding, trust in ssl.enum_certificates(store):
                if encoding == 'x509_asn' and (trust is True or ssl.Purpose.SERVER_AUTH.oid in trust):
                    pems.append(ssl.DER_cert_to_PEM_cert(cert))
        except OSError:
            pass
    if pems:
        try:
            ctx.load_verify_locations(cadata='\n'.join(pems))
        except ssl.SSLError:
            pass
    return ctx


def is_ssl_error(error):
    return isinstance(error, ssl.SSLError) or isinstance(getattr(error, 'reason', None), ssl.SSLError)


class Progress:
    """Prints how far a download is, a line for every tenth of it."""

    def __init__(self, name, size, done):
        self.name, self.size, self.done = name, size, done
        self.first, self.shown = done, done * 10 // size
        self.started, self.lock = time.time(), threading.Lock()

    def add(self, count):
        with self.lock:
            self.done += count
            tenth = self.done * 10 // self.size
            if tenth > self.shown:
                self.shown = tenth
                rate = (self.done - self.first) / 1e6 / max(time.time() - self.started, 0.1)
                print(f'  {self.name}: {tenth * 10}% of {self.size / 1e6:.0f} MB, {rate:.1f} MB/s', flush=True)


def sha256(path):
    digest = hashlib.sha256()
    with open(path, 'rb') as file:
        for block in iter(lambda: file.read(BLOCK), b''):
            digest.update(block)
    return digest.hexdigest()


def fetch_urllib(url, file, start, end, progress, stopped):
    """Write the bytes start to end of url to their place in file via Python urllib."""
    failures = 0
    while start < end:
        try:
            request = urllib.request.Request(url, headers={'Range': f'bytes={start}-{end - 1}'})
            with urllib.request.urlopen(request, timeout=60, context=SSL_CONTEXT) as response, open(file, 'r+b') as target:
                if response.status != 206:
                    raise NotImplementedError('the server does not send parts of a file')
                target.seek(start)
                while start < end:
                    block = response.read(min(1 << 16, end - start))
                    if not block:
                        raise OSError('the connection was closed early')
                    if stopped.is_set():
                        raise InterruptedError('the download was stopped')
                    target.write(block)
                    start += len(block)
                    progress.add(len(block))
        except BROKEN as error:
            if is_ssl_error(error):
                raise
            failures += 1
            if failures == TRIES or stopped.wait(2 * failures):
                raise


def fetch_curl(url, file, start, end, progress, stopped):
    """Write the bytes start to end of url via Windows' built-in curl (SChannel)."""
    failures = 0
    while start < end:
        command = [str(CURL), '-sSfL', '--ssl-no-revoke', '--connect-timeout', '30', '--max-time', '180',
                   '-r', f'{start}-{end - 1}']
        if INSECURE:
            command.append('--insecure')
        command.append(url)
        proc = subprocess.Popen(command, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        wrote = 0
        try:
            with open(file, 'r+b') as target:
                target.seek(start)
                while start < end:
                    block = proc.stdout.read(min(1 << 16, end - start))
                    if not block:
                        break
                    if stopped.is_set():
                        proc.kill()
                        raise InterruptedError('the download was stopped')
                    target.write(block)
                    start += len(block)
                    wrote += len(block)
                    progress.add(len(block))
            stderr = proc.stderr.read().decode('utf-8', 'replace').strip()
            code = proc.wait()
            if code != 0 or start < end:
                # 35/60/77: TLS handshake or certificate error, do not spin retrying
                if code in (35, 60, 77):
                    raise ssl.SSLError(stderr or f'curl SSL error ({code})')
                raise OSError(stderr or f'curl failed ({code}) after {wrote} bytes')
        except BROKEN as error:
            proc.kill()
            proc.wait()
            if is_ssl_error(error):
                raise
            failures += 1
            if failures == TRIES or stopped.wait(2 * failures):
                raise
        finally:
            if proc.stdout:
                proc.stdout.close()
            if proc.stderr:
                proc.stderr.close()


def fetch_segments(archive, part, state, use_curl=False):
    """Download an archive with parallel requests. The segments done are noted in the file state."""
    done = set()
    if part.is_file() and state.is_file():
        try:
            done = set(json.loads(state.read_text()))
        except ValueError:  # cut off while it was written
            pass
    with open(part, 'ab') as file:
        file.truncate(archive.size)
    count = -(-archive.size // SEGMENT)
    size = lambda index: min(SEGMENT, archive.size - index * SEGMENT)
    progress = Progress(archive.name, archive.size, sum(map(size, done)))
    noting, stopped = threading.Lock(), threading.Event()
    worker = fetch_curl if use_curl else fetch_urllib

    def segment(index):
        if stopped.is_set():
            return
        start = index * SEGMENT
        worker(archive.url, part, start, start + size(index), progress, stopped)
        with noting:
            done.add(index)
            state.write_text(json.dumps(sorted(done)))
    with ThreadPoolExecutor(WORKERS) as pool:
        try:
            for finished in as_completed([pool.submit(segment, index) for index in range(count) if index not in done]):
                finished.result()
        except BaseException:
            stopped.set()
            raise


def fetch_whole_urllib(archive, file):
    """Download an archive with one urllib request."""
    for attempt in range(1, TRIES + 1):
        try:
            progress = Progress(archive.name, archive.size, 0)
            with urllib.request.urlopen(archive.url, timeout=60, context=SSL_CONTEXT) as response, open(file, 'wb') as target:
                for block in iter(lambda: response.read(1 << 16), b''):
                    target.write(block)
                    progress.add(len(block))
            if file.stat().st_size != archive.size:
                raise OSError('the connection was closed early')
            return
        except BROKEN as error:
            if is_ssl_error(error) or attempt == TRIES:
                raise
            time.sleep(5 * attempt)


def fetch_whole_curl(archive, file):
    """Download an archive with one Windows curl (SChannel) request, with resume."""
    command = [str(CURL), '-fL', '--ssl-no-revoke', '--connect-timeout', '30', '--retry', str(TRIES),
               '-C', '-', '-o', str(file)]
    if INSECURE:
        command.append('--insecure')
    command.append(archive.url)
    done = subprocess.run(command)
    if done.returncode != 0:
        if done.returncode in (35, 60, 77):
            raise ssl.SSLError(f'curl SSL verification failed ({done.returncode})')
        raise OSError(f'curl failed ({done.returncode})')
    if not file.is_file() or file.stat().st_size != archive.size:
        raise OSError('the download was incomplete')


def download(archive, cache):
    """The archive's file in the cache, downloaded if it is not there, with its hash checked."""
    global USE_CURL
    path = cache / archive.name
    if path.is_file():
        if path.stat().st_size == archive.size and sha256(path) == archive.sha256:
            print(f'  {archive.name}: in the cache', flush=True)
            return path
        print(f'  {archive.name}: the cached file is damaged, downloading it again', flush=True)
        path.unlink()
    cache.mkdir(parents=True, exist_ok=True)
    part, state, whole = (cache / (archive.name + suffix) for suffix in ('.part', '.state', '.whole'))
    complete = part
    try:
        fetch_segments(archive, part, state, use_curl=USE_CURL)
    except (*BROKEN, NotImplementedError) as error:
        if is_ssl_error(error) and not USE_CURL and CURL.is_file():
            print(f'  {archive.name}: Python SSL verification failed ({error}); switching to Windows curl', flush=True)
            USE_CURL = True
            try:
                fetch_segments(archive, part, state, use_curl=True)
                error = None
            except (*BROKEN, NotImplementedError) as curl_error:
                error = curl_error
        if error is not None:
            print(f'  {archive.name}: {error}; trying one plain download', flush=True)
            complete = whole
            try:
                (fetch_whole_curl if (USE_CURL and CURL.is_file()) else fetch_whole_urllib)(archive, whole)
            except BROKEN as second:
                if is_ssl_error(second) and not USE_CURL and CURL.is_file():
                    USE_CURL = True
                    try:
                        fetch_whole_curl(archive, whole)
                        second = None
                    except BROKEN as third:
                        second = third
                if second is not None:
                    whole.unlink(missing_ok=True)
                    hint = ('\nIf an antivirus or proxy is intercepting HTTPS, re-run with --insecure '
                            '(or -Insecure in build.ps1); downloads are still verified by SHA-256.'
                            if is_ssl_error(second) else '\nRun this script again to continue.')
                    sys.exit(f'{archive.name} could not be downloaded from {archive.url}: {second}{hint}')
    found = sha256(complete)
    if found == archive.sha256:
        complete.replace(path)
    for rest in (part, state, whole):
        rest.unlink(missing_ok=True)
    if found != archive.sha256:
        sys.exit(f'{archive.name} has the SHA-256 {found}, not {archive.sha256}')
    return path


# Disc images, cabinets and installer databases

def untar(image, target, *arguments):
    """Unpack a disc image or cabinet with Windows' own tar."""
    target.mkdir(parents=True, exist_ok=True)
    run([SYSTEM / 'tar.exe', '-xf', image, '-C', target, *arguments])


def run(command):
    done = subprocess.run([str(part) for part in command], capture_output=True, text=True, errors='replace')
    if done.returncode:
        sys.exit(f'{Path(command[0]).name} failed ({done.returncode}):\n{(done.stdout + done.stderr).strip()[-2000:]}')


def carve(installer, target):
    """Copy the cabinets inside an installer to files of their own, without running it."""
    target.mkdir(parents=True, exist_ok=True)
    found = []
    with open(installer, 'rb') as file, mmap.mmap(file.fileno(), 0, access=mmap.ACCESS_READ) as data:
        at = data.find(b'MSCF\0\0\0\0')
        while at >= 0:
            size, _, files, _, minor, major = struct.unpack_from('<IIIIBB', data, at + 8)
            if (major, minor) == (1, 3) and files < size <= len(data) - at:
                cabinet = target / f'{len(found)}.cab'
                with open(cabinet, 'wb') as output:
                    for start in range(at, at + size, BLOCK):
                        output.write(data[start:min(start + BLOCK, at + size)])
                found.append(cabinet)
                at += size
            else:
                at += 4
            at = data.find(b'MSCF\0\0\0\0', at)
    if not found:
        sys.exit(f'{installer.name} holds no cabinet')
    return found


class CabinetFile(ctypes.Structure):
    _fields_ = [('name', wintypes.LPCWSTR), ('size', wintypes.DWORD), ('error', wintypes.DWORD), ('date', wintypes.WORD),
                ('time', wintypes.WORD), ('attributes', wintypes.WORD), ('target', wintypes.WCHAR * 260)]


class ExtractedFile(ctypes.Structure):
    _fields_ = [('target', wintypes.LPCWSTR), ('source', wintypes.LPCWSTR), ('error', wintypes.UINT), ('flags', wintypes.UINT)]


FILE_IN_CABINET, NEED_NEXT_CABINET, FILE_EXTRACTED = 0x11, 0x12, 0x13
EXTRACT, SKIP, FILE_NOT_FOUND = 1, 2, 2


def extract(cabinet, place):
    """Unpack a cabinet with setupapi.dll: place(name) gives a file's new path, or None to skip it."""
    setupapi = ctypes.WinDLL('setupapi', use_last_error=True)
    prototype = ctypes.WINFUNCTYPE(wintypes.UINT, ctypes.c_void_p, wintypes.UINT, ctypes.c_size_t, ctypes.c_size_t)
    setupapi.SetupIterateCabinetW.argtypes = [wintypes.LPCWSTR, wintypes.DWORD, prototype, ctypes.c_void_p]
    errors = []

    def notified(context, notification, first, second):
        try:
            if notification == FILE_IN_CABINET:
                file = ctypes.cast(first, ctypes.POINTER(CabinetFile)).contents
                target = place(file.name)
                if target is None:
                    return SKIP
                target.parent.mkdir(parents=True, exist_ok=True)
                file.target = str(target)
                return EXTRACT
            if notification == FILE_EXTRACTED:
                return ctypes.cast(first, ctypes.POINTER(ExtractedFile)).contents.error
            return FILE_NOT_FOUND if notification == NEED_NEXT_CABINET else 0
        except Exception as error:  # an exception does not leave a callback by itself
            errors.append(error)
            return 0
    done = setupapi.SetupIterateCabinetW(str(cabinet), 0, prototype(notified), None)
    if errors:
        raise errors[0]
    if not done:
        raise ctypes.WinError(ctypes.get_last_error())


def query(database, sql):
    """The rows an SQL query of an installer database (.msi) gives, as text."""
    msi = ctypes.WinDLL('msi')
    handle = wintypes.ULONG
    opened, view, record = handle(), handle(), handle()

    def check(error):
        if error:
            raise OSError(f'{Path(database).name}: msi.dll reports error {error} for {sql}')
    check(msi.MsiOpenDatabaseW(ctypes.c_wchar_p(str(database)), None, ctypes.byref(opened)))
    rows = []
    check(msi.MsiDatabaseOpenViewW(opened, ctypes.c_wchar_p(sql), ctypes.byref(view)))
    check(msi.MsiViewExecute(view, handle(0)))
    while msi.MsiViewFetch(view, ctypes.byref(record)) == 0:
        row = []
        for field in range(1, msi.MsiRecordGetFieldCount(record) + 1):
            text = ctypes.create_unicode_buffer(1024)
            check(msi.MsiRecordGetStringW(record, field, text, ctypes.byref(wintypes.DWORD(len(text)))))
            row.append(text.value)
        rows.append(row)
        msi.MsiCloseHandle(record)
    msi.MsiCloseHandle(view)
    msi.MsiCloseHandle(opened)
    return rows


def msiexec(arguments, log):
    """Run Windows Installer on an administrative image, which unpacks files and registers nothing."""
    busy = 1618  # another installation is running
    for attempt in range(60):
        code = subprocess.run(f'"{SYSTEM / "msiexec.exe"}" {arguments} /qn /l* "{log}"').returncode
        if code != busy:
            break
        if not attempt:
            print('  waiting for another installation to finish', flush=True)
        time.sleep(10)
    if code:
        text = log.read_bytes().decode('utf-16', 'replace') if log.is_file() else ''
        errors = re.findall(r'^.*\bError \d{4}\..*$', text, re.M)
        sys.exit('\n'.join([f'msiexec failed ({code})', *(errors or text.splitlines()[-10:])]))


# Packages

def move(source, target):
    """Move a folder, to another drive if need be."""
    target.parent.mkdir(parents=True, exist_ok=True)
    shutil.move(str(source), str(target))


def unpack_vc2005(archives, work, targets):
    """The first release of Visual C++ 2005 and, by patching its image, Service Pack 1."""
    # The setup program's files have to lie beside vcsetup.msi, which is in a cabinet in Ixpvc.exe.
    disc = work / 'disc'
    untar(archives['VC.iso'], disc, '--exclude', 'wcu')
    untar(carve(disc / 'Ixpvc.exe', work / 'cab')[0], disc)
    image = work / 'vc'
    msiexec(f'/a "{disc / "vcsetup.msi"}" TARGETDIR="{image}"', work / 'vc.log')
    shutil.rmtree(disc)
    studio = image / 'Program Files' / 'Microsoft Visual Studio 8'
    parts = [Path('Vc7'), Path('Common7', 'IDE'), Path('SDK', 'v2.0')]
    if 'vc2005' in targets:
        for part in parts:
            shutil.copytree(studio / part, targets['vc2005'] / part)
    if 'vc2005sp1' in targets:
        patch = work / 'sp1'
        extract(carve(archives[VC_SP1.name], patch)[0], lambda name: patch / name)
        msiexec(f'/a "{image / "vcsetup.msi"}" /p "{next(patch.glob("*.msp"))}"', work / 'sp1.log')
        for part in parts:
            move(studio / part, targets['vc2005sp1'] / part)


def unpack_psdk(archives, work, targets):
    """The headers and x86 libraries, placed as the installer's tables say, without running it."""
    image, disc = archives[PSDK.name], work / 'disc'
    untar(image, disc, 'Setup/PSDK-x86.msi')
    database = disc / 'Setup' / 'PSDK-x86.msi'
    long_name = lambda name: name.split('|')[-1]
    folders = {folder: (parent, long_name(name.split(':')[0])) for folder, parent, name in
               query(database, 'SELECT `Directory`, `Directory_Parent`, `DefaultDir` FROM `Directory`')}

    def path(folder):
        parent, name = folders[folder]
        if parent in ('', folder):
            return ''
        return path(parent) + ('' if name == '.' else name + '/')
    components = dict(query(database, 'SELECT `Component`, `Directory_` FROM `Component`'))
    media = sorted((int(last), cabinet) for last, cabinet in query(database, 'SELECT `LastSequence`, `Cabinet` FROM `Media`'))
    wanted = defaultdict(dict)
    for key, component, name, sequence in query(database, 'SELECT `File`, `Component_`, `FileName`, `Sequence` FROM `File`'):
        found = re.fullmatch(r'Microsoft Platform SDK/(Include/.+|Lib/[^/]+)', path(components[component]) + long_name(name), re.I)
        if found:
            cabinet = next(cabinet for last, cabinet in media if int(sequence) <= last)
            wanted[cabinet][key.lower()] = work / 'sdk' / found.group(1)
    untar(image, disc, *(f'Setup/{cabinet}' for cabinet in wanted))
    for cabinet, files in wanted.items():
        extract(disc / 'Setup' / cabinet, lambda name: files.get(name.lower()))
    move(work / 'sdk', targets['psdk'])


def unpack_xdk(name, archive, files):
    """An Xbox 360 SDK's unpacker: the files that match, from the cabinets inside its installer."""
    def unpack(archives, work, targets):
        def places(path):
            for pattern, place in files:
                found = re.fullmatch(pattern, path, re.I)
                if found:
                    yield work / 'sdk' / found.expand(place)
        sdk, support = carve(archives[archive.name], work / 'cab')[:2]
        manifest = work / 'manifest.csv'
        extract(support, lambda path: manifest if path.lower() == manifest.name else None)
        # A file that occurs twice is stored once: the manifest says where its copies go.
        copies = defaultdict(list)
        for line in manifest.read_text(encoding='latin-1').splitlines():
            row = line.split(',')
            if row[2:3] == ['copy']:
                copies[row[4].lower()].append(row[5])
        repeated = []

        def place(path):
            targets = [target for each in (path, *copies[path.lower()]) for target in places(each)]
            repeated.extend((targets[0], target) for target in targets[1:])
            return targets[0] if targets else None
        extract(sdk, place)
        for source, target in repeated:
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(source, target)
        move(work / 'sdk', targets[name])
    return unpack


def remove(folder):
    """Delete a folder, files marked read-only as well."""
    def writable(function, path, _):
        os.chmod(path, 0o666)
        function(path)
    if folder.is_dir():
        shutil.rmtree(folder, onerror=writable)


def missing_file(name, target):
    required = XDK_4929_REQUIRED if name == 'xdk' else ()
    return next((path for path in required if not (target / path).is_file()), None)


def install(names, archives, unpack, cache, dest):
    """Unpack the packages of one installer that are not there yet. A stamp in each names the archives
    it came from and is written last, so a folder without one is unpacked again."""
    stamp = ''.join(f'{archive.sha256}  {archive.name}\n' for archive in archives)
    targets = {}
    for name in names:
        ready = dest / name / '.ready'
        if ready.is_file() and ready.read_text(encoding='ascii') == stamp and not missing_file(name, ready.parent):
            print(f'{name}: ready', flush=True)
        else:
            targets[name] = dest / name
    if not targets:
        return
    started = time.time()
    print(f'{" and ".join(targets)}: preparing', flush=True)
    files = {archive.name: download(archive, cache) for archive in archives}
    print('  unpacking', flush=True)
    for target in targets.values():
        remove(target)
    # Windows Installer takes paths of 259 characters at most, so it works in a short folder.
    with tempfile.TemporaryDirectory(prefix='sf') as work:
        unpack(files, Path(work), targets)
    for name, target in targets.items():
        missing = missing_file(name, target)
        if missing:
            sys.exit(f'{name}: missing {missing} after unpacking')
        (target / '.ready').write_text(stamp, encoding='ascii')
    print(f'  done in {time.time() - started:.0f} s', flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--sdk', choices=['TW', 'KW', 'RA3', 'RA3EP1', 'TT', 'all'], default='all', help='the tools to be built (default: all)')
    parser.add_argument('--no-rtm', action='store_true', help='leave out the first release of Visual C++ 2005')
    parser.add_argument('--cache', type=Path, help='folder of the downloaded archives (default: DEST/.downloads)')
    parser.add_argument('--dest', type=Path, default=ROOT / 'toolchain', help='folder to unpack to (default: toolchain)')
    keep = parser.add_mutually_exclusive_group()
    keep.add_argument('--keep-downloads', dest='keep', action='store_true', default=True, help='keep the archives (default)')
    keep.add_argument('--delete-downloads', dest='keep', action='store_false', help='delete the archives once unpacked')
    parser.add_argument('--insecure', action='store_true',
                        help='skip TLS certificate verification (downloads are still checked by SHA-256)')
    options = parser.parse_args()
    if os.name != 'nt':
        sys.exit('The build and its compilers run on Windows only.')
    global SSL_CONTEXT, INSECURE
    INSECURE = options.insecure
    SSL_CONTEXT = build_ssl_context(insecure=options.insecure)
    dest = options.dest.resolve()
    cache = (options.cache or dest / '.downloads').resolve()

    packages = [(['vc2005sp1'] + ([] if options.no_rtm else ['vc2005']), [VC_ISO, VC_SP1], unpack_vc2005),
                (['psdk'], [PSDK], unpack_psdk)]
    if options.sdk in ('all', 'TW', 'KW'):
        packages.append((['xdk'], [XDK_4929], unpack_xdk('xdk', XDK_4929, XDK_4929_FILES)))
    if options.sdk in ('all', 'RA3', 'RA3EP1', 'TT'):
        packages.append((['xdk-7645'], [XDK_7645], unpack_xdk('xdk-7645', XDK_7645, XDK_7645_FILES)))
    for names, archives, unpack in packages:
        install(names, archives, unpack, cache, dest)
        if not options.keep:
            for archive in archives:
                (cache / archive.name).unlink(missing_ok=True)
    print(f'The toolchain is in {dest}')


if __name__ == '__main__':
    main()
