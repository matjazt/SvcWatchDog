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

#include <Logger/StrippedLogger.h>

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstring>

#ifdef STRIPPED_BUILD

using namespace std;

namespace
{
LogLevel ParseLogLevel(int numericLevel, LogLevel fallback) noexcept
{
    if (numericLevel < TOINT(LogLevel::Verbose) || numericLevel > TOINT(LogLevel::MaskAllLogs))
    {
        return fallback;
    }

    return static_cast<LogLevel>(numericLevel);
}

const char* ToLogLevelTag(LogLevel level) noexcept
{
    switch (level)
    {
        case LogLevel::Verbose:
            return "VRB";
        case LogLevel::Debug:
            return "DBG";
        case LogLevel::Information:
            return "INF";
        case LogLevel::Warning:
            return "WRN";
        case LogLevel::Error:
            return "ERR";
        case LogLevel::Fatal:
            return "FAT";
        case LogLevel::MaskAllLogs:
            return "OFF";
        default:
            return "UNK";
    }
}

constexpr size_t kPrintfBufferSize = 1024;

// Upper bound for one fully composed physical log line.
// Stream payload is capped by LoggerStreamBuffer::Capacity; extra room is for level/tag,
// optional location prefix, suffix marker and newline.
constexpr size_t kComposedLogBufferSize = LoggerStreamBuffer::Capacity + 384;

constexpr const char* kTruncatedSuffix = " [truncated]";

// Captured once at process startup (static initialization) using a monotonic clock.
const uint64_t kProgramStartSteadyMs = SteadyTime();

bool AppendBytes(char* buffer, size_t capacity, size_t& writeOffset, const char* src, size_t srcLen) noexcept
{
    if (src == nullptr || srcLen == 0)
    {
        return true;
    }

    if (writeOffset >= capacity)
    {
        return false;
    }

    const size_t available = capacity - writeOffset;
    const size_t toCopy = min(srcLen, available);
    memcpy(buffer + writeOffset, src, toCopy);
    writeOffset += toCopy;
    return toCopy == srcLen;
}

bool AppendTimestampPrefix(char* buffer, size_t capacity, size_t& writeOffset) noexcept
{
    const uint64_t nowMs = SteadyTime();
    const uint64_t elapsedMs = (nowMs >= kProgramStartSteadyMs) ? (nowMs - kProgramStartSteadyMs) : 0;
    const uint64_t elapsedSec = elapsedMs / 1000;
    const uint64_t elapsedMillis = elapsedMs % 1000;

    char ts[32] = {};
    const int written = snprintf(ts, sizeof(ts), "[%llu.%03llu] ", static_cast<unsigned long long>(elapsedSec),
                                 static_cast<unsigned long long>(elapsedMillis));

    if (written <= 0)
    {
        return false;
    }

    const size_t tsLength = static_cast<size_t>(written);
    return AppendBytes(buffer, capacity, writeOffset, ts, tsLength);
}

bool AppendLiteral(char* buffer, size_t capacity, size_t& writeOffset, const char* text) noexcept
{
    return AppendBytes(buffer, capacity, writeOffset, text, strlen(text));
}

bool AppendChar(char* buffer, size_t capacity, size_t& writeOffset, char value) noexcept
{
    if (writeOffset >= capacity)
    {
        return false;
    }

    buffer[writeOffset++] = value;
    return true;
}

const char* FindFileNameBegin(const char* filePath) noexcept
{
    const char* nameBegin = filePath;
    for (const char* p = filePath; *p != '\0'; ++p)
    {
        if (*p == '/' || *p == '\\')
        {
            nameBegin = p + 1;
        }
    }
    return nameBegin;
}

void GetFileStemView(const char* filePath, const char*& stemBegin, size_t& stemLength) noexcept
{
    stemBegin = FindFileNameBegin(filePath);
    stemLength = strlen(stemBegin);

    for (size_t i = stemLength; i > 0; --i)
    {
        if (stemBegin[i - 1] == '.')
        {
            stemLength = i - 1;
            break;
        }
    }
}

bool AppendLocationPrefix(char* buffer, size_t capacity, size_t& writeOffset, const char* file, const char* funcSignature) noexcept
{
    if (file == nullptr || funcSignature == nullptr || *file == '\0' || *funcSignature == '\0')
    {
        return true;
    }

    const char *g = funcSignature, *p = funcSignature, *colon = nullptr;
    while (*g && *g != '(')
    {
        if (*g == ' ')
        {
            p = g + 1;
        }
        if (*g == ':')
        {
            colon = g;
        }
        ++g;
    }

    const char* fileStemBegin = nullptr;
    size_t fileStemLength = 0;
    GetFileStemView(file, fileStemBegin, fileStemLength);

    if (g <= p)
    {
        return AppendBytes(buffer, capacity, writeOffset, fileStemBegin, fileStemLength);
    }

    if (colon > p)
    {
        const char* end = g;
        if (colon >= g - 1 && end > p)
        {
            --end;
        }

        if (end <= p)
        {
            return AppendBytes(buffer, capacity, writeOffset, fileStemBegin, fileStemLength);
        }

        return AppendBytes(buffer, capacity, writeOffset, p, static_cast<size_t>(end - p));
    }

    bool ok = AppendBytes(buffer, capacity, writeOffset, fileStemBegin, fileStemLength);
    if (fileStemLength > 0)
    {
        ok = AppendChar(buffer, capacity, writeOffset, '.') && ok;
    }

    return AppendBytes(buffer, capacity, writeOffset, p, static_cast<size_t>(g - p)) && ok;
}

class DiscardStreamBuffer : public std::streambuf
{
   protected:
    int_type overflow(int_type ch) override
    {
        if (traits_type::eq_int_type(ch, traits_type::eof()))
        {
            return traits_type::not_eof(ch);
        }
        return ch;
    }

