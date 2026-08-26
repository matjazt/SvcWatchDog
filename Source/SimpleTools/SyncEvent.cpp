#include <SimpleTools/SyncEvent.h>

SyncEvent::SyncEvent(bool initialState, bool autoReset) : m_autoReset(autoReset), m_signaled(initialState) {}

bool SyncEvent::SetEvent()
{
    const std::lock_guard<std::mutex> lock(m_mtx);
    const bool wasSignaled = m_signaled;
    m_signaled = true;
    if (m_autoReset)
    {
        m_cv.notify_one();
    }
    else
    {
        m_cv.notify_all();
    }
    return wasSignaled == false;
}

bool SyncEvent::ResetEvent()
{
    const std::lock_guard<std::mutex> lock(m_mtx);
    const bool wasSignaled = m_signaled;
    m_signaled = false;
    return wasSignaled;
}

void SyncEvent::WaitForSingleEvent()
{
    std::unique_lock<std::mutex> lock(m_mtx);
    m_cv.wait(lock, [this]() { return m_signaled; });
    if (m_autoReset)
    {
        m_signaled = false;
    }
}

bool SyncEvent::WaitForSingleEvent(int milliseconds)
{
    std::unique_lock<std::mutex> lock(m_mtx);
    const bool success = m_cv.wait_for(lock, std::chrono::milliseconds(milliseconds), [this]() { return m_signaled; });
    if (success && m_autoReset)
    {
        m_signaled = false;
    }
    return success;
}
