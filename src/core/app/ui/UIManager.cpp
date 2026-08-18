// =================================================================================
// File: UIManager.cpp
// Description: Implementation for UIManager.
// =================================================================================
#include "UIManager.h"

#include <algorithm>
#include <chrono>
#include <iostream>  // For fprintf if Curses init fails catastrophically
#include <thread>

#include "AppConfig.h"              // For UI constants
#include "DebugUtils.h"             // For emergency_bootstrap_log
#include "ErrorHandler_Original.h"  // For ThrowWC/S macros AND CODE:: enums
#include "Path_Original.h"          // For PATH_ORIGINAL::getPrimaryLogPath()
#include "RandomUtils.h"  // For random delays (assuming this is our refactored RandomUtils)

namespace {
std::vector<std::string> formatElementsForPad(const std::vector<StoryElement> &elements,
                                              int padWidth) {
    emergency_bootstrap_log(
        "formatElementsForPad: ENTER. Input elements count: " + std::to_string(elements.size()) +
        ", PadWidth: " + std::to_string(padWidth));
    std::vector<std::string> lines;

    if (padWidth <= 0) {
        emergency_bootstrap_log("formatElementsForPad: ERROR - Invalid padWidth: " +
                                std::to_string(padWidth) + ". Returning empty lines.");
        return lines;
    }
    if (elements.empty()) {
        emergency_bootstrap_log(
            "formatElementsForPad: Input elements vector is empty. Returning empty lines.");
        return lines;
    }

    for (size_t i = 0; i < elements.size(); ++i) {  // Changed to size_t for index
        const auto &el = elements[i];
        emergency_bootstrap_log(
            "formatElementsForPad: Processing element Idx=" + std::to_string(i) + ", Type: [" +
            el.type + "], Text (raw): [" + el.text.substr(0, 30) + "..." + "]");

        std::string linePrefix;
        if (el.type == "dialogue" && el.character.has_value()) {
            linePrefix = "**" + el.character.value() + ":** ";
        } else if (el.type == "sfx") {
            linePrefix = "***";
        }

        std::string textToFormat = linePrefix + el.text;
        if (el.type == "sfx") {
            textToFormat += "***";
        }
        emergency_bootstrap_log("formatElementsForPad: Element " + std::to_string(i) +
                                " - Full textToFormat (pre-wrap): [" + textToFormat.substr(0, 70) +
                                "..." + "]");

        std::stringstream textStream(textToFormat);  // Requires <sstream>
        std::string segment;
        bool firstSegmentOfElement = true;
        while (std::getline(textStream, segment, '\n')) {
            if (!firstSegmentOfElement && segment.empty() && textStream.eof()) {
                lines.push_back("");
                emergency_bootstrap_log(
                    "formatElementsForPad: Added Empty Line (from trailing newline in segment for "
                    "element " +
                    std::to_string(i) + ")");
                break;
            }
            emergency_bootstrap_log("formatElementsForPad:  Segment for wrapping (element " +
                                    std::to_string(i) + "): [" + segment.substr(0, 60) + "..." +
                                    "]");
            firstSegmentOfElement = false;

            std::string currentLineSegment;
            std::stringstream wordStream(segment);
            std::string word;

            while (wordStream >> word) {  // Reads word by word (space delimited)
                emergency_bootstrap_log("formatElementsForPad:   Word (element " +
                                        std::to_string(i) + "): [" + word + "]");
                // Word wrapping logic
                if (currentLineSegment.length() + word.length() +
                            (currentLineSegment.empty() ? 0 : 1) >
                        static_cast<size_t>(padWidth) &&
                    !currentLineSegment.empty()) {
                    lines.push_back(currentLineSegment);
                    emergency_bootstrap_log(
                        "formatElementsForPad:    Added Line (wrap for element " +
                        std::to_string(i) + "): [" + currentLineSegment.substr(0, 50) + "]");
                    currentLineSegment = word;  // Start new line with current word
                } else {
                    if (!currentLineSegment.empty()) {
                        currentLineSegment += " ";
                    }
                    currentLineSegment += word;
                }
                emergency_bootstrap_log("formatElementsForPad:    currentLineSegment (element " +
                                        std::to_string(i) + ") now: [" +
                                        currentLineSegment.substr(0, 50) + "]");
            }
            // Add any remaining part of currentLineSegment after all words in the segment are
            // processed
            if (!currentLineSegment.empty()) {
                lines.push_back(currentLineSegment);
                emergency_bootstrap_log(
                    "formatElementsForPad:    Added Line (end of segment for element " +
                    std::to_string(i) + "): [" + currentLineSegment.substr(0, 50) + "]");
            } else if (segment.empty() && !lines.empty() && !textStream.eof()) {
                lines.push_back("");
                emergency_bootstrap_log(
                    "formatElementsForPad:    Added Empty Line (from empty segment " +
                    std::to_string(i) + ")");
            }
        }
    }
    emergency_bootstrap_log("formatElementsForPad: EXIT. Output lines count: " +
                            std::to_string(lines.size()));
    if (!lines.empty()) {
        emergency_bootstrap_log("formatElementsForPad: First output line (sample): " +
                                lines[0].substr(0, 50));
    } else if (!elements.empty()) {
        emergency_bootstrap_log("formatElementsForPad: WARNING - Produced 0 lines from " +
                                std::to_string(elements.size()) + " valid input elements.");
    }
    return lines;
}
}  // namespace

// --- Initialization & Cleanup ---
UIManager::UIManager()
    : isCursesInitialized(false),
      winDialogue(nullptr),
      winChoices(nullptr),
      winSubChoice(nullptr),
      dialoguePad_medlem(nullptr),
      dialoguePadLines_medlem(0),
      dialoguePadCurrentTopLine_medlem(0) {}

UIManager::~UIManager() { shutdown(); }

// Renamed for clarity
void UIManager::initializeUIManagerColors() {
    if (start_color() != OK) {
        emergency_bootstrap_log("UIManager: start_color() FAILED.");
        // Cannot use Curses to display this. fprintf or emergency log is fallback.
        fprintf(stderr, "Error: Failed to initialize colors.\n");
        // This is a critical failure for UIManager.
        // The initialize() method should probably return false or throw.
        // For now, just log and let initialize() handle the state.
        return;
    }
    emergency_bootstrap_log("UIManager: start_color() OK.");

    // --- Define all your color pairs using AppConfig constants ---
    // Normal Text
    init_color(AppConfig::NORMAL_TEXT_COLOR_ID, 850, 850, 850);
    init_pair(AppConfig::NORMAL_TEXT_PAIR_ID, AppConfig::NORMAL_TEXT_COLOR_ID, COLOR_BLACK);

    // Bold Text
    init_color(AppConfig::BOLD_TEXT_COLOR_ID, 1000, 1000, 1000);
    init_pair(AppConfig::BOLD_TEXT_PAIR_ID, AppConfig::BOLD_TEXT_COLOR_ID, COLOR_BLACK);

    // Italic Text
    init_color(AppConfig::ITALIC_TEXT_COLOR_ID, 650, 650, 650);
    init_pair(AppConfig::ITALIC_TEXT_PAIR_ID, AppConfig::ITALIC_TEXT_COLOR_ID, COLOR_BLACK);

    // Bold + Italic Text
    init_color(AppConfig::BOLD_ITALIC_TEXT_COLOR_ID, 1000, 1000, 1000);
    init_pair(AppConfig::BOLD_ITALIC_TEXT_PAIR_ID, AppConfig::BOLD_ITALIC_TEXT_COLOR_ID,
              COLOR_BLACK);

    // Final white for FChar effects
    init_color(AppConfig::FINAL_WHITE_COLOR_ID, AppConfig::TEXT_EFFECT_MAX_BRIGHTNESS,
               AppConfig::TEXT_EFFECT_MAX_BRIGHTNESS, AppConfig::TEXT_EFFECT_MAX_BRIGHTNESS);
    init_pair(AppConfig::FINAL_WHITE_PAIR_ID, AppConfig::FINAL_WHITE_COLOR_ID, COLOR_BLACK);

    // General fade IO color/pair
    init_color(AppConfig::FADE_IO_COLOR_ID, 0, 0, 0);
    init_pair(AppConfig::FADE_IO_PAIR_ID, AppConfig::FADE_IO_COLOR_ID, COLOR_BLACK);

    // Window border color/pair
    init_color(AppConfig::WINDOW_BORDER_COLOR_ID, 1000, 1000, 1000);
    init_pair(AppConfig::WINDOW_BORDER_PAIR_ID, AppConfig::WINDOW_BORDER_COLOR_ID, COLOR_BLACK);

    // Window fade box color/pair
    init_color(AppConfig::WINDOW_FADE_COLOR_ID, 1000, 1000, 1000);
    init_pair(AppConfig::WINDOW_FADE_PAIR_ID, AppConfig::WINDOW_FADE_COLOR_ID, COLOR_BLACK);

    // Status bar pair
    init_pair(AppConfig::STATUS_BAR_PAIR_ID, COLOR_BLACK,
              COLOR_WHITE);  // Example: Black text on white bg

    emergency_bootstrap_log("UIManager: Custom color pairs initialized.");
}

