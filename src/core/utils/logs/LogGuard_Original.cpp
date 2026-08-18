// File: LogGuard_Original.cpp
#include "LogGuard_Original.h"

bool LogGuard_Original::active = false;

LogGuard_Original::LogGuard_Original() { active = true; }
LogGuard_Original::~LogGuard_Original() { active = false; }
bool LogGuard_Original::isActive() { return active; }