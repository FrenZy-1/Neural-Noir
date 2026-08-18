// =================================================================================
// File: DataManager.cpp
// Description: Implementation for DataManager using FileHand_Original.
// =================================================================================
#include "DataManager.h"  // Includes StoryNode.h, StringUtils_Original.h, FileHand_Original.h

#include "AppConfig.h"              // For AppConfig constants if needed by logging macros
#include "DebugUtils.h"             // For emergency_bootstrap_log
#include "ErrorHandler_Original.h"  // For ThrowWC/S macros and CODE:: enums
// Note: Path_Original.h is included via DataManager.h for default file path

#include <iostream>  // For std::cout/cerr for immediate feedback during loading
#include <string>    // For std::to_string

DataManager::DataManager() {
    // Constructor is straightforward
}

// Helper to parse an array of story elements
std::vector<StoryElement> DataManager::parseStoryElementArray(const json &storyArrayJson,
                                                              const std::string &contextNodeId) {
    std::vector<StoryElement> elements;
    if (!storyArrayJson.is_array()) {
        emergency_bootstrap_log(
            "parseStoryElementArray (" + contextNodeId +
            "): ERROR - Expected an array but got: " + storyArrayJson.type_name());
        ThrowWC(CODE::JSON::TYPE_MISMATCH,
                "Expected 'story' or flavour content to be an array in node: " + contextNodeId,
                PATH_ORIGINAL::getPrimaryLogPath());
        return elements;
    }

    emergency_bootstrap_log("parseStoryElementArray: ENTERED for context: [" + contextNodeId +
                            "]. Array size: " + std::to_string(storyArrayJson.size()));

    int element_idx = 0;
    for (const auto &elementJson : storyArrayJson) {
        std::string currentElementJsonDump = "N/A";
        try {  // Try to dump, might fail if elementJson is weird (e.g. binary)
            currentElementJsonDump = elementJson.dump(2);  // Indent by 2 for readability
        } catch (...) {                                    /* ignore dump error for logging */
        }

        emergency_bootstrap_log("parseStoryElementArray (" + contextNodeId +
                                "): Processing element " + std::to_string(element_idx) + ": " +
                                currentElementJsonDump.substr(0, 150) + "...");

        if (!elementJson.is_object()) {
            emergency_bootstrap_log("parseStoryElementArray (" + contextNodeId + "): Element " +
                                    std::to_string(element_idx) +
                                    " is NOT an object. It is: " + elementJson.type_name());
            ThrowWC(CODE::JSON::TYPE_MISMATCH,  // Using CODE::
                    "Story element (index " + std::to_string(element_idx) +
                        ") is not an object in node: " + contextNodeId,
                    PATH_ORIGINAL::getPrimaryLogPath());
            element_idx++;  // Increment before continue
            continue;
        }

        StoryElement se;
        std::string_view type_key_sv =
            StringUtils_Original::FIELDS::kStr(StringUtils_Original::FIELDS::Json::TYPE);
        std::string_view text_key_sv =
            StringUtils_Original::FIELDS::kStr(StringUtils_Original::FIELDS::Json::TEXT);
        std::string_view char_key_sv =
            StringUtils_Original::FIELDS::kStr(StringUtils_Original::FIELDS::Json::CHARACTER);
        std::string type_key_str(type_key_sv);  // Convert once for reuse
        std::string text_key_str(text_key_sv);
        std::string char_key_str(char_key_sv);

        // Type (dialogue, sfx, story)
        if (elementJson.contains(type_key_str)) {
            emergency_bootstrap_log("parseStoryElementArray (" + contextNodeId + "): Element " +
                                    std::to_string(element_idx) + " CONTAINS '" + type_key_str +
                                    "' key.");
            const auto &type_val = elementJson.at(type_key_str);
            if (type_val.is_string()) {
                se.type = type_val.get<std::string>();
            } else {
                emergency_bootstrap_log("parseStoryElementArray (" + contextNodeId + "): Element " +
                                        std::to_string(element_idx) + " '" + type_key_str +
                                        "' is NOT a string. It is: " + type_val.type_name());
                ThrowWC(CODE::JSON::TYPE_MISMATCH,
                        "Story element 'type' is not a string in node: " + contextNodeId +
                            " (element " + std::to_string(element_idx) + ")",
                        PATH_ORIGINAL::getPrimaryLogPath());
            }
        } else {
            emergency_bootstrap_log("parseStoryElementArray (" + contextNodeId + "): Element " +
                                    std::to_string(element_idx) + " DOES NOT CONTAIN '" +
                                    type_key_str + "' key. THROWING.");
            ThrowWC(CODE::JSON::KEY_NOT_FOUND,
                    "Story element missing 'type' in node: " + contextNodeId + " (element index " +
                        std::to_string(element_idx) + ")",
                    PATH_ORIGINAL::getPrimaryLogPath());
        }

        // Text
        if (elementJson.contains(text_key_str)) {
            const auto &text_val = elementJson.at(text_key_str);
            if (text_val.is_string()) {
                se.text = text_val.get<std::string>();
            } else {
                ThrowWC(CODE::JSON::TYPE_MISMATCH,
                        "Story element 'text' is not a string in node: " + contextNodeId +
                            " (element " + std::to_string(element_idx) + ")",
                        PATH_ORIGINAL::getPrimaryLogPath());
            }
        } else {
            ThrowWC(CODE::JSON::KEY_NOT_FOUND,
                    "Story element missing 'text' in node: " + contextNodeId + " (element " +
                        std::to_string(element_idx) + ")",
                    PATH_ORIGINAL::getPrimaryLogPath());
        }

        // Character (optional, only for dialogue)
        if (se.type == "dialogue") {
            if (elementJson.contains(char_key_str)) {
                const auto &char_val = elementJson.at(char_key_str);
                if (char_val.is_string()) {
                    se.character = char_val.get<std::string>();
                } else if (char_val.is_null()) {  // Allow character to be null
                    se.character = std::nullopt;
                } else {
                    ThrowWC(
                        CODE::JSON::TYPE_MISMATCH,
                        "Dialogue element 'character' is not a string (and not null) in node: " +
                            contextNodeId + " (element " + std::to_string(element_idx) + ")",
                        PATH_ORIGINAL::getPrimaryLogPath());
                }
            } else {
                se.character = std::nullopt;  // Character is optional if key is missing
            }
        }
        elements.push_back(se);
        element_idx++;  // Increment index
    }
    emergency_bootstrap_log("parseStoryElementArray: EXITED for context: [" + contextNodeId + "]");
    return elements;
}