bool UIManager::initialize() {
    if (isCursesInitialized) return true;

    emergency_bootstrap_log("UIManager::initialize CALLED.");

    if (initscr() == nullptr) {
        emergency_bootstrap_log("UIManager: initscr() FAILED.");
        fprintf(stderr, "FATAL: initscr() failed.\n");  // Fallback, Curses not up
        return false;
    }
    emergency_bootstrap_log("UIManager: initscr() OK.");

    if (has_colors() == FALSE) {
        emergency_bootstrap_log("UIManager: has_colors() returned FALSE.");
        endwin();
        fprintf(stderr, "FATAL: Terminal does not support colors.\n");
        return false;
    }
    emergency_bootstrap_log("UIManager: has_colors() OK.");

    initializeUIManagerColors();  // Initialize our color pairs

    noecho();
    cbreak();
    curs_set(0);
    keypad(stdscr, TRUE);
    nodelay(stdscr, TRUE);

    isCursesInitialized = true;
    emergency_bootstrap_log("UIManager::initialize SUCCEEDED.");
    // Use ThrowS from your system to log success if desired
    ThrowS(CODE::GENERAL::SUCCESS, PATH_ORIGINAL::getPrimaryLogPath());
    return true;
}

void UIManager::shutdown() {
    if (isCursesInitialized) {
        emergency_bootstrap_log("UIManager::shutdown CALLED.");
        destroyWindow(winSubChoice);
        destroyWindow(winChoices);
        destroyWindow(winDialogue);
        destroyWindow(dialoguePad_medlem);

        if (!isendwin()) {
            endwin();
        }
        isCursesInitialized = false;
        emergency_bootstrap_log("UIManager::shutdown COMPLETED.");
    }
}

// --- Basic Screen Operations ---
void UIManager::clearScreen() {
    if (!isCursesInitialized) return;
    werase(stdscr);
    // wnoutrefresh(stdscr); // Batching decision
}

void UIManager::refreshScreen() {
    if (!isCursesInitialized) return;
    // If stdscr was changed directly, it needs wnoutrefresh(stdscr)
    // If only subwindows changed and they used wnoutrefresh, doupdate is enough.
    // For safety, always mark stdscr if it could have changed.
    wnoutrefresh(stdscr);
    doupdate();
}

void UIManager::refreshWindow(WINDOW *win) {
    if (!isCursesInitialized || !win) return;
    wnoutrefresh(win);
    doupdate();
}
void UIManager::touchWindow(WINDOW *win) {
    if (!isCursesInitialized || !win) return;
    touchwin(win);
}

// --- Window Management ---
WINDOW *UIManager::createManagedWindow(int height_perc, int width_perc, int start_y_perc,
                                       int start_x_perc, char type_char, WINDOW *parent_win,
                                       bool with_box) {
    if (!isCursesInitialized) return nullptr;

    int termY = 0, termX = 0;
    int h_abs = 0, w_abs = 0, y_abs = 0, x_abs = 0;

    if (parent_win) {
        getmaxyx(parent_win, termY, termX);
        h_abs = (termY * height_perc) / 100;
        w_abs = (termX * width_perc) / 100;
        y_abs = (termY * start_y_perc) / 100;
        x_abs = (termX * start_x_perc) / 100;
    } else {
        getmaxyx(stdscr, termY, termX);
        int pad_overall = 3;
        int w_reduc_val = 2;  // Renamed to avoid conflict with a potential member `w_reduc`
        int padY_eff = pad_overall - 2;
        int padX_eff = pad_overall;  // Simplified: start_x_perc will handle actual x offset

        if (type_char == 'D') {
            h_abs = (termY * height_perc) / 100 - padY_eff;
            w_abs =
                (termX * width_perc) / 100 - padX_eff * 2;  // Apply padX to both sides conceptually
            y_abs = padY_eff;
            x_abs = padX_eff;
        } else if (type_char == 'C') {
            h_abs = (termY * height_perc) / 100 - padY_eff;
            w_abs = (termX * width_perc) / 100 - padX_eff * 2;
            y_abs = termY - h_abs - padY_eff;
            x_abs = padX_eff;
        } else {
            h_abs = (termY * height_perc) / 100;
            w_abs = (termX * width_perc) / 100;
            y_abs = (termY * start_y_perc) / 100;  // Direct percentage for y
            x_abs = (termX * start_x_perc) / 100;  // Direct percentage for x
        }
    }

    // Boundary and minimum size checks
    h_abs = std::max(1, h_abs);
    w_abs = std::max(1, w_abs);

    if (parent_win) {
        y_abs = std::max(0, y_abs);
        x_abs = std::max(0, x_abs);
        if (y_abs + h_abs > termY) h_abs = termY - y_abs;
        if (x_abs + w_abs > termX) w_abs = termX - x_abs;
    } else {                                                  // For newwin, relative to stdscr
        y_abs = std::max(0, std::min(y_abs, termY - h_abs));  // Ensure window fits
        x_abs = std::max(0, std::min(x_abs, termX - w_abs));
        if (y_abs + h_abs > termY) h_abs = termY - y_abs;
        if (x_abs + w_abs > termX) w_abs = termX - x_abs;
    }
    h_abs = std::max(1, h_abs);  // Recalculate minimums after adjustment
    w_abs = std::max(1, w_abs);

    WINDOW *new_win = nullptr;
    if (parent_win) {
        new_win = derwin(parent_win, h_abs, w_abs, y_abs, x_abs);
    } else {
        new_win = newwin(h_abs, w_abs, y_abs, x_abs);
    }

    if (!new_win) {
        // Use your original CODE::CURSES enum if you add it to ErrorCodes_Original.h
        // For now, using CODE::FILE::CREATION_FAILED as a placeholder for "resource creation
        // failed"
        ThrowWC(CODE::FILE::CREATION_FAILED,  // Or a new CODE::CURSES::WINDOW_CREATION_FAILED
                parent_win ? "derwin failed" : "newwin failed", PATH_ORIGINAL::getPrimaryLogPath());
        return nullptr;
    }

    if (with_box) {
        wattron(new_win, COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));
        box(new_win, 0, 0);
        wattroff(new_win, COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));
    }
    ThrowS(CODE::GENERAL::SUCCESS, PATH_ORIGINAL::getPrimaryLogPath());
    return new_win;
}

WINDOW *UIManager::createDialogueWindow() {
    return createManagedWindow(70, 100, 0, 0, 'D', nullptr,
                               true);  // Example: 96% width to leave small margin
}
WINDOW *UIManager::createChoicesWindow() {
    return createManagedWindow(30, 100, 0, 0, 'C', nullptr, true);  // Example: 26% height
}
WINDOW *UIManager::createSubChoiceWindow(WINDOW *parentChoicesWin) {
    if (!parentChoicesWin) return nullptr;
    return createManagedWindow(100, 30, 0, 72, 'S', parentChoicesWin,
                               true);  // 70% from left of parent
}

// ... (destroyWindow, fadeWindowBoxIn/Out, fadeMultipleWindowBoxes, redrawMainLayout, getters for
// windows as before) ... Make sure they use AppConfig for colors/pairs, and ThrowWC/S if they
// report errors. The fade functions should use std::this_thread::sleep_for.

// For example, redrawMainLayout:
bool UIManager::redrawMainLayout() {
    if (!isCursesInitialized) return false;

    clearScreen();
    wnoutrefresh(stdscr);

    destroyWindow(winSubChoice);
    destroyWindow(winChoices);
    destroyWindow(winDialogue);

    winDialogue = createDialogueWindow();
    winChoices = createChoicesWindow();
    if (winChoices) {
        winSubChoice = createSubChoiceWindow(winChoices);
    }

    bool success = true;
    std::string errorContext;
    if (!winDialogue) {
        errorContext += "DialogueWin fail. ";
        success = false;
    }
    if (!winChoices) {
        errorContext += "ChoicesWin fail. ";
        success = false;
    }
    if (!winSubChoice && winChoices) {
        errorContext += "SubChoiceWin fail. ";
        success = false;
    }  // Only an error if parent existed

    if (success) {
        if (winDialogue) wnoutrefresh(winDialogue);
        if (winChoices) wnoutrefresh(winChoices);
        if (winSubChoice) wnoutrefresh(winSubChoice);
        ThrowS(CODE::GENERAL::SUCCESS, PATH_ORIGINAL::getPrimaryLogPath());
    } else {
        // Use emergency_bootstrap_log if ThrowWC itself is problematic here,
        // but usually, UIManager is up enough for ThrowWC to use the main logger.
        ThrowWC(CODE::FILE::CREATION_FAILED, "redrawMainLayout: " + errorContext,
                PATH_ORIGINAL::getPrimaryLogPath());
        // Fallback Curses message if logging fails or for immediate visibility
        mvprintw(0, 0, "Error: Window redraw failed. Check logs.");
    }
    doupdate();
    return success;
}

// ... (getters for windows: getDialogueWin, getChoicesWin, getSubChoiceWin as before) ...
WINDOW *UIManager::getDialogueWin() const { return winDialogue; }
WINDOW *UIManager::getChoicesWin() const { return winChoices; }
WINDOW *UIManager::getSubChoiceWin() const { return winSubChoice; }

// ... (printText, applyCursesFormat, resetCursesFormat, printStaggeredText, printFormattedText as
// before, using AppConfig colors) ... Ensure they use std::this_thread::sleep_for for delays.

// ... (showTextWithFlickerFade, showTextWithSimpleFade as before, using FChar and AppConfig) ...
// Ensure they use std::this_thread::sleep_for.

