#ifndef _SIMPLETOOLS_SYNC_EVENT_H_
#define _SIMPLETOOLS_SYNC_EVENT_H_

#include <condition_variable>
#include <mutex>

/**
 * @class SyncEvent
 * @brief A thread synchronization primitive that mimics the behavior of Win32 event objects.
 */
class SyncEvent
{
   public:
    SyncEvent(bool initialState, bool autoReset);

    SyncEvent(const SyncEvent&) = delete;
    SyncEvent& operator=(const SyncEvent&) = delete;

    bool SetEvent();
    bool ResetEvent();
    void WaitForSingleEvent();
    bool WaitForSingleEvent(int milliseconds);

   private:
    bool m_autoReset;
    std::mutex m_mtx;
    std::condition_variable m_cv;
    bool m_signaled;
};

#endif
