// =================================================================================
// File: Main.cpp
// Description: Main entry point for the Neural Noir game.
// =================================================================================
#define NOMINMAX
#include <sal.h>  // For WinMain SAL annotations
#include <windows.h>

// Core Configurations and Low-Level Utilities
#include "AppConfig.h"
#include "DebugUtils.h"
#include "Path_Original.h"

// Error Handling & Logging System
#include "ErrorHandler_Original.h"

// UI System
#include "UIManager.h"

// Data Management System
#include "DataManager.h"
#include "StoryNode.h"

// Game Logic and State
#include "Clock.h"
#include "GameState.h"
#include "StoryEngine.h"

// Standard Libraries
#include <algorithm>  // For std::min/max
#include <iostream>   // For fprintf in UIManager pre-init errors, not directly used here
#include <string>
#include <vector>

// Global instances
UIManager uiManager;
DataManager dataManager;
GameState gameState;
Clock gameClock;

// Forward declaration
void displayStartupSequence();

int WINAPI WinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPSTR lpCmdLine,
                   _In_ int nCmdShow) {
    emergency_bootstrap_log("WinMain: Application START.");
    AppConfig::DEFAULT_DEBUG_LOGGING_ENABLED =
        true;  // Set true for dev, false for less verbose logs

    StoryEngine storyEngine(uiManager, dataManager, gameState, gameClock);

    try {
        emergency_bootstrap_log("WinMain: Top of try block.");

        if (!uiManager.initialize()) {
            emergency_bootstrap_log("WinMain: uiManager.initialize() FAILED. Exiting.");
            return 1;
        }
        emergency_bootstrap_log("WinMain: uiManager.initialize() SUCCEEDED.");

        displayStartupSequence();
        emergency_bootstrap_log("WinMain: displayStartupSequence() COMPLETED.");

        // --- Load Game Data ---
        if (uiManager.getDialogueWin()) {  // Check if window exists before printing
            uiManager.printText(uiManager.getDialogueWin(), 4, 1, "Loading game data...",
                                AppConfig::NORMAL_TEXT_PAIR_ID);
            wnoutrefresh(uiManager.getDialogueWin());
            uiManager.refreshScreen();
        }
        uiManager.sleep(100);

        emergency_bootstrap_log("WinMain: BEFORE dataManager.loadGameData().");
        if (dataManager.loadGameData()) {
            emergency_bootstrap_log("WinMain: dataManager.loadGameData() SUCCEEDED.");
            if (uiManager.getDialogueWin()) {
                uiManager.printText(uiManager.getDialogueWin(), 5, 1,
                                    "Game Data Loaded Successfully!",
                                    AppConfig::NORMAL_TEXT_PAIR_ID);
                wnoutrefresh(uiManager.getDialogueWin());
                uiManager.refreshScreen();
            }
        } else {
            emergency_bootstrap_log("WinMain: dataManager.loadGameData() FAILED.");
            if (uiManager.getDialogueWin()) {
                uiManager.printText(uiManager.getDialogueWin(), 5, 1,
                                    "ERROR: Failed to load game data! Check logs.",
                                    AppConfig::NORMAL_TEXT_PAIR_ID, A_BOLD);
                uiManager.printText(uiManager.getDialogueWin(), 7, 1,
                                    "Game cannot continue. Press Q to quit.",
                                    AppConfig::NORMAL_TEXT_PAIR_ID);
                wnoutrefresh(uiManager.getDialogueWin());
                uiManager.refreshScreen();
            }
            nodelay(stdscr, FALSE);
            char err_ch;
            while ((err_ch = uiManager.getCharInput()) != 'q' && err_ch != 'Q');
            nodelay(stdscr, TRUE);
            uiManager.shutdown();
            return 1;
        }
        emergency_bootstrap_log("WinMain: AFTER dataManager.loadGameData() block.");

        // --- Set Initial Game State & Start Game Loop ---
        gameState.currentNodeId = "prologue";
        gameState.gameShouldEnd = false;
        emergency_bootstrap_log("WinMain: Initial node set to: " + gameState.currentNodeId);

        if (uiManager.getChoicesWin()) {
            uiManager.printText(uiManager.getChoicesWin(), 1, 1, "Press Enter to begin story...",
                                AppConfig::NORMAL_TEXT_PAIR_ID);
            wnoutrefresh(uiManager.getChoicesWin());
            uiManager.refreshScreen();
        }

        nodelay(stdscr, FALSE);
        int start_ch;
        while ((start_ch = uiManager.getCharInput()) != '\n' && start_ch != '\r') {
            if (start_ch == 'q' || start_ch == 'Q') {
                gameState.gameShouldEnd = true;
                break;
            }
            uiManager.sleep(10);  // Prevent busy wait if getch has timeout
        }
        nodelay(stdscr, TRUE);

        if (!gameState.gameShouldEnd) {  // Only clear if not quitting
            if (uiManager.getDialogueWin()) {
                werase(uiManager.getDialogueWin());
                box(uiManager.getDialogueWin(), 0, 0);
                wnoutrefresh(uiManager.getDialogueWin());
            }
            if (uiManager.getChoicesWin()) {
                werase(uiManager.getChoicesWin());
                box(uiManager.getChoicesWin(), 0, 0);
                wnoutrefresh(uiManager.getChoicesWin());
            }
            // SubChoiceWindow legend is redrawn by displayScrollableStory/presentChoices as needed
            uiManager.refreshScreen();
        }

        int termH = 0, termW = 0;
        while (!gameState.gameShouldEnd) {
            uiManager.getTerminalSize(termH, termW);

            // StoryEngine processes the current node.
            // It calls UIManager methods which will handle their own wnoutrefresh and potentially
            // doupdate (like displayScrollableStory).
            if (!gameState.currentNodeId.empty()) {
                std::string nodeIdToProcess = gameState.currentNodeId;
                gameState.currentNodeId.clear();
                emergency_bootstrap_log("WinMain Loop: Processing node: " + nodeIdToProcess);
                storyEngine.executeNode(nodeIdToProcess);
                emergency_bootstrap_log(
                    "WinMain Loop: Finished processing node: " + nodeIdToProcess +
                    ". Next node (if any): " + gameState.currentNodeId);
            } else if (!gameState.gameShouldEnd) {
                emergency_bootstrap_log(
                    "WinMain Loop: No current node ID and game not set to end. Ending game.");
                if (uiManager.getDialogueWin()) {
                    uiManager.printText(uiManager.getDialogueWin(), 5, 5,
                                        "End of content or error. Press Q.",
                                        AppConfig::NORMAL_TEXT_PAIR_ID, A_BOLD);
                    wnoutrefresh(uiManager.getDialogueWin());
                }
                gameState.gameShouldEnd = true;
            }

            // After StoryEngine might have done its drawing and doupdates,
            // redraw persistent overlay elements for THIS frame.
            uiManager.printTerminalDimensionsStatus(termH -
                                                    1);  // To stdscr, includes wnoutrefresh(stdscr)

            if (uiManager.getDialogueWin()) {
                std::string timeStr = gameClock.getCurrentTimeString();
                int dialogueW, dialogueH_unused;
                getmaxyx(uiManager.getDialogueWin(), dialogueH_unused, dialogueW);
                // Redraw box as StoryEngine's displayScrollableStory might have erased it for its
                // content
                wattron(uiManager.getDialogueWin(), COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));
                box(uiManager.getDialogueWin(), 0, 0);
                wattroff(uiManager.getDialogueWin(), COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));
                // Print time on top border line
                mvwprintw(uiManager.getDialogueWin(), 0,
                          std::max(1, dialogueW - static_cast<int>(timeStr.length()) - 2), "%s",
                          timeStr.c_str());
                wnoutrefresh(uiManager.getDialogueWin());
            }
            // Ensure other static parts of UI are refreshed if StoryEngine's calls didn't include
            // them in its doupdate
            if (uiManager.getChoicesWin() && gameState.currentNodeId.empty() &&
                !gameState.gameShouldEnd) {
                // If game is about to show choices, presentChoices will handle choicesWin.
                // If game ended or is about to transition, this might be needed.
                // For now, let presentChoices manage choicesWin fully.
                touchwin(uiManager.getChoicesWin());
                wnoutrefresh(uiManager.getChoicesWin());
            }
            if (uiManager.getSubChoiceWin()) {
                touchwin(uiManager.getSubChoiceWin());
                wnoutrefresh(uiManager.getSubChoiceWin());
            }

            uiManager.refreshScreen();  // Final doupdate() for anything marked this frame

            int ch = uiManager.getCharInput();
            if (ch != ERR) {
                if (ch == 'q' || ch == 'Q') {
                    emergency_bootstrap_log(
                        "WinMain Loop: User pressed Q. Setting gameShouldEnd = true.");
                    gameState.gameShouldEnd = true;
                } else if (ch == KEY_RESIZE) {
                    emergency_bootstrap_log("WinMain Loop: KEY_RESIZE detected.");
                    uiManager.clearScreen();
                    if (uiManager.redrawMainLayout()) {
                        // UIManager.redrawMainLayout already handles wnoutrefreshing its windows
                        // and doupdate. Game state (current text, choices) needs to be redisplayed
                        // by StoryEngine. This is complex. Simplest for now: inform user, they
                        // might need to re-trigger current node. For now, we just redraw layout.
                        // Next loop iteration will re-process current node if ID is set.
                        if (uiManager
                                .getDialogueWin()) {  // Add a message to the newly redrawn window
                            uiManager.printText(uiManager.getDialogueWin(), 1, 1,
                                                "UI Resized. Content will refresh.",
                                                AppConfig::NORMAL_TEXT_PAIR_ID);
                            wnoutrefresh(uiManager.getDialogueWin());
                        }
                        // Legend will be redrawn by UIManager::presentChoices or if
                        // displayScrollableStory is adapted
                        uiManager.refreshScreen();  // Show the resize message
                    } else {
                        emergency_bootstrap_log(
                            "WinMain Loop: uiManager.redrawMainLayout() FAILED after resize.");
                    }
                }
                // 'P' for Journal and 'ESC' for Pause are removed for now
            }

            if (!gameState.gameShouldEnd) {
                uiManager.sleep(50);
            }
        }

        emergency_bootstrap_log("WinMain: Game loop exited. Shutting down UI.");
        uiManager.shutdown();

    } catch (const std::runtime_error &e) { /* ... as before, using emergency_bootstrap_log and
                                               potentially MessageBox/fprintf ... */
        emergency_bootstrap_log(std::string("WinMain CATCH std::runtime_error: ") + e.what());
        if (uiManager.getIsCursesInitialized() && !isendwin()) {
            uiManager.clearScreen();
            std::string errorMsg = "Runtime Error: ";
            errorMsg += e.what();
            int th, tw;
            uiManager.getTerminalSize(th, tw);
            mvprintw(th / 2, std::max(0, (tw - (int)errorMsg.length()) / 2), "%.*s", tw - 1,
                     errorMsg.c_str());
            mvprintw(th / 2 + 1, std::max(0, (tw - 20) / 2), "Press any key to exit.");
            refresh();
            nodelay(stdscr, FALSE);
            getch();
            uiManager.shutdown();
        } else {
            fprintf(stderr, "Runtime Error (pre-Curses): %s\n", e.what());
            MessageBoxA(NULL, (std::string("Runtime Error: ") + e.what()).c_str(), "Fatal Error",
                        MB_OK | MB_ICONERROR);
        }
        return 1;
    } catch (const std::exception &e) { /* ... as before ... */
        emergency_bootstrap_log(std::string("WinMain CATCH std::exception: ") + e.what());
        try {
            ThrowWC(CODE::GENERAL::UNKNOWN,
                    std::string("Generic std::exception in WinMain: ") + e.what(),
                    PATH_ORIGINAL::getPrimaryLogPath());
        } catch (const std::runtime_error &) { /* logging the log error failed */
        }
        if (uiManager.getIsCursesInitialized() && !isendwin()) {
            uiManager.clearScreen();
            std::string errorMsg = "Exception: ";
            errorMsg += e.what();
            int th, tw;
            uiManager.getTerminalSize(th, tw);
            mvprintw(th / 2, std::max(0, (tw - (int)errorMsg.length()) / 2), "%.*s", tw - 1,
                     errorMsg.c_str());
            mvprintw(th / 2 + 1, std::max(0, (tw - 20) / 2), "Press any key to exit.");
            refresh();
            nodelay(stdscr, FALSE);
            getch();
            uiManager.shutdown();
        } else {
            fprintf(stderr, "Exception (pre-Curses): %s\n", e.what());
            MessageBoxA(NULL, (std::string("Exception: ") + e.what()).c_str(), "Fatal Error",
                        MB_OK | MB_ICONERROR);
        }
        return 1;
    } catch (...) { /* ... as before ... */
        emergency_bootstrap_log("WinMain CATCH unknown exception (...).");
        try {
            ThrowWC(CODE::GENERAL::UNKNOWN, "Unknown exception caught in WinMain.",
                    PATH_ORIGINAL::getPrimaryLogPath());
        } catch (const std::runtime_error &) { /* logging the log error failed */
        }
        if (uiManager.getIsCursesInitialized() && !isendwin()) {
            uiManager.clearScreen();
            std::string errorMsg = CODE::getFormatCode(CODE::GENERAL::UNKNOWN) +
                                   "An Unknown Exception Occurred in WinMain!";
            int th, tw;
            uiManager.getTerminalSize(th, tw);
            mvprintw(th / 2, std::max(0, (tw - (int)errorMsg.length()) / 2), "%.*s", tw - 1,
                     errorMsg.c_str());
            mvprintw(th / 2 + 1, std::max(0, (tw - 20) / 2), "Press any key to exit.");
            refresh();
            nodelay(stdscr, FALSE);
            getch();
            uiManager.shutdown();
        } else {
            fprintf(stderr, "Unknown Exception (pre-Curses).\n");
            MessageBoxA(NULL, "An Unknown Exception Occurred.", "Fatal Error",
                        MB_OK | MB_ICONERROR);
        }
        return 1;
    }

    emergency_bootstrap_log("WinMain: Application EXIT NORMAL.");
    return 0;
}