// --- User Input & Utilities ---
int UIManager::getCharInput() { /* ... as before ... */
    if (!isCursesInitialized) return ERR;
    return getch();
}
void UIManager::sleep(int milliseconds) { /* ... as before ... */
    std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
}
void UIManager::getTerminalSize(int &height, int &width) { /* ... as before ... */
    if (!isCursesInitialized) {
        height = 0;
        width = 0;
        return;
    }
    getmaxyx(stdscr, height, width);
}

void UIManager::printTerminalDimensionsStatus(int y_pos_on_stdscr) {
    if (!isCursesInitialized) return;
    int termY, termX;
    getmaxyx(stdscr, termY, termX);
    if (y_pos_on_stdscr < 0 || y_pos_on_stdscr >= termY) {
        y_pos_on_stdscr = termY - 1;
    }
    attron(COLOR_PAIR(AppConfig::STATUS_BAR_PAIR_ID) | A_BOLD);  // Use status bar pair
    mvwhline(stdscr, y_pos_on_stdscr, 0, ' ', termX);
    mvwprintw(stdscr, y_pos_on_stdscr, 0, " Term: Y=%d, X=%d | Q:Quit ", termY, termX);
    attroff(COLOR_PAIR(AppConfig::STATUS_BAR_PAIR_ID) | A_BOLD);
    wnoutrefresh(stdscr);  // Mark stdscr for update
}

bool UIManager::getIsCursesInitialized() const { return isCursesInitialized; }

void UIManager::printText(WINDOW *win, int y, int x, const std::string &text,
                          std::optional<short> colorPair, int attributes) {
    if (!isCursesInitialized || !win) return;
    if (colorPair.has_value()) {
        wattron(win, COLOR_PAIR(colorPair.value()));
    }
    if (attributes != 0) {
        wattron(win, attributes);
    }
    mvwprintw(win, y, x, "%s", text.c_str());
    if (attributes != 0) {
        wattroff(win, attributes);
    }
    if (colorPair.has_value()) {
        wattroff(win, COLOR_PAIR(colorPair.value()));
    }
}

void UIManager::applyCursesFormat(WINDOW *win, TextFormatState &state) {
    if (state.currentPairId != 0) {
        wattroff(win, COLOR_PAIR(state.currentPairId));
    }
    wattroff(win, A_BOLD);

    if (state.bold && state.italic) {
        wattron(win, COLOR_PAIR(AppConfig::BOLD_ITALIC_TEXT_PAIR_ID) | A_BOLD);
        state.currentPairId = AppConfig::BOLD_ITALIC_TEXT_PAIR_ID;
    } else if (state.bold) {
        wattron(win, COLOR_PAIR(AppConfig::BOLD_TEXT_PAIR_ID) | A_BOLD);
        state.currentPairId = AppConfig::BOLD_TEXT_PAIR_ID;
    } else if (state.italic) {
        wattron(win, COLOR_PAIR(AppConfig::ITALIC_TEXT_PAIR_ID));
        state.currentPairId = AppConfig::ITALIC_TEXT_PAIR_ID;
    } else {
        wattron(win, COLOR_PAIR(AppConfig::NORMAL_TEXT_PAIR_ID));
        state.currentPairId = AppConfig::NORMAL_TEXT_PAIR_ID;
    }
}
void UIManager::resetCursesFormat(WINDOW *win, TextFormatState &state) {
    if (state.currentPairId != 0 && state.currentPairId != AppConfig::NORMAL_TEXT_PAIR_ID) {
        wattroff(win, COLOR_PAIR(state.currentPairId));
    }
    if (state.bold) {
        wattroff(win, A_BOLD);
    }
    state.bold = false;
    state.italic = false;
    state.currentPairId = 0;
    wattron(win, COLOR_PAIR(AppConfig::NORMAL_TEXT_PAIR_ID));
}

void UIManager::printStaggeredText(WINDOW *win, int y, int x, const std::string &text,
                                   bool parseMarkup) {
    // ... (Full implementation from our working version, using apply/resetCursesFormat, AppConfig
    // for delays, RandomUtils) ... This is the version from "You found it!" message, ensure it's
    // correct.
    if (!isCursesInitialized || !win) return;
    TextFormatState currentFormatState;
    int currentY = y;
    int currentX = x;
    int maxX, maxY;
    getmaxyx(win, maxY, maxX);
    applyCursesFormat(win, currentFormatState);  // Initial: set to normal

    for (size_t i = 0; i < text.length(); ++i) {
        if (currentX >= maxX - 1 && text[i] != '\n') {
            currentY++;
            currentX = 1;
            if (currentY >= maxY - 1) break;
        }
        if (currentY >= maxY - 1) {
            break;
        }

        bool styleChangedByToken = false;
        if (parseMarkup) { /* ... your triple, double, single star logic ... */
            if (i + 2 < text.length() && text[i] == '*' && text[i + 1] == '*' &&
                text[i + 2] == '*') {
                currentFormatState.bold = !currentFormatState.bold;
                currentFormatState.italic = !currentFormatState.italic;
                styleChangedByToken = true;
                i += 2;
            } else if (i + 1 < text.length() && text[i] == '*' && text[i + 1] == '*') {
                currentFormatState.bold = !currentFormatState.bold;
                styleChangedByToken = true;
                i += 1;
            } else if (text[i] == '*') {
                currentFormatState.italic = !currentFormatState.italic;
                styleChangedByToken = true;
            }
            if (styleChangedByToken) {
                applyCursesFormat(win, currentFormatState);
                continue;
            }
        }
        if (text[i] == '\n') {
            currentY++;
            currentX = 1;
            if (currentY >= maxY - 1) break;
            continue;
        }

        int delayMs = AppConfig::STAGGER_NORMAL_INTERVAL_MS +
                      RandomUtils::getRandomInt(AppConfig::STAGGER_RAND_DELAY_MIN_MS,
                                                AppConfig::STAGGER_RAND_DELAY_MAX_MS);
        if (i + 4 < text.length() && text[i] == '.' && text[i + 1] == ' ' && text[i + 2] == '.' &&
            text[i + 3] == ' ' && text[i + 4] == '.') {
            for (int k = 0; k < 3; ++k) {
                if (currentX >= maxX - 1) {
                    currentY++;
                    currentX = 1;
                    if (currentY >= maxY - 1) goto end_staggered_loop_ui;
                }
                mvwaddch(win, currentY, currentX++, '.');
                wrefresh(win);
                sleep(AppConfig::STAGGER_PUNCTUATION_DELAY_MS);
                if (k < 2) {
                    if (currentX >= maxX - 1) {
                        currentY++;
                        currentX = 1;
                        if (currentY >= maxY - 1) goto end_staggered_loop_ui;
                    }
                    mvwaddch(win, currentY, currentX++, ' ');
                    wrefresh(win);
                }
            }
            if (currentY >= maxY - 1 && i + 4 < text.length()) goto end_staggered_loop_ui;
            sleep(AppConfig::STAGGER_ELLIPSIS_PAUSE_MS);
            i += 4;
        } else if (text[i] == '.' || text[i] == '?' || text[i] == '!') {
            mvwaddch(win, currentY, currentX++, text[i]);
            wrefresh(win);
            sleep(AppConfig::STAGGER_PUNCTUATION_DELAY_MS);
        } else {
            mvwaddch(win, currentY, currentX++, text[i]);
            wrefresh(win);
            sleep(delayMs);
        }
    }
end_staggered_loop_ui:;
    resetCursesFormat(win, currentFormatState);
    wrefresh(win);
}

