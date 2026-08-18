// File: DebugUtils.cpp
#include "DebugUtils.h"

#include <chrono>
#include <cstring>  // For strlen
#include <ctime>
#include <filesystem>  // Required for fs::create_directories and fs::exists
#include <fstream>
#include <iomanip>

#include "AppConfig.h"

namespace fs = std::filesystem;

void emergency_bootstrap_log(const std::string &message) {
    if (!AppConfig::DEFAULT_BOOTSTRAP_LOGGING_ENABLED) {
        return;
    }

    const char *emergency_log_path = "C:/temp/NeuralNoir_Bootstrap_Log.txt";
    // MANUALLY CREATE C:\temp if it doesn't exist
    std::ofstream bootstrap_log_stream(emergency_log_path, std::ios::app);

    if (bootstrap_log_stream.is_open()) {
        auto now = std::chrono::system_clock::now();
        std::time_t now_tt = std::chrono::system_clock::to_time_t(now);
        std::tm timeinfo_tm{};
#ifdef _WIN32
        localtime_s(&timeinfo_tm, &now_tt);
#else
        localtime_r(&now_tt, &timeinfo_tm);
#endif

        char time_buffer[100];
        if (std::strftime(time_buffer, sizeof(time_buffer), "%Y-%m-%d %H:%M:%S", &timeinfo_tm) >
            0) {
            bootstrap_log_stream << "[" << time_buffer << "] BOOTSTRAP: " << message << std::endl;
        } else {
            bootstrap_log_stream << "[TIME_FORMAT_ERROR] BOOTSTRAP: " << message << std::endl;
        }
    }
}

bool ensure_directory_for_file_emergency(const fs::path &filePath) {
    fs::path dir = filePath.parent_path();
    if (!dir.empty() && !fs::exists(dir)) {
        emergency_bootstrap_log("ensure_directory_for_file_emergency: Directory '" + dir.string() +
                                "' does not exist. Attempting to create.");
        try {
            if (fs::create_directories(dir)) {
                emergency_bootstrap_log("ensure_directory_for_file_emergency: Directory '" +
                                        dir.string() + "' created successfully.");
                return true;
            } else {
                emergency_bootstrap_log(
                    "ensure_directory_for_file_emergency: fs::create_directories FAILED (returned "
                    "false) for '" +
                    dir.string() + "'.");
                return false;
            }
        } catch (const fs::filesystem_error &e) {
            emergency_bootstrap_log(
                "ensure_directory_for_file_emergency: fs::create_directories THREW for '" +
                dir.string() + "'. Error: " + e.what());
            return false;
        }
    } else if (dir.empty()) {
        // No parent directory (e.g. "log.txt" in current dir), assume current dir is writable for
        // this context
        return true;
    } else {
        // Directory already exists
        return true;
    }
    return true;  // Should be covered
}