    streamsize xsputn(const char*, streamsize count) override { return count; }
};

struct ThreadLocalDiscardStreamState
{
    DiscardStreamBuffer buffer;
    ostream stream;

    ThreadLocalDiscardStreamState() noexcept : buffer(), stream(&buffer) {}
};

struct ThreadLocalLoggerStreamState
{
    LoggerStreamBuffer buffer;
    ostream stream;
    bool active;

    ThreadLocalLoggerStreamState() noexcept : buffer(), stream(&buffer), active(false) {}
};

ThreadLocalDiscardStreamState& GetThreadLocalDiscardStreamState() noexcept
{
    static thread_local ThreadLocalDiscardStreamState state;
    return state;
}

ThreadLocalLoggerStreamState& GetThreadLocalLoggerStreamState() noexcept
{
    static thread_local ThreadLocalLoggerStreamState state;
    return state;
}

// The per-thread stream is reused by every log statement, so its error state and formatting must not leak from one statement into the
// next. Without this, a single failed insertion (such as a string truncated by xsputn) would silence the thread's logs for good, and
// manipulators like std::hex or std::setprecision would affect all the following logs.
void ResetStreamState(ostream& stream) noexcept
{
    stream.clear();
    stream.flags(ios_base::skipws | ios_base::dec);
    stream.precision(6);
    stream.width(0);
    stream.fill(' ');
}

}  // namespace

Logger* Logger::m_instance = nullptr;

Logger::Logger() noexcept : m_minConsoleLevel(LogLevel::Verbose), m_mute(false) {}

Logger::~Logger()
{
    Shutdown();
    if (m_instance == this)
    {
        m_instance = nullptr;
    }
}

Logger* Logger::GetInstance() noexcept { return m_instance; }

void Logger::SetInstance(Logger* instance) noexcept { m_instance = instance; }

void Logger::Start() {}

void Logger::Shutdown() { Flush(true); }

void Logger::Mute(bool mute) noexcept { m_mute = mute; }

void Logger::Log(LogLevel level, const std::string& message, const char* file, const char* func)
{
    if (GetThreadLocalLoggerStreamState().active)
    {
        return;
    }

    LogRaw(level, message.c_str(), message.length(), false, file, func);
}