// void UIManager::printStaggeredText(WINDOW* win, int y, int x, const std::string& text,
//                                    bool parseMarkup, bool doCharByCharRefresh) { // Added param
//     if (!isCursesInitialized || !win) return;
//
//     TextFormatState currentFormatState;
//     int currentY = y;
//     int currentX = x;
//     int maxX, maxY;
//     getmaxyx(win, maxY, maxX);
//
//     applyCursesFormat(win, currentFormatState);
//
//     for (size_t i = 0; i < text.length(); ++i) {
//         if (currentX >= maxX -1 && text[i] != '\n') { /* wrap logic: currentY++; currentX = 1; */
//         if (currentY >= maxY-1) break;} if (currentY >= maxY -1 ) { break; }
//
//         bool styleChangedByToken = false;
//         if (parseMarkup) { /* ... your markup parsing that sets currentFormatState and i ... */
//              if (i + 2 < text.length() && text[i] == '*' && text[i+1] == '*' && text[i+2] == '*')
//              {
//                  currentFormatState.bold = !currentFormatState.bold; currentFormatState.italic =
//                  !currentFormatState.italic; styleChangedByToken = true; i += 2;
//              } else if (i + 1 < text.length() && text[i] == '*' && text[i+1] == '*') {
//                  currentFormatState.bold = !currentFormatState.bold; styleChangedByToken = true;
//                  i += 1;
//              } else if (text[i] == '*') {
//                  currentFormatState.italic = !currentFormatState.italic; styleChangedByToken =
//                  true;
//              }
//              if (styleChangedByToken) { applyCursesFormat(win, currentFormatState); continue; }
//         }
//         if (text[i] == '\n') { currentY++; currentX = 1; if (currentY >= maxY - 1) break;
//         continue; }
//
//         // applyCursesFormat(win, currentFormatState); // Already applied if style changed, or is
//         current
//
//         int delayMs = AppConfig::STAGGER_NORMAL_INTERVAL_MS +
//         RandomUtils::getRandomInt(AppConfig::STAGGER_RAND_DELAY_MIN_MS,
//         AppConfig::STAGGER_RAND_DELAY_MAX_MS);
//
//         if (i + 4 < text.length() && text[i] == '.' && text[i+1] == ' ' && text[i+2] == '.' &&
//         text[i+3] == ' ' && text[i+4] == '.') {
//             for (int k=0; k<3; ++k) {
//                 if (currentX >= maxX -1) { currentY++; currentX=1; if (currentY >= maxY-1) goto
//                 end_staggered_text_loop_ui_detail; } mvwaddch(win, currentY, currentX++, '.'); if
//                 (doCharByCharRefresh) wrefresh(win); // Conditional refresh
//                 sleep(AppConfig::STAGGER_PUNCTUATION_DELAY_MS);
//                 if (k < 2) {
//                     if (currentX >= maxX -1) { currentY++; currentX=1; if (currentY >= maxY-1)
//                     goto end_staggered_text_loop_ui_detail;} mvwaddch(win, currentY, currentX++,
//                     ' '); if (doCharByCharRefresh) wrefresh(win);
//                 }
//             }
//             if (currentY >= maxY-1 && i+4 < text.length()) goto
//             end_staggered_text_loop_ui_detail; sleep(AppConfig::STAGGER_ELLIPSIS_PAUSE_MS); i +=
//             4;
//         } else if (text[i] == '.' || text[i] == '?' || text[i] == '!') {
//             mvwaddch(win, currentY, currentX++, text[i]);
//             if (doCharByCharRefresh) wrefresh(win); // Conditional refresh
//             sleep(AppConfig::STAGGER_PUNCTUATION_DELAY_MS);
//         } else {
//             mvwaddch(win, currentY, currentX++, text[i]);
//             if (doCharByCharRefresh) wrefresh(win); // Conditional refresh
//             sleep(delayMs);
//         }
//     }
// end_staggered_text_loop_ui_detail:;
//     resetCursesFormat(win, currentFormatState);
//     if (doCharByCharRefresh) wrefresh(win); // Final refresh for this call
//     // If not doing char-by-char, the caller (displayScrollableStory) handles eventual refresh
//     via pnoutrefresh/doupdate
// }

int UIManager::printFormattedText(WINDOW *win, int y, int x, const std::string &markedUpText) {
    // ... (Full implementation from our working version, using apply/resetCursesFormat) ...
    if (!isCursesInitialized || !win) return y;
    TextFormatState currentFormatState;
    int currentY = y;
    int currentX = x;
    int maxX, maxY;
    getmaxyx(win, maxY, maxX);
    applyCursesFormat(win, currentFormatState);

    for (size_t i = 0; i < markedUpText.length(); ++i) {
        if (currentX >= maxX - 1 && markedUpText[i] != '\n') {
            currentY++;
            currentX = 1;
            if (currentY >= maxY - 1) break;
        }
        if (currentY >= maxY - 1) break;
        bool styleChangedByToken = false;
        if (i + 2 < markedUpText.length() && markedUpText[i] == '*' && markedUpText[i + 1] == '*' &&
            markedUpText[i + 2] == '*') {
            currentFormatState.bold = !currentFormatState.bold;
            currentFormatState.italic = !currentFormatState.italic;
            styleChangedByToken = true;
            i += 2;
        } else if (i + 1 < markedUpText.length() && markedUpText[i] == '*' &&
                   markedUpText[i + 1] == '*') {
            currentFormatState.bold = !currentFormatState.bold;
            styleChangedByToken = true;
            i += 1;
        } else if (markedUpText[i] == '*') {
            currentFormatState.italic = !currentFormatState.italic;
            styleChangedByToken = true;
        }
        if (styleChangedByToken) {
            applyCursesFormat(win, currentFormatState);
            continue;
        }
        if (markedUpText[i] == '\n') {
            currentY++;
            currentX = 1;
            if (currentY >= maxY - 1) break;
            continue;
        }
        mvwaddch(win, currentY, currentX++, markedUpText[i]);
    }
    resetCursesFormat(win, currentFormatState);
    return currentY;
}

void UIManager::showTextWithFlickerFade(
    WINDOW *targetWin, const std::string &text, int y,
    int x) { /* ...Paste your full working FChar effect logic here... */
    if (!isCursesInitialized || !targetWin) return;
    std::vector<std::unique_ptr<FChar>> fchars = FChar::createFromString(text, y, x);
    std::vector<PChar> layoutChars;
    int currentX_layout = x;
    for (char c : text) {
        layoutChars.emplace_back(c, y, currentX_layout++);
    }
    bool stillAnimating = true;
    while (stillAnimating) {
        stillAnimating = false;
        int fcharIdx = 0;
        for (const auto &pchar : layoutChars) {
            if (pchar.getChar() == ' ') {
                mvwaddch(targetWin, pchar.getY(), pchar.getX(), ' ');
            } else {
                if (fcharIdx < fchars.size() && fchars[fcharIdx]) {
                    if (fchars[fcharIdx]->updateStateAndDraw(targetWin)) {
                        stillAnimating = true;
                    }
                }
                fcharIdx++;
            }
        }
        wrefresh(targetWin);
        sleep(AppConfig::TEXT_ANIMATION_SLEEP_MS);
    }
    currentX_layout = x;
    wattron(targetWin, COLOR_PAIR(AppConfig::FINAL_WHITE_PAIR_ID) | A_BOLD);
    for (char c : text) {
        mvwaddch(targetWin, y, currentX_layout++, c);
    }
    wattroff(targetWin, COLOR_PAIR(AppConfig::FINAL_WHITE_PAIR_ID) | A_BOLD);
    wrefresh(targetWin);
}
void UIManager::showTextWithSimpleFade(
    WINDOW *targetWin, const std::string &text, int y, int x, bool fadeIn,
    int duration_ms) { /* ...Paste your full working simple fade logic here... */
    if (!isCursesInitialized || !targetWin || duration_ms <= 0) return;
    int steps = AppConfig::TEXT_EFFECT_MAX_BRIGHTNESS / AppConfig::FADE_IO_BRIGHTNESS_STEP;
    if (steps <= 0) steps = 1;
    int sleep_per_step = duration_ms / steps;
    if (sleep_per_step <= 0) sleep_per_step = 1;
    int start_brightness = fadeIn ? 0 : AppConfig::TEXT_EFFECT_MAX_BRIGHTNESS;
    int end_brightness = fadeIn ? AppConfig::TEXT_EFFECT_MAX_BRIGHTNESS : 0;
    for (int brightness = start_brightness;
         (fadeIn ? brightness <= end_brightness : brightness >= end_brightness);
         brightness +=
         (fadeIn ? AppConfig::FADE_IO_BRIGHTNESS_STEP : -AppConfig::FADE_IO_BRIGHTNESS_STEP)) {
        init_color(AppConfig::FADE_IO_COLOR_ID, brightness, brightness, brightness);
        wattron(targetWin, COLOR_PAIR(AppConfig::FADE_IO_PAIR_ID) | A_BOLD);
        mvwprintw(targetWin, y, x, "%s", text.c_str());
        wattroff(targetWin, COLOR_PAIR(AppConfig::FADE_IO_PAIR_ID) | A_BOLD);
        wrefresh(targetWin);
        sleep(sleep_per_step);
    }
    if (fadeIn) {
        wattron(targetWin, COLOR_PAIR(AppConfig::FINAL_WHITE_PAIR_ID) | A_BOLD);
        mvwprintw(targetWin, y, x, "%s", text.c_str());
        wattroff(targetWin, COLOR_PAIR(AppConfig::FINAL_WHITE_PAIR_ID) | A_BOLD);
    } else {
        std::string spaces(text.length(), ' ');
        mvwprintw(targetWin, y, x, "%s", spaces.c_str());
    }
    wrefresh(targetWin);
}

