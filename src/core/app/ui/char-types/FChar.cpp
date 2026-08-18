// =================================================================================
// File: FChar.cpp
// Description: Implementation for FChar.
// =================================================================================
#include "FChar.h"

#include <algorithm>  // For std::max, std::min
#include <chrono>     // For std::chrono::milliseconds
#include <thread>     // For std::this_thread::sleep_for

// Define the static member
const std::vector<char> FChar::FCHAR_RANDOM_GLYPHS = {'@', '#', '!',  '$', '%', '^', '&', '*',
                                                      '?', '"', '\'', '(', ')', '|', ',', '.'};

FChar::FChar(char baseChar, int yPos, int xPos, int flickerDur, int centerY, int centerX,
             int initialDelay)
    : PChar(baseChar, yPos, xPos),
      flickerDuration(flickerDur),
      flickerTimeLeft(flickerDur),
      distanceFromCenter(0),
      initialDelayMs(initialDelay),
      delayTimeLeftMs(0),  // Will be set based on distance and initialDelay
      currentBrightness(0),
      isFadingIn(false),
      isFullyLit(false) {
    double dy = static_cast<double>(yPos - centerY);
    double dx = static_cast<double>(xPos - centerX);
    distanceFromCenter = static_cast<int>(std::sqrt((dy * dy) + (dx * dx)));

    // Base delay + distance factor + random element
    // The distanceFactor can be tuned to control how much spread the effect has.
    // int distanceFactor = distanceFromCenter * 5; // Example: 5ms delay per unit of distance
    // delayTimeLeftMs = initialDelayMs + distanceFactor +
    // RandomUtils::getRandomInt(AppConfig::MIN_RANDOM_DELAY_MS, AppConfig::MAX_RANDOM_DELAY_MS);
    delayTimeLeftMs = initialDelayMs + RandomUtils::getRandomInt(AppConfig::MIN_RANDOM_DELAY_MS,
                                                                 AppConfig::MAX_RANDOM_DELAY_MS);
}

bool FChar::getIsFullyLit() const { return isFullyLit; }

void FChar::setInitialDelayMs(int delayMs) {
    initialDelayMs = delayMs;
    // Recalculate delayTimeLeftMs if needed, or assume it's an additive delay
    delayTimeLeftMs += delayMs;  // Simple addition; could be more complex
}

bool FChar::updateStateAndDraw(WINDOW *targetWin) {
    if (isFullyLit) {
        // Ensure final state is drawn if window is refreshed separately
        // wattron(targetWin, COLOR_PAIR(AppConfig::FINAL_WHITE_PAIR_ID) | A_BOLD);
        // mvwaddch(targetWin, yPos, xPos, originalChar);
        // wattroff(targetWin, COLOR_PAIR(AppConfig::FINAL_WHITE_PAIR_ID) | A_BOLD);
        return false;  // Animation finished
    }

    // 1. Initial Delay Phase
    if (delayTimeLeftMs > 0) {
        delayTimeLeftMs -= AppConfig::TEXT_ANIMATION_SLEEP_MS;  // Decrement by typical frame time
        if (delayTimeLeftMs <= 0) delayTimeLeftMs = 0;          // Clamp
        // Optionally draw a space or nothing during pure delay
        mvwaddch(targetWin, yPos, xPos, ' ');
        return true;  // Still delaying
    }

    // 2. Flicker Phase
    if (flickerTimeLeft > 0) {
        char randomGlyph = RandomUtils::getRandomChar(FCHAR_RANDOM_GLYPHS);
        wattron(targetWin, A_DIM);  // Make flicker characters dim
        mvwaddch(targetWin, yPos, xPos, randomGlyph);
        wattroff(targetWin, A_DIM);
        flickerTimeLeft--;
        if (flickerTimeLeft == 0) {
            isFadingIn = true;  // Transition to fade-in
        }
        return true;  // Still flickering
    }

    // 3. Fade-In Phase
    if (isFadingIn) {
        currentBrightness += AppConfig::TEXT_EFFECT_BRIGHTNESS_STEP;
        if (currentBrightness >= AppConfig::TEXT_EFFECT_MAX_BRIGHTNESS) {
            currentBrightness = AppConfig::TEXT_EFFECT_MAX_BRIGHTNESS;
            isFadingIn = false;
            isFullyLit = true;  // Transition to fully lit

            // Draw final fully lit character
            wattron(targetWin, COLOR_PAIR(AppConfig::FINAL_WHITE_PAIR_ID) | A_BOLD);
            mvwaddch(targetWin, yPos, xPos, originalChar);
            wattroff(targetWin, COLOR_PAIR(AppConfig::FINAL_WHITE_PAIR_ID) | A_BOLD);
            return false;  // Animation finished for this character
        } else {
            // Use one of the dynamic color pairs
            // The modulo ensures we cycle through available pairs if many FChars are on screen
            short dynamic_color_id = AppConfig::DYNAMIC_BRIGHTNESS_COLOR_START_ID +
                                     (xPos % AppConfig::NUM_DYNAMIC_TEXT_COLOR_PAIRS);
            short dynamic_pair_id = AppConfig::DYNAMIC_BRIGHTNESS_PAIR_START_ID +
                                    (xPos % AppConfig::NUM_DYNAMIC_TEXT_COLOR_PAIRS);

            init_color(dynamic_color_id, currentBrightness, currentBrightness, currentBrightness);
            init_pair(dynamic_pair_id, dynamic_color_id, COLOR_BLACK);

            wattron(targetWin, COLOR_PAIR(dynamic_pair_id) | A_BOLD);
            mvwaddch(targetWin, yPos, xPos, originalChar);
            wattroff(targetWin, COLOR_PAIR(dynamic_pair_id) | A_BOLD);
            return true;  // Still fading in
        }
    }
    // Should not be reached if logic is correct, but as a fallback:
    if (!isFullyLit) {  // Ensure it's drawn correctly once done
        isFullyLit = true;
        wattron(targetWin, COLOR_PAIR(AppConfig::FINAL_WHITE_PAIR_ID) | A_BOLD);
        mvwaddch(targetWin, yPos, xPos, originalChar);
        wattroff(targetWin, COLOR_PAIR(AppConfig::FINAL_WHITE_PAIR_ID) | A_BOLD);
    }
    return false;  // Animation finished
}

