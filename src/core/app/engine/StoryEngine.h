// File: StoryEngine.h
#pragma once

#include <string>
#include <vector>

#include "StoryNode.h"  // Needs StoryNode struct

// Forward declarations
class UIManager;
class DataManager;
struct GameState;  // Use struct GameState from GameState.h
class Clock;       // Use class Clock from Clock.h

class StoryEngine {
   private:
    UIManager &uiManager_ref;  // Use references to managers
    DataManager &dataManager_ref;
    GameState &gameState_ref;
    Clock &gameClock_ref;

    // Internal state for current node processing
    std::vector<StoryElement> currentElementsToDisplay;
    size_t currentElementChunkStartIndex;  // For chunking display

    void processStoryElements(const std::vector<StoryElement> &elements);
    void processFlavourElements(const std::vector<FlavourBlock> &flavourBlocks);
    void processNamedSequence(const std::string &sequenceKey, const StoryNode &node);
    void applyNodeEffects(const StoryNode &node);      // Handles flags, time, etc.
    void transitionToNode(const std::string &nodeId);  // Updates game state with next node

   public:
    StoryEngine(UIManager &ui, DataManager &dm, GameState &gs, Clock &clk);

    // Main function to process a node
    void executeNode(const std::string &nodeId);
};