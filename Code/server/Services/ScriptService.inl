#include <sol/sol.hpp>

template <typename... Args>
std::tuple<bool, String> ScriptService::CallCancelableEvent(const String& acName, Args&&... args) noexcept
{
    const auto itor = m_callbacks.find(acName);
    if (itor == m_callbacks.end())
        return std::make_tuple(false, "");

    // A handler can trigger another event, its result must not replace the one of this event
    const bool cOuterCanceled = m_eventCanceled;
    m_eventCanceled = false;

    // Copied, a handler may add handlers while this runs
    const TCallbacks callbacks = itor->second;

    for (auto& callback : callbacks)
    {
        sol::protected_function pf{callback};
        auto result = pf(std::forward<Args>(args)...);

        if (!result.valid())
        {
            sol::error err = result;
            spdlog::error(err.what());
        }

        if (m_eventCanceled)
        {
            m_eventCanceled = cOuterCanceled;
            return std::make_tuple(true, m_cancelReason);
        }
    }

    m_eventCanceled = cOuterCanceled;
    return std::make_tuple(false, "");
}

template <typename... Args> void ScriptService::CallEvent(const String& acName, Args&&... args) noexcept
{
    const auto itor = m_callbacks.find(acName);
    if (itor == m_callbacks.end())
        return;

    // Copied, a handler may add handlers while this runs
    const TCallbacks callbacks = itor->second;

    for (auto& callback : callbacks)
    {
        sol::protected_function pf{callback};
        auto result = pf(std::forward<Args>(args)...);
        if (!result.valid())
        {
            sol::error err = result;
            spdlog::error(err.what());
        }
    }
}
