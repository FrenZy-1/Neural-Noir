// =================================================================================
// File: FileHand_Original.cpp
// Description: Implementation for your FileHand class, adapted.
// =================================================================================
#include "FileHand_Original.h"

#include <algorithm>  // For std::min if used
#include <cctype>     // For std::toupper if used in writeFile overloads

#include "AppConfig.h"              // For AppConfig::DEFAULT_DEBUG_LOGGING_ENABLED
#include "DebugUtils.h"             // For emergency_bootstrap_log
#include "ErrorHandler_Original.h"  // For ThrowWC/S macros AND CODE:: enums
#include "Path_Original.h"          // For PATH_ORIGINAL::getPrimaryLogPath()

// Static helper to get the log path for internal errors (could also be member)
fs::path FileHand_Original::getInternalLogPath() const {
    // In this project, it consistently uses the primary log path.
    return PATH_ORIGINAL::getPrimaryLogPath();
}

FileHand_Original::~FileHand_Original() {
    if (fileRead.is_open()) {
        fileRead.close();
    }
    if (fileWrite.is_open()) {
        fileWrite.close();
    }
}

// Your private methods adapted
int FileHand_Original::openFileI_original(fs::path inputFileP) {
    emergency_bootstrap_log("FileHand_Original::openFileI_original CALLED with path: [" +
                            inputFileP.string() + "]");  // CRUCIAL DEBUG

    if (!fs::exists(inputFileP)) {
        emergency_bootstrap_log(
            "FileHand_Original::openFileI_original - fs::exists is FALSE for: " +
            inputFileP.string());
        ThrowWC(CODE::FILE::NOT_FOUND, inputFileP.string(),
                getInternalLogPath());  // getInternalLogPath() resolves to primary log path
    }
    emergency_bootstrap_log("FileHand_Original::openFileI_original - fs::exists is TRUE for: " +
                            inputFileP.string());

    // Ensure fileRead is not already open or in an error state
    if (fileRead.is_open()) {
        fileRead.close();
    }
    fileRead.clear();  // Clear any error flags

    fileRead.open(inputFileP, std::ios::in);
    if (!fileRead.is_open() || !fileRead.good()) {
        emergency_bootstrap_log(
            "FileHand_Original::openFileI_original - ifstream::open FAILED or stream not good "
            "for: " +
            inputFileP.string());
        ThrowWC(CODE::FILE::OPEN_FAILED, inputFileP.string(), getInternalLogPath());
    }
    emergency_bootstrap_log(
        "FileHand_Original::openFileI_original - ifstream::open SUCCEEDED for: " +
        inputFileP.string());
    ThrowS(CODE::GENERAL::SUCCESS, getInternalLogPath());
    return 1;
}

int FileHand_Original::openFileO_original_truncate(fs::path inputFileP) {
    if (!ensure_directory_for_file_emergency(inputFileP)) {  // Ensure dir for any output file
        ThrowWC(CODE::FILE::CREATION_FAILED, "Cannot create directory for: " + inputFileP.string(),
                getInternalLogPath());
    }
    fileWrite.close();                                            // Close if already open
    fileWrite.open(inputFileP, std::ios::out | std::ios::trunc);  // TRUNCATES
    if (!fileWrite.is_open() || !fileWrite.good()) {
        ThrowWC(CODE::FILE::OPEN_FAILED, inputFileP.string(), getInternalLogPath());
    }
    // Your original had write check here.
    // if (!getFO()) { ThrowWC(CODE::FILE::WRITE_FAILED, ...); }
    ThrowS(CODE::GENERAL::SUCCESS, getInternalLogPath());
    return 1;
}

void FileHand_Original::closeFileI_original() {
    if (fileRead.is_open()) {
        fileRead.close();
    }
    ThrowS(CODE::GENERAL::SUCCESS, getInternalLogPath());
}

void FileHand_Original::closeFileO_original() {
    if (fileWrite.is_open()) {
        fileWrite.close();
    }
    ThrowS(CODE::GENERAL::SUCCESS, getInternalLogPath());
}

