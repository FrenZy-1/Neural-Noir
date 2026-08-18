// File: LogGuard_Original.h
#pragma once

class LogGuard_Original {  // Renamed to avoid conflict if old one is still in project
   private:
    static bool active;

   public:
    LogGuard_Original();
    ~LogGuard_Original();
    static bool isActive();
};