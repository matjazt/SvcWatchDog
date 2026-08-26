#include <SimpleTools/Stopwatch.h>

#include <utility>

Stopwatch::Stopwatch(std::string name) : m_name(std::move(name)), m_startWall(), m_endWall() { Start(); }

void Stopwatch::Start()
{
    m_startWall = std::chrono::steady_clock::now();
    m_startCpu = std::clock();
    m_running = true;
}

void Stopwatch::Stop()
{
    m_endWall = std::chrono::steady_clock::now();
    m_endCpu = std::clock();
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
    const std::clock_t end = m_running ? std::clock() : m_endCpu;
    return double(end - m_startCpu) * 1000.0 / CLOCKS_PER_SEC;
}

std::string Stopwatch::SummaryText() const
{
    return (m_name.empty() ? "Stopwatch" : m_name) + ": duration " + std::to_string(int(ElapsedWallMilliseconds())) + " ms, CPU time " +
           std::to_string(int(ElapsedCpuMilliseconds())) + " ms";
}
