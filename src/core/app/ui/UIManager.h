// =================================================================================
// File: UIManager.h
// Description: Manages Curses initialization, windows, and text rendering.
//              Uses the "Original" error handling system.
// =================================================================================
#pragma once

#include "AppConfig.h"  // Still needed for UI constants
#include "FChar.h"      // For text effects (assuming PChar.h is included by FChar.h)
#include "StoryNode.h"

// No direct include of ErrorCodes_Original.h here.
// ErrorHandler_Original.h will bring in CODE:: and the macros.
// #include "ErrorHandler_Original.h" // Only include if macros are USED in this header, generally
// not.

extern "C" {
#include <curses.h>
}
#include <memory>
#include <optional>
#include <string>
#include <vector>

// Forward declaration for text formatting state (defined at bottom of this header)
struct TextFormatState;

class UIManager {
   public:
    UIManager();
    ~UIManager();

    bool initialize();  // Initializes Curses and colors
    void shutdown();    // Cleans up Curses

    void clearScreen();
    void refreshScreen();
    void refreshWindow(WINDOW *win);
    void touchWindow(WINDOW *win);

    WINDOW *createManagedWindow(int height_perc, int width_perc, int start_y_perc, int start_x_perc,
                                char type_char, WINDOW *parent_win = nullptr, bool with_box = true);
    WINDOW *createDialogueWindow();
    WINDOW *createChoicesWindow();
    WINDOW *createSubChoiceWindow(WINDOW *parentChoicesWin);

    void destroyWindow(WINDOW *&win);

    void fadeWindowBoxIn(WINDOW *win, int duration_ms = 500);
    void fadeWindowBoxOut(WINDOW *win, int duration_ms = 500);
    void fadeMultipleWindowBoxes(const std::vector<WINDOW *> &windows, bool fadeIn,
                                 int duration_ms_total = 750);

    bool redrawMainLayout();
    WINDOW *getDialogueWin() const;
    WINDOW *getChoicesWin() const;
    WINDOW *getSubChoiceWin() const;

    void printText(WINDOW *win, int y, int x, const std::string &text,
                   std::optional<short> colorPair = std::nullopt, int attributes = 0);
    void printStaggeredText(WINDOW *win, int y, int x, const std::string &text,
                            bool parseMarkup = true);

    // void printStaggeredText(WINDOW *win, int y, int x, const std::string &text, bool parseMarkup
    // = true, bool doCharByCharRefresh = true);

    void showTextWithFlickerFade(WINDOW *targetWin, const std::string &text, int y, int x);
    void showTextWithSimpleFade(WINDOW *targetWin, const std::string &text, int y, int x,
                                bool fadeIn, int duration_ms = 750);

    void printMenu();

    // Displays a list of story elements in a scrollable manner in the target window.
    // Waits for 'Enter' to proceed after player is done scrolling/reading.
    // Returns true if player proceeded, false if they quit/escaped during display (optional
    // feature).
    bool displayScrollableStory(WINDOW *targetWin, const std::vector<StoryElement> &elements);
    int presentChoices(WINDOW *targetWin, const std::vector<std::string> &choices);
    void displayPlayerJournal(const std::vector<JournalEntry> &entries);

    int getCharInput();
    void sleep(int milliseconds);
    void getTerminalSize(int &height, int &width);
    void printTerminalDimensionsStatus(int y_pos_on_stdscr);
    int printFormattedText(WINDOW *win, int y, int x, const std::string &markedUpText);
    bool getIsCursesInitialized() const;

   private:
    bool isCursesInitialized;  // Renamed from your original for consistency
    WINDOW *winDialogue;
    WINDOW *winChoices;
    WINDOW *winSubChoice;

    WINDOW *dialoguePad_medlem;            // Pad for scrollable dialogue text
    int dialoguePadLines_medlem;           // Total lines currently in the dialogue pad
    int dialoguePadCurrentTopLine_medlem;  // Current top visible line of the pad

    void applyCursesFormat(WINDOW *win, TextFormatState &state);
    void resetCursesFormat(WINDOW *win, TextFormatState &state);
    void initializeUIManagerColors();  // Renamed from initializeColors for clarity
};

// Definition for TextFormatState
struct TextFormatState {
    bool bold = false;
    bool italic = false;
    short currentPairId = 0;
};