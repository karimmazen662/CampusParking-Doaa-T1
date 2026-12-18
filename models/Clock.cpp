#define _CRT_SECURE_NO_WARNINGS     // Visual Studio: allow localtime() and gmtime()
#include "Clock.h"
#include <ctime>

long long Clock::offset = 0;     // static member is defined outside the class

static string twoDigits(int n) {
    if (n < 10) return "0" + to_string(n);
    return to_string(n);
}

long long Clock::now() {
    return time(0) + offset;
}

void Clock::moveForward(long long seconds) {
    offset += seconds;
}

// Number of days from 1970-01-01 to the given date.
int Clock::makeDay(int year, int month, int day) {
    if (month <= 2) {          // count January and February as months 13 and 14 of the year before
        year--;
        month += 12;
    }
    return 365 * year + year / 4 - year / 100 + year / 400 + (153 * (month - 3) + 2) / 5 + day - 719469;
}

int Clock::dayOf(long long seconds) {
    time_t t = seconds;
    tm* local = localtime(&t);
    return makeDay(local->tm_year + 1900, local->tm_mon + 1, local->tm_mday);
}

int Clock::today() {
    return dayOf(now());
}

int Clock::parseDate(string text) {
    if (text.size() != 10 || text[4] != '-' || text[7] != '-')
        return -1;
    for (int i = 0; i < 10; i++)
        if (i != 4 && i != 7 && (text[i] < '0' || text[i] > '9'))
            return -1;

    int year = stoi(text.substr(0, 4));
    int month = stoi(text.substr(5, 2));
    int day = stoi(text.substr(8, 2));
    if (month < 1 || month > 12 || day < 1 || day > 31)
        return -1;

    int result = makeDay(year, month, day);
    if (dateText(result) != text)        // catches dates like 2026-02-30
        return -1;
    return result;
}

string Clock::dateText(int day) {
    time_t t = day * 86400LL + 43200;    // noon of that day
    tm* d = gmtime(&t);
    return to_string(d->tm_year + 1900) + "-" + twoDigits(d->tm_mon + 1) + "-" + twoDigits(d->tm_mday);
}

string Clock::timeText(long long seconds) {
    time_t t = seconds;
    tm* d = localtime(&t);
    return to_string(d->tm_year + 1900) + "-" + twoDigits(d->tm_mon + 1) + "-" + twoDigits(d->tm_mday) +
           " " + twoDigits(d->tm_hour) + ":" + twoDigits(d->tm_min);
}
