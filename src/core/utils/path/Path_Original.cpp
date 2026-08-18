// File: Path_Original.cpp
#include "Path_Original.h"

#include <Windows.h>  // For GetModuleFileNameA

#include <stdexcept>  // For std::runtime_error
#include <string>     // For std::to_string

#include "AppConfig.h"   // For LOGS_DIR_NAME, DEFAULT_LOG_FILENAME
#include "DebugUtils.h"  // For emergency_bootstrap_log

namespace PATH_ORIGINAL {
fs::path getExePath_impl() {
    char buffer[MAX_PATH];
    DWORD length = GetModuleFileNameA(NULL, buffer, MAX_PATH);
    if (length == 0 || length == MAX_PATH) {
        emergency_bootstrap_log("getExePath_impl: GetModuleFileNameA FAILED. Length: " +
                                std::to_string(length));
        throw std::runtime_error("FATAL: GetModuleFileNameA failed in PathUtils.");
    }
    return fs::path(buffer).parent_path();
}

fs::path getExePath() {
    static fs::path exe_path_cached = getExePath_impl();
    return exe_path_cached;
}

fs::path root() { return getExePath(); }
fs::path data() { return root() / AppConfig::DATA_DIR_NAME; }  // Use AppConfig
fs::path logs() { return root() / AppConfig::LOGS_DIR_NAME; }  // Use AppConfig

fs::path getPrimaryLogPath() {
    emergency_bootstrap_log("getPrimaryLogPath: START");
    fs::path logDir = logs();
    if (!ensure_directory_for_file_emergency(logDir / "dummy.txt")) {  // ensure dir for this path
        emergency_bootstrap_log("getPrimaryLogPath: Failed to ensure log directory '" +
                                logDir.string() + "'. Falling back to exe dir.");
        return root() / AppConfig::DEFAULT_LOG_FILENAME;  // Fallback
    }
    fs::path finalPath = logDir / AppConfig::DEFAULT_LOG_FILENAME;  // Use AppConfig
    emergency_bootstrap_log("getPrimaryLogPath: RETURNING: " + finalPath.string());
    return finalPath;
}

fs::path getGameDataFilePath() {
    // This MUST append the filename from AppConfig
    return data() / AppConfig::GAME_DATA_FILENAME;
}
}  // namespace PATH_ORIGINAL