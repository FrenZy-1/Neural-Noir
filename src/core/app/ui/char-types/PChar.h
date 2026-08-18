// =================================================================================
// File: PChar.h
// Description: Base class for a printable character with position.
// =================================================================================
#pragma once

#include <memory>  // For std::unique_ptr
#include <string>
#include <vector>

// Basic character with position
class PChar {
   protected:
    char originalChar;
    int yPos;
    int xPos;

   public:
    PChar(char character = ' ', int y = 0, int x = 0);
    virtual ~PChar() = default;  // Important for proper cleanup of derived classes

    char getChar() const;
    int getY() const;
    int getX() const;

    // Static factory method (optional, FChar has its own)
    static std::vector<std::unique_ptr<PChar>> createFromString(const std::string &text, int startY,
                                                                int startX);
};