"""Build BinaryAssetBuilder and its plugins for Tiberium Wars (TW), Kane's Wrath (KW), Red Alert 3 (RA3), Uprising (RA3EP1) and Tiberian Twilight (TT).

    python scripts/build.py [--sdk TW|KW|RA3|RA3EP1|TT|all] [--assembly NAME ...] [--out DIR]
                            [--sp1-only] [--debug] [--clean]

The C# assemblies are compiled with the compiler of Windows' .NET Framework 2.0, the C++/CLI ones
with Visual C++ 2005, each against the assemblies built before it. The result goes to out/<SDK>,
everything in between to .build/.

scripts/setup-deps.py puts the compilers and libraries in toolchain/. These environment variables
name other folders:

    VS80        Visual C++ 2005 with Service Pack 1 (the folder that holds Vc7, Common7 and SDK)
    VS80RTM     its first release, for TW/KW's native libraries
    PSDK        the Platform SDK
    NETFX20     .NET Framework 2.0 reference assemblies (2.0.50727.42 and 2.0.50727.832)
    XDK         the Xbox 360 SDK's Windows headers and libraries for TW and KW
    XDK7645     the same for RA3, RA3EP1 and TT
    NVDXT       NVIDIA's DXT library
    QUICKTIME   the QuickTime 4.1.2 SDK
"""
import argparse
import lzma
import os
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
import threading
import time
import xml.etree.ElementTree as ElementTree
import zlib
from collections import namedtuple
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / '.build'
MANAGED = ROOT / 'third_party' / 'managed'
FRAMEWORK = Path(os.environ.get('SystemRoot', r'C:\Windows')) / 'Microsoft.NET' / 'Framework' / 'v2.0.50727'

Assembly = namedtuple('Assembly', 'name language references platform uses')


def csharp(name, *references, platform):
    return Assembly(name, 'C#', references, platform, ())


def cpp(name, *references, uses=()):
    return Assembly(name, 'C++', references, 'x86', uses)