std::vector<std::unique_ptr<FChar>> FChar::createFromString(const std::string &text, int startY,
                                                            int startX, int baseFlickerDuration,
                                                            int baseInitialDelay) {
    std::vector<std::unique_ptr<FChar>> fChars;
    int currentX = startX;
    int textCenterX = startX + static_cast<int>(text.length() / 2);

    for (size_t i = 0; i < text.length(); ++i) {
        char c = text[i];
        if (c != ' ') {  // Don't create FChar for spaces, let UIManager handle them
            // Add a slight per-character incremental delay to make text appear sequentially
            int charSpecificDelay = static_cast<int>(
                i * (AppConfig::STAGGER_NORMAL_INTERVAL_MS / 2));  // Tune this factor
            fChars.push_back(
                std::make_unique<FChar>(c, startY, currentX, baseFlickerDuration, startY,
                                        textCenterX,  // Centering for distance calculation
                                        baseInitialDelay + charSpecificDelay));
        }
        currentX++;
    }
    return fChars;
}

void FChar::runEffectOnStdscr(std::vector<std::unique_ptr<FChar>> &fChars) {
    if (fChars.empty()) return;

    bool stillAnimating = true;
    while (stillAnimating) {
        stillAnimating = false;
        for (auto &fchar_ptr : fChars) {
            if (fchar_ptr) {  // Check if pointer is valid
                // Find original character's position in string to draw spaces correctly
                bool charAnimated = false;
                if (fchar_ptr->originalChar != ' ') {  // Only update/draw non-space FChars
                    charAnimated = fchar_ptr->updateStateAndDraw(stdscr);
                }

                if (charAnimated) {
                    stillAnimating = true;
                } else if (fchar_ptr->getIsFullyLit() && fchar_ptr->originalChar != ' ') {
                    // Ensure final lit state is drawn correctly if updateStateAndDraw returned
                    // false this frame
                    wattron(stdscr, COLOR_PAIR(AppConfig::FINAL_WHITE_PAIR_ID) | A_BOLD);
                    mvwaddch(stdscr, fchar_ptr->getY(), fchar_ptr->getX(), fchar_ptr->getChar());
                    wattroff(stdscr, COLOR_PAIR(AppConfig::FINAL_WHITE_PAIR_ID) | A_BOLD);
                }
            }
        }
        wrefresh(stdscr);  // Refresh the screen once per animation frame
        std::this_thread::sleep_for(std::chrono::milliseconds(AppConfig::TEXT_ANIMATION_SLEEP_MS));
    }
}