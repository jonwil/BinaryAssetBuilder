/*
**  sagetools
**  Copyright 2026 Jonathan Wilson
**
**  This program is free software: you can redistribute it and/or modify
**  it under the terms of the GNU General Public License as published by
**  the Free Software Foundation, either version 3 of the License, or
**  (at your option) any later version.
**
**  This program is distributed in the hope that it will be useful,
**  but WITHOUT ANY WARRANTY; without even the implied warranty of
**  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**  GNU General Public License for more details.
**
**  You should have received a copy of the GNU General Public License
**  along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#include "bigfile.h"
#define NOMINMAX
#include <windows.h>
#include <string.h>
#include <algorithm>
#include <condition_variable>
#include <mutex>
#include <new>
#include <system_error>
#include <thread>
#include "codex.h"
#include "refcodex.h"

static const unsigned int HeaderSize = 16;
static const unsigned int FooterSize = 8;
static const unsigned int Alignment = 64;
static const unsigned int BlockSize = 0x100000;

static BigError Get_Last_Error(const wchar_t* action, const std::wstring& path)
{
    wchar_t text[512];
    DWORD error = GetLastError();
    DWORD length = FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, error, 0, text, _countof(text), NULL);

    while (length > 0 && text[length - 1] <= L' ')
    {
        length--;
    }

    return BigError{ std::wstring(action) + L" " + Get_Shown_Path(path) + L": " + std::wstring(text, length) };
}

std::wstring Get_Long_Path(const std::wstring& path)
{
    if (path.compare(0, 4, L"\\\\?\\") == 0)
    {
        return path;
    }

    DWORD length = GetFullPathNameW(path.c_str(), 0, NULL, NULL);
    std::wstring result(length, L'\0');
    result.resize(length ? GetFullPathNameW(path.c_str(), length, &result[0], NULL) : 0);

    if (result.empty())
    {
        throw BigError{ L"'" + path + L"' is not a path." };
    }

    if (result.compare(0, 4, L"\\\\.\\") == 0)
    {
        return result;
    }

    return result.compare(0, 2, L"\\\\") == 0 ? L"\\\\?\\UNC\\" + result.substr(2) : L"\\\\?\\" + result;
}

std::wstring Get_Shown_Path(const std::wstring& path)
{
    if (path.compare(0, 8, L"\\\\?\\UNC\\") == 0)
    {
        return L"\\\\" + path.substr(8);
    }

    return path.compare(0, 4, L"\\\\?\\") == 0 ? path.substr(4) : path;
}

static FilePointer Open(const std::wstring& path, const wchar_t* mode, const wchar_t* action)
{
    // Nobody else can write to the file while it is open.
    FILE* file = _wfsopen(Get_Long_Path(path).c_str(), mode, _SH_DENYWR);

    if (!file)
    {
        throw Get_Last_Error(action, path);
    }

    return FilePointer(file);
}

FilePointer Open_To_Read(const std::wstring& path)
{
    return Open(path, L"rb", L"Cannot read");
}

FilePointer Open_To_Write(const std::wstring& path)
{
    return Open(path, L"wb", L"Cannot write");
}

unsigned long long Get_Size(FILE* file)
{
    _fseeki64(file, 0, SEEK_END);
    unsigned long long size = _ftelli64(file);
    _fseeki64(file, 0, SEEK_SET);
    return size;
}

static const BigError WriteError = { L"Cannot write the file. The disk may be full." };

static void Write_Bytes(FILE* file, const void* data, size_t size)
{
    if (fwrite(data, 1, size, file) != size)
    {
        throw WriteError;
    }
}

// The last bytes are only written now, so this can fail too.
static void Close_Written(FilePointer& file)
{
    if (fclose(file.release()) != 0)
    {
        throw WriteError;
    }
}

static void Copy_Bytes(FILE* in, FILE* out, unsigned long long size)
{
    std::unique_ptr<char[]> block(new char[BlockSize]);

    while (size > 0)
    {
        size_t count = (size_t)std::min<unsigned long long>(size, BlockSize);

        if (fread(block.get(), 1, count, in) != count)
        {
            throw BigError{ L"Cannot read all of the file." };
        }

        Write_Bytes(out, block.get(), count);
        size -= count;
    }
}

// Goes through packed data as REF_decode does, but only to see that it stays inside both buffers and fills the second.
static bool Is_Valid_Packed(const unsigned char* data, unsigned int size, unsigned int unpackedsize)
{
    unsigned int type = ggetm(data, 2);
    unsigned int position = 2 + ((type & 0x8000) ? 4 : 3) * ((type & 0x100) ? 2 : 1);
    unsigned int written = 0;

    while (position < size)
    {
        unsigned char first = data[position];
        unsigned int length = first < 0x80 ? 2 : first < 0xc0 ? 3 : first < 0xe0 ? 4 : 1;

        if (length > size - position)
        {
            return false;
        }

        const unsigned char* command = data + position;
        unsigned int literal = first & 3;
        unsigned int distance = 0;
        unsigned int match = 0;
        position += length;

        if (length == 2)
        {
            distance = ((first & 0x60) << 3) + command[1] + 1;
            match = ((first & 0x1c) >> 2) + 3;
        }
        else if (length == 3)
        {
            literal = command[1] >> 6;
            distance = ((command[1] & 0x3f) << 8) + command[2] + 1;
            match = (first & 0x3f) + 4;
        }
        else if (length == 4)
        {
            distance = ((first & 0x10) << 12) + (command[1] << 8) + command[2] + 1;
            match = ((first & 0x0c) << 6) + command[3] + 5;
        }
        else if (first < 0xfc)
        {
            literal = ((first & 0x1f) << 2) + 4;
        }

        if (literal > size - position || literal > unpackedsize - written)
        {
            return false;
        }

        position += literal;
        written += literal;

        if (first >= 0xfc)
        {
            return written == unpackedsize;
        }

        if (distance > written || match > unpackedsize - written)
        {
            return false;
        }

        written += match;
    }

    return false;
}

BigReader::BigReader(const std::wstring& filename) : handle(Open_To_Read(filename))
{
    const BigError damaged = { Get_Shown_Path(filename) + L" is not a .big file, or it is damaged." };
    unsigned long long length = Get_Size(handle.get());
    unsigned char header[HeaderSize];

    if (fread(header, 1, HeaderSize, handle.get()) != HeaderSize || (memcmp(header, "BIG4", 4) != 0 && memcmp(header, "BIGF", 4) != 0))
    {
        throw damaged;
    }

    unsigned int filecount = ggetm(header + 8, 4);
    unsigned int headersize = ggetm(header + 12, 4);

    if (headersize < HeaderSize || headersize > length)
    {
        throw damaged;
    }

    std::vector<char> names(headersize - HeaderSize + 1);
    fread(names.data(), 1, names.size() - 1, handle.get());
    const char* headerptr = names.data();
    const char* headerend = headerptr + names.size() - 1;

    for (unsigned int i = 0; i < filecount; i++)
    {
        // An offset, a size and at least the zero behind the name
        if (headerend - headerptr < 9)
        {
            throw damaged;
        }

        BigEntry entry;
        entry.offset = ggetm(headerptr, 4);
        entry.size = ggetm(headerptr + 4, 4);
        entry.name = headerptr + 8;
        entry.compressed = false;
        entry.unpackedsize = entry.size;
        headerptr += 8 + entry.name.size() + 1;

        if (headerptr > headerend || (unsigned long long)entry.offset + entry.size > length)
        {
            throw damaged;
        }

        if (entry.size > 12)
        {
            char start[12];
            _fseeki64(handle.get(), entry.offset, SEEK_SET);
            fread(start, 1, sizeof(start), handle.get());

            if (REF_is(start))
            {
                entry.unpackedsize = REF_size(start);
                entry.compressed = true;
            }
        }

        entries.push_back(entry);
    }
}

void BigReader::Extract_File(int index, const std::wstring& outfilename)
{
    const BigEntry& entry = entries[index];
    _fseeki64(handle.get(), entry.offset, SEEK_SET);

    if (!entry.compressed)
    {
        FilePointer file = Open_To_Write(outfilename);
        Copy_Bytes(handle.get(), file.get(), entry.size);
        Close_Written(file);
        return;
    }

    std::unique_ptr<unsigned char[]> packed(new unsigned char[entry.size]);

    if (fread(packed.get(), 1, entry.size, handle.get()) != entry.size)
    {
        throw BigError{ L"Cannot read all of the file." };
    }

    if (!Is_Valid_Packed(packed.get(), entry.size, entry.unpackedsize))
    {
        throw BigError{ L"The packed data is damaged." };
    }

    std::unique_ptr<char[]> data(new char[entry.unpackedsize]);
    REF_decode(data.get(), packed.get());
    FilePointer file = Open_To_Write(outfilename);
    Write_Bytes(file.get(), data.get(), entry.unpackedsize);
    Close_Written(file);
}

// Compresses files in several threads. The results are taken in the order of the files.
class Packer
{
public:
    Packer(const std::vector<BigWriteEntry>& entries, unsigned int threshold);
    ~Packer();
    // Waits for a file. Returns null if it has to be stored as it is, also if it cannot be read or memory runs out.
    std::unique_ptr<char[]> Take(size_t index, unsigned int& size);
    // Called for each result when it is not needed any more.
    void Give_Back(unsigned long long size);
private:
    struct Result
    {
        std::unique_ptr<char[]> data;
        unsigned int size = 0;
        bool isdone = false;
    };

    // What files in work and results that wait may take. A larger file is packed alone.
    static const unsigned long long MemoryLimit = 0x40000000;

    void Run();
    void Pack(Result& result, FILE* file, unsigned int filesize);

    const std::vector<BigWriteEntry>& filenames;
    const unsigned int threshold;
    std::vector<Result> results;
    std::vector<std::thread> threads;
    std::mutex nextlock;
    size_t next;
    std::mutex lock;
    std::condition_variable changed;
    unsigned long long used;
    bool isstopped;
};

Packer::Packer(const std::vector<BigWriteEntry>& entries, unsigned int threshold) : filenames(entries), threshold(threshold), results(entries.size()), next(0), used(0), isstopped(false)
{
    size_t count = std::count_if(entries.begin(), entries.end(), [](const BigWriteEntry& entry) { return entry.compressed; });
    count = std::min<size_t>(count, std::max(1u, std::thread::hardware_concurrency()));

    try
    {
        for (size_t i = 0; i < count; i++)
        {
            threads.emplace_back(&Packer::Run, this);
        }
    }
    catch (const std::system_error&)
    {
        if (threads.empty())
        {
            throw BigError{ L"Windows cannot start another thread." };
        }
    }
}

Packer::~Packer()
{
    {
        std::lock_guard<std::mutex> guard(lock);
        isstopped = true;
    }

    changed.notify_all();

    for (std::thread& thread : threads)
    {
        thread.join();
    }
}

std::unique_ptr<char[]> Packer::Take(size_t index, unsigned int& size)
{
    std::unique_lock<std::mutex> guard(lock);
    Result& result = results[index];
    changed.wait(guard, [&] { return result.isdone; });
    size = result.size;
    return std::move(result.data);
}

void Packer::Give_Back(unsigned long long size)
{
    {
        std::lock_guard<std::mutex> guard(lock);
        used -= size;
    }

    changed.notify_all();
}

void Packer::Run()
{
    for (;;)
    {
        size_t index;
        unsigned int filesize = 0;
        unsigned long long memory = 0;
        FilePointer file;

        {
            // Memory is given out in the order of the files, so the one that is written next never waits for a later one.
            std::lock_guard<std::mutex> order(nextlock);

            while (next < filenames.size() && !filenames[next].compressed)
            {
                next++;
            }

            if (next == filenames.size())
            {
                return;
            }

            index = next++;

            try
            {
                file = Open_To_Read(filenames[index].srcfilename);
                unsigned long long size = Get_Size(file.get());
                filesize = size < MemoryLimit ? (unsigned int)size : 0;
            }
            catch (...)
            {
            }

            memory = filesize * 2ull;
            std::unique_lock<std::mutex> guard(lock);
            changed.wait(guard, [&] { return used == 0 || used + memory <= MemoryLimit || isstopped; });

            if (isstopped)
            {
                return;
            }

            used += memory;
        }

        try
        {
            if (filesize > threshold)
            {
                Pack(results[index], file.get(), filesize);
            }
        }
        catch (const std::bad_alloc&)
        {
        }

        {
            std::lock_guard<std::mutex> guard(lock);
            used -= memory - results[index].size;
            results[index].isdone = true;
        }

        changed.notify_all();
    }
}

void Packer::Pack(Result& result, FILE* file, unsigned int filesize)
{
    // The result depends on where the data lies in memory (see teff in refencode.cpp). new gives an address that is a
    // multiple of 8, as it was for EA.
    std::unique_ptr<char[]> data(new char[filesize]);

    if (fread(data.get(), 1, filesize, file) != filesize)
    {
        return;
    }

    // Data without repetitions grows by one byte for every 112, and there is a header.
    std::unique_ptr<char[]> packed(new char[filesize + filesize / 100 + 1024]);
    unsigned int size = REF_encode(packed.get(), data.get(), filesize);
    data.reset();

    // The size is 0 if there was no memory for its tables.
    if (size == 0 || (unsigned long long)size + threshold >= filesize)
    {
        return;
    }

    result.data.reset(new char[size]);
    memcpy(result.data.get(), packed.get(), size);
    result.size = size;
}

void BigWriter::Add_File(const std::wstring& srcfilename, const std::wstring& destfilename, bool compressed)
{
    // The games look for names in lower case, with backslashes.
    std::wstring lower(destfilename.size(), L'\0');
    LCMapStringEx(LOCALE_NAME_INVARIANT, LCMAP_LOWERCASE, destfilename.c_str(), (int)destfilename.size(), &lower[0], (int)lower.size(), NULL, NULL, 0);
    std::replace(lower.begin(), lower.end(), L'/', L'\\');
    std::string name(lower.size() * 3, '\0');
    name.resize(WideCharToMultiByte(CP_UTF8, 0, lower.c_str(), (int)lower.size(), &name[0], (int)name.size(), NULL, NULL));

    if (name.empty())
    {
        throw BigError{ L"A file needs a name in the archive: " + Get_Shown_Path(srcfilename) };
    }

    filenames.push_back(BigWriteEntry{ srcfilename, name, compressed });
}

void BigWriter::Sort_Files()
{
    std::sort(filenames.begin(), filenames.end(), [](const BigWriteEntry& a, const BigWriteEntry& b) { return a.destfilename < b.destfilename; });
}

unsigned long long BigWriter::Write(const std::wstring& outfilename)
{
    const std::wstring path = Get_Long_Path(outfilename);
    const std::wstring temporary = path + L".tmp";
    unsigned long long headersize = HeaderSize + FooterSize;

    for (const BigWriteEntry& entry : filenames)
    {
        headersize += 8 + entry.destfilename.size() + 1;
    }

    const BigError toolarge = { L"The files are larger than the 4 GB that a .big file can hold." };
    std::vector<char> header((size_t)headersize);
    char* headerptr = header.data() + HeaderSize;
    unsigned long long position = headersize;
    FilePointer handle = Open_To_Write(temporary);

    try
    {
        Packer packer(filenames, threshold);
        Write_Bytes(handle.get(), header.data(), header.size());

        for (size_t i = 0; i < filenames.size(); i++)
        {
            const BigWriteEntry& entry = filenames[i];
            static const char zeros[Alignment] = { 0 };
            unsigned int padding = (unsigned int)(0 - position) % Alignment;
            unsigned long long filesize;
            unsigned int packedsize = 0;
            std::unique_ptr<char[]> packed;

            if (entry.compressed)
            {
                packed = packer.Take(i, packedsize);
            }

            FilePointer in;

            if (packed)
            {
                filesize = packedsize;
            }
            else
            {
                in = Open_To_Read(entry.srcfilename);
                filesize = Get_Size(in.get());
            }

            if (position + padding + filesize > 0xffffffff)
            {
                throw toolarge;
            }

            Write_Bytes(handle.get(), zeros, padding);
            position += padding;

            if (packed)
            {
                Write_Bytes(handle.get(), packed.get(), packedsize);
                packer.Give_Back(packedsize);
            }
            else
            {
                Copy_Bytes(in.get(), handle.get(), filesize);
            }

            gputm(headerptr, (unsigned int)position, 4);
            gputm(headerptr + 4, (unsigned int)filesize, 4);
            strcpy(headerptr + 8, entry.destfilename.c_str());
            headerptr += 8 + entry.destfilename.size() + 1;
            position += filesize;
        }

        gputm(header.data(), 'BIG4', 4);
        gputi(header.data() + 4, (unsigned int)position, 4);
        gputm(header.data() + 8, (unsigned int)filenames.size(), 4);
        gputm(header.data() + 12, (unsigned int)headersize, 4);
        gputm(headerptr, 'L280', 4);
        gputm(headerptr + 4, compress ? 0x15050001 : 0x15050000, 4);
        _fseeki64(handle.get(), 0, SEEK_SET);
        Write_Bytes(handle.get(), header.data(), header.size());
        Close_Written(handle);

        if (!MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING))
        {
            throw Get_Last_Error(L"Cannot replace", outfilename);
        }
    }
    catch (...)
    {
        handle.reset();
        DeleteFileW(temporary.c_str());
        throw;
    }

    return position;
}