// This is for parsing general JSON data, used by readFileObj_original
json FileHand_Original::readFile_original_json(const std::string_view &inputId_sv,
                                               StringUtils_Original::FIELDS::Json inputKey_enum,
                                               fs::path inputFileP) {
    openFileI_original(inputFileP);  // Handles its own errors with ThrowWC

    json parsedJsonData;
    try {
        fileRead >> parsedJsonData;
    } catch (const json::parse_error &e) {
        closeFileI_original();  // Close before throwing
        ThrowWC(CODE::JSON::PARSE_FAILED, "File: " + inputFileP.string() + ", Error: " + e.what(),
                getInternalLogPath());
    } catch (const std::exception &e) {  // Catch other stream errors
        closeFileI_original();
        ThrowWC(CODE::FILE::READ_FAILED, "File: " + inputFileP.string() + ", Error: " + e.what(),
                getInternalLogPath());
    }
    closeFileI_original();

    if (parsedJsonData.is_null() || parsedJsonData.empty() && fs::file_size(inputFileP) > 0) {
        // Handle cases where file has non-JSON content or is empty but not valid JSON
        // The try-catch for parse_error should catch most invalid JSON.
        // This handles if it parsed to an empty/null JSON object from a non-empty file.
        ThrowWC(CODE::FILE::EMPTY, "JSON file parsed to empty/null: " + inputFileP.string(),
                getInternalLogPath());
    }

    // searchIdKey_original will validate if the ID and Key exist within the parsed JSON
    searchIdKey_original(inputId_sv, inputKey_enum, parsedJsonData, inputFileP);

    ThrowS(CODE::GENERAL::SUCCESS, getInternalLogPath());
    return parsedJsonData;
}

// Validates structure within already parsed JSON (used by readFile_original_json)
void FileHand_Original::searchIdKey_original(const std::string_view &inputId_sv,
                                             StringUtils_Original::FIELDS::Json inputKey_enum,
                                             const json &parsedJsonFile,
                                             const fs::path &filePathForContext) {
    std::string inputId(inputId_sv);  // For nlohmann::json key access

    if (inputId_sv ==
        StringUtils_Original::FIELDS::kStr(StringUtils_Original::FIELDS::Json::UNKNOWN)) {
        ThrowWC(CODE::JSON::ID_NOT_FOUND,
                "ID to search is 'unknown'. Context: " + filePathForContext.string(),
                getInternalLogPath());
    }

    if (inputId_sv != "ALL") {  // "ALL" implies the whole file content is desired (already parsed)
        if (!parsedJsonFile.is_object()) {
            ThrowWC(CODE::JSON::NOT_OBJECT,
                    "Top level JSON is not an object when searching for ID '" + inputId +
                        "'. Context: " + filePathForContext.string(),
                    getInternalLogPath());
        }
        if (!parsedJsonFile.contains(inputId)) {
            ThrowWC(CODE::JSON::ID_NOT_FOUND,
                    "ID '" + inputId + "' not found. Context: " + filePathForContext.string(),
                    getInternalLogPath());
        }

        const auto &idObject = parsedJsonFile.at(inputId);
        if (!idObject.is_object()) {
            ThrowWC(CODE::JSON::NOT_OBJECT,
                    "Value for ID '" + inputId +
                        "' is not an object. Context: " + filePathForContext.string(),
                    getInternalLogPath());
        }

        // If inputKey_enum is UNKNOWN or a special "get whole object" key, we don't check further
        // down. Your original "DEF" key for readFile in FileHand was like this. Let's say if
        // inputKey_enum is UNKNOWN, we just needed to validate up to the ID object.
        if (inputKey_enum != StringUtils_Original::FIELDS::Json::UNKNOWN &&
            StringUtils_Original::FIELDS::kStr(inputKey_enum) != "DEF" /* Your special key */) {
            std::string_view keyToFind_sv = StringUtils_Original::FIELDS::kStr(inputKey_enum);
            if (!idObject.contains(
                    std::string(keyToFind_sv))) {  // Convert string_view for .contains
                ThrowWC(CODE::JSON::KEY_NOT_FOUND,
                        "Key '" + std::string(keyToFind_sv) + "' not found in ID '" + inputId +
                            "'. Context: " + filePathForContext.string(),
                        getInternalLogPath());
            }
        }
    }
    // If inputId is "ALL", no specific ID/key search needed beyond parsing the file itself.
    ThrowS(CODE::GENERAL::SUCCESS, getInternalLogPath());
}

