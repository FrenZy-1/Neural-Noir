// File: ErrorHandler_Original.h
#pragma once

#include <sstream>    // For std::ostringstream
#include <stdexcept>  // For std::runtime_error
#include <string>     // For std::string conversion from string_view

#include "AppConfig.h"            // For AppConfig::DEFAULT_DEBUG_LOGGING_ENABLED
#include "ErrorCodes_Original.h"  // For CODE:: enums, helpers, AND DECLARATIONS of throw funcs
#include "LogGuard_Original.h"    // For LogGuard_Original class
#include "Logger_Original.h"      // For Logger_Original class
#include "Path_Original.h"        // For PATH_ORIGINAL::getPrimaryLogPath() as a default

namespace fs = std::filesystem;  // Alias from ErrorCodes_Original.h

namespace CODE {
// DEFINITIONS of template functions (previously declared in ErrorCodes_Original.h)
template <typename T>
void throwWithCtx(T code, const std::optional<std::string> &inputContext,
                  fs::path inputFileP,  // This is the path where the log should be written
                  const std::string_view &func_sv, const std::string_view &file_sv, int line) {
    std::ostringstream str_os;
    std::string func(func_sv);
    std::string file(file_sv);

    if (inputContext.has_value()) {
        str_os << CODE::getCodeMsg(code) << " \"" << inputContext.value() << "\" {" << func << "}"
               << "(" << file << ":" << std::to_string(line) << ")";
    } else {
        str_os << CODE::getCodeMsg(code) << " {" << func << "}" << "(" << file << ":"
               << std::to_string(line) << ")";
    }

    if (!LogGuard_Original::isActive()) {
        LogGuard_Original tempGuardInstance;
        Logger_Original logHandler;
        logHandler.log(str_os.str(), inputFileP);
    }

    if (getCode(code) != getCode(CODE::GENERAL::SUCCESS)) {
        throw std::runtime_error(str_os.str());
    }
}

template <typename T>
void debugThrowWithCtx(T code, fs::path inputFileP, const std::string_view &func,
                       const std::string_view &file, int line) {
    if (AppConfig::DEFAULT_DEBUG_LOGGING_ENABLED) {
        CODE::throwWithCtx(code, std::nullopt, inputFileP, func, file, line);
    }
}
}  // namespace CODE

// MACROS defined here, AFTER the functions they call are fully defined/visible.
#define ThrowWC(code, ctx, inputFileP) \
    CODE::throwWithCtx(code, ctx, inputFileP, __func__, __FILE__, __LINE__)

#define ThrowS(code, inputFileP) \
    CODE::debugThrowWithCtx(code, inputFileP, __func__, __FILE__, __LINE__)