void UIManager::printMenu() {
    if (!isCursesInitialized) {
        emergency_bootstrap_log(
            "UIManager::printMenu - Curses not initialized. Cannot display menu.");
        // Fallback if Curses isn't up, or if logger isn't available early on
        fprintf(stderr, "Error: UIManager not initialized, cannot print menu.\n");
        return;
    }

    // Clear the entire screen for the menu
    clearScreen();  // This should werase(stdscr) and wnoutrefresh(stdscr)
    // refreshScreen(); // doupdate() to show the cleared screen immediately if desired

    int termY, termX;
    getmaxyx(stdscr, termY, termX);

    // ASCII Art for the title. The lttrs array will determine what this spells.
    // Example: "GAMESL GRIS" based on the 'lttrs' array and visual interpretation.
    const char *heading[9][8] = {
        {"      __     ", "     /\"\"\\    ", "    /    \\   ", "   /' /\\  \\  ", "  //  __'  \\ ",
         " /   /  \\\\  \\", "(___/    \\___)", NULL},
        {"  _______ ", " /\"     \"|", "(: ______)", " \\/    |  ", " // ___)_ ", "(:      \"|",
         " \\_______)", NULL},
        {"  __    ", " |\" \\   ", " ||  |  ", " |:  |  ", " |.  |  ", " /\\  |\\ ", "(__\\_|_)",
         NULL},
        {" ___      ", "|\"  |     ", "||  |     ", "|:  |     ", " \\  |___  ", "( \\_|:  \\ ",
         "\\_______)", NULL},
        {" _____  ___  ", "(\\\"   \\|\"  \\ ", "|.\\\\   \\    |", "|: \\.   \\\\  |",
         "|.  \\    \\. |", "|    \\    \\ |", " \\___|\\____\\)", NULL},
        {"    ______   ", "   /    \" \\  ", "  // ____  \\ ", " /  /    ) :)", "(: (____/ // ",
         " \\        /  ", "  \\\"_____/   ", NULL},
        {"  _______  ", " /\"      \\ ", "|:        |", "|_____/   )", " //      / ",
         "|:  __   \\ ", "|__|  \\___)", NULL},
        {" ____  ____ ", "(\"  _||_ \" |", "|   (  ) : |", "(:  |  | . )", " \\\\ \\__/ // ",
         " /\\\\ __ //\\ ", "(__________)", NULL},
        {"     ", "     ", "     ", "     ", "     ", "     ", "     ", NULL}};

    int lttrs[] = {4, 1, 7, 6, 0, 3, 8, 4, 5, 2, 6};
    int numLetters = static_cast<int>(sizeof(lttrs) / sizeof(lttrs[0]));
    const int MAX_ART_HEIGHT = 7;  // Max lines in any letter's ASCII art

    int headingWidth = 0;
    int artHeight = 0;  // Actual max height of the letters used in 'lttrs'

    // Calculate total width and actual max height of the ASCII art title
    for (int j = 0; j < numLetters; ++j) {
        int letterIndex = lttrs[j];
        if (letterIndex < 0 ||
            static_cast<size_t>(letterIndex) >= (sizeof(heading) / sizeof(heading[0])) ||
            !heading[letterIndex][0]) {
            emergency_bootstrap_log("printMenu: Invalid letterIndex " +
                                    std::to_string(letterIndex) + " skipped.");
            continue;
        }

        int currentLetterWidth = 0;
        const char *firstLine = heading[letterIndex][0];
        while (firstLine[currentLetterWidth] != '\0') {
            currentLetterWidth++;
        }
        headingWidth += currentLetterWidth;
        if (j < numLetters - 1) {  // Add 1 for space between letters, but not after the last one
            headingWidth++;
        }

        if (artHeight == 0) {  // Calculate artHeight based on the first valid letter
            int currentHeightCheck = 0;
            while (heading[letterIndex][currentHeightCheck] != nullptr &&
                   currentHeightCheck < MAX_ART_HEIGHT) {
                currentHeightCheck++;
            }
            artHeight = currentHeightCheck;
        }
    }

    if (artHeight == 0 &&
        numLetters > 0) {  // Fallback if all letters were invalid but lttrs not empty
        emergency_bootstrap_log(
            "printMenu: artHeight is 0, defaulting to MAX_ART_HEIGHT. Check letter definitions.");
        artHeight = MAX_ART_HEIGHT;
    }
    if (headingWidth == 0 && numLetters > 0) {
        emergency_bootstrap_log("printMenu: headingWidth is 0. Title will not display correctly.");
    }

    // Centering calculations
    int titleStartY = termY / 2 - artHeight / 2 - 2;  // "-2" to push it up for subheading
    int titleStartX = termX / 2 - headingWidth / 2;
    if (titleStartY < 0) titleStartY = 0;
    if (titleStartX < 0) titleStartX = 0;

    std::vector<std::unique_ptr<FChar>> fChars;  // For the animated title
    int currentCompositeX = titleStartX;         // Tracks X position for the start of each letter

    for (int j = 0; j < numLetters; ++j) {
        int letterIndex = lttrs[j];
        if (letterIndex < 0 ||
            static_cast<size_t>(letterIndex) >= (sizeof(heading) / sizeof(heading[0])) ||
            !heading[letterIndex][0]) {
            // If a letter was skipped in width calculation, ensure we handle its spacing or width
            // here too. For simplicity, assuming all lttrs indices are valid and were counted. If a
            // letter art is truly just a space (like index 8), it will have its own width.
            int skippedLetterWidth = 0;  // Estimate or retrieve width if this path is taken
            if (letterIndex == 8 && heading[letterIndex][0]) {  // Special case for space character
                const char *spaceLine = heading[letterIndex][0];
                while (spaceLine[skippedLetterWidth] != '\0') {
                    skippedLetterWidth++;
                }
            }
            currentCompositeX += skippedLetterWidth + ((j < numLetters - 1) ? 1 : 0);
            continue;
        }

        int individualLetterWidth = 0;
        const char *firstLine = heading[letterIndex][0];
        while (firstLine[individualLetterWidth] != '\0') {
            individualLetterWidth++;
        }

        for (int i = 0; i < artHeight;
             ++i)  // Iterate through lines of the art (up to actual artHeight)
        {
            if (!heading[letterIndex][i]) continue;  // Skip if this line of art doesn't exist

            for (size_t k_draw = 0; heading[letterIndex][i][k_draw]; ++k_draw) {
                char artChar = heading[letterIndex][i][k_draw];
                if (artChar != ' ')  // Only animate non-space characters
                {
                    // Create FChar for each non-space character of the ASCII art
                    fChars.push_back(std::make_unique<FChar>(
                        artChar, titleStartY + i,
                        currentCompositeX +
                            static_cast<int>(k_draw),         // X pos of this specific char
                        AppConfig::FLICKER_DURATION_DEFAULT,  // From AppConfig.h
                        titleStartY + artHeight / 2,          // Center Y for effect origin
                        titleStartX + headingWidth / 2        // Center X for effect origin
                        ));
                }
            }
        }
        currentCompositeX +=
            individualLetterWidth +
            ((j < numLetters - 1) ? 1 : 0);  // Move to the start of the next letter (+1 for space)
    }

    // Run the flicker/fade animation for the title using FChar objects
    if (!fChars.empty()) {
        // Assuming FChar::runFlickerFadeEffect is a static method that takes the vector
        // and handles the animation loop on stdscr by default or has stdscr accessible.
        // If it needs stdscr explicitly: FChar::runFlickerFadeEffect(stdscr, fChars);
        FChar::runEffectOnStdscr(fChars);
    }

    // Explicitly draw final state of title ON STDSCR (after animation)
    attron(COLOR_PAIR(AppConfig::FINAL_WHITE_PAIR_ID) | A_BOLD);
    currentCompositeX = titleStartX;  // Reset X for drawing the final state
    for (int j = 0; j < numLetters; ++j) {
        int letterIndex = lttrs[j];
        if (letterIndex < 0 ||
            static_cast<size_t>(letterIndex) >= (sizeof(heading) / sizeof(heading[0])) ||
            !heading[letterIndex][0]) {
            int skippedLetterWidth = 0;
            if (letterIndex == 8 && heading[letterIndex][0]) {
                const char *spaceLine = heading[letterIndex][0];
                while (spaceLine[skippedLetterWidth] != '\0') {
                    skippedLetterWidth++;
                }
            }
            currentCompositeX += skippedLetterWidth + ((j < numLetters - 1) ? 1 : 0);
            continue;
        }

        int individualLetterWidth = 0;
        const char *firstLine = heading[letterIndex][0];
        while (firstLine[individualLetterWidth] != '\0') {
            individualLetterWidth++;
        }

        for (int i = 0; i < artHeight; ++i) {
            if (!heading[letterIndex][i]) continue;
            // Print the full line of the letter art at its correct position
            mvwprintw(stdscr, titleStartY + i, currentCompositeX, "%s", heading[letterIndex][i]);
        }
        currentCompositeX += individualLetterWidth + ((j < numLetters - 1) ? 1 : 0);
    }
    attroff(COLOR_PAIR(AppConfig::FINAL_WHITE_PAIR_ID) | A_BOLD);
    // wnoutrefresh(stdscr); // Mark stdscr, refresh will be called after subheading or later

    refresh();  // Final refresh of stdscr to show everything from this function
}

