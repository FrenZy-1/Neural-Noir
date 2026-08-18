// =================================================================================
// File: FileHand_Original.h
// Description: Your FileHand class, adapted. Handles file I/O including JSON and log writing.
// =================================================================================
#pragma once

#include <filesystem>
#include <fstream>
#include <functional>  // For std::function (if keeping writeFileHelper)
#include <optional>
#include <string_view>
#include <vector>

#include "StringUtils_Original.h"  // For StringUtils_Original::FIELDS::Json
#include "json.hpp"                // From nlohmann

// Forward declare for helper function. Actual macros/definitions will be in ErrorHandler_Original.h
// This is just to ensure the FileHand_Original class itself can be declared.
// Files including this header AND using ThrowWC/S will need to include ErrorHandler_Original.h.

namespace fs = std::filesystem;
using json = nlohmann::ordered_json;  // As per your original in FormatTest.cpp

class FileHand_Original {
   private:
    std::ifstream fileRead;
    std::ofstream fileWrite;

    // Helper method to get a default log path for internal ThrowWC/S calls
    // to avoid direct dependency on global Path_Original if this class were used elsewhere.
    // For this project, it will likely resolve to Path_Original::getPrimaryLogPath().
    fs::path getInternalLogPath() const;

    // Your private methods from FormatTest.cpp FileHand
    int openFileI_original(
        fs::path inputFileP);  // Renamed to avoid conflict if we have other openFileI
    int openFileO_original_truncate(fs::path inputFileP);  // Specific name for truncating open

    void closeFileI_original();
    void closeFileO_original();

    // copyObj was not used by public interface in FormatTest.cpp's FileHand, keeping if needed
    // int copyObj(const json& inputObj, const std::string_view& inputId, json& inputFile);

    json readFile_original_json(const std::string_view &inputId,
                                StringUtils_Original::FIELDS::Json inputKey, fs::path inputFileP);
    void searchIdKey_original(const std::string_view &inputId,
                              StringUtils_Original::FIELDS::Json inputKey,
                              const json &parsedJsonFile, const fs::path &filePathForContext);

    // writeFileHelper and its dependent writeFile overloads are complex.
    // If they are essential for game logic (not just logging), we'll keep them.
    // For now, focus is on writeLogFile and readFileObj.
    // int writeFileHelper_original(...);
    // int writeFile_original(const std::vector<json>& ...);
    // int writeFile_original(const std::string& ...);
    // int writeFile_original(int ...);
    // int writeFile_original(bool ...);

   public:
    FileHand_Original() = default;
    ~FileHand_Original();

    // Public methods from your FormatTest.cpp FileHand
    // For reading game.json primarily
    json readFileObj_original(const std::string_view &inputId, const std::string_view &inputKey_sv,
                              fs::path inputFileP);

    // For writing PlayerJournal.json or other game data (if needed)
    // std::string_view writeFileObj_original(...); // Keep if essential

    // Crucial for logging - THIS IS THE ONE THE LOGGER WILL USE
    // Returns "OK" or an error string. Uses emergency_bootstrap_log for its own critical file
    // errors.
    std::string_view writeLogFile_original(const std::string_view &inputLog, fs::path inputFileP);

    // Getters for streams (if other parts of your code used them directly)
    // Generally, it's better to encapsulate stream operations within the class.
    // std::ifstream& getFI();
    // std::ofstream& getFO();
};