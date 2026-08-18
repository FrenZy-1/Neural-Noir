// File: Path_Original.h
#pragma once
#include <filesystem>
// No Windows.h here, keep it in .cpp

namespace fs = std::filesystem;

namespace PATH_ORIGINAL {
fs::path getExePath();  // Returns directory of exe
fs::path root();
fs::path data();
fs::path logs();
fs::path getPrimaryLogPath();  // e.g., Logs/NeuralNoir_GameLog.txt
fs::path getGameDataFilePath();
}  // namespace PATH_ORIGINAL