// =================================================================================
// File: Clock.cpp (Defines the timestamp manager)
// =================================================================================
#include "Clock.h"

Clock::Clock() : yearsAfterVf(1525), years(3525), days(15), hours(7), minutes(0) {}

long long Clock::getYears() const { return years; }
long long Clock::getDays() const { return days; }
long long Clock::getHours() const { return hours; }
long long Clock::getMinutes() const { return minutes; }

std::string Clock::getCurrentTimeString() const {
    std::stringstream ss;
    ss << std::setw(2) << std::setfill('0') << hours << ":" << std::setw(2) << std::setfill('0')
       << minutes << " - " << years << ", Day " << std::setw(3) << std::setfill('0') << days
       << " | " << yearsAfterVf << " PVF";
    return ss.str();
}

void Clock::advanceTime(long long minutesToAdvance) {
    if (minutesToAdvance <= 0) return;
    minutes += minutesToAdvance;
    checkTimeInternal();
}

void Clock::checkTimeInternal() {
    if (minutes >= minutesPerHour) {
        long long gainedHours = minutes / minutesPerHour;
        minutes %= minutesPerHour;
        hours += gainedHours;
    }

    if (hours >= hoursPerDay) {
        long long gainedDays = hours / hoursPerDay;
        hours %= hoursPerDay;
        days += gainedDays;
    }

    if (days >= daysPerYear) {  // Assuming day 1 is start, so >= handles crossing 500 to 0/1
        long long gainedYears = days / daysPerYear;
        days %= daysPerYear;
        if (days == 0 && gainedYears > 0) {  // If it was exactly 500, 1000 etc.
            days = daysPerYear;              // Show as day 500 of previous year
            years += (gainedYears - 1);
        } else {
            years += gainedYears;
        }
        yearsAfterVf += gainedYears;  // PVF always increments
    }
}