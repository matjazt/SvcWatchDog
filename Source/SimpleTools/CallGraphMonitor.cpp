#include <SimpleTools/CallGraphMonitor.h>
#include <SimpleTools/SimpleTools.h>

CallGraphMonitor* CallGraphMonitor::m_instance = nullptr;

CallGraphMonitor::CallGraphMonitor() noexcept = default;

void CallGraphMonitor::Calibrate()
{
    auto calibrationStartTime = std::chrono::steady_clock::now();

    bool calibrationDone = false;
    while (!calibrationDone)
    {
        CALL_GRAPH_MONITOR_AGENT();

        auto now = std::chrono::steady_clock::now();
        calibrationDone = std::chrono::duration_cast<std::chrono::milliseconds>(now - calibrationStartTime).count() >= 500;
    }

    const double overheadMeasurementTime =
        double(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - calibrationStartTime).count());

    m_overheadPerCall = overheadMeasurementTime / double(m_totalCallCount);

#ifdef CALL_GRAPH_MONITOR_CALIBRATION_FACTOR
    m_overheadPerCall *= CALL_GRAPH_MONITOR_CALIBRATION_FACTOR;
#elif _MSC_VER
    m_overheadPerCall *= 2.5;
#else
    m_overheadPerCall *= 2.1;
#endif

    m_callStackStats.clear();
}

CallGraphMonitor* CallGraphMonitor::GetInstance() noexcept { return m_instance; }

void CallGraphMonitor::SetInstance(CallGraphMonitor* instance) noexcept { m_instance = instance; }

void CallGraphMonitor::StartFunction(const std::string& functionName) noexcept
{
    const std::lock_guard<std::mutex> lock(m_mtx);

    m_callStack.push_back({functionName, std::chrono::steady_clock::now(), m_totalCallCount});
    m_totalCallCount++;
}

void CallGraphMonitor::StopFunction() noexcept
{
    const std::lock_guard<std::mutex> lock(m_mtx);

    if (m_callStack.empty())
    {
        return;
    }

    const auto now = std::chrono::steady_clock::now();

    auto callStackString = GetCallStackAsString();
    auto& callInfo = m_callStack.back();
    const auto overhead = static_cast<uint64_t>(static_cast<double>(m_totalCallCount - callInfo.totalCallCount) * m_overheadPerCall);
    uint64_t duration = std::chrono::duration_cast<std::chrono::microseconds>(now - callInfo.startTime).count();
    if (duration > overhead)
    {
        duration -= overhead;
    }
    else
    {
        duration = 0;
    }
    m_callStack.pop_back();

    auto& stats = m_callStackStats[callStackString];
    stats.callCount++;
    stats.totalDuration += duration;
}

void CallGraphMonitor::Reset()
{
    const std::lock_guard<std::mutex> lock(m_mtx);

    m_callStack.clear();
    m_callStackStats.clear();
}

std::string CallGraphMonitor::SummaryText()
{
    const std::lock_guard<std::mutex> lock(m_mtx);

    std::vector<CallStackSummaryStats> statsArray;
    statsArray.reserve(m_callStackStats.size());
    for (const auto& [callStack, stats] : m_callStackStats)
    {
        statsArray.push_back({callStack, stats.callCount, stats.totalDuration, stats.totalDuration / stats.callCount});
    }

    std::ranges::sort(statsArray,
                      [](const CallStackSummaryStats& a, const CallStackSummaryStats& b) { return a.totalDuration > b.totalDuration; });

    std::string summary;
    const char* separator = "";
    for (const auto& stats : statsArray)
    {
        summary += separator;
        separator = "\n";
        summary += std::to_string(stats.totalDuration) + " us : ";
        summary += stats.callStack;
        summary += " (" + std::to_string(stats.callCount) + " calls, ";
        summary += std::to_string(stats.averageDuration) + " us average)";
    }
    return summary;
}

std::string CallGraphMonitor::GetCallStackAsString() const
{
    std::string callStack;
    const char* separator = "";
    for (const auto& frame : m_callStack)
    {
        callStack += separator + frame.functionName;
        separator = " -> ";
    }
    return callStack;
}

CallGraphMonitorAgent::CallGraphMonitorAgent(const char* file, const char* func)
{
    auto instance = CallGraphMonitor::GetInstance();
    if (instance)
    {
        instance->StartFunction(GetLocationPrefix(file, func));
    }
}

CallGraphMonitorAgent::~CallGraphMonitorAgent()
{
    auto instance = CallGraphMonitor::GetInstance();
    if (instance)
    {
        instance->StopFunction();
    }
}
