#include "ValanMoon.hh"

#include <cmath>

namespace {

constexpr double PI = 3.14159265358979323846;

// Mean synodic month in days.
constexpr double SYNODIC_MONTH = 29.530588853;

// Reference new moon: 2000-01-06, approximately 18:14 UTC.
constexpr double REFERENCE_NEW_MOON = 2451550.2597;

double julianDate(int year, int month, int day) {

    if (month <= 2) {
        --year;
        month += 12;
    }

    const int a = year / 100;
    const int b = 2 - a + a / 4;

    return std::floor(365.25 * (year + 4716)) +
           std::floor(30.6001 * (month + 1)) + day + b - 1524.0;
}

} // namespace

namespace ValanMoon {

double phase(int year, int month, int day) {

    const double jd = julianDate(year, month, day);

    const double cycles = (jd - REFERENCE_NEW_MOON) / SYNODIC_MONTH;

    return cycles - std::floor(cycles);
}

double illumination(double phase) {

    return (1.0 - std::cos(2.0 * PI * phase)) / 2.0;
}

bool waxing(double phase) {

    return phase < 0.5;
}

const char *phaseName(double phase) {

    const int index = static_cast<int>(std::floor(phase * 8.0 + 0.5)) % 8;

    static const char *names[] = {
        "Nymåne",   "Tilltagande skära", "Första kvarteret", "Tilltagande måne",
        "Fullmåne", "Avtagande måne",    "Sista kvarteret",  "Avtagande skära"};

    return names[index];
}

} // namespace ValanMoon