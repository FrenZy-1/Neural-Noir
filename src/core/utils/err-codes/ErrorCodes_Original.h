// File: ErrorCodes_Original.h
#pragma once
// Minimal includes needed for enums and inline helpers
#include <chrono>
#include <ctime>
#include <filesystem>
#include <iomanip>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>

namespace fs = std::filesystem;

namespace CODE {
// PASTE YOUR ENUMS (GENERAL, FILE, JSON) HERE
// PASTE YOUR INLINE HELPERS (getTime, getCode, getTag, getFormatCode, getUnknownMsg, getCodeMsg)
// HERE
enum class GENERAL {
    SUCCESS = 0,
    FAILED_TO_FIND_PATH = 10,
    LOG_FILE_UNAVAILABLE = 20,
    UNKNOWN = 999
};
enum class FILE {
    NOT_FOUND = 100,
    EMPTY = 102,
    CREATION_FAILED = 110,
    OPEN_FAILED = 111,
    READ_FAILED = 112,
    WRITE_FAILED = 113
};
enum class JSON {
    PARSE_FAILED = 300,
    ID_NOT_FOUND = 301,
    KEY_NOT_FOUND = 302,
    TYPE_MISMATCH = 303,
    NOT_OBJECT = 310,
    NO_MATCHING_FIELDS = 311
};
enum class CURSWIN { WINDOW_CREATION_FAILED = 400, PAD_CREATION_FAILED = 401 };

inline std::string getTime() { /* ... your impl ... */
    auto now = std::chrono::system_clock::now();
    std::time_t epoc = std::chrono::system_clock::to_time_t(now);
    std::tm formatted{};
#ifdef _WIN32
    gmtime_s(&formatted, &epoc);
#else
    gmtime_r(&epoc, &formatted);
#endif
    std::ostringstream str;
    str << "[" << std::put_time(&formatted, "%d-%m-%Y %H:%M:%S UTC") << "]";
    return str.str();
}

template <typename T>
inline int getCode(T code) {
    return static_cast<int>(code);
}

template <typename T>
constexpr const char *getTag() {
    return "[GENERAL]";
}
template <>
constexpr const char *getTag<GENERAL>() {
    return "[GENERAL]";
}
template <>
constexpr const char *getTag<FILE>() {
    return "[FILE]";
}
template <>
constexpr const char *getTag<JSON>() {
    return "[JSON]";
}
template <>
constexpr const char *getTag<CURSWIN>() {
    return "[WINDOW]";
}

template <typename T>
inline std::string getFormatCode(T code) {
    return getTime() + "[NN-" + std::to_string(getCode(code)) + "]" + getTag<T>() + ": ";
}
inline std::string getUnknownMsg() {
    return getFormatCode(GENERAL::UNKNOWN) + "An Unknown Error Has Occurred!";
}
template <typename T>
inline std::string getCodeMsg(T code) {
    return getUnknownMsg();
}
template <>
inline std::string getCodeMsg(GENERAL code) { /* ... your cases ... */
    switch (code) {
        case GENERAL::SUCCESS:
            return getFormatCode(GENERAL::SUCCESS) + "Operation Successful!";
        case GENERAL::FAILED_TO_FIND_PATH:
            return getFormatCode(GENERAL::FAILED_TO_FIND_PATH) + "Failed To Find Exe Path!";
        case GENERAL::LOG_FILE_UNAVAILABLE:
            return getFormatCode(GENERAL::LOG_FILE_UNAVAILABLE) +
                   "Log File Unavailable! No Logging!";
        default:
            return getUnknownMsg();
    }
}
template <>
inline std::string getCodeMsg(FILE code) { /* ... your cases ... */
    switch (code) {
        case FILE::NOT_FOUND:
            return getFormatCode(FILE::NOT_FOUND) + "Not Found!";
        case FILE::EMPTY:
            return getFormatCode(FILE::EMPTY) + "Is Empty!";
        case FILE::CREATION_FAILED:
            return getFormatCode(FILE::CREATION_FAILED) + "Creation Failed!";
        case FILE::OPEN_FAILED:
            return getFormatCode(FILE::OPEN_FAILED) + "Open Failed!";
        case FILE::READ_FAILED:
            return getFormatCode(FILE::READ_FAILED) + "Read Failed!";
        case FILE::WRITE_FAILED:
            return getFormatCode(FILE::WRITE_FAILED) + "Write Failed!";
        default:
            return getUnknownMsg();
    }
}
template <>
inline std::string getCodeMsg(JSON code) { /* ... your cases ... */
    switch (code) {
        case JSON::PARSE_FAILED:
            return getFormatCode(JSON::PARSE_FAILED) + "Parsing Failed!";
        case JSON::ID_NOT_FOUND:
            return getFormatCode(JSON::ID_NOT_FOUND) + "ID Not Found!";
        case JSON::KEY_NOT_FOUND:
            return getFormatCode(JSON::KEY_NOT_FOUND) + "KEY Not Found!";
        case JSON::TYPE_MISMATCH:
            return getFormatCode(JSON::TYPE_MISMATCH) + "Type Mismatch!";
        case JSON::NOT_OBJECT:
            return getFormatCode(JSON::NOT_OBJECT) + "ID Is Not A Valid Object!";
        case JSON::NO_MATCHING_FIELDS:
            return getFormatCode(JSON::NO_MATCHING_FIELDS) + "No Input Fields Match!";
        default:
            return getUnknownMsg();
    }
}
template <>
inline std::string getCodeMsg(CURSWIN code) {
    switch (code) {
        case CURSWIN::WINDOW_CREATION_FAILED:
            return getFormatCode(CURSWIN::WINDOW_CREATION_FAILED) + "Window Creation Failed!";
        case CURSWIN::PAD_CREATION_FAILED:
            return getFormatCode(CURSWIN::PAD_CREATION_FAILED) + "Pad Creation Failed!";
        default:
            return getUnknownMsg();
    }
}

// DECLARATIONS ONLY for throw functions
template <typename T>
void throwWithCtx(T code, const std::optional<std::string> &inputContext, fs::path inputFileP,
                  const std::string_view &func, const std::string_view &file, int line);

template <typename T>
void debugThrowWithCtx(T code, fs::path inputFileP, const std::string_view &func,
                       const std::string_view &file, int line);
}  // namespace CODE