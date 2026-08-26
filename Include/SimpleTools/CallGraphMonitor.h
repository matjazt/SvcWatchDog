#ifndef _SIMPLETOOLS_CALL_GRAPH_MONITOR_H_
#define _SIMPLETOOLS_CALL_GRAPH_MONITOR_H_

#include <chrono>
#include <map>
#include <mutex>
#include <string>
#include <vector>

class CallGraphMonitor
{
   public:
    CallGraphMonitor() noexcept;

    CallGraphMonitor(const CallGraphMonitor&) = delete;
    CallGraphMonitor& operator=(const CallGraphMonitor&) = delete;

    static CallGraphMonitor* GetInstance() noexcept;
    static void SetInstance(CallGraphMonitor* instance) noexcept;

    void Calibrate();
    void StartFunction(const std::string& functionName) noexcept;
    void StopFunction() noexcept;
    void Reset();
    std::string SummaryText();

   private:
    static CallGraphMonitor* m_instance;

    std::string GetCallStackAsString() const;

    std::mutex m_mtx;
    uint64_t m_totalCallCount = 0;
    double m_overheadPerCall = 0;

    struct CallInfo
    {
        std::string functionName;
        std::chrono::steady_clock::time_point startTime;
        uint64_t totalCallCount;
    };

    std::vector<CallInfo> m_callStack;

    struct CallStackStats
    {
        uint64_t callCount = 0;
        uint64_t totalDuration = 0;
    };

    std::map<std::string, CallStackStats> m_callStackStats;

    struct CallStackSummaryStats
    {
        std::string callStack;
        uint64_t callCount = 0;
        uint64_t totalDuration = 0;
        uint64_t averageDuration = 0;
    };
};

class CallGraphMonitorAgent
{
   public:
    CallGraphMonitorAgent(const char* file, const char* func);

    CallGraphMonitorAgent(const CallGraphMonitorAgent&) = delete;
    CallGraphMonitorAgent& operator=(const CallGraphMonitorAgent&) = delete;

    ~CallGraphMonitorAgent();
};

#ifndef FUNC_SIGNATURE
#if defined(_MSC_VER)
#define FUNC_SIGNATURE __FUNCSIG__
#elif defined(__GNUC__)
#define FUNC_SIGNATURE __PRETTY_FUNCTION__
#else
#define FUNC_SIGNATURE __func__
#endif
#endif

#ifdef CALL_GRAPH_MONITOR_ENABLED
#define CALL_GRAPH_MONITOR_INITIALIZE()               \
    CallGraphMonitor callGraphMonitor;                \
    CallGraphMonitor::SetInstance(&callGraphMonitor); \
    callGraphMonitor.Calibrate();

#define CALL_GRAPH_MONITOR_LOG_STATS() LOGSTR(Information) << "CallGraphMonitor statistics:\n" << callGraphMonitor.SummaryText()

#define CALL_GRAPH_MONITOR_AGENT() CallGraphMonitorAgent __callGraphAgent(__FILE__, FUNC_SIGNATURE);
#else
#define CALL_GRAPH_MONITOR_INITIALIZE()
#define CALL_GRAPH_MONITOR_LOG_STATS()
#define CALL_GRAPH_MONITOR_AGENT()
#endif

#endif
