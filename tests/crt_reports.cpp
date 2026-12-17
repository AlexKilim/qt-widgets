// Linked into every test under MSVC. The debug runtime reports a failed STL check, such
// as an empty std::optional dereference, in a modal dialog that hangs an unattended test.
// Sending the reports to stderr lets the check terminate the test instead.
#include <crtdbg.h>

#include <initializer_list>

namespace {

const bool reports_to_stderr = [] {
    for (const int type : {_CRT_ERROR, _CRT_ASSERT}) {
        _CrtSetReportMode(type, _CRTDBG_MODE_FILE | _CRTDBG_MODE_DEBUG);
        _CrtSetReportFile(type, _CRTDBG_FILE_STDERR);
    }
    return true;
}();

}  // namespace
