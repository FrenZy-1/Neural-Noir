// File: StoryEngine.cpp
#include "StoryEngine.h"

#include "AppConfig.h"  // For any config constants
#include "Clock.h"
#include "DataManager.h"
#include "DebugUtils.h"
#include "ErrorHandler_Original.h"  // For ThrowWC/S and CODE::
#include "GameState.h"
#include "Path_Original.h"  // For log paths
#include "UIManager.h"

StoryEngine::StoryEngine(UIManager &ui, DataManager &dm, GameState &gs, Clock &clk)
    : uiManager_ref(ui),
      dataManager_ref(dm),
      gameState_ref(gs),
      gameClock_ref(clk),
      currentElementChunkStartIndex(0) {  // Assuming this member exists if you planned chunking
    emergency_bootstrap_log("StoryEngine: CONSTRUCTED.");
}

void StoryEngine::executeNode(const std::string &nodeId) {
    emergency_bootstrap_log("StoryEngine::executeNode START for Node ID: [" + nodeId + "]");

    std::optional<StoryNode> nodeOpt = dataManager_ref.getStoryNode(nodeId);
    if (!nodeOpt.has_value()) {
        emergency_bootstrap_log("StoryEngine::executeNode - ERROR: Node ID not found: " + nodeId);
        ThrowWC(CODE::JSON::ID_NOT_FOUND, "StoryEngine: Node ID not found: " + nodeId,
                PATH_ORIGINAL::getPrimaryLogPath());
        gameState_ref.gameShouldEnd = true;
        return;
    }
    const StoryNode &currentNode = nodeOpt.value();
    emergency_bootstrap_log("StoryEngine::executeNode - Successfully fetched node: " +
                            currentNode.id + ", Type: " + currentNode.nodeType);

    // 0. TODO: Node visit conditions (e.g., prerequisite flags not met to even enter this node)

    // 1. Display initial common story elements for the current node
    if (!currentNode.storyElements.empty()) {
        emergency_bootstrap_log("StoryEngine::executeNode (" + currentNode.id +
                                ") - Processing main storyElements. Count: " +
                                std::to_string(currentNode.storyElements.size()));
        bool proceed = uiManager_ref.displayScrollableStory(uiManager_ref.getDialogueWin(),
                                                            currentNode.storyElements);
        if (!proceed) {
            emergency_bootstrap_log(
                "StoryEngine::executeNode - Quit signalled during main story display for " +
                currentNode.id);
            gameState_ref.gameShouldEnd = true;
            return;
        }
    } else {
        emergency_bootstrap_log("StoryEngine::executeNode (" + currentNode.id +
                                ") - Main storyElements is empty.");
    }

    // 2. TODO: Process applicable Flavour Blocks
    // if (!currentNode.flavourBlocks.empty()) {
    //     for (const auto& fb : currentNode.flavourBlocks) {
    //         if (gameState_ref.flags[fb.conditionFlag] == true) { // Assuming flags is std::map or
    //         unordered_map
    //             emergency_bootstrap_log("StoryEngine::executeNode (" + currentNode.id + ") -
    //             Processing flavour block for flag: " + fb.conditionFlag); bool proceed =
    //             uiManager_ref.displayScrollableStory(uiManager_ref.getDialogueWin(),
    //             fb.elements); if (!proceed) { gameState_ref.gameShouldEnd = true; return; }
    //         }
    //     }
    // }

    // 3. Process applicable Named Sequences (for "attempt_sequence" nodetype)
    if (currentNode.nodeType == "attempt_sequence") {
        int currentAttemptValueForDisplay =
            gameState_ref.nodeAttemptCounters[currentNode.id];  // Count before this attempt
                                                                // (0-indexed for map)
        std::string sequenceKey = "attempt_" + std::to_string(currentAttemptValueForDisplay +
                                                              1);  // For "attempt_1", "attempt_2"

        emergency_bootstrap_log("StoryEngine (" + currentNode.id +
                                ") is 'attempt_sequence'. Attempt index to display: " +
                                std::to_string(currentAttemptValueForDisplay) +
                                ". Looking for sequence key: " + sequenceKey);

        auto it = currentNode.namedStorySequences.find(sequenceKey);
        if (it != currentNode.namedStorySequences.end()) {
            emergency_bootstrap_log("StoryEngine (" + currentNode.id +
                                    ") - Found sequence: " + sequenceKey + ". Displaying.");
            bool proceed =
                uiManager_ref.displayScrollableStory(uiManager_ref.getDialogueWin(), it->second);
            if (!proceed) { /* ... set gameShouldEnd and return ... */
            }
        } else {
            emergency_bootstrap_log("StoryEngine (" + currentNode.id + ") - Sequence key '" +
                                    sequenceKey + "' NOT FOUND in namedStorySequences.");
            // Display a fallback message if sequence is missing?
            // uiManager_ref.printText(uiManager_ref.getDialogueWin(), 1,1, "(Error: story sequence
            // " + sequenceKey + " missing for this attempt.)", ...);
        }

        // Increment attempt counter AFTER this attempt's interaction is complete.
        gameState_ref.nodeAttemptCounters[currentNode.id] = currentAttemptValueForDisplay + 1;
        emergency_bootstrap_log("StoryEngine (" + currentNode.id +
                                ") - Incremented attempt counter to: " +
                                std::to_string(gameState_ref.nodeAttemptCounters[currentNode.id]));
    }

    // 4. TODO: Process post-flavour/post-choice story elements
    // if (!currentNode.postFlavourStoryElements.empty()) { ... process ... if
    // (gameState_ref.gameShouldEnd) return; }

    // Check if player quit during any of the above display stages
    if (gameState_ref.gameShouldEnd) {
        emergency_bootstrap_log("StoryEngine::executeNode (" + currentNode.id +
                                ") - gameShouldEnd is true before effects/transitions. Returning.");
        return;
    }

    // 5. Apply effects of the CURRENT node (flags, time)
    applyNodeEffects(currentNode);

    // 6. Handle transitions / choices
    if (currentNode.nodeType == "attempt_sequence") {
        emergency_bootstrap_log("StoryEngine::executeNode (" + currentNode.id +
                                ") - Handling transition for 'attempt_sequence'.");
        int attemptsMadeSoFar = gameState_ref.nodeAttemptCounters[currentNode.id];
        int maxAttempts = currentNode.maxRepeat.value_or(3);

        emergency_bootstrap_log("StoryEngine::executeNode (" + currentNode.id +
                                ") - Attempts made so far: " + std::to_string(attemptsMadeSoFar) +
                                ", Max allowed: " + std::to_string(maxAttempts));

        // Note: attemptsMadeSoFar is the count *after* the current attempt was displayed and
        // counter incremented. So if maxAttempts is 3:
        // - After 1st display, counter is 1. 1 < 3.
        // - After 2nd display, counter is 2. 2 < 3.
        // - After 3rd display, counter is 3. 3 < 3 is false. Max attempts reached.
        if (attemptsMadeSoFar < maxAttempts) {
            if (!currentNode.links.empty()) {
                emergency_bootstrap_log(
                    "StoryEngine::executeNode (" + currentNode.id +
                    ") - Attempts remaining. Transitioning back to: " + currentNode.links[0]);
                transitionToNode(
                    currentNode.links[0]);  // Loop back to the node that offered "Try Again"
            } else {
                emergency_bootstrap_log(
                    "StoryEngine::executeNode (" + currentNode.id +
                    ") - ERROR: 'attempt_sequence' has attempts remaining but NO links.");
                ThrowWC(CODE::GENERAL::UNKNOWN,
                        "Attempt_sequence node " + currentNode.id + " has no link to return to.",
                        PATH_ORIGINAL::getPrimaryLogPath());
                gameState_ref.gameShouldEnd = true;
            }
        } else {
            emergency_bootstrap_log("StoryEngine::executeNode (" + currentNode.id +
                                    ") - Max attempts reached.");
            // Max attempts reached. Transition to the link (usually the same one).
            // The destination node then needs to check if "Try Again" should still be an option.
            if (!currentNode.links.empty()) {
                emergency_bootstrap_log(
                    "StoryEngine::executeNode (" + currentNode.id +
                    ") - Max attempts. Transitioning to (fallback/consequence): " +
                    currentNode.links[0]);
                // Set a flag indicating max attempts for *this* sequence node were used.
                // The node that *offers* this attempt_sequence as a choice can check this flag.
                gameState_ref.flags[currentNode.id + "_max_attempts_reached"] = true;
                emergency_bootstrap_log("StoryEngine: Setting flag '" + currentNode.id +
                                        "_max_attempts_reached' to true.");
                transitionToNode(currentNode.links[0]);
            } else {
                emergency_bootstrap_log("StoryEngine::executeNode (" + currentNode.id +
                                        ") - Max attempts and NO links. Ending game.");
                gameState_ref.gameShouldEnd = true;
            }
        }
    } else if (currentNode.links.empty()) {
        emergency_bootstrap_log("StoryEngine::executeNode - Node " + currentNode.id +
                                " has no links. Setting gameShouldEnd=true.");
        if (uiManager_ref.getChoicesWin()) {
            werase(uiManager_ref.getChoicesWin());
            box(uiManager_ref.getChoicesWin(), 0, 0);
            uiManager_ref.printText(uiManager_ref.getChoicesWin(), 1, 1,
                                    "(End of story path. Press Q to exit.)",
                                    AppConfig::NORMAL_TEXT_PAIR_ID);
            wnoutrefresh(uiManager_ref.getChoicesWin());
        }
        gameState_ref.gameShouldEnd = true;
    } else if (currentNode.links.size() == 1 && currentNode.nodeType != "branch") {
        emergency_bootstrap_log("StoryEngine::executeNode (" + currentNode.id +
                                ") Auto-transitioning to: " + currentNode.links[0]);
        transitionToNode(currentNode.links[0]);
    } else {
        emergency_bootstrap_log("StoryEngine::executeNode (" + currentNode.id +
                                ") - Presenting choices.");
        std::vector<std::string> choiceDisplayTexts;
        std::vector<std::string> actualLinksToPresent;

        for (const std::string &linkId : currentNode.links) {
            bool includeThisLink = true;

            // Specific check for "c1_zenith-district_talk-to-npc_one" offering
            // "c1_zenith-district_convo-try-npc_one"
            if (currentNode.id == "c1_zenith-district_talk-to-npc_one" &&
                linkId == "c1_zenith-district_convo-try-npc_one") {
                std::string maxAttemptsFlagName =
                    linkId +
                    "_max_attempts_reached";  // e.g.,
                                              // "c1_zenith-district_convo-try-npc_one_max_attempts_reached"
                bool flag_is_set = false;
                auto flag_it = gameState_ref.flags.find(maxAttemptsFlagName);
                if (flag_it != gameState_ref.flags.end()) {
                    flag_is_set = flag_it->second;
                }
                emergency_bootstrap_log("StoryEngine (" + currentNode.id + "): Checking flag [" +
                                        maxAttemptsFlagName +
                                        "]. Value is: " + (flag_is_set ? "true" : "false"));

                if (flag_is_set) {  // If the flag '..._max_attempts_reached' is true
                    includeThisLink = false;
                    emergency_bootstrap_log(
                        "StoryEngine: Max attempts flag is TRUE. 'Try Again' choice OMITTED from " +
                        currentNode.id);
                } else {
                    emergency_bootstrap_log(
                        "StoryEngine: Max attempts flag is FALSE or not set. 'Try Again' choice "
                        "INCLUDED for " +
                        currentNode.id);
                }
            }

            if (includeThisLink) {
                actualLinksToPresent.push_back(linkId);
                std::optional<StoryNode> linkedNodeOpt = dataManager_ref.getStoryNode(linkId);
                if (linkedNodeOpt.has_value()) {
                    const auto &linkedNode = linkedNodeOpt.value();
                    if (linkedNode.choiceText.has_value() &&
                        !linkedNode.choiceText.value().empty()) {
                        choiceDisplayTexts.push_back(linkedNode.choiceText.value());
                    } else {
                        choiceDisplayTexts.push_back(linkedNode.description.substr(0, 50) +
                                                     "... (ID:" + linkId + ")");
                    }
                } else {
                    choiceDisplayTexts.push_back("[Error: Broken link to '" + linkId + "']");
                }
            }
        }

        if (choiceDisplayTexts.empty()) {
            emergency_bootstrap_log(
                "StoryEngine::executeNode (" + currentNode.id +
                ") - No valid choices to display after filtering! Setting gameShouldEnd.");
            if (uiManager_ref.getChoicesWin()) {
                werase(uiManager_ref.getChoicesWin());
                box(uiManager_ref.getChoicesWin(), 0, 0);
                uiManager_ref.printText(uiManager_ref.getChoicesWin(), 1, 1,
                                        "(No options left. Press Q.)",
                                        AppConfig::NORMAL_TEXT_PAIR_ID);
                wnoutrefresh(uiManager_ref.getChoicesWin());
            }
            gameState_ref.gameShouldEnd = true;
            return;
        }

        if (uiManager_ref.getChoicesWin()) {
            werase(uiManager_ref.getChoicesWin());
            box(uiManager_ref.getChoicesWin(), 0, 0);
            wnoutrefresh(uiManager_ref.getChoicesWin());
        }

        int selectedIndex =
            uiManager_ref.presentChoices(uiManager_ref.getChoicesWin(), choiceDisplayTexts);

        if (selectedIndex >= 0 && selectedIndex < static_cast<int>(actualLinksToPresent.size())) {
            std::string chosenNodeId = actualLinksToPresent[selectedIndex];
            std::string choiceTextMade = choiceDisplayTexts[selectedIndex];

            std::optional<StoryNode> nextNodeOpt = dataManager_ref.getStoryNode(chosenNodeId);
            std::string outcomeDesc = "Selected: " + choiceTextMade;
            if (nextNodeOpt.has_value() && !nextNodeOpt.value().description.empty()) {
                outcomeDesc +=
                    " -> Leads to: " + nextNodeOpt.value().description.substr(0, 60) + "...";
            } else if (nextNodeOpt.has_value()) {
                outcomeDesc += " -> Leads to node " + chosenNodeId;
            } else {
                outcomeDesc += " -> Leads to UNKNOWN node " + chosenNodeId;
            }

            JournalEntry entry(gameClock_ref.getCurrentTimeString(), currentNode.id, choiceTextMade,
                               outcomeDesc);
            gameState_ref.playerJournalEntries.push_back(entry);
            emergency_bootstrap_log("StoryEngine: Added journal entry for choice '" +
                                    choiceTextMade + "' at node " + currentNode.id +
                                    ", leading to " + chosenNodeId);

            transitionToNode(chosenNodeId);
        } else {
            emergency_bootstrap_log("StoryEngine::executeNode (" + currentNode.id +
                                    ") - User quit/escaped from choices. Setting gameShouldEnd.");
            gameState_ref.gameShouldEnd = true;
        }
    }
    emergency_bootstrap_log("StoryEngine::executeNode END for Node ID: " + currentNode.id);
}

