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

#define NOMINMAX
#include <windows.h>
#include <shlwapi.h>
#include <stdio.h>
#include <algorithm>
#include <filesystem>
#include <new>
#include <string>
#include <vector>
#include "bigfile.h"

static const wchar_t* const Usage =
    L"Creates a .big file, or unpacks one.\n"
    L"\n"
    L"  BigTool -create -big FILE -path FOLDER [-compress] [-exclude PATTERN]...\n"
    L"  BigTool -create -big FILE -list LIST [-compress]\n"
    L"  BigTool -big FILE -path FOLDER\n"
    L"\n"
    L"  -create    Put the files into a new .big file. Without it the .big file is unpacked.\n"
    L"  -big       The .big file\n"
    L"  -path      The folder to pack, or to unpack to\n"
    L"  -compress  Compress the files that get smaller by it\n"
    L"  -exclude   Leave out the files with this name, such as *.tmp. Files with the extension .asset never go in.\n"
    L"  -list      A text file with a line \"file\"=\"name in the .big file\" for each file. The lines -pack1 and -pack0\n"
    L"             turn compression on and off for those after them.\n";

static void Print(FILE* file, const std::wstring& text)
{
    // Programs that read this expect the code page of the console.
    UINT codepage = GetConsoleOutputCP() ? GetConsoleOutputCP() : GetOEMCP();
    std::string bytes(text.size() * 4, '\0');
    bytes.resize(WideCharToMultiByte(codepage, 0, text.c_str(), (int)text.size(), &bytes[0], (int)bytes.size(), NULL, NULL));
    fwrite(bytes.data(), 1, bytes.size(), file);
}

// Text in UTF-8, or in the code page of Windows if it is not valid UTF-8
static std::wstring Get_Text(const std::string& bytes)
{
    std::wstring text(bytes.size(), L'\0');
    int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes.data(), (int)bytes.size(), &text[0], (int)text.size());

    if (length == 0)
    {
        length = MultiByteToWideChar(CP_ACP, 0, bytes.data(), (int)bytes.size(), &text[0], (int)text.size());
    }

    text.resize(length);
    return text;
}

static std::wstring Trim(const std::wstring& text)
{
    size_t start = text.find_first_not_of(L" \t\r\n");
    return start == std::wstring::npos ? L"" : text.substr(start, text.find_last_not_of(L" \t\r\n") - start + 1);
}

static std::wstring Strip_Quotes(const std::wstring& text)
{
    std::wstring result = Trim(text);
    return result.size() >= 2 && result.front() == L'"' && result.back() == L'"' ? result.substr(1, result.size() - 2) : result;
}

// The message of the exception that was caught
static std::wstring Get_Error()
{
    try
    {
        throw;
    }
    catch (const BigError& error)
    {
        return error.message;
    }
    catch (const std::filesystem::filesystem_error& error)
    {
        return Get_Shown_Path(error.path1().native()) + L": " + Get_Text(error.code().message());
    }
    catch (const std::bad_alloc&)
    {
        return L"There is not enough memory.";
    }
}

static bool Has_Extension(const std::wstring& name, std::initializer_list<const wchar_t*> extensions)
{
    const wchar_t* extension = PathFindExtensionW(name.c_str());
    return std::any_of(extensions.begin(), extensions.end(), [&](const wchar_t* other) { return _wcsicmp(extension, other) == 0; });
}

static bool Is_Same_Path(const std::wstring& a, const std::wstring& b)
{
    return CompareStringOrdinal(a.c_str(), -1, b.c_str(), -1, TRUE) == CSTR_EQUAL;
}

static void Add_Folder(BigWriter& writer, const std::wstring& path, const std::wstring& big, const std::vector<std::wstring>& excluded, bool compress)
{
    std::wstring folder = Get_Long_Path(path);

    if (!std::filesystem::is_directory(folder))
    {
        throw BigError{ L"There is no folder " + Get_Shown_Path(folder) + L"." };
    }

    if (folder.back() != L'\\')
    {
        folder += L'\\';
    }

    for (const std::filesystem::directory_entry& entry : std::filesystem::recursive_directory_iterator(folder, std::filesystem::directory_options::follow_directory_symlink))
    {
        if (entry.is_directory() || Is_Same_Path(entry.path().native(), big) || Is_Same_Path(entry.path().native(), big + L".tmp"))
        {
            continue;
        }

        std::wstring name = entry.path().native().substr(folder.size());

        if (!Has_Extension(name, { L".asset" }) && std::none_of(excluded.begin(), excluded.end(), [&](const std::wstring& pattern) {
            return PathMatchSpecW(name.c_str(), pattern.c_str()) || PathMatchSpecW(PathFindFileNameW(name.c_str()), pattern.c_str()); }))
        {
            // EA's archives never have these compressed.
            writer.Add_File(entry.path().native(), name, compress && !Has_Extension(name, { L".cdata", L".vp6", L".snd", L".imp" }));
        }
    }

    writer.Sort_Files();
    writer.Set_Compress(compress);
}