// Helper to parse flavour blocks
std::vector<FlavourBlock> DataManager::parseFlavourBlockArray(const json &flavourArrayJson,
                                                              const std::string &contextNodeId) {
    std::vector<FlavourBlock> blocks;
    if (!flavourArrayJson.is_array()) {
        emergency_bootstrap_log(
            "parseFlavourBlockArray (" + contextNodeId +
            "): ERROR - Expected an array but got: " + flavourArrayJson.type_name());
        ThrowWC(CODE::JSON::TYPE_MISMATCH,
                "Expected 'flavour' to be an array in node: " + contextNodeId,
                PATH_ORIGINAL::getPrimaryLogPath());
        return blocks;
    }

    emergency_bootstrap_log("parseFlavourBlockArray: ENTERED for context: [" + contextNodeId +
                            "]. Array size: " + std::to_string(flavourArrayJson.size()));
    int block_idx = 0;
    for (const auto &flavourEntryJson : flavourArrayJson) {
        emergency_bootstrap_log("parseFlavourBlockArray (" + contextNodeId +
                                "): Processing flavour block " + std::to_string(block_idx));
        if (!flavourEntryJson.is_object() || flavourEntryJson.empty()) {
            emergency_bootstrap_log("parseFlavourBlockArray (" + contextNodeId +
                                    "): Flavour block " + std::to_string(block_idx) +
                                    " is not a non-empty object.");
            ThrowWC(CODE::JSON::TYPE_MISMATCH,
                    "Flavour entry (index " + std::to_string(block_idx) +
                        ") is not a non-empty object in node: " + contextNodeId,
                    PATH_ORIGINAL::getPrimaryLogPath());
            block_idx++;
            continue;
        }

        FlavourBlock fb;
        auto it = flavourEntryJson.begin();
        fb.conditionFlag = it.key();
        const json &conditionalStoryElementsJson = it.value();
        emergency_bootstrap_log("parseFlavourBlockArray (" + contextNodeId + "): Flavour block " +
                                std::to_string(block_idx) +
                                " has condition flag: " + fb.conditionFlag);

        fb.elements =
            parseStoryElementArray(conditionalStoryElementsJson,
                                   contextNodeId + " -> flavour['" + fb.conditionFlag + "']");
        blocks.push_back(fb);
        block_idx++;
    }
    emergency_bootstrap_log("parseFlavourBlockArray: EXITED for context: [" + contextNodeId + "]");
    return blocks;
}