void Logger::Msg(LogLevel level, const char* pszFmt, ...)
{
    if (GetThreadLocalLoggerStreamState().active)
    {
        return;
    }

    if (pszFmt == nullptr)
    {
        return;
    }

    // Static rather than on the stack, for the same reason as the composed buffer in LogRaw().
    static char buffer[kPrintfBufferSize + 1];
    buffer[0] = '\0';

    va_list args;
    va_start(args, pszFmt);
    const int written = vsnprintf(buffer, sizeof(buffer), pszFmt, args);
    va_end(args);

    bool truncated = false;
    size_t messageLength = 0;

    if (written < 0)
    {
        messageLength = strnlen(buffer, kPrintfBufferSize);
        truncated = true;
    }
    else if (written >= TOINT(sizeof(buffer)))
    {
        messageLength = kPrintfBufferSize;
        truncated = true;
    }
    else
    {
        messageLength = static_cast<size_t>(written);
    }

    LogRaw(level, buffer, messageLength, truncated, nullptr, nullptr);
}

void Logger::Flush(bool force)
{
    (void)force;
    fflush(stdout);
}

void Logger::LogRaw(LogLevel level, const char* message, size_t messageLength, bool truncated, const char* file, const char* func)
{
    if (m_mute || m_minConsoleLevel == LogLevel::MaskAllLogs || level < m_minConsoleLevel)
    {
        return;
    }

    if (message == nullptr)
    {
        message = "";
        messageLength = 0;
    }

    // Keep one physical line per log entry.
    while (messageLength > 0 && (message[messageLength - 1] == '\n' || message[messageLength - 1] == '\r'))
    {
        --messageLength;
    }

    // Static rather than on the stack: it is too big for small embedded stacks (the AURIX CPU0 user stack is only 2 KB).
    // A single shared buffer is safe because stripped builds are single-threaded and LogRaw() never re-enters itself.
    static char composed[kComposedLogBufferSize];
    size_t composedLength = 0;

    bool fullyComposed = true;
    fullyComposed = AppendTimestampPrefix(composed, sizeof(composed), composedLength) && fullyComposed;
    fullyComposed = AppendChar(composed, sizeof(composed), composedLength, '[') && fullyComposed;
    fullyComposed = AppendLiteral(composed, sizeof(composed), composedLength, ToLogLevelTag(level)) && fullyComposed;
    fullyComposed = AppendLiteral(composed, sizeof(composed), composedLength, "] ") && fullyComposed;

    if (file != nullptr && func != nullptr)
    {
        fullyComposed = AppendLocationPrefix(composed, sizeof(composed), composedLength, file, func) && fullyComposed;
        fullyComposed = AppendLiteral(composed, sizeof(composed), composedLength, ": ") && fullyComposed;
    }

    fullyComposed = AppendBytes(composed, sizeof(composed), composedLength, message, messageLength) && fullyComposed;

    bool finalTruncated = truncated || !fullyComposed;
    if (finalTruncated)
    {
        (void)AppendLiteral(composed, sizeof(composed), composedLength, kTruncatedSuffix);
    }

    if (!AppendChar(composed, sizeof(composed), composedLength, '\n'))
    {
        composed[sizeof(composed) - 1] = '\n';
        composedLength = sizeof(composed);
        finalTruncated = true;
    }

    // Sink handoff is centralized here; swap this in one place when redirecting logs.
    fwrite(composed, 1, composedLength, stdout);

    if (level >= LogLevel::Error || finalTruncated)
    {
        fflush(stdout);
    }
}

// --------------------------------------------------------
// LoggerStreamBuffer implementation
// --------------------------------------------------------

LoggerStreamBuffer::LoggerStreamBuffer() noexcept : m_data{}, m_truncated(false) { Reset(); }

void LoggerStreamBuffer::Reset() noexcept
{
    m_truncated = false;
    m_data[0] = '\0';
    setp(m_data, m_data + Capacity);
}

const char* LoggerStreamBuffer::Data() const noexcept { return m_data; }

// pptr()/pbase() are not const-qualified in streambuf, so const_cast is required.
size_t LoggerStreamBuffer::Size() const noexcept
{
    auto self = const_cast<LoggerStreamBuffer*>(this);
    return static_cast<size_t>(self->pptr() - self->pbase());
}

bool LoggerStreamBuffer::Truncated() const noexcept { return m_truncated; }