# Every assembly after those it references. A plugin's uses are the graphics libraries it needs.
CORE, HASH, UTILITY = 'BinaryAssetBuilder.Core', 'EALA.Hash', 'BinaryAssetBuilder.Utility'
METRICS, REMOTE = 'EALA.Metrics', 'BinaryAssetBuilder.Remote'
ASSEMBLIES = {
    'TW': [
        cpp(HASH),
        cpp(UTILITY),
        csharp(CORE, HASH, UTILITY, platform='x86'),
        csharp('BinaryAssetBuilder.ExpressionEval', CORE, 'antlr.runtime', platform='x86'),
        csharp('BinaryAssetBuilder.GameDataVerifier', CORE, platform='x86'),
        csharp('BinaryAssetBuilder', CORE, platform='x86'),
        cpp('BinaryAssetBuilder.XmlCompiler', CORE, HASH, uses=['XDK_HEADERS']),
        cpp('BinaryAssetBuilder.W3XCompiler', CORE, HASH),
        cpp('BinaryAssetBuilder.TextureCompiler', CORE, HASH, uses=['NVDXT', 'XDK']),
        cpp('BinaryAssetBuilder.AudioCompiler', CORE, HASH),
    ],
    'KW': [
        cpp(HASH),
        cpp(UTILITY),
        csharp(CORE, HASH, UTILITY, platform='x86'),
        csharp('BinaryAssetBuilder.ExpressionEval', CORE, 'antlr.runtime', platform='x86'),
        csharp('BinaryAssetBuilder.GameDataVerifier', CORE, platform='x86'),
        csharp('BinaryAssetBuilder', CORE, platform='x86'),
        cpp('BinaryAssetBuilder.XmlCompiler', CORE, HASH, uses=['XDK_HEADERS']),
        cpp('BinaryAssetBuilder.W3XCompiler', CORE, HASH),
        cpp('BinaryAssetBuilder.TextureCompiler', CORE, HASH, uses=['NVDXT', 'XDK']),
        cpp('BinaryAssetBuilder.AudioCompiler', CORE, HASH),
    ],
    'RA3': [
        cpp(HASH),
        cpp(UTILITY),
        csharp(METRICS, platform='anycpu'),
        csharp(REMOTE, platform='anycpu'),
        csharp(CORE, HASH, UTILITY, METRICS, platform='anycpu'),
        csharp('BinaryAssetBuilder.ExpressionEval', CORE, 'antlr.runtime', platform='anycpu'),
        csharp('BinaryAssetBuilder.GameDataVerifier', CORE, platform='anycpu'),
        # Built as x86 (EA shipped AnyCPU, which fails on 64-bit Windows when loading the 32-bit plugins).
        csharp('BinaryAssetBuilder', CORE, METRICS, REMOTE, platform='x86'),
        cpp('BinaryAssetBuilder.XmlCompiler', CORE, HASH, METRICS),
        cpp('BinaryAssetBuilder.W3XCompiler', CORE, HASH, METRICS, uses=['XDK7645_HEADERS']),
        cpp('BinaryAssetBuilder.TextureCompiler', CORE, HASH, METRICS, uses=['NVDXT', 'XDK7645']),
        cpp('BinaryAssetBuilder.AudioCompiler', CORE, HASH, METRICS),
        cpp('BinaryAssetBuilder.Tokenizer', CORE, HASH, METRICS),
    ],
    'RA3EP1': [
        cpp(HASH),
        cpp(UTILITY),
        csharp(METRICS, platform='anycpu'),
        csharp(REMOTE, platform='anycpu'),
        csharp(CORE, HASH, UTILITY, METRICS, platform='anycpu'),
        csharp('BinaryAssetBuilder.ExpressionEval', CORE, 'antlr.runtime', platform='anycpu'),
        csharp('BinaryAssetBuilder.GameDataVerifier', CORE, platform='anycpu'),
        # Built as x86 (EA shipped AnyCPU, which fails on 64-bit Windows when loading the 32-bit plugins).
        csharp('BinaryAssetBuilder', CORE, METRICS, REMOTE, platform='x86'),
        cpp('BinaryAssetBuilder.XmlCompiler', CORE, HASH, METRICS),
        cpp('BinaryAssetBuilder.W3XCompiler', CORE, HASH, METRICS, uses=['XDK7645_HEADERS']),
        cpp('BinaryAssetBuilder.TextureCompiler', CORE, HASH, METRICS, uses=['NVDXT', 'XDK7645']),
        cpp('BinaryAssetBuilder.AudioCompiler', CORE, HASH, METRICS),
        cpp('BinaryAssetBuilder.Tokenizer', CORE, HASH, METRICS),
    ],
    'TT': [
        cpp(HASH),
        cpp(UTILITY),
        csharp(METRICS, platform='anycpu'),
        csharp(REMOTE, platform='anycpu'),
        csharp(CORE, HASH, UTILITY, METRICS, platform='anycpu'),
        csharp('BinaryAssetBuilder.ExpressionEval', CORE, 'antlr.runtime', platform='anycpu'),
        csharp('BinaryAssetBuilder.GameDataVerifier', CORE, platform='anycpu'),
        # Built as x86 (EA shipped AnyCPU, which fails on 64-bit Windows when loading the 32-bit plugins).
        csharp('BinaryAssetBuilder', CORE, METRICS, REMOTE, platform='x86'),
        cpp('BinaryAssetBuilder.XmlCompiler', CORE, HASH, METRICS),
        cpp('BinaryAssetBuilder.W3XCompiler', CORE, HASH, METRICS, uses=['XDK7645_HEADERS']),
        cpp('BinaryAssetBuilder.TextureCompiler', CORE, HASH, METRICS, uses=['NVDXT', 'XDK7645']),
        cpp('BinaryAssetBuilder.AudioCompiler', CORE, HASH, METRICS),
        cpp('BinaryAssetBuilder.Tokenizer', CORE, HASH, METRICS),
    ],
}
PROGRAM = 'BinaryAssetBuilder'
# What the tools load that is not built here, with its licences.
SUPPLIED = ['antlr.runtime.dll', 'Mvp.Xml.dll', 'LICENSE.ANTLR.txt', 'LICENSE.Mvp.Xml.txt']

