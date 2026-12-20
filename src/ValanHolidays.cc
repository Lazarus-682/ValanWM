#include "ValanHolidays.hh"

#include <ctime>

namespace {

struct Date {
    int year;
    int month;
    int day;
};

// Gregorian Easter calculation.
Date easterSunday(int year) {
    const int a = year % 19;
    const int b = year / 100;
    const int c = year % 100;
    const int d = b / 4;
    const int e = b % 4;
    const int f = (b + 8) / 25;
    const int g = (b - f + 1) / 3;
    const int h = (19 * a + b - d - g + 15) % 30;
    const int i = c / 4;
    const int k = c % 4;
    const int l = (32 + 2 * e + 2 * i - h - k) % 7;
    const int m = (a + 11 * h + 22 * l) / 451;
    const int n = h + l - 7 * m + 114;

    return {year, n / 31, n % 31 + 1};
}

Date addDays(Date date, int offset) {
    std::tm t = {};

    t.tm_year = date.year - 1900;
    t.tm_mon = date.month - 1;
    t.tm_mday = date.day + offset;
    t.tm_hour = 12;
    t.tm_isdst = -1;

    std::mktime(&t);

    return {t.tm_year + 1900, t.tm_mon + 1, t.tm_mday};
}

int weekday(Date date) {
    std::tm t = {};

    t.tm_year = date.year - 1900;
    t.tm_mon = date.month - 1;
    t.tm_mday = date.day;
    t.tm_hour = 12;
    t.tm_isdst = -1;

    std::mktime(&t);

    return t.tm_wday;
}

bool sameDate(Date a, Date b) {
    return a.year == b.year && a.month == b.month && a.day == b.day;
}

} // namespace

namespace ValanHolidays {

Holiday lookup(int year, int month, int day) {

    const Date date = {year, month, day};
    const int wd = weekday(date);

    // Fixed public holidays.
    if (month == 1 && day == 1)
        return {"Nyårsdagen", true};

    if (month == 1 && day == 6)
        return {"Trettondedag jul", true};

    if (month == 5 && day == 1)
        return {"Första maj", true};

    if (month == 6 && day == 6)
        return {"Nationaldagen", true};

    if (month == 12 && day == 25)
        return {"Juldagen", true};

    if (month == 12 && day == 26)
        return {"Annandag jul", true};

    // Easter and related holidays.
    const Date easter = easterSunday(year);

    if (sameDate(date, addDays(easter, -2)))
        return {"Långfredagen", true};

    if (sameDate(date, addDays(easter, -1)))
        return {"Påskafton", false};

    if (sameDate(date, easter))
        return {"Påskdagen", true};

    if (sameDate(date, addDays(easter, 1)))
        return {"Annandag påsk", true};

    if (sameDate(date, addDays(easter, 39)))
        return {"Kristi himmelsfärdsdag", true};

    if (sameDate(date, addDays(easter, 48)))
        return {"Pingstafton", false};

    if (sameDate(date, addDays(easter, 49)))
        return {"Pingstdagen", true};

    // Midsummer.
    if (month == 6 && day >= 19 && day <= 25 && wd == 5)
        return {"Midsommarafton", false};

    if (month == 6 && day >= 20 && day <= 26 && wd == 6)
        return {"Midsommardagen", true};

    // All Saints' Day.
    if (wd == 6 && ((month == 10 && day == 31) || (month == 11 && day <= 6)))
        return {"Alla helgons dag", true};

    // Traditional celebrations.
    if (month == 4 && day == 30)
        return {"Valborgsmässoafton", wd == 0};

    if (month == 12 && day == 13)
        return {"Lucia", wd == 0};

    if (month == 12 && day == 24)
        return {"Julafton", wd == 0};

    if (month == 12 && day == 31)
        return {"Nyårsafton", wd == 0};

    // All Sundays are public holidays.
    return {nullptr, wd == 0};
}

} // namespace ValanHolidays