bool UIManager::displayScrollableStory(WINDOW *targetWin,
                                       const std::vector<StoryElement> &elements) {
    if (!isCursesInitialized ||
        !targetWin) {  // Removed elements.empty() check, formatElementsForPad handles it
        emergency_bootstrap_log(
            "UIManager::displayScrollableStory - Early exit: Not initialized or no targetWin.");
        return true;
    }
    emergency_bootstrap_log("UIManager::displayScrollableStory - INPUT elements count: " +
                            std::to_string(elements.size()));

    int targetWinH, targetWinW;
    getmaxyx(targetWin, targetWinH, targetWinW);
    int viewableLines = std::max(1, targetWinH - 2);  // Ensure at least 1 viewable line
    int viewableWidth = std::max(1, targetWinW - 2);  // Ensure at least 1 viewable width
    emergency_bootstrap_log("UIManager::displayScrollableStory - Viewable WxH: " +
                            std::to_string(viewableWidth) + "x" + std::to_string(viewableLines));

    if (elements.empty()) {
        emergency_bootstrap_log(
            "UIManager::displayScrollableStory - Input 'elements' vector is empty. Clearing "
            "targetWin.");
        werase(targetWin);
        wattron(targetWin, COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));
        box(targetWin, 0, 0);
        wattroff(targetWin, COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));
        wnoutrefresh(targetWin);
        return true;
    }

    std::vector<std::string> pad_lines = formatElementsForPad(elements, viewableWidth);

    emergency_bootstrap_log(
        "UIManager::displayScrollableStory - pad_lines.size() AFTER formatElementsForPad call: " +
        std::to_string(pad_lines.size()));

    // Use a local variable for the number of lines determined by formatElementsForPad for THIS CALL
    int current_call_pad_lines = static_cast<int>(pad_lines.size());
    emergency_bootstrap_log(
        "UIManager::displayScrollableStory - Local current_call_pad_lines set to: " +
        std::to_string(current_call_pad_lines));

    // Update the member variable that might be used elsewhere (though for this func, local is key)
    dialoguePadLines_medlem = current_call_pad_lines;

    if (current_call_pad_lines == 0) {
        emergency_bootstrap_log(
            "UIManager::displayScrollableStory - Condition (current_call_pad_lines == 0) is TRUE. "
            "No lines to display after formatting. Clearing targetWin.");
        werase(targetWin);
        wattron(targetWin, COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));
        box(targetWin, 0, 0);
        wattroff(targetWin, COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));
        wnoutrefresh(targetWin);
        return true;
    }
    emergency_bootstrap_log(
        "UIManager::displayScrollableStory - Condition (current_call_pad_lines == 0) is FALSE. "
        "Proceeding to pad creation.");

    // --- Pad Creation/Recreation Logic ---
    // Delete the old pad if it exists
    if (dialoguePad_medlem != nullptr) {  // dialoguePad_medlem is WINDOW*
        emergency_bootstrap_log(
            "UIManager::displayScrollableStory - Deleting existing dialoguePad_medlem.");
        delwin(dialoguePad_medlem);
        dialoguePad_medlem = nullptr;
    }

    // Create new pad with the correct number of lines for the current content
    int num_pad_lines_for_newpad =
        std::max(1, current_call_pad_lines) + 1;  // newpad needs at least 1 line
    emergency_bootstrap_log("UIManager::displayScrollableStory - Calling newpad(" +
                            std::to_string(num_pad_lines_for_newpad) + ", " +
                            std::to_string(viewableWidth) + ")");
    dialoguePad_medlem = newpad(num_pad_lines_for_newpad, viewableWidth);

    if (dialoguePad_medlem == nullptr) {  // Check if newpad failed
        emergency_bootstrap_log("UIManager::displayScrollableStory - newpad FAILED!");
        // Ensure CODE::CURSES::PAD_CREATION_FAILED is defined in ErrorCodes_Original.h
        ThrowWC(CODE::CURSWIN::PAD_CREATION_FAILED,
                "Failed to create dialogue pad (newpad returned NULL). Lines: " +
                    std::to_string(num_pad_lines_for_newpad) +
                    " Width: " + std::to_string(viewableWidth),
                PATH_ORIGINAL::getPrimaryLogPath());
        return false;  // Indicate critical error (player cannot proceed with story)
    }
    emergency_bootstrap_log("UIManager::displayScrollableStory - newpad SUCCEEDED.");
    // --- End Pad Creation ---

    werase(dialoguePad_medlem);
    int currentPadLineToFill = 0;
    for (const auto &line_str : pad_lines) {
        if (currentPadLineToFill == dialoguePadLines_medlem - 1) {  // Check if it's the last line
            emergency_bootstrap_log("UIManager::displayScrollableStory - Filling LAST pad line (" +
                                    std::to_string(currentPadLineToFill) + ") with text: [" +
                                    line_str.substr(0, 70) + "]");
        }
        printFormattedText(dialoguePad_medlem, currentPadLineToFill, 0, line_str);
        currentPadLineToFill++;
    }
    emergency_bootstrap_log(
        "UIManager::displayScrollableStory - Pad filled. Total lines processed for filling: " +
        std::to_string(currentPadLineToFill));

    dialoguePadCurrentTopLine_medlem = 0;
    int ch;
    bool readingThisChunk = true;
    int termH_main, termW_main;  // For stdscr dimensions for status bar

    // Initial draw of all components before the loop starts
    werase(targetWin);  // Clear the main dialogue display area
    wattron(targetWin, COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));
    box(targetWin, 0, 0);
    wattroff(targetWin, COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));
    wnoutrefresh(targetWin);

    if (winChoices) {        // Assuming winChoices is the member variable for the choices window
        werase(winChoices);  // Clear if it might have old content
        wattron(winChoices, COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));
        box(winChoices, 0, 0);
        wattroff(winChoices, COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));
        // If choices window has static text for this phase, print it here
        wnoutrefresh(winChoices);
    }
    if (winSubChoice) {  // Assuming winSubChoice is the member variable for the legend
        werase(winSubChoice);
        wattron(winSubChoice, COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));
        box(winSubChoice, 0, 0);
        wattroff(winSubChoice, COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));
        printText(winSubChoice, 1, 1, "Legends:\nW/S:Up/Down Scroll\nEnter:Load Next Chunk\nQ:Quit",
                  AppConfig::NORMAL_TEXT_PAIR_ID);
        wnoutrefresh(winSubChoice);
    }
    getTerminalSize(termH_main, termW_main);        // Get stdscr size
    printTerminalDimensionsStatus(termH_main - 1);  // This internally calls wnoutrefresh(stdscr)

    nodelay(stdscr, FALSE);  // BLOCKING input for scroll loop

    while (readingThisChunk) {
        // --- Start of Redraw All Visible Static Elements ---
        // 1. Dialogue window box (targetWin IS winDialogue)
        //    No need to werase, box will draw over. If pad doesn't fill entirely, might need
        //    werase. For now, just ensure box is always fresh.
        wattron(targetWin, COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));
        box(targetWin, 0, 0);
        wattroff(targetWin, COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));
        wnoutrefresh(targetWin);

        // 2. Choices window box (and any static content if applicable)
        if (winChoices) {
            wattron(winChoices, COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));
            box(winChoices, 0, 0);
            wattroff(winChoices, COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));
            // If choices window has any persistent text during story display, print it here
            // e.g., printText(winChoices, 1, 1, "Scrolling story...",
            // AppConfig::NORMAL_TEXT_PAIR_ID);
            wnoutrefresh(winChoices);
        }

        // 3. Sub-choice (legend) window box and content
        if (winSubChoice) {
            // werase(winSubChoice); // Optional: only if text content changes or overdraw issues
            wattron(winSubChoice, COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));
            box(winSubChoice, 0, 0);
            wattroff(winSubChoice, COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));
            printText(winSubChoice, 1, 1, "Legends:", AppConfig::NORMAL_TEXT_PAIR_ID);
            printText(winSubChoice, 2, 1, "W/S:Up/Down Scroll", AppConfig::NORMAL_TEXT_PAIR_ID);
            printText(winSubChoice, 3, 1, "Enter:Load Next Chunk", AppConfig::NORMAL_TEXT_PAIR_ID);
            printText(winSubChoice, 4, 1, "Q:Quit", AppConfig::NORMAL_TEXT_PAIR_ID);
            wnoutrefresh(winSubChoice);
        }

        // 4. Status bar on stdscr
        getTerminalSize(termH_main, termW_main);        // Get current size in case of resize
        printTerminalDimensionsStatus(termH_main - 1);  // This calls wnoutrefresh(stdscr)

        // --- End of Redraw All Visible Static Elements ---

        emergency_bootstrap_log(
            "UIManager::displayScrollableStory - Scroll loop TOP. "
            "dialoguePadCurrentTopLine_medlem: " +
            std::to_string(dialoguePadCurrentTopLine_medlem) + " / " +
            std::to_string(dialoguePadLines_medlem - viewableLines));

        // Calculate pad display coordinates
        int sminy = getbegy(targetWin) + 1;
        int sminx = getbegx(targetWin) + 1;
        int smaxy = sminy + viewableLines - 1;
        int smaxx = sminx + viewableWidth - 1;

        // Refresh portion of pad to screen
        if (dialoguePad_medlem) {  // Ensure pad exists
            pnoutrefresh(dialoguePad_medlem, dialoguePadCurrentTopLine_medlem, 0, sminy, sminx,
                         smaxy, smaxx);
        }

        if (dialoguePadCurrentTopLine_medlem == (dialoguePadLines_medlem - viewableLines) &&
            dialoguePadLines_medlem > viewableLines) {
            emergency_bootstrap_log(
                "UIManager::displayScrollableStory - Preparing to pnoutrefresh a view THAT SHOULD "
                "INCLUDE THE LAST PAD LINE.");
            emergency_bootstrap_log("  Pad Total Lines: " +
                                    std::to_string(dialoguePadLines_medlem));
            emergency_bootstrap_log("  Viewable Lines: " + std::to_string(viewableLines));
            emergency_bootstrap_log("  Pad Top Line (pminrow): " +
                                    std::to_string(dialoguePadCurrentTopLine_medlem));
            // The last line index in the pad is dialoguePadLines_medlem - 1.
            // The lines being shown from the pad are from index dialoguePadCurrentTopLine_medlem
            // up to dialoguePadCurrentTopLine_medlem + viewableLines - 1.
        }
        if (dialoguePad_medlem) {  // Ensure pad is not null
            pnoutrefresh(dialoguePad_medlem, dialoguePadCurrentTopLine_medlem, 0, sminy, sminx,
                         smaxy, smaxx);
        } else {
            emergency_bootstrap_log(
                "UIManager::displayScrollableStory - ERROR: dialoguePad_medlem is NULL before "
                "pnoutrefresh!");
        }
        doupdate();

        ch = getCharInput();  // Should be blocking now

        if (ch != ERR) {  // Should always be true if input is blocking
            emergency_bootstrap_log(
                "UIManager::displayScrollableStory - Input: " + std::to_string(ch) + " ('" +
                (ch >= 32 && ch <= 126 ? std::string(1, (char)ch) : "?") + "')");
            switch (ch) {
                case KEY_UP:
                case 'w':
                case 'W':
                    if (dialoguePadCurrentTopLine_medlem > 0) {
                        dialoguePadCurrentTopLine_medlem--;
                    }
                    break;
                case KEY_DOWN:
                case 's':
                case 'S':
                    if (dialoguePadLines_medlem >
                            viewableLines &&  // Use dialoguePadLines_medlem (total lines in pad)
                        dialoguePadCurrentTopLine_medlem <
                            (dialoguePadLines_medlem - viewableLines)) {
                        dialoguePadCurrentTopLine_medlem++;
                    }
                    break;
                case '\n':
                case '\r':
                case ' ':
                    readingThisChunk = false;
                    emergency_bootstrap_log(
                        "UIManager::displayScrollableStory - Enter/Space pressed, ending scroll.");
                    break;
                case 'q':
                case 'Q':
                    emergency_bootstrap_log(
                        "UIManager::displayScrollableStory - Q pressed, signaling quit.");
                    nodelay(stdscr, TRUE);
                    return false;  // Signal quit
            }
        }
    }
    nodelay(stdscr, TRUE);  // Restore non-blocking mode for stdscr
    emergency_bootstrap_log(
        "UIManager::displayScrollableStory - Exiting scroll loop successfully.");
    return true;
}

