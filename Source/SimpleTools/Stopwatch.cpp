#ifdef _WIN32
#include <windows.h>
#endif

#include <SimpleTools/Stopwatch.h>

#include <cstdint>
#include <utility>

namespace
{
// Returns the CPU time used by the process, in std::clock() units. On Windows std::clock() can't be used for that, because the
// Microsoft implementation returns the elapsed (wall) time instead of the CPU time.
std::clock_t CpuClock() noexcept
{
#ifdef _WIN32
    FILETIME creationTime, exitTime, kernelTime, userTime;
    if (GetProcessTimes(GetCurrentProcess(), &creationTime, &exitTime, &kernelTime, &userTime))
    {
        // FILETIME contains the number of 100 ns intervals
        const uint64_t kernel = (uint64_t(kernelTime.dwHighDateTime) << 32) | kernelTime.dwLowDateTime;
        const uint64_t user = (uint64_t(userTime.dwHighDateTime) << 32) | userTime.dwLowDateTime;
        return std::clock_t((kernel + user) * CLOCKS_PER_SEC / 10000000);
    }
#endif
    return std::clock();
}
}  // namespace

Stopwatch::Stopwatch(std::string name) : m_name(std::move(name)), m_startWall(), m_endWall() { Start(); }

void Stopwatch::Start()
{
    m_startWall = std::chrono::steady_clock::now();
    m_startCpu = CpuClock();
    m_running = true;
}

void Stopwatch::Stop()
{
    m_endWall = std::chrono::steady_clock::now();
    m_endCpu = CpuClock();
    m_running = false;
}

double Stopwatch::ElapsedWallMilliseconds() const
{
    auto end = m_running ? std::chrono::steady_clock::now() : m_endWall;
    const std::chrono::duration<double, std::milli> duration = end - m_startWall;
    return duration.count();
}

double Stopwatch::ElapsedCpuMilliseconds() const
{
    const std::clock_t end = m_running ? CpuClock() : m_endCpu;
    return double(end - m_startCpu) * 1000.0 / CLOCKS_PER_SEC;
}

std::string Stopwatch::SummaryText() const
{
    return (m_name.empty() ? "Stopwatch" : m_name) + ": duration " + std::to_string(int(ElapsedWallMilliseconds())) + " ms, CPU time " +
           std::to_string(int(ElapsedCpuMilliseconds())) + " ms";
}
