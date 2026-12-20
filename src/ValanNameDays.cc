#include "ValanNameDays.hh"

#include <fstream>
#include <sstream>
#include <cctype>

bool ValanNameDays::validDate(int month, int day) {

    static const int days[] = {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    return month >= 1 && month <= 12 && day >= 1 && day <= days[month - 1];
}

bool ValanNameDays::load(const std::string &filename) {

    std::ifstream file(filename);

    if (!file)
        return false;

    std::map<int, std::vector<std::string>> names;
    std::string line;

    while (std::getline(file, line)) {

        const auto start = line.find_first_not_of(" \t\r");

        if (start == std::string::npos || line[start] == '#')
            continue;

        std::istringstream input(line);

        int month, day;
        char separator;

        if (!(input >> month >> separator >> day))
            continue;

        if (separator != '-' || !validDate(month, day))
            continue;

        std::string name;
        std::getline(input, name);

        const auto first = name.find_first_not_of(" \t\r");

        if (first == std::string::npos)
            continue;

        const auto last = name.find_last_not_of(" \t\r");

        name = name.substr(first, last - first + 1);

        names[month * 100 + day].push_back(name);
    }

    m_names.swap(names);

    return true;
}

std::vector<std::string> ValanNameDays::lookup(int month, int day) const {

    const auto it = m_names.find(month * 100 + day);

    if (it != m_names.end())
        return it->second;

    return {};
}