static void Add_List(BigWriter& writer, const std::wstring& path, bool compress)
{
    FilePointer file = Open_To_Read(path);
    std::string bytes((size_t)Get_Size(file.get()), '\0');
    bytes.resize(fread(&bytes[0], 1, bytes.size(), file.get()));

    if (bytes.compare(0, 3, "\xef\xbb\xbf") == 0)
    {
        bytes.erase(0, 3);
    }

    int number = 0;

    for (size_t start = 0; start < bytes.size();)
    {
        size_t end = std::min(bytes.find('\n', start), bytes.size());
        std::wstring line = Trim(Get_Text(bytes.substr(start, end - start)));
        start = end + 1;
        number++;

        if (line.empty())
        {
            continue;
        }

        if (line == L"-pack0" || line == L"-pack1")
        {
            compress = line == L"-pack1";
            continue;
        }

        if (line.compare(0, 11, L"-packthresh") == 0)
        {
            writer.Set_Threshold(wcstoul(line.c_str() + 11, NULL, 10));
            continue;
        }

        // A name in quotes can have a = in it.
        size_t separator = line.find(L'=', line[0] == L'"' ? line.find(L'"', 1) : 0);

        if (separator == std::wstring::npos || Strip_Quotes(line.substr(0, separator)).empty() || Strip_Quotes(line.substr(separator + 1)).empty())
        {
            throw BigError{ L"Line " + std::to_wstring(number) + L" of " + path + L" is not \"file\"=\"name\": " + line };
        }

        writer.Add_File(Strip_Quotes(line.substr(0, separator)), Strip_Quotes(line.substr(separator + 1)), compress);
    }

    writer.Set_Compress(compress);
}

static void Create(const std::wstring& big, const std::wstring& path, const std::wstring& list, const std::vector<std::wstring>& excluded, bool compress)
{
    BigWriter writer;

    if (!list.empty())
    {
        Add_List(writer, list, compress);
    }
    else
    {
        Add_Folder(writer, path, Get_Long_Path(big), excluded, compress);
    }

    std::filesystem::create_directories(std::filesystem::path(Get_Long_Path(big)).parent_path());
    unsigned long long size = writer.Write(big);
    Print(stdout, L"Created " + big + L": " + std::to_wstring(writer.Get_File_Count()) + L" files, " + std::to_wstring(size) + L" bytes\n");
}

// Whether a file with this name stays in the folder that the .big file is unpacked to
static bool Is_Safe_Name(const std::wstring& name)
{
    if (name.empty() || name.find(L':') != std::wstring::npos || name.front() == L'\\' || name.front() == L'/')
    {
        return false;
    }

    const std::filesystem::path path(name);
    return std::none_of(path.begin(), path.end(), [](const std::filesystem::path& part) { return part == L".."; });
}

// Returns whether all files were unpacked.
static bool Extract(const std::wstring& big, const std::wstring& path)
{
    BigReader reader(big);
    std::wstring folder = Get_Long_Path(path);
    int failures = 0;

    if (folder.back() != L'\\')
    {
        folder += L'\\';
    }

    std::filesystem::create_directories(folder);

    for (int i = 0; i < reader.Get_File_Count(); i++)
    {
        std::wstring name = Get_Text(reader.Get_File_Entry(i).name);

        try
        {
            if (!Is_Safe_Name(name))
            {
                throw BigError{ L"The name leads out of the folder." };
            }

            // Without this, names with a / or a . in them would not be found behind the \\?\ of a long path.
            const std::filesystem::path file = Get_Long_Path(Get_Shown_Path(folder) + name);
            std::filesystem::create_directories(file.parent_path());
            reader.Extract_File(i, file.native());
        }
        catch (...)
        {
            Print(stderr, L"Critical: " + name + L": " + Get_Error() + L"\n");
            failures++;
        }
    }

    Print(stdout, L"Unpacked " + std::to_wstring(reader.Get_File_Count() - failures) + L" of " + std::to_wstring(reader.Get_File_Count()) + L" files to " + path + L"\n");
    return failures == 0;
}

static int Run(int argc, wchar_t* argv[])
{
    std::wstring big;
    std::wstring path;
    std::wstring list;
    std::vector<std::wstring> excluded;
    bool create = false;
    bool compress = false;

    for (int i = 1; i < argc; i++)
    {
        const std::wstring option = argv[i];
        auto next = [&]() -> std::wstring
        {
            if (++i >= argc || !argv[i][0])
            {
                throw BigError{ L"Option " + option + L" needs a value." };
            }

            return argv[i];
        };

        if (!_wcsicmp(argv[i], L"-big"))
        {
            big = next();
        }
        else if (!_wcsicmp(argv[i], L"-path"))
        {
            path = next();
        }
        else if (!_wcsicmp(argv[i], L"-list"))
        {
            list = next();
        }
        else if (!_wcsicmp(argv[i], L"-exclude"))
        {
            excluded.push_back(next());
        }
        else if (!_wcsicmp(argv[i], L"-create"))
        {
            create = true;
        }
        else if (!_wcsicmp(argv[i], L"-compress"))
        {
            compress = true;
        }
        else
        {
            throw BigError{ L"There is no option " + option + L". Start BigTool without options to see them all." };
        }
    }

    if (argc < 2)
    {
        Print(stdout, Usage);
        return 0;
    }

    if (big.empty() || path.empty() == list.empty() || (!create && !list.empty()))
    {
        throw BigError{ create ? L"-create needs -big, and either -path or -list." : L"Unpacking needs -big and -path." };
    }

    if (create)
    {
        Create(big, path, list, excluded, compress);
        return 0;
    }

    return Extract(big, path) ? 0 : 1;
}

int wmain(int argc, wchar_t* argv[])
{
    try
    {
        return Run(argc, argv);
    }
    catch (...)
    {
        Print(stderr, L"Critical: " + Get_Error() + L"\n");
        return 1;
    }
}