# The options each game's C++/CLI was compiled with: TW's is not optimised, RA3's is. /Z7 is /Zi
# without a separate file, and leaves __FILE__ relative.
TW_CLR = ['/Od', '/Ob1', '/Oi', '/Os', '/GF', '/DNDEBUG', '/Z7']
RA3_CLR = ['/O2', '/D_SECURE_SCL=0', '/Zc:wchar_t-', '/GS-', '/DNDEBUG', '/Z7']
CLR_FLAGS = {'TW': TW_CLR, 'KW': TW_CLR, 'RA3': RA3_CLR, 'RA3EP1': RA3_CLR, 'TT': RA3_CLR}
OPTIMISATION = ['/O2', '/Ob1', '/Oi', '/Os']
CLR_REFERENCES = ['System.Data.dll', 'System.dll', 'System.Xml.dll']
NETFX_RELEASES = {
    'TW': '2.0.50727.42',
    'KW': '2.0.50727.42',
    'RA3': '2.0.50727.832',
    'RA3EP1': '2.0.50727.832',
    'TT': '2.0.50727.832',
}
NETFX_ARCHIVE = ROOT / 'third_party' / 'netfx20' / 'netfx20.tar.xz'
NETFX_HELPERS = ('alink.dll', '1033/alinkui.dll', 'diasymreader.dll', 'mscorjit.dll', 'mscorpe.dll',
                 'mscorrc.dll', 'mscorsn.dll', 'mscorwks.dll')
LINK_FLAGS = ['/DLL', '/DEBUG', '/OPT:REF', '/INCREMENTAL:NO', '/ASSEMBLYDEBUG', '/SUBSYSTEM:CONSOLE']
SYSTEM_LIBRARIES = ['user32.lib', 'advapi32.lib']
JOBS = max(1, (os.cpu_count() or 2) - 1)


def fail(message):
    raise SystemExit(message)


# The toolchain

LOCATIONS = {  # variable: (default folder, a file it has to hold)
    'VS80': ('toolchain/vc2005sp1', 'Vc7/bin/cl.exe'),
    'VS80RTM': ('toolchain/vc2005', 'Vc7/bin/cl.exe'),
    'PSDK': ('toolchain/psdk', 'Lib/mscoree.lib'),
    'XDK': ('toolchain/xdk', 'lib/win32/d3dx9.lib'),
    'XDK7645': ('toolchain/xdk-7645', 'lib/win32/vs2005/d3dx9.lib'),
    'NVDXT': ('third_party/nvdxt', 'lib/nvDXTlibMTDLL.vc8.lib'),
    'QUICKTIME': ('third_party/quicktime', 'Libraries/qtmlClient.lib'),
}


def location(variable):
    default, _ = LOCATIONS[variable]
    return Path(os.environ.get(variable) or ROOT / default)


def available(variable):
    return (location(variable) / LOCATIONS[variable][1]).is_file()


def folder(variable):
    """The folder of a compiler or library, which has to be there."""
    if not available(variable):
        fail(f'{location(variable)} does not hold {LOCATIONS[variable][1]}.\n'
             f'Run scripts/setup-deps.py, or set {variable} to the right folder.')
    return location(variable)


# A 32-bit program whose manifest names no execution level gets its file access virtualised, and
# Windows 11 then leaks kernel handles each time one of these runs, until the next restart.
AS_INVOKER = """<assembly xmlns="urn:schemas-microsoft-com:asm.v1" manifestVersion="1.0">
  <trustInfo xmlns="urn:schemas-microsoft-com:asm.v3"><security><requestedPrivileges>
    <requestedExecutionLevel level="asInvoker" uiAccess="false"/>
  </requestedPrivileges></security></trustInfo>
</assembly>
"""
PATCHING = threading.Lock()


