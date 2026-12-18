#ifndef CLOCK_H
#define CLOCK_H

#include <string>
using namespace std;

// Time and date helpers.
// - Times (like "locked until") are saved as seconds.
// - Dates (like "permit expires on") are saved as a day number (days since 1970-01-01),
//   so adding 120 days to a date is just: date + 120
class Clock {
private:
    static long long offset;      // used by the tests to move time forward

public:
    static long long now();                   // current time in seconds
    static void moveForward(long long seconds);
    static int today();                       // today's day number
    static int dayOf(long long seconds);      // the day of a time
    static int makeDay(int year, int month, int day);
    static int parseDate(string text);        // "2026-12-20" -> day number, -1 if wrong
    static string dateText(int day);          // day number -> "2026-12-20"
    static string timeText(long long seconds);// seconds -> "2026-12-20 14:05"
};

#endif
