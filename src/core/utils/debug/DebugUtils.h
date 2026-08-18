// File: DebugUtils.h
#pragma once
#include <filesystem>  // For fs::path in some debug contexts if needed
#include <string>

void emergency_bootstrap_log(const std::string &message);
// Helper to ensure directory for a file path exists, uses emergency log for its own errors
bool ensure_directory_for_file_emergency(const std::filesystem::path &filePath);