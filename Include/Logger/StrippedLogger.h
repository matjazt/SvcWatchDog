#ifndef _STRIPPED_LOGGER_H_
#define _STRIPPED_LOGGER_H_

#include <cstddef>
#include <memory>
#include <mutex>
#include <ostream>
#include <queue>
#include <sstream>
#include <thread>
#include <atomic>
#include <vector>
#include <streambuf>
#include <SimpleTools/SimpleTools.h>

#ifndef STRIPPED_BUILD
#error "This file should not be included in normal builds. Use LoggerWrapper.h instead."
#endif

enum LogLevel
{
    // Anything and everything you might want to know about a running block of code.
    Verbose,

    // Internal system events that aren't necessarily observable from the outside.
    Debug,

    // The lifeblood of operational intelligence - things happen.
    Information,

    // Service is degraded or endangered.
    Warning,

    // Functionality is unavailable, invariants are broken or data is lost.
    Error,

    // If you have a pager, it goes off when one of these occurs.
    Fatal,

    // No logging at all.
    MaskAllLogs
};

class Logger
{
   public:
    Logger() noexcept;
    ~Logger();

    // prevent copying and assignment
    DELETE_COPY_AND_ASSIGNMENT(Logger);

    static Logger* GetInstance() noexcept;
    static void SetInstance(Logger* instance) noexcept;

    void Start();     // Starts the background logging thread.
    void Shutdown();  // Stops the logging thread and flushes all output.
    void Mute(bool mute) noexcept;
    void Log(LogLevel level, const std::string& message, const char* file = nullptr, const char* func = nullptr);
    void Msg(LogLevel level, const char* pszFmt, ...);

    void Flush(
        bool force);  // flush both file queue and plugins - but avoid doing it manually, since the logger thread does it automatically

   private:
    static Logger* m_instance;

    LogLevel m_minConsoleLevel;

    std::atomic_bool m_mute;

    void LogRaw(LogLevel level, const char* message, std::size_t messageLength, bool truncated, const char* file, const char* func);

    friend class LoggerStream;
};

#define Lg (*Logger::GetInstance())
#define LOGSTR(...) LoggerStream().GetEx(__FILE__, FUNC_SIGNATURE, ##__VA_ARGS__)  // optional log level;
// We use ##__VA_ARGS__ for optional log level argument compatibility across current toolchains.
#define LOGMSG(LEVEL, MSG) Logger::GetInstance()->Log((LEVEL), (MSG), __FILE__, FUNC_SIGNATURE);
#define LOGASSERT(CONDITION)                                                                                                      \
    do                                                                                                                            \
    {                                                                                                                             \
        if (!(CONDITION))                                                                                                         \
        {                                                                                                                         \
            Logger::GetInstance()->Log(Fatal, "assertion failure at line " + std::to_string(__LINE__), __FILE__, FUNC_SIGNATURE); \
            Logger::GetInstance()->Flush(false);                                                                                  \
        }                                                                                                                         \
    } while (0)

#define LOG_DISCARD_EXPR(EXPR)                                                               \
    do                                                                                       \
    {                                                                                        \
        if (false)                                                                           \
        {                                                                                    \
            using __log_discard_t__ = decltype(std::declval<std::ostringstream&>() << EXPR); \
            (void)sizeof(__log_discard_t__);                                                 \
        }                                                                                    \
    } while (0)

// logging macros which causes the logs to only *compile* in debug mode, so they have no impact whatsoever in release mode
#if (defined(_DEBUG) || defined(FORCE_LOG_DEBUG)) && !defined(PREVENT_LOG_DEBUG) && !defined(PREVENT_LOGGING)
#define LOG_DEBUG(a) LOGSTR(Debug) << a;
#define LOG_DEBUG_ENABLED
#else
#define LOG_DEBUG(a) LOG_DISCARD_EXPR(a)
#endif

#if (defined(_DEBUG) || defined(FORCE_LOG_VERBOSE)) && !defined(PREVENT_LOG_VERBOSE) && !defined(PREVENT_LOGGING)
#define LOG_VERBOSE(a) LOGSTR(Verbose) << a;
#define LOG_VERBOSE_ENABLED
#else
#define LOG_VERBOSE(a) LOG_DISCARD_EXPR(a)
#endif

#if !defined(PREVENT_LOGGING)
#define LOG_ANY(level, a) LOGSTR(level) << a;
#else
#define LOG_ANY(level, a) LOG_DISCARD_EXPR(a)
#endif

class LoggerStreamBuffer : public std::streambuf
{
   public:
    static constexpr std::size_t Capacity = 1024;

    LoggerStreamBuffer() noexcept;

    void Reset() noexcept;
    const char* Data() const noexcept;
    std::size_t Size() const noexcept;
    bool Truncated() const noexcept;

   protected:
    int_type overflow(int_type ch) override;
    std::streamsize xsputn(const char* s, std::streamsize count) override;

   private:
    char m_data[Capacity + 1];
    bool m_truncated;
};

class LoggerStream
{
   public:
    LoggerStream() noexcept;
    virtual ~LoggerStream();

    // prevent copying and assignment
    DELETE_COPY_AND_ASSIGNMENT(LoggerStream);

    std::ostream& Get(LogLevel level = Debug) noexcept;
    std::ostream& GetEx(const char* file, const char* func, LogLevel level = Debug) noexcept;

    // testing & debugging methods
    std::string GetBuffer() const;

   protected:
    LoggerStreamBuffer* m_buffer;
    std::ostream* m_stream;

   private:
    const char* m_file;
    const char* m_func;
    LogLevel m_level;
    bool m_stateInitialized;
    bool m_ownsSharedState;
    bool m_dropNested;
};

#endif
