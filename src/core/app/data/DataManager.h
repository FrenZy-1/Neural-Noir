// =================================================================================
// File: DataManager.h
// Description: Manages loading, parsing, and access to game data (story nodes, etc.).
//              Uses FileHand_Original directly.
// =================================================================================
#pragma once

#include <memory>    // For std::shared_ptr or std::unique_ptr if needed
#include <optional>  // For std::optional
#include <string>
#include <unordered_map>
#include <vector>

#include "FileHand_Original.h"        // Uses your adapted FileHand directly
#include "Path_Original.h"            // For PATH_ORIGINAL::getGameDataFilePath() default
#include "StoryNode.h"                // For the StoryNode structure
#include "StringUtils_Original.h"     // For StringUtils_Original::FIELDS constants
#include "json.hpp"                   // For json type alias
using json = nlohmann::ordered_json;  // Using just nlohmann::json, not necessarily ordered_json

class DataManager {
   private:
    FileHand_Original fileHandler_medlem;                          // Instance to handle file I/O
    std::unordered_map<std::string, StoryNode> storyNodes_medlem;  // Stores loaded nodes

    // Helper function to parse a single JSON node object into a StoryNode struct
    StoryNode parseJsonToStoryNode(const std::string &nodeId, const json &nodeJsonData);

    // Helper to parse an array of story elements
    std::vector<StoryElement> parseStoryElementArray(const json &storyArrayJson,
                                                     const std::string &contextNodeId);

    // Helper to parse flavour blocks
    std::vector<FlavourBlock> parseFlavourBlockArray(const json &flavourArrayJson,
                                                     const std::string &contextNodeId);

   public:
    DataManager();

    // Loads game data from the specified JSON file
    bool loadGameData(const fs::path &gameDataFilePath = PATH_ORIGINAL::getGameDataFilePath());

    // Retrieves a story node by its ID
    std::optional<StoryNode> getStoryNode(const std::string &nodeId) const;

    // TODO: Player Journal methods (will also use FileHand_Original)
};