// Definition for displayStartupSequence
// (Ensure it uses uiManager.printText(stdscr, ...) for non-flicker/fade messages)
void displayStartupSequence() {
    emergency_bootstrap_log("displayStartupSequence: START.");
    int termH = 0, termW = 0;
    uiManager.getTerminalSize(termH, termW);
    if ((termH == 0 || termW == 0) && uiManager.getIsCursesInitialized()) {
        getmaxyx(stdscr, termH, termW);
    }
    if (termH == 0) termH = 24;
    if (termW == 0) termW = 80;

    int centerX = termW / 2;
    int centerY = termH / 2;
    std::string msg;
    int inputChar = ERR;

    auto waitForInput = [&]() {
        inputChar = ERR;
        nodelay(stdscr, FALSE);
        while (inputChar != 'x' && inputChar != 'X' && inputChar != '\n' &&
               inputChar != '\r') {  // Removed Q from here, global Q will handle
            inputChar = uiManager.getCharInput();
            if (inputChar == 'q' || inputChar == 'Q') {  // Allow Q to exit startup sequence early
                emergency_bootstrap_log(
                    "displayStartupSequence: User pressed Q to quit during startup.");
                uiManager.shutdown();
                exit(0);  // Or throw a special exception to signal graceful exit
            }
            uiManager.sleep(10);
        }
        nodelay(stdscr, TRUE);
    };

    auto printAndWait = [&](const std::string &mainMsg, const std::string &promptMsg,
                            bool flicker) {
        uiManager.clearScreen();
        int mainMsgX = std::max(0, centerX - static_cast<int>(mainMsg.length() / 2));
        int promptMsgX = std::max(0, centerX - static_cast<int>(promptMsg.length() / 2));

        if (flicker) {
            uiManager.showTextWithFlickerFade(stdscr, mainMsg, centerY - 1, mainMsgX);
        } else {
            uiManager.printText(stdscr, centerY - 1, mainMsgX, mainMsg,
                                AppConfig::NORMAL_TEXT_PAIR_ID, A_BOLD);
        }
        uiManager.showTextWithSimpleFade(stdscr, promptMsg, centerY + 1, promptMsgX, true, 300);
        // showText... methods call refresh internally, so uiManager.refreshScreen() not strictly
        // needed here.
        waitForInput();
    };

    printAndWait("Play in fullscreen for a better experience.", "Press X or Enter to continue...",
                 true);
    printAndWait("A Game By: Qasim Abdul Qadeer & Umer Iftikhar", "Press X or Enter to continue...",
                 true);

    uiManager.clearScreen();
    msg = "Initializing Systems...";
    int initMsgX = std::max(0, centerX - static_cast<int>(msg.length() / 2));
    uiManager.showTextWithFlickerFade(stdscr, msg, centerY - 2, initMsgX);
    msg = "Please do not close the application.";
    int noCloseMsgX = std::max(0, centerX - static_cast<int>(msg.length() / 2));
    uiManager.printText(stdscr, centerY, noCloseMsgX, msg, AppConfig::NORMAL_TEXT_PAIR_ID, A_BOLD);
    uiManager.refreshScreen();
    uiManager.sleep(1500);

    printAndWait("Systems Initialized.", "Press X or Enter to continue...", false);

    printAndWait("Loading Interface...", "Press X or Enter to display UI...", true);

    uiManager.clearScreen();

    uiManager.printMenu();

    uiManager.sleep(100);

    printAndWait("New Game", "Press X or Enter to start . . .", true);

    uiManager.clearScreen();
    if (!uiManager.redrawMainLayout()) {
        emergency_bootstrap_log("displayStartupSequence: redrawMainLayout FAILED.");
        uiManager.printText(stdscr, 0, 0, "FATAL: UI Layout failed. Check logs.",
                            AppConfig::NORMAL_TEXT_PAIR_ID, A_BOLD | A_BLINK);
        uiManager.refreshScreen();
        uiManager.sleep(5000);
        exit(1);
    }
    std::vector<WINDOW *> mainWindows;
    if (uiManager.getDialogueWin()) mainWindows.push_back(uiManager.getDialogueWin());
    if (uiManager.getChoicesWin()) mainWindows.push_back(uiManager.getChoicesWin());
    if (uiManager.getSubChoiceWin()) mainWindows.push_back(uiManager.getSubChoiceWin());
    uiManager.fadeMultipleWindowBoxes(mainWindows, true, 750);

    if (uiManager.getDialogueWin()) {
        uiManager.printStaggeredText(uiManager.getDialogueWin(), 1, 1,
                                     "Welcome to Neural Noir.\nThis is the Dialogue Window.\nStory "
                                     "and conversations will appear here.",
                                     true);  // Stagger visible
    }
    if (uiManager.getChoicesWin()) {
        uiManager.printStaggeredText(uiManager.getChoicesWin(), 1, 1,
                                     "Choices will be listed here.", true);  // Stagger visible
    }
    if (uiManager.getSubChoiceWin()) {
        uiManager.printStaggeredText(uiManager.getSubChoiceWin(), 1, 1,
                                     "Legends:\nEnter:Load Next Chunk\nQ:Quit",
                                     true);  // Stagger visible
    }
    emergency_bootstrap_log("displayStartupSequence: END.");
}