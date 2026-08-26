#ifndef _SIMPLETOOLS_STOPWATCH_H_
#define _SIMPLETOOLS_STOPWATCH_H_

#include <chrono>
#include <ctime>
#include <string>

/**
 * @class Stopwatch
 * @brief High-precision timing utility for wall clock and CPU time.
 */
class Stopwatch
{
   public:
    explicit Stopwatch(std::string name = "");

    Stopwatch(const Stopwatch&) = delete;
    Stopwatch& operator=(const Stopwatch&) = delete;

    void Start();
    void Stop();

    double ElapsedWallMilliseconds() const;
    double ElapsedCpuMilliseconds() const;

    std::string SummaryText() const;

   private:
    std::string m_name;
    std::chrono::steady_clock::time_point m_startWall, m_endWall;
    std::clock_t m_startCpu = 0, m_endCpu = 0;
    bool m_running = false;
};

#endif
