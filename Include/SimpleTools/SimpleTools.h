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

#ifndef _SIMPLETOOLS_H_
#define _SIMPLETOOLS_H_

#include <string>
#include <vector>
#include <span>
#include <filesystem>
#include <string.h>

// default throw macros, can be overridden by the including project, for example to abort execution on platforms
// where exceptions are not supported or desired
#ifndef THROW_STD_RUNTIME_ERROR
#define THROW_STD_RUNTIME_ERROR(msg) throw std::runtime_error(msg)
#endif

#ifndef THROW_STD_INVALID_ARGUMENT
#define THROW_STD_INVALID_ARGUMENT(msg) throw std::invalid_argument(msg)
#endif

#define SAFE_STRING_COPY(t, s)                                                                         \
    do                                                                                                 \
    {                                                                                                  \
        static_assert(std::is_array_v<decltype(t)>, "Error: target must be an array, not a pointer!"); \
        strncpy((t), (s), sizeof(t) - 1);                                                              \
        (t)[sizeof(t) - 1] = 0;                                                                        \
    } while (0)

#define AUTO_TERMINATE(s)                                                                                 \
    do                                                                                                    \
    {                                                                                                     \
        static_assert(std::is_array_v<decltype(s)>, "Error: parameter must be an array, not a pointer!"); \
        s[sizeof(s) - 1] = 0;                                                                             \
    } while (0)

#define SAFE_DELETE(x)   \
    do                   \
    {                    \
        if (x)           \
        {                \
            delete x;    \
            x = nullptr; \
        }                \
    } while (0)

#define SAFE_DELETE_ARRAY(x) \
    do                       \
    {                        \
        if (x)               \
        {                    \
            delete[] x;      \
            x = nullptr;     \
        }                    \
    } while (0)

#define SAFE_FREE(x)     \
    do                   \
    {                    \
        if (x)           \
        {                \
            free(x);     \
            x = nullptr; \
        }                \
    } while (0)

#define SAFE_CLOSE_SOCKET(s)         \
    do                               \
    {                                \
        if ((s) != (INVALID_SOCKET)) \
        {                            \
            closesocket(s);          \
            s = INVALID_SOCKET;      \
        }                            \
    } while (0)

#define EMPTYIFNULL(s) ((s) ? (s) : "")
#define NULLOREMPTY(s) ((s) == nullptr || *(s) == 0)

#define TOINT32(s) (static_cast<int32_t>(s))
#define TOUINT32(s) (static_cast<uint32_t>(s))
#define TOUINT64(s) (static_cast<uint64_t>(s))
#define TOINT64(s) (static_cast<int64_t>(s))
#define TOUINT(s) (static_cast<unsigned int>(s))
#define TOINT(s) (static_cast<int>(s))
#define TOSIZE(s) (static_cast<size_t>(s))
#define TOFLOAT(s) (static_cast<float>(s))
#define TODOUBLE(s) (static_cast<double>(s))
#define TOLONG(s) (static_cast<long>(s))
#define TOLONGLONG(s) (static_cast<long long>(s))
#define TOCHAR(s) (static_cast<char>(s))
#define TOUCHAR(s) (static_cast<unsigned char>(s))

inline double POW2(double a) { return a * a; }

inline double POW3(double a) { return a * a * a; }

inline double POW4(double a) { return a * a * a * a; }

inline double POW5(double a) { return a * a * a * a * a; }

#define DELETE_COPY_AND_ASSIGNMENT(ClassName) \
    ClassName(const ClassName&) = delete;     \
    ClassName& operator=(const ClassName&) = delete;

std::string LoadTextFile(const std::filesystem::path& filePath);

void GetCurrentLocalTime(struct tm& localTime, int& milliseconds) noexcept;

uint64_t SteadyTime() noexcept;
#define SLEEP(MILLISECONDS) std::this_thread::sleep_for(std::chrono::milliseconds(MILLISECONDS))

std::filesystem::path GetExecutableFullPath();
std::string GetExecutableName();
std::pair<std::filesystem::path, std::filesystem::path> GetBaseFolderAndDefaultConfigurationPath();
std::string GetHostname();