// --- Public Methods ---

// For reading game.json data
json FileHand_Original::readFileObj_original(
    const std::string_view &inputId_sv,
    const std::string_view &inputKey_str_sv,  // Key comes as string
    fs::path inputFileP) {
    // Convert string key to enum
    StringUtils_Original::FIELDS::Json keyEnum =
        StringUtils_Original::FIELDS::strK(inputKey_str_sv);
    if (keyEnum == StringUtils_Original::FIELDS::Json::UNKNOWN && inputKey_str_sv != "DEF" &&
        inputKey_str_sv != "ALL") {
        // If strK returns UNKNOWN and it's not a special "whole object" key like "DEF" or "ALL"
        ThrowWC(CODE::JSON::KEY_NOT_FOUND,
                "Input key '" + std::string(inputKey_str_sv) + "' is unknown or invalid.",
                getInternalLogPath());
    }

    // readFile_original_json will parse the whole file and call searchIdKey_original for validation
    json fullParsedJson = readFile_original_json(inputId_sv, keyEnum, inputFileP);

    if (inputId_sv == "ALL") {  // If "ALL", return the entire parsed file
        ThrowS(CODE::GENERAL::SUCCESS, getInternalLogPath());
        return fullParsedJson;
    }

    // If not "ALL", extract the specific part
    // searchIdKey_original already validated that inputId and keyEnum (if not UNKNOWN/"DEF") exist
    const auto &idObject = fullParsedJson.at(std::string(inputId_sv));
    if (keyEnum == StringUtils_Original::FIELDS::Json::UNKNOWN ||
        StringUtils_Original::FIELDS::kStr(keyEnum) == "DEF") {
        // Return the whole object for the ID if key is "DEF" or unknown (after validation)
        ThrowS(CODE::GENERAL::SUCCESS, getInternalLogPath());
        return idObject;
    }

    ThrowS(CODE::GENERAL::SUCCESS, getInternalLogPath());
    return idObject.at(std::string(StringUtils_Original::FIELDS::kStr(keyEnum)));
}

// This is the logger's primary interface to this class
std::string_view FileHand_Original::writeLogFile_original(const std::string_view &inputLog,
                                                          fs::path inputFileP) {
    // Ensure directory exists using the emergency logger as this is low-level
    if (!ensure_directory_for_file_emergency(inputFileP)) {
        // emergency_bootstrap_log already called
        return "FAIL_DIR_CREATE";  // Error indicator
    }

    // Open in append mode. This is critical for logging.
    fileWrite.close();  // Ensure it's not open to something else
    fileWrite.open(inputFileP, std::ios::out | std::ios::app);

    if (!fileWrite.is_open()) {
        emergency_bootstrap_log("FileHand_Original::writeLogFile - FAILED to open for append: " +
                                inputFileP.string());
        return "FAIL_OPEN";
    }

    fileWrite
        << inputLog;  // The inputLog from CODE::throwWithCtx already has timestamp and formatting
    // Your original added "\n\r". Let's match that.
    fileWrite << "\r\n";  // Windows-style newline. For cross-platform, just "\n" is often better.
    // Or ensure inputLog itself ends with the desired newline sequence.

    if (!fileWrite.good()) {
        emergency_bootstrap_log("FileHand_Original::writeLogFile - FAILED stream after write to: " +
                                inputFileP.string());
        fileWrite.close();
        return "FAIL_WRITE";
    }

    fileWrite.close();
    // DO NOT CALL ThrowS(SUCCESS) here - this function is part of the logging path!
    return "OK";  // Success indicator from your original
}

// Implement writeFileObj_original and its helpers (writeFile_original overloads) if you need them.
// They would use openFileO_original_truncate and ThrowWC/S with getInternalLogPath().
// For now, I'll omit them to focus on logging and reading game data.
// If you need them, they would follow the pattern of adapting your original code
// to use the new class/namespace names and getInternalLogPath().