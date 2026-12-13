#include <TiltedOnlinePCH.h>

#include <Games/Primitives.h>

void NiRefObject::IncRef()
{
    InterlockedIncrement(&refCount);
}

void NiRefObject::DecRef()
{
    if (Release())
        Destroy();
}

bool NiRefObject::Release()
{
    return InterlockedDecrement(&refCount) == 0;
}

void BSRecursiveLock::Lock()
{
    const auto tid = GetCurrentThreadId();
    _mm_lfence();

    if (m_tid == tid)
    {
        InterlockedIncrement(&m_counter);
    }
    else
    {
        if (InterlockedCompareExchange(&m_counter, 1, 0))
        {
            while (true)
            {
                _mm_pause();
                if (!InterlockedCompareExchange(&m_counter, 1, 0))
                {
                    break;
                }
                std::this_thread::yield();
            }

            _mm_lfence();
        }

        m_tid = tid;
        _mm_sfence();
    }
}

void BSReadWriteLock::LockForRead() noexcept
{
    TP_THIS_FUNCTION(TLock, void, BSReadWriteLock);
    POINTER_FALLOUT4(TLock, s_lockForRead, 1573164);
    TiltedPhoques::ThisCall(s_lockForRead, this);
}

void BSReadWriteLock::LockForWrite() noexcept
{
    TP_THIS_FUNCTION(TLock, void, BSReadWriteLock);
    POINTER_FALLOUT4(TLock, s_lockForWrite, 336186);
    TiltedPhoques::ThisCall(s_lockForWrite, this);
}

// The engine inlines both unlocks, same as CommonLibF4's BSReadWriteLock.
void BSReadWriteLock::UnlockRead() noexcept
{
    InterlockedDecrement(&m_lock);
}

void BSReadWriteLock::UnlockWrite() noexcept
{
    if (static_cast<uint32_t>(m_lock) == 0x80000001)
    {
        m_writerThread = 0;
        InterlockedExchange(&m_lock, 0);
    }
    else
    {
        InterlockedDecrement(&m_lock);
    }
}

void BSRecursiveLock::Unlock()
{
    _mm_lfence();
    if (m_tid == GetCurrentThreadId())
    {
        if (m_counter == 1)
        {
            m_tid = 0;
            _mm_mfence();
            InterlockedCompareExchange(&m_counter, 0, 1);
        }
        else
        {
            InterlockedDecrement(&m_counter);
        }
    }
}
