#include "logger.h"
#include "debug/sfassert.h"
#include "platform/platform.h"
#include <cstdarg>
#include "sfstrings.h"

static PFN_console_write console_hook = 0;

void logger_console_write_hook_set(PFN_console_write hook) {
    console_hook = hook;
}

void _log_output(log_level level, const char* message, ...) {
    const char* level_strs[6] = {"[FATAL]: ", "[ERROR]: ", "[WARN]:  ", "[INFO]:  ", "[DEBUG]: ", "[TRACE]: "};
    __builtin_va_list arg_ptr;
    va_start(arg_ptr, message);
    char* formatted = core::string::format_v(message, arg_ptr);
    va_end(arg_ptr);
    char* out_message = core::string::format("%s%s\n", level_strs[level], formatted);
    core::string::free(formatted);
    // If the console hook is defined, make sure to forward messages to it, and it will pass along to consumers.
    // Otherwise the platform layer will be used directly.
    if (console_hook) {
        console_hook(level, out_message);
    } else {
        core::platform::console_write(0, level, out_message);
    }
    core::string::free(out_message);
    if (level == LOG_LEVEL_FATAL) {
        sfdebug_break();
    }
}

void report_assertion_failure(const char* expression, const char* message, const char* file, i32 line) {
    _log_output(LOG_LEVEL_FATAL, "Assertion Failure: %s, message: '%s', (file:line): %s:%d\n", expression, message, file, line);
}
