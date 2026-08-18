// Logger_Original.cpp
#include "Logger_Original.h"

#include "DebugUtils.h"     // For emergency_bootstrap_log
#include "Path_Original.h"  // For PATH_ORIGINAL::logs()
// #include "ErrorCodes_Original.h" // For CODE:: for mvprintw, but mvprintw is removed
// #include "ErrorMacros_Original.h"// For ThrowS, but we removed it from Logger::log

Logger_Original::Logger_Original() : fileAvailable(true) {
    try {
        fs::path logDir = PATH_ORIGINAL::logs();  // PathUtils uses bootstrap for its errors
        if (!ensure_directory_for_file_emergency(logDir / "dummy.txt")) {  // use helper
            emergency_bootstrap_log(
                "Logger_Original Constructor: Failed to ensure log directory: " + logDir.string());
            fileAvailable = false;
        } else {
            emergency_bootstrap_log("Logger_Original Constructor: Log directory ensured: " +
                                    logDir.string());
        }
    } catch (const std::exception &e) {
        emergency_bootstrap_log(
            std::string("Logger_Original Constructor: Exception ensuring log directory: ") +
            e.what());
        fileAvailable = false;
    }
}

bool Logger_Original::getFileAvailable() const { return fileAvailable; }

void Logger_Original::log(const std::string_view &message, fs::path logFilePath) {
    if (!fileAvailable) {
        emergency_bootstrap_log(
            "Logger_Original::log: Attempted to log when fileAvailable is false. Message: " +
            std::string(message.substr(0, 100)));
        // Your original mvprintw fallback is very risky before Curses is fully up
        // and if called from non-main threads. Best to rely on emergency log for this state.
        return;
    }
    // fileHandler_medlem's writeLogFile will use emergency_bootstrap_log for its own low-level file
    // errors
    std::string_view result = fileHandler_medlem.writeLogFile_original(message, logFilePath);
    if (result != "OK") {
        fileAvailable = false;  // Mark as unavailable if writeLogFile indicated failure
        emergency_bootstrap_log(
            "Logger_Original::log: fileHandler.writeLogFile reported failure. Result: " +
            std::string(result));
    }
    // NO ThrowS(SUCCESS) here
}