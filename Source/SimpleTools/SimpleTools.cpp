/*
 * MIT License
 *
 * Copyright (c) 2025 Matjaž Terpin (mt.dev@gmx.com)
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 *
 * ---------------------------------------------------------------------------
 *
 * Official repository: https://github.com/matjazt/SvcWatchDog
 */

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <climits>
#endif

#include <SimpleTools/SimpleTools.h>
#include <fstream>
#include <filesystem>
#include <cassert>
#include <algorithm>

using namespace std;

string LoadTextFile(const filesystem::path& filePath)
{
    // Check if the file exists and is a regular file
    if (filePath.empty() || !filesystem::exists(filePath) || !filesystem::is_regular_file(filePath))
    {
        THROW_STD_RUNTIME_ERROR("File does not exist or is not a valid file: " + filePath.string());
    }

    // Open the file using an ifstream
    std::ifstream file(filePath, std::ios::in);
    if (!file.is_open())
    {
        THROW_STD_RUNTIME_ERROR("Failed to open the file: " + filePath.string());
    }

    // Move the file pointer to the end to get the file size
    file.seekg(0, std::ios::end);
    const auto fileSize = file.tellg();
    file.seekg(0, std::ios::beg);

    // Reserve space and read the entire file into a string
    std::string content;
    content.resize((size_t)fileSize);
    file.read(&content[0], fileSize);

    // In text mode each CRLF is read as a single LF, so fewer than fileSize characters might have been read. Drop the unused
    // (zero-filled) tail of the string.
    content.resize((size_t)file.gcount());

    return content;
}

void GetCurrentLocalTime(struct tm& localTime, int& milliseconds) noexcept
{
    // Get the current time as a time_point
    const auto now = std::chrono::system_clock::now();
    // Convert to time_t for formatting (seconds precision)
    const auto now_time = std::chrono::system_clock::to_time_t(now);

#if defined(_MSC_VER)
    localtime_s(&localTime, &now_time);
#else
    localtime_r(&now_time, &localTime);
#endif

    // localTime = std::localtime(&now_time);
    // Extract milliseconds from the current time_point
    milliseconds = TOINT((std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000).count());
}

#ifndef __BARE_METAL__

uint64_t SteadyTime() noexcept
{
    const auto now = std::chrono::steady_clock::now();
    const auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch());
    return duration.count();
}

#endif

filesystem::path GetExecutableFullPath()
{
#if defined(_WIN32)
    char path[MAX_PATH];
    GetModuleFileNameA(NULL, path, sizeof(path) - 1);
    AUTO_TERMINATE(path);
    return filesystem::path(path);
#elif defined(__linux__)
    char path[MAX_PATH];
    const ssize_t len = readlink("/proc/self/exe", path, sizeof(path) - 1);
    if (len > 0 && len < TOLONG(sizeof(path) - 1))
    {
        path[len] = 0;  // Null-terminate the string, because readlink does not do it
    }
    else
    {
        SAFE_STRING_COPY(path, "unknown");
    }
    AUTO_TERMINATE(path);
    return filesystem::path(path);
#else
    // Bare-metal / embedded targets have no notion of an executable path.
    return filesystem::path("unknown");
#endif
}

string GetExecutableName()
{
    auto fullPath = GetExecutableFullPath();
    return fullPath.stem().string();
}

pair<filesystem::path, filesystem::path> GetBaseFolderAndDefaultConfigurationPath()
{
    auto exePath = GetExecutableFullPath();
    auto exeFolder = exePath.parent_path();
    auto baseFolder = exeFolder;

    // descend up to three levels if we detect special folder names like "debug", "release", "bin" or "build.*" which are typically used in
    // build output folders, but we want the base folder to be the project root, not the build output folder
    for (int i = 0; i < 3; i++)
    {
        // now use the stem() of the folder until it returns the same name as the folder, which means we have reached a folder without
        // any extensions, so we can stop
        auto fn = baseFolder;
        while (true)
        {
            auto ex = fn;
            fn = fn.stem();
            if (fn == ex)
            {
                // we have reached a folder without an extension, so we can stop
                break;
            }
        }
        auto folderName = fn.string();

        std::ranges::transform(folderName, folderName.begin(), [](unsigned char c) { return char(std::tolower(c)); });

        // NOTE: stem() returns the last part of the path without extension, so we get "build" for "build.linux", for example
        if (folderName == "debug" || folderName == "release" || folderName == "bin" || folderName == "build")
        {
            baseFolder = baseFolder.parent_path();
        }
        else
        {
            break;
        }
    }

    auto cfgPath = baseFolder / "etc" / (exePath.stem().string() + ".json");
    return {baseFolder, cfgPath};
}