void StoryEngine::applyNodeEffects(const StoryNode &node) {
    emergency_bootstrap_log("StoryEngine::applyNodeEffects for Node ID: " + node.id);
    // Set flags
    for (const auto &flagPair : node.flagsToSet) {
        gameState_ref.flags[flagPair.first] = flagPair.second;  // This will go into GameState later
        emergency_bootstrap_log("StoryEngine: Setting flag '" + flagPair.first + "' to " +
                                (flagPair.second ? "true" : "false"));
    }

    // Advance time
    if (node.timeConsuming.value_or(false) && node.timeWeight.has_value()) {
        long long timeToAdvance = static_cast<long long>(node.timeWeight.value()) *
                                  15;  // Example: 1 timeweight = 15 game minutes
        gameClock_ref.advanceTime(timeToAdvance);
        emergency_bootstrap_log("StoryEngine: Time advanced by " + std::to_string(timeToAdvance) +
                                " minutes. New time: " + gameClock_ref.getCurrentTimeString());

        // TODO: Update time display in UIManager
        // uiManager_ref.updateTimeDisplay(gameClock_ref.getCurrentTimeString());
    }
}

void StoryEngine::transitionToNode(const std::string &nodeId) {
    emergency_bootstrap_log("StoryEngine::transitionToNode - New Node ID: " + nodeId);
    gameState_ref.currentNodeId = nodeId;
    // The main game loop in Main.cpp will pick this up and call executeNode.
}