def programs(studio):
    """Visual C++ 2005's programs: a copy of the folder whose manifests ask to run as the caller."""
    original = studio / 'Vc7' / 'bin'
    names = ['cl.exe', 'link.exe', 'lib.exe', 'cvtres.exe']
    stamp = 0
    for name in names:
        stamp = zlib.crc32((original / name).read_bytes(), stamp)
    copy = BUILD / 'vc8' / f'{stamp:08x}'
    with PATCHING:
        if not copy.is_dir():
            copy.parent.mkdir(parents=True, exist_ok=True)
            with tempfile.TemporaryDirectory(dir=copy.parent) as scratch:
                made, manifest = Path(scratch) / 'bin', Path(scratch) / 'asinvoker.manifest'
                shutil.copytree(original, made)
                manifest.write_text(AS_INVOKER, encoding='ascii')
                for name in names:
                    # Some ask for it already, and a program that asks twice does not start.
                    if b'requestedExecutionLevel' not in (original / name).read_bytes():
                        os.chmod(made / name, 0o666)
                        run([original / 'mt.exe', '-nologo', '-manifest', manifest, f'-updateresource:{made / name};#1'], os.environ)
                try:
                    made.rename(copy)
                except OSError:
                    if not copy.is_dir():  # another build may have made it meanwhile
                        raise
    return copy


def framework(sdk):
    """Prepare the SDK's .NET Framework 2.0 reference assemblies alongside Windows' native runtime
    helpers so VC++ 2005 reads the exact release EA built against."""
    release = NETFX_RELEASES[sdk]
    root = BUILD / 'netfx' / release
    with PATCHING:
        if not root.is_dir():
            root.parent.mkdir(parents=True, exist_ok=True)
            with tempfile.TemporaryDirectory(dir=root.parent) as scratch:
                made = Path(scratch) / 'made'
                target = made / FRAMEWORK.name
                (target / '1033').mkdir(parents=True)
                for helper in NETFX_HELPERS:
                    shutil.copy2(FRAMEWORK / helper, target / helper)
                override = os.environ.get('NETFX20')
                if override:
                    assemblies = sorted((Path(override) / release).glob('*.dll'))
                    if not assemblies:
                        fail(f'{Path(override) / release} holds no .NET Framework {release} assemblies.')
                    for path in assemblies:
                        shutil.copy2(path, target / path.name)
                else:
                    if not NETFX_ARCHIVE.is_file():
                        fail(f'{NETFX_ARCHIVE} is missing (or set NETFX20 to a folder holding {release}).')
                    copied = 0
                    with lzma.open(NETFX_ARCHIVE, 'rb') as xz, tarfile.open(fileobj=xz, mode='r|') as tar:
                        for member in tar:
                            if member.isfile() and member.name.startswith(release + '/') and member.name.endswith('.dll'):
                                (target / Path(member.name).name).write_bytes(tar.extractfile(member).read())
                                copied += 1
                    if not copied:
                        fail(f'{NETFX_ARCHIVE} holds no assemblies for {release}.')
                try:
                    made.rename(root)
                except OSError:
                    if not root.is_dir():
                        raise
    return {'COMPLUS_InstallRoot': f'{root}\\', 'COMPLUS_Version': FRAMEWORK.name}


def environment(studio, include=(), extra=()):
    """The variables Visual C++ 2005 is run with. Options and folders of another compiler are left out."""
    own = {name: value for name, value in os.environ.items() if name.upper() not in ('CL', '_CL_', 'LINK', '_LINK_', 'LIBPATH')}
    psdk = folder('PSDK')
    own['PATH'] = os.pathsep.join([str(programs(studio)), str(studio / 'Common7' / 'IDE'), os.environ['PATH']])
    own['INCLUDE'] = os.pathsep.join(map(str, [studio / 'Vc7' / 'include', psdk / 'Include', *include]))
    own['LIB'] = os.pathsep.join(map(str, [studio / 'Vc7' / 'lib', psdk / 'Lib']))
    own.update(extra)
    return own


def run(command, env):
    """Run a tool from the repository's folder."""
    done = subprocess.run([str(part) for part in command], capture_output=True, text=True, errors='replace', env=env, cwd=ROOT)
    if done.returncode:
        fail(f'{Path(command[0]).name} failed ({done.returncode}):\n{(done.stdout + done.stderr).strip()[-3000:]}')


