#ifndef VALANNAMEDAYS_HH
#define VALANNAMEDAYS_HH

#include <string>
#include <vector>
#include <map>

class ValanNameDays {
  public:
    bool load(const std::string &filename);

    std::vector<std::string> lookup(int month, int day) const;

  private:
    std::map<int, std::vector<std::string>> m_names;

    static bool validDate(int month, int day);
};

#endif
