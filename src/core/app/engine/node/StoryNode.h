// =================================================================================
// File: StoryNode.h
// Description: Defines structures for representing game story nodes and elements.
// =================================================================================
#pragma once

#include <map>       // For flags (string to bool)
#include <optional>  // For optional fields like choice text
#include <string>
#include <vector>

#include "Clock.h"  // If you want to store a Clock snapshot or time string

// Represents a single element within a story node's "story" or "flavour" array
struct StoryElement {
    std::string type;                      // e.g., "dialogue", "sfx", "story"
    std::string text;                      // The actual content
    std::optional<std::string> character;  // Character name, only for "dialogue" type

    // Default constructor
    StoryElement(std::string type_val = "", std::string text_val = "",
                 std::optional<std::string> char_val = std::nullopt)
        : type(std::move(type_val)), text(std::move(text_val)), character(std::move(char_val)) {}
};

// Represents a conditional block of story elements (used for "flavour" text)
struct FlavourBlock {
    std::string conditionFlag;  // The flag name that must be true (e.g., "pickedToolStore")
    std::vector<StoryElement> elements;  // The story elements to display if condition is met
};

struct JournalEntry {
    std::string timestampString;  // From gameClock.getCurrentTimeString() when entry was made
    std::string nodeID;           // ID of the node where the choice/event occurred
    std::string choiceMadeText;   // e.g., node.choiceText if it was a selected choice option
    std::string
        outcomeOrDescription;  // Brief description of what happened or the choice's description

    JournalEntry(std::string ts = "", std::string id = "", std::string choice = "",
                 std::string desc = "")
        : timestampString(std::move(ts)),
          nodeID(std::move(id)),
          choiceMadeText(std::move(choice)),
          outcomeOrDescription(std::move(desc)) {}
};

// Represents a complete story node from game.json
struct StoryNode {
    std::string id;
    std::string nodeType;
    std::string description;

    std::vector<StoryElement> storyElements;
    std::vector<std::string> links;

    std::optional<std::string> choiceText;

    std::optional<bool> timeConsuming;
    std::optional<int> timeWeight;
    std::optional<int> maxRepeat;

    std::map<std::string, bool> flagsToSet;
    std::vector<FlavourBlock> flavourBlocks;
    std::vector<StoryElement> postFlavourStoryElements;

    std::map<std::string, std::vector<StoryElement>> namedStorySequences;

    // Default constructor
    StoryNode(std::string id_val = "") : id(std::move(id_val)) {}
};