def response(path, arguments):
    """A tool's arguments in a file, as a command line is too short for them."""
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text('\n'.join(f'"{argument}"' if ' ' in str(argument) else str(argument) for argument in arguments) + '\n',
                    encoding='mbcs')
    return f'@{path}'


def relative(path):
    """A path as the compiler is given it: from the repository's folder, so that no other name ends
    up in what is built."""
    path = Path(os.path.normpath(path))
    return path.relative_to(ROOT) if ROOT in path.parents else path


def compile_all(jobs):
    """Run (command, environment) pairs side by side."""
    with ThreadPoolExecutor(JOBS) as pool:
        for finished in [pool.submit(run, *job) for job in jobs]:
            finished.result()


# Visual C++ projects

class Project:
    """What a .vcproj says of its first configuration."""

    def __init__(self, path):
        self.path, self.name, self.folder = path, path.stem, path.parent
        root = ElementTree.parse(path).getroot()
        self.settings = self.compiler(root.find('Configurations/Configuration'))
        self.files = []  # (source file, its own compiler settings) in the order they are linked
        for item in root.iter('File'):
            file = self.beside(item.get('RelativePath'))
            own = item.find('FileConfiguration')
            excluded = own is not None and own.get('ExcludedFromBuild') == 'true'
            if file.suffix.lower() in ('.c', '.cpp') and not excluded:
                self.files.append((file, self.compiler(own) if own is not None else {}))
        self.references = [self.beside(item.get('RelativePathToProject')) for item in root.iter('ProjectReference')]

    def beside(self, path):
        return Path(os.path.normpath(self.folder / path))

    @staticmethod
    def compiler(configuration):
        tool = configuration.find("Tool[@Name='VCCLCompilerTool']")
        return dict(tool.attrib) if tool is not None else {}

    def includes(self):
        """The additional include directories."""
        listed = self.settings.get('AdditionalIncludeDirectories', '')
        listed = re.sub(r'\$\((\w+)\)', lambda variable: str(folder(variable.group(1))), listed)
        return [relative(self.beside(item.strip(' "'))) for item in re.split('[;,]', listed) if item.strip()]


# The compiler options that Visual Studio 2005 makes of a project's settings, and its defaults.
OPTIONS = {
    'Optimization': {'0': '/Od', '1': '/O1', '2': '/O2', '3': '/Ox'},
    'InlineFunctionExpansion': {'0': '/Ob0', '1': '/Ob1', '2': '/Ob2'},
    'EnableIntrinsicFunctions': {'true': '/Oi'},
    'FavorSizeOrSpeed': {'1': '/Ot', '2': '/Os'},
    'OmitFramePointers': {'true': '/Oy', 'false': '/Oy-'},
    'StringPooling': {'true': '/GF'},
    'ExceptionHandling': {'0': None, '1': '/EHsc', '2': '/EHa'},
    'RuntimeLibrary': {'0': '/MT', '1': '/MTd', '2': '/MD', '3': '/MDd'},
    'BufferSecurityCheck': {'true': '/GS', 'false': '/GS-'},
    'EnableEnhancedInstructionSet': {'0': None, '1': '/arch:SSE', '2': '/arch:SSE2'},
    'FloatingPointModel': {'0': '/fp:precise', '1': '/fp:strict', '2': '/fp:fast'},
    'RuntimeTypeInfo': {'true': '/GR', 'false': '/GR-'},
    'TreatWChar_tAsBuiltInType': {'true': '/Zc:wchar_t', 'false': '/Zc:wchar_t-'},
    'DebugInformationFormat': {'0': None, '1': '/Z7', '3': '/Z7'},  # 3 is /Zi: see CLR_FLAGS
}
DEFAULTS = {'ExceptionHandling': '1', 'RuntimeLibrary': '0'}
DEBUG = {'Optimization': '0', 'InlineFunctionExpansion': '1', 'OmitFramePointers': 'false', 'DebugInformationFormat': '1'}
ELSEWHERE = {'Name', 'AdditionalIncludeDirectories'}