// overflow() is only called when pptr == epptr (put area exhausted). Always truncate.
LoggerStreamBuffer::int_type LoggerStreamBuffer::overflow(int_type ch)
{
    if (traits_type::eq_int_type(ch, traits_type::eof())) return traits_type::not_eof(ch);

    m_truncated = true;
    return traits_type::not_eof(ch);  // discard silently — don't set ostream failbit
}

streamsize LoggerStreamBuffer::xsputn(const char* s, streamsize count)
{
    if (count <= 0) return 0;

    // Use epptr()-pptr() — correct regardless of how many bytes were written
    // via sputc() (which bypasses xsputn but does advance pptr in the base class).
    const size_t available = static_cast<size_t>(epptr() - pptr());
    const size_t toCopy = min(available, static_cast<size_t>(count));

    if (toCopy > 0)
    {
        memcpy(pptr(), s, toCopy);
        pbump(static_cast<int>(toCopy));
        // Null-terminate at current pptr. Safe because m_data has Capacity+1 bytes
        // and pptr never exceeds epptr = m_data+Capacity, so *pptr() = m_data[<=Capacity].
        *pptr() = '\0';
    }

    if (toCopy < static_cast<size_t>(count)) m_truncated = true;

    return static_cast<streamsize>(toCopy);
}

// --------------------------------------------------------
// LoggerStream implementation
// --------------------------------------------------------

LoggerStream::LoggerStream() noexcept
    : m_buffer(nullptr),
      m_stream(nullptr),
      m_file(nullptr),
      m_func(nullptr),
      m_level(LogLevel::Debug),
      m_stateInitialized(false),
      m_ownsSharedState(false),
      m_dropNested(false)
{
}

ostream& LoggerStream::Get(LogLevel level) noexcept
{
    m_file = nullptr;
    m_func = nullptr;
    m_level = level;

    if (!m_stateInitialized)
    {
        auto& sharedState = GetThreadLocalLoggerStreamState();
        if (sharedState.active)
        {
            m_dropNested = true;
            m_ownsSharedState = false;
            m_buffer = nullptr;
            m_stream = &GetThreadLocalDiscardStreamState().stream;
        }
        else
        {
            sharedState.active = true;
            m_dropNested = false;
            m_ownsSharedState = true;
            m_buffer = &sharedState.buffer;
            m_stream = &sharedState.stream;
        }

        m_stateInitialized = true;
    }

    if (m_dropNested)
    {
        return *m_stream;
    }

    m_buffer->Reset();
    ResetStreamState(*m_stream);
    return *m_stream;
}

ostream& LoggerStream::GetEx(const char* file, const char* func, LogLevel level) noexcept
{
    m_file = file;
    m_func = func;
    m_level = level;

    if (!m_stateInitialized)
    {
        auto& sharedState = GetThreadLocalLoggerStreamState();
        if (sharedState.active)
        {
            m_dropNested = true;
            m_ownsSharedState = false;
            m_buffer = nullptr;
            m_stream = &GetThreadLocalDiscardStreamState().stream;
        }
        else
        {
            sharedState.active = true;
            m_dropNested = false;
            m_ownsSharedState = true;
            m_buffer = &sharedState.buffer;
            m_stream = &sharedState.stream;
        }

        m_stateInitialized = true;
    }

    if (m_dropNested)
    {
        return *m_stream;
    }

    m_buffer->Reset();
    ResetStreamState(*m_stream);
    return *m_stream;
}

std::string LoggerStream::GetBuffer() const
{
    if (m_buffer == nullptr)
    {
        return {};
    }

    return std::string(m_buffer->Data(), m_buffer->Size());
}

LoggerStream::~LoggerStream()
{
    if (!m_stateInitialized)
    {
        return;
    }

    if (!m_dropNested && m_buffer != nullptr)
    {
        const auto logger = Logger::GetInstance();
        if (logger)
        {
            logger->LogRaw(m_level, m_buffer->Data(), m_buffer->Size(), m_buffer->Truncated(), m_file, m_func);
        }
    }

    if (m_ownsSharedState)
    {
        auto& sharedState = GetThreadLocalLoggerStreamState();
        sharedState.active = false;
    }
}

#endif
