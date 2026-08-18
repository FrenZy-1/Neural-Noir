// Logger_Original.h
#pragma once
#include <filesystem>
#include <string_view>

#include "FileHand_Original.h"
// #include <curses.h> // mvprintw is problematic here

namespace fs = std::filesystem;

class Logger_Original {
   private:
    FileHand_Original fileHandler_medlem;
    bool fileAvailable;
    // writeLog removed, log calls fileHandler directly
   public:
    Logger_Original();
    void log(const std::string_view &message, fs::path logFilePath);
    bool getFileAvailable() const;
};