def options(project, own, debug):
    """The options for a file with settings of its own in a project."""
    flags = []
    for setting, value in {**DEFAULTS, **project.settings, **own, **(DEBUG if debug else {})}.items():
        if setting == 'PreprocessorDefinitions':
            flags += [f'/D{name}' for name in re.split('[;,]', value) if name]
        elif setting in OPTIONS and value in OPTIONS[setting]:
            flags += [OPTIONS[setting][value]] if OPTIONS[setting][value] else []
        elif setting not in ELSEWHERE:
            fail(f'{project.path.name}: {setting}="{value}" is not a setting this script knows')
    return flags


class Builder:
    """Builds one game's tools."""

    def __init__(self, sdk, out, debug, sp1_only):
        self.sdk, self.out, self.debug = sdk, out, debug
        self.source, self.work = ROOT / 'source' / sdk, BUILD / sdk
        self.libraries = {}
        # Only TW's native libraries were compiled with the first release of Visual C++ 2005.
        self.native_variable = 'VS80'
        if sdk in ('TW', 'KW') and not sp1_only:
            if available('VS80RTM'):
                self.native_variable = 'VS80RTM'
            else:
                print('TW/KW: no Visual C++ 2005 without Service Pack 1, so Service Pack 1 compiles the native libraries too.\n'
                      '    The first release is only needed to reproduce the original code of rwaudiocore byte for byte.')

    def file(self, name):
        """An assembly's file in the output folder."""
        return self.out / (name + ('.exe' if name == PROGRAM else '.dll'))

    def products(self, assembly):
        file = self.file(assembly.name)
        return [file, file.with_suffix('.pdb')] + ([file.with_name(file.name + '.config')] if assembly.name == PROGRAM else [])

    def supply(self):
        self.out.mkdir(parents=True, exist_ok=True)
        for name in SUPPLIED:
            shutil.copyfile(MANAGED / name, self.out / name)

    def build(self, assembly):
        work = self.work / assembly.name
        shutil.rmtree(work, ignore_errors=True)
        work.mkdir(parents=True)
        made = work / self.file(assembly.name).name
        (self.build_csharp if assembly.language == 'C#' else self.build_cpp)(assembly, work, made)
        for product in self.products(assembly):
            if (work / product.name).is_file() and (self.debug or product.suffix != '.pdb'):
                shutil.copyfile(work / product.name, product)
            else:
                product.unlink(missing_ok=True)

    # C#

    def build_csharp(self, assembly, work, made):
        source = self.source / assembly.name
        # The classes that xsd.exe made from a schema go last, as they were added last.
        files = sorted(source.rglob('*.cs'), key=lambda path: (path.with_suffix('.xsd').is_file(), str(path).lower()))
        arguments = ['/nologo', '/warn:0', f'/target:{"exe" if assembly.name == PROGRAM else "library"}', f'/platform:{assembly.platform}',
                     *(['/debug+', '/optimize-'] if self.debug else ['/debug-', '/optimize+']), f'/out:{relative(made)}']
        arguments += [f'/reference:{relative(self.file(name))}' for name in assembly.references]
        arguments += [f'/resource:{relative(path)},{name}' for path, name in self.resources(source, work)]
        arguments += [relative(path) for path in files]
        run([FRAMEWORK / 'csc.exe', response(work / 'csc.rsp', arguments)], os.environ)
        config = source / 'app.config'
        if config.is_file():
            shutil.copyfile(config, made.with_name(made.name + '.config'))

    def resources(self, source, work):
        """What an assembly embeds: its forms' resources, compiled, and its schemas."""
        found = []
        for resx in sorted(source.rglob('*.resx')):
            # Visual Studio names a form's resources after its class.
            namespace = re.search(r'^namespace ([\w.]+)', resx.with_suffix('.cs').read_text(encoding='utf-8-sig'), re.M).group(1)
            name = f'{namespace}.{resx.stem}.resources'
            run([folder('VS80') / 'SDK' / 'v2.0' / 'Bin' / 'ResGen.exe', resx, work / name], os.environ)
            found.append((work / name, name))
        return found + [(schema, schema.name) for schema in sorted(source.rglob('*.xsd'))]

    # C++/CLI

    def build_cpp(self, assembly, work, made):
        project = Project(self.source / assembly.name / f'{assembly.name}.vcproj')
        studio = folder('VS80')
        before, after, libraries = [], [], []
        if 'NVDXT' in assembly.uses:
            before.append(relative(folder('NVDXT') / 'inc'))
            libraries.append(folder('NVDXT') / 'lib' / 'nvDXTlibMTDLL.vc8.lib')
            # Its headers include "../../../MemoryTracker.h", as they lay in the project's folder nvdxt/inc/dds.
            after.append(project.folder / 'nvdxt' / 'inc' / 'dds')
        for variable, subfolder in (('XDK', ''), ('XDK7645', 'vs2005')):
            if variable in assembly.uses or f'{variable}_HEADERS' in assembly.uses:
                before.append(relative(folder(variable) / 'include' / 'win32'))
            if variable in assembly.uses:
                libraries += [folder(variable) / 'lib' / 'win32' / subfolder / name for name in ('d3d9.lib', 'd3dx9.lib', 'xgraphics.lib')]
                libraries += SYSTEM_LIBRARIES
        libraries += self.link_libraries(project)

        env = environment(studio, after, framework(self.sdk))
        # The folders searched before the system's: /I comes ahead of INCLUDE.
        own = [relative(project.folder / 'External')] if (project.folder / 'External').is_dir() else []
        includes = [f'/I{path}' for path in before + project.includes() + own]
        flags = CLR_FLAGS[self.sdk]
        if self.debug:
            # The others decide what a type looks like, which the native libraries have to agree on.
            flags = ['/Od'] + [flag for flag in flags if flag not in OPTIMISATION + ['/Od']]
        references = [f'/FU{name}' for name in CLR_REFERENCES]
        references += [f'/FU{relative(self.file(name))}' for name in assembly.references]
        compiler, linker, embedder = (programs(studio) / name for name in ('cl.exe', 'link.exe', 'mt.exe'))
        objects, jobs = [], []
        for file, _ in project.files:
            target = work / 'obj' / (file.stem + '.obj')
            objects.append(target)
            jobs.append(([compiler, response(target.with_suffix('.rsp'), [
                '/nologo', '/clr', '/bigobj', '/c', '/MD', '/W0', *flags, *includes, *references, f'/Fo{relative(target)}', relative(file)])], env))
        compile_all(jobs)
        run([linker, response(work / 'link.rsp', [
            '/nologo', *LINK_FLAGS, f'/OUT:{relative(made)}', f'/PDB:{relative(made.with_suffix(".pdb"))}', '/PDBALTPATH:%_PDB%',
            *map(relative, objects), *(path if path in SYSTEM_LIBRARIES else relative(path) for path in libraries)])], env)
        # Windows finds the C runtime through the manifest, which has to be inside a library.
        run([embedder, '-nologo', '-manifest', made.with_name(made.name + '.manifest'), f'-outputresource:{made};#2'], env)

    def link_libraries(self, project):
        """The static libraries for a project's references, in the order the linker has to search them."""
        linked = self.packages(project, {})
        libraries = [library for library in linked.values() if library]
        if 'SIMEX' in linked:
            libraries.insert(libraries.index(linked['SIMEX']) + 1, folder('QUICKTIME') / 'Libraries' / 'qtmlClient.lib')
            variable = 'XDK' if self.sdk in ('TW', 'KW') else 'XDK7645'
            encoder = folder(variable) / 'lib' / 'win32' / 'vs2005' / 'xmaencoder.lib'
            if not encoder.is_file():
                fail(f'{encoder} is missing.\nRun scripts/setup-deps.py --sdk {self.sdk}, or set {variable} to the right folder.')
            libraries.append(encoder)
            libraries += SYSTEM_LIBRARIES
        return libraries

    def packages(self, project, found):
        """{name: library} of the packages a project references, its own first and in its order, then theirs."""
        direct = [Project(path) for path in project.references if path.stem not in found]
        found.update((package.name, None) for package in direct)
        for package in direct:
            self.packages(package, found)
            found[package.name] = self.package(package)
        return found

    def package(self, project):
        """A package's static library, compiled once. One that has only headers has none."""
        if not project.files:
            return None
        if project.name not in self.libraries:
            work = self.work / 'External' / project.name
            shutil.rmtree(work, ignore_errors=True)
            studio = folder(self.native_variable)
            env = environment(studio)
            includes = [f'/I{path}' for path in project.includes()]
            objects, jobs = [], []
            for file, own in project.files:
                target = work / (file.stem + '.obj')
                objects.append(target)
                jobs.append(([programs(studio) / 'cl.exe', response(target.with_suffix('.rsp'), [
                    '/nologo', '/c', '/W0', *options(project, own, self.debug), *includes, f'/Fo{relative(target)}', relative(file)])], env))
            compile_all(jobs)
            library = work / (project.name + '.lib')
            run([programs(studio) / 'lib.exe', response(work / 'lib.rsp', ['/nologo', f'/OUT:{relative(library)}', *map(relative, objects)])], env)
            self.libraries[project.name] = library
        return self.libraries[project.name]


