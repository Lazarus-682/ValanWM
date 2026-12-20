#ifndef VALANHOLIDAYS_HH
#define VALANHOLIDAYS_HH

namespace ValanHolidays {

struct Holiday {
    const char *name;
    bool red_day;
};

// Month: 1-12, day: 1-31.
Holiday lookup(int year, int month, int day);

} // namespace ValanHolidays

#endif
