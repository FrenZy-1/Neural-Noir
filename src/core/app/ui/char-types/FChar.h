// =================================================================================
// File: FChar.h
// Description: Represents a "Flicker Character" for text animation effects.
// =================================================================================
#pragma once

#include <curses.h>  // For Curses drawing functions & attributes

#include <cmath>   // For std::sqrt
#include <memory>  // For std::unique_ptr
#include <string>
#include <vector>

#include "AppConfig.h"    // For animation constants
#include "PChar.h"        // Base class (will define PChar.h next)
#include "RandomUtils.h"  // For random number generation

class FChar : public PChar {
   private:
    int flickerDuration;
    int flickerTimeLeft;
    int distanceFromCenter;  // Used for staggered delay calculation, if needed
    int initialDelayMs;
    int delayTimeLeftMs;
    int currentBrightness;
    bool isFadingIn;
    bool isFullyLit;

    static const std::vector<char> FCHAR_RANDOM_GLYPHS;  // Unique name

   public:
    FChar(char baseChar, int yPos, int xPos, int flickerDur, int centerY, int centerX,
          int initialDelay = 0);

    // Getters
    bool getIsFullyLit() const;

    // Setters
    void setInitialDelayMs(int delayMs);  // To override calculated or add to it

    // Update the character's state for one frame of animation.
    // Returns true if the character is still animating, false if it's reached its final state.
    // Draws directly to stdscr.
    bool updateStateAndDraw(WINDOW *targetWin = stdscr);

    // Static factory method to convert a string to a vector of FChar objects
    static std::vector<std::unique_ptr<FChar>> createFromString(
        const std::string &text, int startY, int startX,
        int baseFlickerDuration = AppConfig::FLICKER_DURATION_DEFAULT, int baseInitialDelay = 0);

    // Static method to run the flicker/fade effect for a vector of FChars on stdscr
    static void runEffectOnStdscr(std::vector<std::unique_ptr<FChar>> &fChars);
};