string GetHostname()
{
    char hostname[256] = "";
#if defined(_WIN32)
    DWORD size = sizeof(hostname);
    const bool ok = GetComputerNameA(hostname, &size);
#elif defined(__linux__)
    const bool ok = gethostname(hostname, sizeof(hostname)) == 0;
#else
    // Bare-metal / embedded  targets have no hostname concept.
    const bool ok = false;
#endif
    return ok ? hostname : "unknown";
}

// helper function to split a string by delimiter
vector<string> Split(const string& str, char delimiter)
{
    vector<std::string> tokens;
    size_t start = 0, end = 0;

    while ((end = str.find(delimiter, start)) != std::string::npos)
    {
        tokens.push_back(str.substr(start, end - start));
        start = end + 1;
    }
    tokens.push_back(str.substr(start));  // Add last token
    return tokens;
}

string JoinStrings(const vector<string>& words, const string& delimiter)
{
    size_t totalLength = 0;
    for (const string& word : words)
    {
        totalLength += word.length();
    }
    if (!words.empty())
    {
        totalLength += delimiter.length() * (words.size() - 1);
    }
    string result;
    result.reserve(totalLength);

    bool firstWord = true;
    for (const string& word : words)
    {
        if (!firstWord)
        {
            result += delimiter;  // Add delimiter before the next word
        }
        firstWord = false;
        result += word;
    }

    return result;
}

double ParseStrictDouble(const std::string& s)
{
    size_t pos = 0;
    const double result = std::stod(s, &pos);
    if (pos != s.size())
    {
        THROW_STD_INVALID_ARGUMENT("trailing garbage after numeric value: '" + s + "'");
    }
    return result;
}

string TrimEx(const string& str, const string& leftTrimChars, const string& rightTrimChars)
{
    const size_t start = str.find_first_not_of(leftTrimChars);
    if (start == string::npos)
    {
        return "";  // All characters are trimmed
    }
    const size_t end = str.find_last_not_of(rightTrimChars);
    if (end == string::npos || end < start)
    {
        return "";  // All characters are trimmed (from the right, or by the left and the right trim together)
    }
    return str.substr(start, end - start + 1);
}

string Trim(const string& str, const string& trimChars) { return TrimEx(str, trimChars, trimChars); }

string TrimLeft(const string& str, const string& trimChars) { return TrimEx(str, trimChars, ""); }

string TrimRight(const string& str, const string& trimChars) { return TrimEx(str, "", trimChars); }

string BytesToHexString(const vector<uint8_t>& data)
{
    ostringstream oss;
    oss << std::hex << std::setfill('0');
    for (const uint8_t byte : data)
    {
        oss << std::setw(2) << TOUINT(byte);
    }
    return oss.str();
}

string GetFileStem(const char* file)
{
    const char* g = file + strlen(file) - 1;
    const char *f = g, *dot = g;
    while (f > file && *f != filesystem::path::preferred_separator)
    {
        if (dot == g && *f == '.')
        {
            dot = f;
        }
        f--;
    }
    if (*f == filesystem::path::preferred_separator)
    {
        f++;
    }

    return string(f, dot - f + (dot == g ? 1 : 0));
}

string GetLocationPrefix(const char* file, const char* funcSignature)
{
    assert(!NULLOREMPTY(file));
    assert(!NULLOREMPTY(funcSignature));

    // find ( or end of string
    const char *g = funcSignature, *p = funcSignature, *colon = nullptr;
    while (*g && *g != '(')
    {
        if (*g == ' ')
        {
            p = g + 1;  // remember the position after the last space
        }
        if (*g == ':')
        {
            colon = g;
        }
        g++;
    }

    if (g <= p)
    {
        // something is wrong, return just the file stem
        return GetFileStem(file);
    }

    if (colon > p)
    {
        if (colon >= g - 1)
        {
            // we have a colon followed by nothing useful, so we should get rid of the colon, too
            g--;
        }

        // we have something like ClassName::MethodName, so just return it
        return string(p, g - p);
    }

    const string functionName(p, g - p);

    // the function name does not contain the class name, so we should log the file name to make it clear where the log came from
    return functionName.length() > 0 ? GetFileStem(file) + "." + functionName : GetFileStem(file);
}
