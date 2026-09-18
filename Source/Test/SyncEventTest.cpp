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

#include <Logger/Logger.h>

using namespace std;

void SyncEventTest(bool autoReset)
{
    SyncEvent event(false, autoReset);

    LOGSTR() << "there should be an assertion failure in the next line (line " << (__LINE__ + 1) << ")";
    LOGASSERT(0);

    event.ResetEvent();
    LOGASSERT(event.WaitForSingleEvent(10) == false);
    event.SetEvent();
    LOGASSERT(event.WaitForSingleEvent(10));

    mutex mtx;
    int threadSignalCounter = 0;
    int threadLoopCounter = 0;

    // endTime is also used to stop the threads, so it has to be atomic
    atomic<uint64_t> endTime = SteadyTime() + 1000;
    const int numThreads = 10;
    atomic<int> finishedThreads = 0;

    // now start a couple of threads - they use our local variables, so they have to be joined before we return
    vector<thread> threads;
    for (int i = 0; i < numThreads; ++i)
    {
        threads.emplace_back(
            [&event, i, &endTime, &mtx, &threadSignalCounter, &threadLoopCounter, &finishedThreads]()
            {
                while (SteadyTime() < endTime)
                {
                    // wait for the event to be set
                    const bool signaled = event.WaitForSingleEvent(1100);
                    const lock_guard lock(mtx);
                    if (signaled)
                    {
                        threadSignalCounter++;
                    }
                    threadLoopCounter++;
                }
                LOGSTR() << "thread " << i << " finished";
                finishedThreads++;
            });
    }

    if (autoReset)
    {
        int expectedSignals = 0;
        while (SteadyTime() < endTime)
        {
            event.SetEvent();
            expectedSignals++;
            SLEEP(10);  // Sleep for 50 milliseconds to allow threads to process the event
        }
        LOGSTR() << "expected " << expectedSignals << " signals";
        LOGASSERT(threadSignalCounter == expectedSignals);
        LOGASSERT(threadLoopCounter == threadSignalCounter);
        LOGSTR() << "Auto reset TestRun completed with " << threadSignalCounter << " received signals and " << threadLoopCounter
                 << " loop iterations";

        // stop all threads - keep signaling until all of them are finished (counting the signals isn't reliable, because some threads
        // might have finished on their own already)
        endTime = 0;
        while (finishedThreads < numThreads)
        {
            event.SetEvent();
            SLEEP(1);
        }
        for (auto& t : threads)
        {
            t.join();
        }
    }
    else
    {
        // in manual reset mode, we need to set the event only once
        event.SetEvent();
        SLEEP(100);
        // stop all threads
        endTime = 0;
        for (auto& t : threads)
        {
            t.join();
        }

        LOGASSERT(threadSignalCounter > 1000);
        LOGASSERT(threadLoopCounter == threadSignalCounter);

        LOGSTR() << "Manual reset TestRun completed with " << threadSignalCounter << " received signals and " << threadLoopCounter
                 << " loop iterations";
    }

    LOGSTR() << "all threads should be finished now";
}
