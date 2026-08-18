// =================================================================================
// File: Clock.h (Defines the timestamp manager)
// =================================================================================
#pragma once
#include <iomanip>  // For std::setw, std::setfill
#include <sstream>  // For std::stringstream
#include <string>
class Clock {
   private:
    long long yearsAfterVf;  // Added _medlem to match your style if this was from FormatTest
    long long years;
    long long days;
    long long hours;
    long long minutes;

    const long long daysPerYear = 500;
    const long long hoursPerDay = 40;
    const long long minutesPerHour = 60;

    void checkTimeInternal();  // Renamed from checkTime

   public:
    Clock();

    long long getYears() const;    // Made const
    long long getDays() const;     // Made const
    long long getHours() const;    // Made const
    long long getMinutes() const;  // Made const

    // setTime might not be needed if time only advances
    // void setTime(long long y, long long d, long long h, long long m);

    std::string getCurrentTimeString() const;      // Renamed from getTime
    void advanceTime(long long minutesToAdvance);  // Parameter name more descriptive
};