// UIManager.cpp
int UIManager::presentChoices(WINDOW *targetWin, const std::vector<std::string> &choices) {
    if (!isCursesInitialized || !targetWin || choices.empty()) {
        emergency_bootstrap_log(
            "UIManager::presentChoices - Called with no choices or invalid window.");
        return -1;
    }
    emergency_bootstrap_log(
        "UIManager::presentChoices - Presenting " + std::to_string(choices.size()) +
        " choices to window: " +
        (targetWin == winChoices ? "winChoices" : "UNKNOWN_TARGET_FOR_CHOICES"));

    int choiceCount = static_cast<int>(choices.size());
    int currentSelection = 0;
    int ch;

    int winH, winW;
    getmaxyx(targetWin, winH, winW);
    int displayableChoicesInView = std::max(1, winH - 2);
    int choiceScrollOffset = 0;

    nodelay(stdscr, FALSE);

    while (true) {
        // 1. Prepare the Choice Window (targetWin is winChoices)
        wclear(targetWin);  // Use wclear for a more thorough blanking
        wattron(targetWin, COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));
        box(targetWin, 0, 0);
        wattroff(targetWin, COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));

        for (int i = 0; i < displayableChoicesInView; ++i) {
            int actualChoiceIndex = choiceScrollOffset + i;
            if (actualChoiceIndex >= choiceCount) break;

            std::string choiceStr =
                std::to_string(actualChoiceIndex + 1) + ". " + choices[actualChoiceIndex];
            int printY = i + 1;  // Line inside the box
            int printX = 2;      // Column inside the box

            if (actualChoiceIndex == currentSelection) {
                wattron(targetWin, A_REVERSE | A_BOLD);
                mvwprintw(targetWin, printY, printX, "%.*s", winW - (printX + 1),
                          choiceStr.c_str());  // Ensure space for right border
                wattroff(targetWin, A_REVERSE | A_BOLD);
            } else {
                mvwprintw(targetWin, printY, printX, "%.*s", winW - (printX + 1),
                          choiceStr.c_str());
            }
        }
        touchwin(targetWin);  // Explicitly mark entire window as changed
        wnoutrefresh(targetWin);

        // 2. Refresh the Dialogue Window (winDialogue) AND ITS PAD CONTENT
        if (winDialogue && dialoguePad_medlem) {
            wattron(winDialogue, COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));
            box(winDialogue, 0, 0);
            wattroff(winDialogue, COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));
            wnoutrefresh(winDialogue);

            int actualDialogueWinH, actualDialogueWinW;
            getmaxyx(winDialogue, actualDialogueWinH, actualDialogueWinW);
            int actualViewableLines = std::max(1, actualDialogueWinH - 2);
            int actualViewableWidth = std::max(1, actualDialogueWinW - 2);
            int sminy = getbegy(winDialogue) + 1;
            int sminx = getbegx(winDialogue) + 1;
            int smaxy = sminy + actualViewableLines - 1;
            int smaxx = sminx + actualViewableWidth - 1;
            pnoutrefresh(dialoguePad_medlem, dialoguePadCurrentTopLine_medlem, 0, sminy, sminx,
                         smaxy, smaxx);
        } else if (winDialogue) {
            wattron(winDialogue, COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));
            box(winDialogue, 0, 0);
            wattroff(winDialogue, COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));
            wnoutrefresh(winDialogue);
        }

        // 3. Refresh the Sub-Choice (Legend) Window
        if (winSubChoice) {
            wclear(winSubChoice);  // Use wclear here too
            wattron(winSubChoice, COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));
            box(winSubChoice, 0, 0);
            wattroff(winSubChoice, COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));
            // Print legend line by line for better control if \n causes issues with mvwprintw in
            // some contexts
            printText(winSubChoice, 1, 1, "Legends:", AppConfig::NORMAL_TEXT_PAIR_ID);
            printText(winSubChoice, 2, 1, "UP/DN: Nav",
                      AppConfig::NORMAL_TEXT_PAIR_ID);  // Shortened for space
            printText(winSubChoice, 3, 1, "ENTER: Sel", AppConfig::NORMAL_TEXT_PAIR_ID);
            printText(winSubChoice, 4, 1, "Q:Back/Quit", AppConfig::NORMAL_TEXT_PAIR_ID);
            touchwin(winSubChoice);
            wnoutrefresh(winSubChoice);
        }

        // 4. Refresh Status Bar on stdscr
        int termH_main, termW_main;
        getTerminalSize(termH_main, termW_main);
        printTerminalDimensionsStatus(termH_main - 1);  // This calls wnoutrefresh(stdscr)

        // 5. Update the physical screen
        doupdate();

        // 6. Get Input
        ch = getCharInput();
        switch (ch) {
            // ... (case statements for KEY_UP, KEY_DOWN, Enter, Q/ESC as before) ...
            // No drawing changes needed in the switch cases themselves if the loop redraws all
            case KEY_UP:
            case 'w':
            case 'W':
                currentSelection--;
                if (currentSelection < 0) currentSelection = choiceCount - 1;
                if (currentSelection < choiceScrollOffset)
                    choiceScrollOffset = currentSelection;
                else if (currentSelection >= choiceScrollOffset + displayableChoicesInView &&
                         choiceScrollOffset > 0) {
                    // This case handles when wrapping from top selection to bottom, and bottom is
                    // off-screen
                    choiceScrollOffset =
                        std::max(0, currentSelection - displayableChoicesInView + 1);
                }
                break;
            case KEY_DOWN:
            case 's':
            case 'S':
                currentSelection++;
                if (currentSelection >= choiceCount) currentSelection = 0;
                if (currentSelection >= choiceScrollOffset + displayableChoicesInView)
                    choiceScrollOffset = currentSelection - displayableChoicesInView + 1;
                else if (currentSelection < choiceScrollOffset) {  // Wrapped from bottom to top
                    choiceScrollOffset = currentSelection;
                }
                // Ensure choiceScrollOffset doesn't go too far if choiceCount <
                // displayableChoicesInView
                if (choiceCount <= displayableChoicesInView)
                    choiceScrollOffset = 0;
                else {
                    choiceScrollOffset = std::min(
                        choiceScrollOffset, std::max(0, choiceCount - displayableChoicesInView));
                }

                break;
            case '\n':
            case '\r':
                nodelay(stdscr, TRUE);
                emergency_bootstrap_log("UIManager::presentChoices - Choice " +
                                        std::to_string(currentSelection) + " selected.");
                return currentSelection;
            case 'q':
            case 'Q':
            case 27:
                nodelay(stdscr, TRUE);
                emergency_bootstrap_log("UIManager::presentChoices - Quit/Escape from choices.");
                return -1;
        }
    }
    // Should not be reached if loop is infinite until selection/quit
    nodelay(stdscr, TRUE);  // Failsafe
    return -1;
}

