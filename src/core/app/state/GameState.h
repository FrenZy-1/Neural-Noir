// File: GameState.h
#pragma once
#include <map>  // For flags and attempt counters later
#include <optional>
#include <string>
#include <vector>

class StoryEngine;  // Forward declaration

struct GameState {
    std::string currentNodeId;
    bool gameShouldEnd;

    std::map<std::string, bool> flags;
    std::map<std::string, int> nodeAttemptCounters;
    std::vector<JournalEntry> playerJournalEntries;

    GameState() : gameShouldEnd(false) {}
};