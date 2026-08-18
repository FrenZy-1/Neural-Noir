// =================================================================================
// File: PChar.cpp
// Description: Implementation for PChar.
// =================================================================================
#include "PChar.h"

PChar::PChar(char character, int y, int x) : originalChar(character), yPos(y), xPos(x) {}

char PChar::getChar() const { return originalChar; }

int PChar::getY() const { return yPos; }

int PChar::getX() const { return xPos; }

std::vector<std::unique_ptr<PChar>> PChar::createFromString(const std::string &text, int startY,
                                                            int startX) {
    std::vector<std::unique_ptr<PChar>> pChars;
    int currentX = startX;
    for (char c : text) {
        pChars.push_back(std::make_unique<PChar>(c, startY, currentX++));
    }
    return pChars;
}