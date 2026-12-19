#include "CrashHandler.h"

#include <sentry.h>
#include <spdlog/spdlog.h>

#include <BuildInfo.h>

namespace
{
spdlog::level::level_enum TranslateSentryLevel(sentry_level_t aSentryLevel)
{
    using ll = spdlog::level::level_enum;

    switch (aSentryLevel)
    {
    case SENTRY_LEVEL_DEBUG: return ll::debug;
    case SENTRY_LEVEL_INFO: return ll::info;
    case SENTRY_LEVEL_WARNING: return ll::warn;
    case SENTRY_LEVEL_ERROR: return ll::err;
    case SENTRY_LEVEL_FATAL: return ll::critical;
    default: return ll::trace;
    }
}

void SentryLogHandler(sentry_level_t aLogLevel, const char* aFormat, va_list aArgList, void* apUserPointer)
{
    // this also null terminates.
    char rawBuffer[1024]{'\n'};
    vsprintf(rawBuffer, aFormat, aArgList);

    auto level = TranslateSentryLevel(aLogLevel);
    spdlog::default_logger()->log(level, rawBuffer);
}

// here for future implementation :D
#if 0
    {

        Base::TaskDialog dia(GetModuleHandleW(nullptr), L"SkyrimTogether Crash", L"SkyrimTogether has crashed!",
                             L"Crash information has been collected", L"SkyrimTogether.exe+0x4FEAFF");
        dia.AppendButton(100, L"Close");
        dia.AppendButton(101, L"Report the bug on GitHub");
        dia.SetDefaultButton(100);

        const int result = dia.Show();
        if (result == 101)
        {
            ShellExecuteW(nullptr, L"open", LR"(https://github.com/SupperCraft5000/Fallout-Together-Reborn/issues)",
                          nullptr, nullptr, SW_SHOWNORMAL);
        }

        exit(4);
    }
#endif

sentry_value_t BeforeSendHandler(sentry_value_t event, void* hint, void* closure)
{
    // MessageBoxW(nullptr, L"BeforeSend", 0, 0);
    return event;
}

bool IsDebugging()
{
#if defined _WIN32
    return ::IsDebuggerPresent();
#endif
    return false;
}
} // namespace

void InstallCrashHandler(bool aServer, bool aSkyrim)
{
    if (IsDebugging())
        return;

    sentry_options_t* options = sentry_options_new();

    // No DSN on purpose, the upstream Sentry project is not ours to send to. Without a DSN the crashpad
    // backend cannot start ("Sentry init failed" on every start), so only run Sentry when SENTRY_DSN is set.
    // The client writes its own crash dumps (client/CrashHandler.cpp).
    const char* pDsn = sentry_options_get_dsn(options);
    if (!pDsn || !*pDsn)
    {
        sentry_options_free(options);
        spdlog::debug("Sentry is off, SENTRY_DSN is not set");
        return;
    }

    sentry_options_set_database_path(options, ".sentry-native");

    sentry_options_set_auto_session_tracking(options, false);
    sentry_options_set_symbolize_stacktraces(options, true);
    // sentry_options_set_before_send(options, BeforeSendHandler, nullptr);

#if 0
    sentry_options_set_debug(options, 1);
    sentry_set_level(sentry_level_t::SENTRY_LEVEL_DEBUG);
#endif

    sentry_options_set_logger(options, SentryLogHandler, nullptr);
    sentry_options_set_release(options, BUILD_COMMIT);

    if (sentry_init(options) != 0)
        spdlog::error("Sentry init failed");
}

void UninstallCrashHandler()
{
    if (IsDebugging())
        return;
    sentry_shutdown();
}