def selected(sdk, names, builder):
    """The assemblies to build: all of them, or those named and what they reference that is not built yet."""
    assemblies = ASSEMBLIES[sdk]
    if not names:
        return assemblies
    known = {assembly.name: assembly for assembly in assemblies}
    wanted = {name for name in names if name in known}
    seen = set()

    def need(name):
        for reference in known[name].references:
            if reference in known and reference not in seen:
                seen.add(reference)
                if not builder.file(reference).is_file():
                    wanted.add(reference)
                need(reference)
    for name in list(wanted):
        need(name)
    return [assembly for assembly in assemblies if assembly.name in wanted]


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--sdk', choices=['TW', 'KW', 'RA3', 'RA3EP1', 'TT', 'all'], default='all', help='the tools to build (default: all)')
    parser.add_argument('--assembly', nargs='+', default=[], metavar='NAME',
                        help='build only these, and what they reference that is not built yet')
    parser.add_argument('--out', type=Path, default=ROOT / 'out', metavar='DIR', help='folder for the tools (default: out)')
    parser.add_argument('--sp1-only', action='store_true', help='compile TW/KW\'s native libraries with Service Pack 1 as well')
    parser.add_argument('--debug', action='store_true', help='compile without optimisation and keep the debug information')
    parser.add_argument('--clean', action='store_true', help='remove the previous build first')
    arguments = parser.parse_args()
    if os.name != 'nt':
        fail('The build and its compilers run on Windows only.')
    if not (FRAMEWORK / 'csc.exe').is_file():
        fail(f'{FRAMEWORK} has no csc.exe: turn on the Windows feature ".NET Framework 3.5 (includes .NET 2.0 and 3.0)".')
    sdks = list(ASSEMBLIES) if arguments.sdk == 'all' else [arguments.sdk]
    unknown = [name for name in arguments.assembly if not any(name == assembly.name for sdk in sdks for assembly in ASSEMBLIES[sdk])]
    if unknown:
        fail(f'No assembly {", ".join(unknown)}. There are:\n  ' + '\n  '.join(
            sorted({assembly.name for sdk in sdks for assembly in ASSEMBLIES[sdk]})))
    if arguments.assembly:
        # A game without any of these assemblies is left alone, also by --clean.
        sdks = [sdk for sdk in sdks if any(assembly.name in arguments.assembly for assembly in ASSEMBLIES[sdk])]
    out = Path(os.path.abspath(arguments.out))
    started, count = time.time(), 0
    for sdk in sdks:
        builder = Builder(sdk, out / sdk, arguments.debug, arguments.sp1_only)
        if arguments.clean:
            shutil.rmtree(builder.work, ignore_errors=True)
            for assembly in ASSEMBLIES[sdk]:
                for product in builder.products(assembly):
                    product.unlink(missing_ok=True)
        builder.supply()
        for assembly in selected(sdk, arguments.assembly, builder):
            begun = time.time()
            print(f'{sdk} {assembly.name}', end=' ', flush=True)
            builder.build(assembly)
            print(f'({time.time() - begun:.0f} s)', flush=True)
            count += 1
    print(f'Built {count} assemblies in {time.time() - started:.0f} s: {out}')


if __name__ == '__main__':
    main()
