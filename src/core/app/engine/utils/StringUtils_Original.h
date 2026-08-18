// File: StringUtils_Original.h
#pragma once
#include <algorithm>  // For std::min
#include <array>
#include <climits>  // For INT_MAX
#include <string>
#include <string_view>
#include <utility>
#include <vector>
// No ErrorCodes include here to keep it lightweight, unless FIELDS itself needs error codes.

namespace StringUtils_Original {  // Renamed namespace
namespace FIELDS {
// --- Paste your ENTIRE FIELDS namespace here ---
enum class Json  // Renamed from JSON to Json to follow typical enum class naming
{
    ID,
    NODETYPE,
    CHOICE,
    DESCRIPTION,
    TIMECONSUMING,
    TIMEWEIGHT,
    MAXREPEAT,
    STORY,      // Story array
    LINKS,      // Array of next node IDs
    FLAGS,      // Object for boolean flags
    TYPE,       // For elements within the "story" array (e.g., "dialogue", "sfx")
    TEXT,       // Text content of a story element
    CHARACTER,  // Character name for dialogue
    FLAVOUR,    // For conditional flavour text blocks
    POST_FLAVOUR_STORY,
    CONDITION,              // For conditions within flavour text or other conditional logic
    PICKEDTOOLSTORE,        // pickedToolStore
    PICKEDNEURALINK,        // pickedNeuraLink
    PICKEDSTRANGEFIGURINE,  // pickedStrangeFigurine
    PICKEDVANACHIP,         // pickedVanaChip (careful with naming convention consistency)
    // Add any other specific keys you expect in game.json
    UNKNOWN
};

// Using std::string_view for better performance with string literals
// Keep this updated with your actual JSON keys
static constexpr std::array<std::pair<Json, std::string_view>, 21> ARRK = {{
    {Json::ID, "id"},
    {Json::NODETYPE, "nodetype"},
    {Json::CHOICE, "choice"},
    {Json::DESCRIPTION, "description"},
    {Json::TIMECONSUMING, "timeconsuming"},
    {Json::TIMEWEIGHT, "timeweight"},
    {Json::MAXREPEAT, "maxrepeat"},
    {Json::STORY, "story"},
    {Json::LINKS, "links"},
    {Json::FLAGS, "flags"},
    {Json::TYPE, "type"},
    {Json::TEXT, "text"},
    {Json::CHARACTER, "character"},
    {Json::FLAVOUR, "flavour"},
    {Json::POST_FLAVOUR_STORY, "post_flavour_story"},
    {Json::CONDITION, "condition"},
    {Json::PICKEDTOOLSTORE, "pickedToolStore"},
    {Json::PICKEDNEURALINK, "pickedNeuraLink"},
    {Json::PICKEDSTRANGEFIGURINE, "pickedStrangeFigurine"},
    {Json::PICKEDVANACHIP, "pickedVanaChip"},
    {Json::UNKNOWN, "unknown"}  // Should always be last
}};

inline int leveDist(const std::string &s1_std_str,
                    const std::string_view &s2_sv) {  // Adapted params for clarity
    std::string_view s1_sv = s1_std_str;              // Convert if needed, or take two string_views
    const size_t len1 = s1_sv.length(), len2 = s2_sv.length();
    std::vector<std::vector<int>> d(len1 + 1, std::vector<int>(len2 + 1));
    for (size_t i = 0; i <= len1; ++i) d[i][0] = static_cast<int>(i);
    for (size_t j = 0; j <= len2; ++j) d[0][j] = static_cast<int>(j);
    for (size_t i = 1; i <= len1; ++i) {
        for (size_t j = 1; j <= len2; ++j) {
            d[i][j] = std::min({d[i - 1][j] + 1, d[i][j - 1] + 1,
                                d[i - 1][j - 1] + (s1_sv[i - 1] == s2_sv[j - 1] ? 0 : 1)});
        }
    }
    return d[len1][len2];
}

inline Json bestMatch(const std::string_view &inputStr) {
    Json match = Json::UNKNOWN;
    int minDist = INT_MAX;
    for (const auto &p : ARRK) {
        if (p.first == Json::UNKNOWN) continue;
        int dist =
            leveDist(std::string(p.second), inputStr);  // leveDist expects std::string, const char*
        if (dist < minDist && dist <= 2) {
            minDist = dist;
            match = p.first;
        }
    }
    return match;
}

inline constexpr std::string_view kStr(Json key) {
    for (const auto &k_pair : ARRK) {  // Renamed k to k_pair
        if (k_pair.first == key) return k_pair.second;
    }
    // Find UNKNOWN explicitly
    for (const auto &k_pair : ARRK) {
        if (k_pair.first == Json::UNKNOWN) return k_pair.second;
    }
    return "";  // Should not happen if UNKNOWN is in ARRK
}

inline Json strK(const std::string_view &str_sv) {
    // First try exact match
    for (const auto &k_pair : ARRK) {
        if (k_pair.second == str_sv) return k_pair.first;
    }
    // Then try best match
    Json corr = bestMatch(str_sv);
    // No need to loop again, bestMatch returns the enum
    return corr;  // If UNKNOWN, bestMatch returns UNKNOWN
}
}  // namespace FIELDS
}  // namespace StringUtils_Original