StoryNode DataManager::parseJsonToStoryNode(const std::string &nodeId, const json &nodeJsonData) {
    emergency_bootstrap_log("parseJsonToStoryNode: PARSING NODE ID: [" + nodeId + "]");
    StoryNode node(nodeId);

    // Lambda helpers for safe JSON field access
    auto get_string_val = [&](StringUtils_Original::FIELDS::Json key_enum) -> std::string {
        std::string_view key_sv = StringUtils_Original::FIELDS::kStr(key_enum);
        std::string key_str(key_sv);
        if (nodeJsonData.contains(key_str)) {
            const auto &val = nodeJsonData.at(key_str);
            if (val.is_string()) {
                return val.get<std::string>();
            }
            ThrowWC(CODE::JSON::TYPE_MISMATCH,
                    "Node '" + nodeId + "': field '" + key_str + "' is not a string.",
                    PATH_ORIGINAL::getPrimaryLogPath());
        }
        ThrowWC(CODE::JSON::KEY_NOT_FOUND,
                "Node '" + nodeId + "': required field '" + key_str + "' is missing.",
                PATH_ORIGINAL::getPrimaryLogPath());
        return "";  // Unreachable
    };

    auto get_opt_string =
        [&](StringUtils_Original::FIELDS::Json key_enum) -> std::optional<std::string> {
        std::string_view key_sv = StringUtils_Original::FIELDS::kStr(key_enum);
        std::string key_str(key_sv);
        if (nodeJsonData.contains(key_str)) {
            const auto &val = nodeJsonData.at(key_str);
            if (val.is_string()) {
                return val.get<std::string>();
            }
            if (val.is_null()) {
                return std::nullopt;
            }
            ThrowWC(
                CODE::JSON::TYPE_MISMATCH,
                "Node '" + nodeId + "': field '" + key_str + "' is not a string (and not null).",
                PATH_ORIGINAL::getPrimaryLogPath());
        }
        return std::nullopt;
    };

    auto get_opt_bool = [&](StringUtils_Original::FIELDS::Json key_enum) -> std::optional<bool> {
        std::string_view key_sv = StringUtils_Original::FIELDS::kStr(key_enum);
        std::string key_str(key_sv);
        if (nodeJsonData.contains(key_str)) {
            const auto &val = nodeJsonData.at(key_str);
            if (val.is_boolean()) {
                return val.get<bool>();
            }
            if (val.is_null()) {
                return std::nullopt;
            }
            ThrowWC(
                CODE::JSON::TYPE_MISMATCH,
                "Node '" + nodeId + "': field '" + key_str + "' is not a boolean (and not null).",
                PATH_ORIGINAL::getPrimaryLogPath());
        }
        return std::nullopt;
    };

    auto get_opt_int = [&](StringUtils_Original::FIELDS::Json key_enum) -> std::optional<int> {
        std::string_view key_sv = StringUtils_Original::FIELDS::kStr(key_enum);
        std::string key_str(key_sv);
        if (nodeJsonData.contains(key_str)) {
            const auto &val = nodeJsonData.at(key_str);
            if (val.is_number_integer()) {
                return val.get<int>();
            }
            if (val.is_null()) {
                return std::nullopt;
            }
            ThrowWC(
                CODE::JSON::TYPE_MISMATCH,
                "Node '" + nodeId + "': field '" + key_str + "' is not an integer (and not null).",
                PATH_ORIGINAL::getPrimaryLogPath());
        }
        return std::nullopt;
    };

    // --- ID (Confirm it matches the key if present) ---
    std::string_view id_key_sv =
        StringUtils_Original::FIELDS::kStr(StringUtils_Original::FIELDS::Json::ID);
    std::string id_key_str(id_key_sv);
    if (nodeJsonData.contains(id_key_str)) {
        if (nodeJsonData.at(id_key_str).is_string()) {
            std::string id_from_json = nodeJsonData.at(id_key_str).get<std::string>();
            if (id_from_json != nodeId) {
                emergency_bootstrap_log("parseJsonToStoryNode (" + nodeId +
                                        "): WARNING - 'id' field in JSON ('" + id_from_json +
                                        "') does not match object key '" + nodeId +
                                        "'. Using object key.");
                // Optionally, you could make this a strict error:
                // ThrowWC(CODE::JSON::ID_NOT_FOUND, "Node '" + nodeId + "': 'id' field in JSON ('"
                // + id_from_json + "') does not match object key.",
                // PATH_ORIGINAL::getPrimaryLogPath());
            }
        } else {
            ThrowWC(CODE::JSON::TYPE_MISMATCH,
                    "Node '" + nodeId + "': field 'id' is present but not a string.",
                    PATH_ORIGINAL::getPrimaryLogPath());
        }
    } else {
        ThrowWC(CODE::JSON::KEY_NOT_FOUND,
                "Node '" + nodeId + "': required field 'id' not found within the node object.",
                PATH_ORIGINAL::getPrimaryLogPath());
    }

    // --- Mandatory fields ---
    node.nodeType = get_string_val(StringUtils_Original::FIELDS::Json::NODETYPE);
    node.description = get_string_val(StringUtils_Original::FIELDS::Json::DESCRIPTION);
    emergency_bootstrap_log("parseJsonToStoryNode (" + nodeId + "): NodeType is '" + node.nodeType +
                            "'");

    // --- Story Elements OR Named Sequences based on NodeType ---
    std::string_view story_key_sv =
        StringUtils_Original::FIELDS::kStr(StringUtils_Original::FIELDS::Json::STORY);
    std::string story_key_str(story_key_sv);

    if (nodeJsonData.contains(story_key_str)) {
        const auto &storyOrSequencesJson = nodeJsonData.at(story_key_str);

        if (node.nodeType == "attempt_sequence") {  // Your chosen special nodetype
            emergency_bootstrap_log("parseJsonToStoryNode (" + nodeId +
                                    "): Parsing 'story' field as 'attempt_sequence'.");
            if (storyOrSequencesJson.is_array()) {
                int seq_idx = 0;
                for (const auto &sequenceObjectJson :
                     storyOrSequencesJson) {  // e.g., {"story1": [...]}
                    if (sequenceObjectJson.is_object() && !sequenceObjectJson.empty()) {
                        // Expecting only one key in sequenceObjectJson, which is the sequence name
                        auto it = sequenceObjectJson.begin();
                        std::string sequenceName = it.key();
                        const json &sequenceElementsJson = it.value();

                        emergency_bootstrap_log("parseJsonToStoryNode (" + nodeId +
                                                "): Found named sequence '" + sequenceName +
                                                "' within 'story' array at index " +
                                                std::to_string(seq_idx));

                        if (sequenceElementsJson.is_array()) {
                            node.namedStorySequences[sequenceName] = parseStoryElementArray(
                                sequenceElementsJson,
                                nodeId + " -> story_sequence['" + sequenceName + "']");
                        } else {
                            ThrowWC(CODE::JSON::TYPE_MISMATCH,
                                    "Node '" + nodeId + "': content for named sequence '" +
                                        sequenceName + "' (from 'story' array) is not an array.",
                                    PATH_ORIGINAL::getPrimaryLogPath());
                        }
                    } else {
                        ThrowWC(CODE::JSON::TYPE_MISMATCH,
                                "Node '" + nodeId +
                                    "' (type attempt_sequence): element in 'story' array is not a "
                                    "non-empty object. Index: " +
                                    std::to_string(seq_idx),
                                PATH_ORIGINAL::getPrimaryLogPath());
                    }
                    seq_idx++;
                }
            } else {  // storyOrSequencesJson is not an array for "attempt_sequence" type
                ThrowWC(CODE::JSON::TYPE_MISMATCH,
                        "Node '" + nodeId +
                            "' (type attempt_sequence): 'story' field is not an array of sequence "
                            "objects.",
                        PATH_ORIGINAL::getPrimaryLogPath());
            }
        } else {  // Standard node type, parse "story" into node.storyElements
            emergency_bootstrap_log("parseJsonToStoryNode (" + nodeId +
                                    "): Parsing 'story' field as standard story array.");
            if (storyOrSequencesJson.is_array()) {
                node.storyElements =
                    parseStoryElementArray(storyOrSequencesJson, nodeId + " -> story");
            } else if (!storyOrSequencesJson.is_null()) {  // Allow "story": null
                ThrowWC(CODE::JSON::TYPE_MISMATCH,
                        "Node '" + nodeId + "': field 'story' not an array (and not null).",
                        PATH_ORIGINAL::getPrimaryLogPath());
            }
            // If "story" is null or missing and not attempt_sequence, storyElements remains empty.
        }
    } else {  // "story" key is missing entirely
        if (node.nodeType != "attempt_sequence") {
            emergency_bootstrap_log("parseJsonToStoryNode (" + nodeId +
                                    "): Optional field 'story' not found for standard node type '" +
                                    node.nodeType + "'.");
        } else {
            emergency_bootstrap_log("parseJsonToStoryNode (" + nodeId +
                                    "): Field 'story' (expected for attempt_sequence) not found.");
            // This might be an error if attempt_sequence always requires a "story" key holding the
            // sequences ThrowWC(CODE::JSON::KEY_NOT_FOUND, "Node '" + nodeId + "' (type
            // attempt_sequence): required field 'story' (for sequences) not found.",
            // PATH_ORIGINAL::getPrimaryLogPath());
        }
    }

    // --- Links ---
    std::string_view links_key_sv =
        StringUtils_Original::FIELDS::kStr(StringUtils_Original::FIELDS::Json::LINKS);
    std::string links_key_str(links_key_sv);
    if (nodeJsonData.contains(links_key_str)) {
        const auto &linksJson = nodeJsonData.at(links_key_str);
        if (linksJson.is_array()) {
            for (const auto &linkItem : linksJson) {
                if (linkItem.is_string()) {
                    node.links.push_back(linkItem.get<std::string>());
                } else {
                    ThrowWC(CODE::JSON::TYPE_MISMATCH,
                            "Node '" + nodeId + "': item in 'links' array not a string.",
                            PATH_ORIGINAL::getPrimaryLogPath());
                }
            }
        } else if (!linksJson.is_null()) {
            ThrowWC(CODE::JSON::TYPE_MISMATCH,
                    "Node '" + nodeId + "': field 'links' is not an array (and not null).",
                    PATH_ORIGINAL::getPrimaryLogPath());
        }
    }

    // --- Optional fields ---
    node.choiceText = get_opt_string(StringUtils_Original::FIELDS::Json::CHOICE);
    node.timeConsuming = get_opt_bool(StringUtils_Original::FIELDS::Json::TIMECONSUMING);
    node.timeWeight = get_opt_int(StringUtils_Original::FIELDS::Json::TIMEWEIGHT);
    node.maxRepeat = get_opt_int(StringUtils_Original::FIELDS::Json::MAXREPEAT);

    // --- Flags ---
    std::string_view flags_key_sv =
        StringUtils_Original::FIELDS::kStr(StringUtils_Original::FIELDS::Json::FLAGS);
    std::string flags_key_str(flags_key_sv);
    if (nodeJsonData.contains(flags_key_str)) {
        const auto &flagsJson = nodeJsonData.at(flags_key_str);
        if (flagsJson.is_object()) {
            if (flagsJson.contains("bool") && flagsJson.at("bool").is_object()) {
                for (auto &[flagName_s, flagValue] : flagsJson.at("bool").items()) {
                    if (flagValue.is_boolean()) {
                        node.flagsToSet[flagName_s] = flagValue.get<bool>();
                    } else {
                        ThrowWC(CODE::JSON::TYPE_MISMATCH,
                                "Node '" + nodeId + "': flag '" + flagName_s + "' not a boolean.",
                                PATH_ORIGINAL::getPrimaryLogPath());
                    }
                }
            }
        } else if (!flagsJson.is_null()) {
            ThrowWC(CODE::JSON::TYPE_MISMATCH,
                    "Node '" + nodeId + "': field 'flags' not an object (and not null).",
                    PATH_ORIGINAL::getPrimaryLogPath());
        }
    }

    // --- Flavour text (top-level key) ---
    std::string_view flavour_key_sv =
        StringUtils_Original::FIELDS::kStr(StringUtils_Original::FIELDS::Json::FLAVOUR);
    std::string flavour_key_str(flavour_key_sv);
    if (nodeJsonData.contains(flavour_key_str)) {
        const auto &flavourJson = nodeJsonData.at(flavour_key_str);
        if (flavourJson.is_array()) {
            node.flavourBlocks = parseFlavourBlockArray(flavourJson, nodeId);
        } else if (!flavourJson.is_null()) {
            ThrowWC(CODE::JSON::TYPE_MISMATCH,
                    "Node '" + nodeId + "': field 'flavour' not an array (and not null).",
                    PATH_ORIGINAL::getPrimaryLogPath());
        }
    }

    // --- Post-Flavour Story elements (top-level key) ---
    // ***** ENSURE Json::POST_FLAVOUR_STORY is defined in StringUtils_Original::FIELDS and ARRK
    // *****
    std::string_view post_flavour_key_sv =
        StringUtils_Original::FIELDS::kStr(StringUtils_Original::FIELDS::Json::POST_FLAVOUR_STORY);
    std::string post_flavour_key_str(post_flavour_key_sv);
    if (nodeJsonData.contains(post_flavour_key_str)) {
        const auto &postFlavourJson = nodeJsonData.at(post_flavour_key_str);
        if (postFlavourJson.is_array()) {
            node.postFlavourStoryElements =
                parseStoryElementArray(postFlavourJson, nodeId + " -> " + post_flavour_key_str);
        } else if (!postFlavourJson.is_null()) {
            ThrowWC(CODE::JSON::TYPE_MISMATCH,
                    "Node '" + nodeId + "': field '" + post_flavour_key_str +
                        "' is not an array (and not null).",
                    PATH_ORIGINAL::getPrimaryLogPath());
        }
    }

    if (nodeId == "prologue") {  // Or any specific node you want to check first
        emergency_bootstrap_log("parseJsonToStoryNode (" + nodeId +
                                "): FINAL CHECK before return.");
        emergency_bootstrap_log("  > storyElements.size() = " +
                                std::to_string(node.storyElements.size()));
        for (size_t i = 0; i < node.storyElements.size(); ++i) {
            const auto &el = node.storyElements[i];
            emergency_bootstrap_log("  > Element [" + std::to_string(i) + "] Type: [" + el.type +
                                    "], Text: [" + el.text.substr(0, 40) + "..." + "], Char: [" +
                                    el.character.value_or("N/A") + "]");
        }
        // Log other important fields too if needed, like namedStorySequences for "attempt_sequence"
        // nodes
        if (node.nodeType == "attempt_sequence") {
            emergency_bootstrap_log("  > namedStorySequences.size() = " +
                                    std::to_string(node.namedStorySequences.size()));
            for (const auto &pair : node.namedStorySequences) {
                emergency_bootstrap_log("    > Sequence Key: [" + pair.first +
                                        "], Num Elements: " + std::to_string(pair.second.size()));
            }
        }
    }

    emergency_bootstrap_log("parseJsonToStoryNode: FINISHED PARSING NODE ID: [" + nodeId + "]");
    return node;
}

