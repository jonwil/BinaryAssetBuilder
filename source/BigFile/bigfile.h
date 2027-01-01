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

#ifndef BIGFILE_H
#define BIGFILE_H

#include <stdio.h>
#include <memory>
#include <string>
#include <vector>

#if defined(_MSC_VER)
#pragma once
#endif

// What went wrong, as a sentence for the user
struct BigError
{
    std::wstring message;
};

struct FileCloser
{
    void operator()(FILE* file) const { fclose(file); }
};

typedef std::unique_ptr<FILE, FileCloser> FilePointer;

// The full path in the form that can be longer than 260 characters, and the same path for a message
std::wstring Get_Long_Path(const std::wstring& path);
std::wstring Get_Shown_Path(const std::wstring& path);

// These throw a BigError if the file cannot be opened.
FilePointer Open_To_Read(const std::wstring& path);
FilePointer Open_To_Write(const std::wstring& path);

unsigned long long Get_Size(FILE* file);

struct BigEntry
{
    unsigned int offset;
    unsigned int size;
    unsigned int unpackedsize;
    bool compressed;
    std::string name;
};

class BigReader
{
public:
    BigReader(const std::wstring& filename);
    int Get_File_Count() const { return (int)entries.size(); }
    const BigEntry& Get_File_Entry(int index) const { return entries[index]; }
    void Extract_File(int index, const std::wstring& outfilename);
private:
    FilePointer handle;
    std::vector<BigEntry> entries;
};

struct BigWriteEntry
{
    std::wstring srcfilename;
    std::string destfilename;
    bool compressed;
};

class BigWriter
{
public:
    BigWriter() : compress(false), threshold(1024) {}
    void Add_File(const std::wstring& srcfilename, const std::wstring& destfilename, bool compressed);
    // Puts the files in the order of their names, as they are in most of EA's archives.
    void Sort_Files();
    void Set_Compress(bool set) { compress = set; }
    // A file is stored as it is if compressing it does not save more than this many bytes.
    void Set_Threshold(unsigned int bytes) { threshold = bytes; }
    int Get_File_Count() const { return (int)filenames.size(); }
    // Returns the size of the archive. An existing file is replaced when the new one is complete.
    unsigned long long Write(const std::wstring& outfilename);
private:
    std::vector<BigWriteEntry> filenames;
    bool compress;
    unsigned int threshold;
};

#endif
