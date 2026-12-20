#ifndef VALANMOON_HH
#define VALANMOON_HH

namespace ValanMoon {

// Phase from 0.0 to 1.0.
// 0.00 = New moon
// 0.25 = First quarter
// 0.50 = Full moon
// 0.75 = Last quarter

double phase(int year, int month, int day);

double illumination(double phase);

bool waxing(double phase);

const char *phaseName(double phase);

} // namespace ValanMoon

#endif