bool DataManager::loadGameData(const fs::path &gameDataFilePath) {
    json gameJsonData;
    emergency_bootstrap_log("loadGameData: Attempting to read JSON file: " +
                            gameDataFilePath.string());
    try {
        std::string all_id = "ALL";
        std::string def_key = "DEF";
        gameJsonData = fileHandler_medlem.readFileObj_original(all_id, def_key, gameDataFilePath);
        emergency_bootstrap_log("loadGameData: JSON file read successfully by FileHand_Original.");
    } catch (const std::runtime_error &e) {
        emergency_bootstrap_log(
            std::string("loadGameData: CATCH std::runtime_error from readEntireJsonFile: ") +
            e.what());
        std::cerr
            << "DataManager: Catastrophic failure during fileHandler_medlem.readEntireJsonFile for "
            << gameDataFilePath.string() << ". Error was: " << e.what() << std::endl;
        return false;
    }

    if (!gameJsonData.is_object()) {
        emergency_bootstrap_log("loadGameData: ERROR - Game data file root is not an object: " +
                                gameDataFilePath.string());
        ThrowWC(CODE::JSON::NOT_OBJECT,
                "Game data file root is not an object: " + gameDataFilePath.string(),
                PATH_ORIGINAL::getPrimaryLogPath());
        return false;
    }

    storyNodes_medlem.clear();
    emergency_bootstrap_log("loadGameData: Starting to parse " +
                            std::to_string(gameJsonData.size()) + " top-level nodes.");

    for (auto &[nodeId_str, nodeValueJson] : gameJsonData.items()) {
        emergency_bootstrap_log("loadGameData: Processing top-level node key: " + nodeId_str);
        if (nodeValueJson.is_object()) {
            try {
                storyNodes_medlem[nodeId_str] = parseJsonToStoryNode(nodeId_str, nodeValueJson);
            } catch (const std::runtime_error &e) {
                emergency_bootstrap_log(std::string("loadGameData: CATCH std::runtime_error from "
                                                    "parseJsonToStoryNode for node '") +
                                        nodeId_str + "': " + e.what());
                std::cerr << "DataManager: Failed to parse node '" << nodeId_str
                          << "' from game data. Error: " << e.what() << std::endl;
                return false;
            }
        } else {
            emergency_bootstrap_log(
                "loadGameData: ERROR - Node '" + nodeId_str +
                "' in game data is not a JSON object. It is: " + nodeValueJson.type_name());
            ThrowWC(CODE::JSON::NOT_OBJECT,
                    "Node '" + nodeId_str + "' in game data is not a JSON object.",
                    PATH_ORIGINAL::getPrimaryLogPath());
            return false;
        }
    }

    emergency_bootstrap_log("loadGameData: All nodes parsed. Total: " +
                            std::to_string(storyNodes_medlem.size()));
    ThrowS(CODE::GENERAL::SUCCESS, PATH_ORIGINAL::getPrimaryLogPath());
    std::cout << "Game data loaded successfully. " << storyNodes_medlem.size() << " nodes parsed."
              << std::endl;
    return true;
}

std::optional<StoryNode> DataManager::getStoryNode(const std::string &nodeId) const {
    auto it = storyNodes_medlem.find(nodeId);
    if (it != storyNodes_medlem.end()) {
        return it->second;
    }
    std::string context = "Requested Story Node ID not found in loaded data: " + nodeId;
    emergency_bootstrap_log("getStoryNode: WARNING - " +
                            context);  // Log to bootstrap as well for visibility
    ThrowS(CODE::JSON::ID_NOT_FOUND,
           PATH_ORIGINAL::getPrimaryLogPath());  // Log to main log (debug level)
    return std::nullopt;
}