// UIManager.cpp
void UIManager::displayPlayerJournal(const std::vector<JournalEntry> &entries) {
    if (!isCursesInitialized) return;
    if (entries.empty()) {
        // Display "Journal is empty" message briefly in a small window or choices window
        WINDOW *tempMsgWin =
            derwin(stdscr, 3, 40, LINES / 2 - 1, COLS / 2 - 20);  // Centered small window
        if (tempMsgWin) {
            box(tempMsgWin, 0, 0);
            mvwprintw(tempMsgWin, 1, 2, "Player Journal is currently empty.");
            wrefresh(tempMsgWin);
            nodelay(stdscr, FALSE);
            getCharInput();
            nodelay(stdscr, TRUE);  // Wait for key
            delwin(tempMsgWin);
            // Need to refresh the underlying screen (main windows)
            if (winDialogue) {
                touchwin(winDialogue);
                wnoutrefresh(winDialogue);
            }
            if (winChoices) {
                touchwin(winChoices);
                wnoutrefresh(winChoices);
            }
            if (winSubChoice) {
                touchwin(winSubChoice);
                wnoutrefresh(winSubChoice);
            }
            // Status bar refresh
            int termH_main, termW_main;
            getTerminalSize(termH_main, termW_main);
            printTerminalDimensionsStatus(termH_main - 1);
            doupdate();
        }
        return;
    }
    emergency_bootstrap_log("UIManager::displayPlayerJournal - Displaying " +
                            std::to_string(entries.size()) + " journal entries.");

    // 1. Save current screen state (optional, can just redraw later)
    // WINDOW *save_dialogue = winDialogue, *save_choices = winChoices, *save_sub = winSubChoice;
    // For simplicity, we'll just clear stdscr and redraw UI later.

    // 2. Prepare Journal Pad
    wclear(stdscr);        // Clear entire screen for journal view
    wnoutrefresh(stdscr);  // Mark stdscr for update

    int termH, termW;
    getmaxyx(stdscr, termH, termW);
    WINDOW *journalPad = nullptr;
    std::vector<std::string> journal_lines;

    for (const auto &entry : entries) {
        journal_lines.push_back("Timestamp: " + entry.timestampString);
        journal_lines.push_back("  Node: " + entry.nodeID);
        journal_lines.push_back("  Action: " + entry.choiceMadeText);
        journal_lines.push_back("    Desc: " + entry.outcomeOrDescription);
        journal_lines.push_back("------------------------------------");
    }

    if (journal_lines.empty())
        journal_lines.push_back(
            "(No entries to display)");  // Should be caught by entries.empty() above

    int journalPadLines = std::max(1, (int)journal_lines.size());
    int journalPadWidth = termW - 2;  // Full width with small margin

    journalPad = newpad(journalPadLines, journalPadWidth);
    if (!journalPad) {
        ThrowWC(CODE::CURSWIN::PAD_CREATION_FAILED, "Failed to create journal pad.",
                PATH_ORIGINAL::getPrimaryLogPath());
        // Need to redraw main layout before returning if this fails
        redrawMainLayout();  // Redraw original UI
        refreshScreen();     // Show it
        return;
    }

    for (int i = 0; i < (int)journal_lines.size(); ++i) {
        // Using simple printText to pad, assuming no complex markup in journal lines for now
        // If journal lines have markup, use printFormattedText
        printText(journalPad, i, 0, journal_lines[i], AppConfig::NORMAL_TEXT_PAIR_ID);
    }

    // 3. Journal Scroll Loop
    int currentJournalTopLine = 0;
    int ch;
    bool viewingJournal = true;
    nodelay(stdscr, FALSE);  // Blocking input

    while (viewingJournal) {
        werase(stdscr);  // Clear screen for each journal refresh
        mvprintw(0, 0, "PLAYER JOURNAL (Press 'P' or 'ESC' to close, Q to quit game)");  // Header

        int sminy = 2;  // Start journal content below header
        int sminx = 1;
        int smaxy = termH - 2;  // Leave room for bottom instruction/border
        int smaxx = termW - 1;
        int viewableJournalLines = smaxy - sminy + 1;

        if (journalPad) {
            pnoutrefresh(journalPad, currentJournalTopLine, 0, sminy, sminx, smaxy, smaxx);
        }
        refresh();  // doupdate() equivalent for stdscr focused operations

        ch = getCharInput();
        switch (ch) {
            case KEY_UP:
            case 'w':
            case 'W':
                if (currentJournalTopLine > 0) currentJournalTopLine--;
                break;
            case KEY_DOWN:
            case 's':
            case 'S':
                if (journalPadLines > viewableJournalLines &&
                    currentJournalTopLine < (journalPadLines - viewableJournalLines)) {
                    currentJournalTopLine++;
                }
                break;
            case 'p':
            case 'P':
            case 27:  // ESC
                viewingJournal = false;
                break;
            case 'q':
            case 'Q':
                viewingJournal = false;
                // This should ideally signal back to main to set gameState.gameShouldEnd = true
                // For now, Main.cpp's global Q handler will catch it if this returns.
                // TODO: Better quit signaling from journal view
                break;
        }
    }
    nodelay(stdscr, TRUE);  // Restore non-blocking

    // 4. Cleanup and Restore
    if (journalPad) {
        delwin(journalPad);
        journalPad = nullptr;
    }
    clearScreen();       // Clear the journal view
    redrawMainLayout();  // Redraw the main game UI windows
    refreshScreen();     // Show them
    emergency_bootstrap_log("UIManager::displayPlayerJournal - Exited.");
}

// Implement other UIManager methods (fadeWindowBoxIn/Out, fadeMultipleWindowBoxes, destroyWindow)
// ensuring they use AppConfig for timings and colors, and appropriate error handling if needed.
// ...
void UIManager::destroyWindow(WINDOW *&win) { /* As before */
    if (win) {
        delwin(win);
        win = nullptr;
    }
}
void UIManager::fadeWindowBoxIn(WINDOW *win,
                                int duration_ms) { /* As before, using AppConfig and sleep() */
    if (!win || duration_ms <= 0) return;
    int steps = AppConfig::TEXT_EFFECT_MAX_BRIGHTNESS / AppConfig::FADE_IO_BRIGHTNESS_STEP;
    if (steps <= 0) steps = 1;
    int sleep_per_step = duration_ms / steps;
    if (sleep_per_step <= 0) sleep_per_step = 1;
    for (int b = 0; b <= AppConfig::TEXT_EFFECT_MAX_BRIGHTNESS;
         b += AppConfig::FADE_IO_BRIGHTNESS_STEP) {
        init_color(AppConfig::WINDOW_FADE_COLOR_ID, b, b, b);
        wattron(win, COLOR_PAIR(AppConfig::WINDOW_FADE_PAIR_ID));
        box(win, 0, 0);
        wattroff(win, COLOR_PAIR(AppConfig::WINDOW_FADE_PAIR_ID));
        wnoutrefresh(win);
        doupdate();
        sleep(sleep_per_step);
    }
    init_color(AppConfig::WINDOW_BORDER_COLOR_ID, 1000, 1000, 1000);
    wattron(win, COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));
    box(win, 0, 0);
    wattroff(win, COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));
    wnoutrefresh(win);
    doupdate();
}
void UIManager::fadeWindowBoxOut(WINDOW *win, int duration_ms) { /* As before */
    if (!win || duration_ms <= 0) return;
    int steps = AppConfig::TEXT_EFFECT_MAX_BRIGHTNESS / AppConfig::FADE_IO_BRIGHTNESS_STEP;
    if (steps <= 0) steps = 1;
    int sleep_per_step = duration_ms / steps;
    if (sleep_per_step <= 0) sleep_per_step = 1;
    for (int b = AppConfig::TEXT_EFFECT_MAX_BRIGHTNESS; b >= 0;
         b -= AppConfig::FADE_IO_BRIGHTNESS_STEP) {
        init_color(AppConfig::WINDOW_FADE_COLOR_ID, b, b, b);
        wattron(win, COLOR_PAIR(AppConfig::WINDOW_FADE_PAIR_ID));
        box(win, 0, 0);
        wattroff(win, COLOR_PAIR(AppConfig::WINDOW_FADE_PAIR_ID));
        wnoutrefresh(win);
        doupdate();
        sleep(sleep_per_step);
    }
    werase(win);
    wnoutrefresh(win);
    doupdate();
}
void UIManager::fadeMultipleWindowBoxes(const std::vector<WINDOW *> &windows, bool fadeIn,
                                        int duration_ms_total) { /* As before */
    if (windows.empty() || duration_ms_total <= 0) return;
    int steps = AppConfig::TEXT_EFFECT_MAX_BRIGHTNESS / AppConfig::FADE_IO_BRIGHTNESS_STEP;
    if (steps <= 0) steps = 1;
    int sleep_per_step = duration_ms_total / steps;
    if (sleep_per_step <= 0) sleep_per_step = 1;
    int start_b = fadeIn ? 0 : AppConfig::TEXT_EFFECT_MAX_BRIGHTNESS;
    int end_b = fadeIn ? AppConfig::TEXT_EFFECT_MAX_BRIGHTNESS : 0;
    for (int b = start_b; (fadeIn ? b <= end_b : b >= end_b);
         b += (fadeIn ? AppConfig::FADE_IO_BRIGHTNESS_STEP : -AppConfig::FADE_IO_BRIGHTNESS_STEP)) {
        init_color(AppConfig::WINDOW_FADE_COLOR_ID, b, b, b);
        for (WINDOW *win : windows) {
            if (win) {
                wattron(win, COLOR_PAIR(AppConfig::WINDOW_FADE_PAIR_ID));
                box(win, 0, 0);
                wattroff(win, COLOR_PAIR(AppConfig::WINDOW_FADE_PAIR_ID));
                touchwin(win);
                wnoutrefresh(win);
            }
        }
        doupdate();
        sleep(sleep_per_step);
    }
    if (fadeIn) {
        init_color(AppConfig::WINDOW_BORDER_COLOR_ID, 1000, 1000, 1000);
        for (WINDOW *win : windows) {
            if (win) {
                wattron(win, COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));
                box(win, 0, 0);
                wattroff(win, COLOR_PAIR(AppConfig::WINDOW_BORDER_PAIR_ID));
                wnoutrefresh(win);
            }
        }
    } else {
        for (WINDOW *win : windows) {
            if (win) {
                werase(win);
                wnoutrefresh(win);
            }
        }
    }
    doupdate();
}