template <typename T>
std::string NumberFormat(T num, const char* formatString)
{
    std::string retVal;
    retVal.resize(100);
    int l = snprintf(&retVal[0], retVal.size() - 1, formatString, num);
    if (l > 0)
    {
        retVal.resize(l);
    }
    return retVal;
}
#define FLOAT2(f) NumberFormat((f), "%3.2lf")
#define FLOAT3(f) NumberFormat((f), "%3.3lf")
#define FLOAT4(f) NumberFormat((f), "%3.4lf")
#define FLOAT5(f) NumberFormat((f), "%3.5lf")
#define FLOAT6(f) NumberFormat((f), "%3.6lf")
#define FLOAT7(f) NumberFormat((f), "%3.7lf")
#define FLOAT8(f) NumberFormat((f), "%3.8lf")
#define FLOAT9(f) NumberFormat((f), "%3.9lf")
#define FLOATFULL(f) NumberFormat((f), "%3.17lf")
#define BOOL2STR(b) ((b) ? "true" : "false")

std::vector<std::string> Split(const std::string& str, char delimiter);
std::string JoinStrings(const std::vector<std::string>& words, const std::string& delimiter);

/// Parse @p s as a double. Throws std::invalid_argument if @p s contains any trailing
/// non-numeric characters after the value (e.g. "1.23haha" or "1e4a").
double ParseStrictDouble(const std::string& s);

template <typename T>
std::string AnythingToString(const T& value)
{
    if constexpr (std::is_same_v<T, bool>)
    {
        return value ? "true" : "false";
    }
    else if constexpr (std::is_arithmetic_v<T>)
    {
        return std::to_string(value);
    }
    else
    {
        // For other types, attempt to use stream operator
        std::ostringstream oss;
        oss << value;
        return oss.str();
    }
}

/** @brief Converts a span of values to a vector of strings.
 * @param values Span of values to convert.
 * @return Vector of string representations of the values.
 */
template <typename T>
std::vector<std::string> ConvertToStringVector(const std::span<const T>& values)
{
    std::vector<std::string> result;
    result.reserve(values.size());

    for (const auto& val : values)
    {
        result.push_back(AnythingToString(val));
    }

    return result;
}

/** @brief Pairs names with their corresponding values.
 * @param names Span of names.
 * @param values Span of values.
 * @return Vector of strings in the format "name=value".
 * @throws std::runtime_error if the sizes of names and values do not match.
 */
template <typename T>
std::vector<std::string> PairNamesAndValues(const std::span<const std::string>& names, const std::span<const T>& values)
{
    std::vector<std::string> result;
    if (names.size() != values.size())
    {
        THROW_STD_RUNTIME_ERROR("PairNamesAndValues: names size does not match values size");
    }

    result.reserve(names.size());

    for (size_t i = 0; i < names.size(); ++i)
    {
        result.push_back(names[i] + "=" + AnythingToString(values[i]));
    }

    return result;
}

std::string TrimEx(const std::string& str, const std::string& leftTrimChars, const std::string& rightTrimChars);
std::string Trim(const std::string& str, const std::string& trimChars = " \t\n\r\f\v");
std::string TrimLeft(const std::string& str, const std::string& trimChars = " \t\n\r\f\v");
std::string TrimRight(const std::string& str, const std::string& trimChars = " \t\n\r\f\v");
std::string BytesToHexString(const std::vector<uint8_t>& data);
std::string GetFileStem(const char* file);
std::string GetLocationPrefix(const char* file, const char* funcSignature);

#ifdef _MSC_VER

#define SAFE_CLOSE_HANDLE(h) \
    do                       \
    {                        \
        if (h)               \
        {                    \
            CloseHandle(h);  \
            h = nullptr;     \
        }                    \
    } while (0)

#define O_SYNC 0
#define strcasecmp stricmp

#define FUNC_SIGNATURE __FUNCSIG__

#endif

#ifdef __GNUC__
// GCC (or Clang pretending to be GCC)

#define UNIX

#define SOCKET int
#define INVALID_SOCKET -1
#define SOCKET_ERROR -1
#define closesocket close

#define _stat stat

#define __stdcall

#define O_BINARY 0

#define stricmp strcasecmp

#define _MAX_PATH 256
#define MAX_PATH 256

#define _chdir(d) chdir(d)
#define _getcwd(buf, size) getcwd(buf, size)
#define _vsnprintf vsnprintf

#define _ftime ftime
#define _timeb struct timeb

#define FUNC_SIGNATURE __PRETTY_FUNCTION__

#endif

#endif
