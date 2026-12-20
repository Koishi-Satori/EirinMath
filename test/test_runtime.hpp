#pragma once

#if defined(_MSC_VER) || __has_include(<crtdbg.h>)
#    include <crtdbg.h>
#    include <cstdlib>

namespace test_runtime
{
// Route CRT / MSVC STL assertion reports to stderr instead of modal dialogs so
// headless test runs surface failures in the captured output.
struct suppress_crt_dialogs
{
    suppress_crt_dialogs() noexcept
    {
        _CrtSetReportMode(_CRT_WARN, _CRTDBG_MODE_FILE);
        _CrtSetReportFile(_CRT_WARN, _CRTDBG_FILE_STDERR);
        _CrtSetReportMode(_CRT_ERROR, _CRTDBG_MODE_FILE);
        _CrtSetReportFile(_CRT_ERROR, _CRTDBG_FILE_STDERR);
        _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
        _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
        _set_abort_behavior(_WRITE_ABORT_MSG, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
    }
};

inline const suppress_crt_dialogs g_suppress_crt_dialogs;
} // namespace test_runtime
#endif
