#include "ValanNotes.hh"

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <sstream>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

bool ValanNotes::validDate(int year, int month, int day) {

    if (year < 1 || year > 9999 || month < 1 || month > 12 || day < 1)
        return false;

    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    int max_day = days[month - 1];

    const bool leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);

    if (month == 2 && leap)
        ++max_day;

    return day <= max_day;
}

int ValanNotes::dateKey(int year, int month, int day) {

    return year * 10000 + month * 100 + day;
}

namespace {

std::string trimNote(const std::string &text) {
    const auto first = text.find_first_not_of(" \t\r");
    if (first == std::string::npos)
        return {};

    return text.substr(first, text.find_last_not_of(" \t\r") - first + 1);
}
bool replaceNotesFile(const std::string &path, const std::string &contents) {
    std::string temporary = path + ".tmp.XXXXXX";
    const int fd = mkstemp(&temporary[0]);
    if (fd < 0)
        return false;

    std::FILE *file = fdopen(fd, "w");
    if (!file) {
        close(fd);
        std::remove(temporary.c_str());
        return false;
    }

    const bool written =
        std::fwrite(contents.data(), 1, contents.size(), file) == contents.size();
    const bool closed = std::fclose(file) == 0;

    if (written && closed && std::rename(temporary.c_str(), path.c_str()) == 0)
        return true;

    std::remove(temporary.c_str());
    return false;
}
} // namespace

bool ValanNotes::parseLine(const std::string &line, int &key,
                          std::string &note) {
    const auto start = line.find_first_not_of(" \t\r");
    if (start == std::string::npos || line[start] == '#')
        return false;

    std::istringstream input(line);
    int year, month, day;
    char separator1, separator2;

    if (!(input >> year >> separator1 >> month >> separator2 >> day))
        return false;

    if (separator1 != '-' || separator2 != '-' || !validDate(year, month, day))
        return false;

    std::getline(input, note);
    note = trimNote(note);
    key = dateKey(year, month, day);
    return !note.empty();
}

bool ValanNotes::load(const std::string &filename) {
    std::ifstream file(filename);
    if (!file)
        return false;

    std::map<int, std::string> notes;
    std::string line;

    while (std::getline(file, line)) {
        int key;
        std::string note;
        if (parseLine(line, key, note))
            notes[key] = note;
    }

    if (file.bad())
        return false;

    m_notes.swap(notes);
    return true;
}

bool ValanNotes::setNote(const std::string &filename, int year, int month,
                        int day, const std::string &text) {
    if (filename.empty() || !validDate(year, month, day) ||
        text.find_first_of("\r\n") != std::string::npos ||
        text.find('\0') != std::string::npos)
        return false;

    const auto slash = filename.find_last_of('/');
    if (slash != std::string::npos && slash > 0 &&
        mkdir(filename.substr(0, slash).c_str(), 0700) != 0 && errno != EEXIST)
        return false;

    const std::unique_ptr<char, decltype(&std::free)> resolved(
        realpath(filename.c_str(), nullptr), &std::free);
    if (!resolved) {
        struct stat entry;
        if (errno != ENOENT || lstat(filename.c_str(), &entry) == 0)
            return false;
    }

    const std::string path = resolved ? resolved.get() : filename;

    auto closeFile = [](std::FILE *file) { std::fclose(file); };
    const std::unique_ptr<std::FILE, decltype(closeFile)> lock(
        std::fopen((path + ".lock").c_str(), "a"), closeFile);
    if (!lock || flock(fileno(lock.get()), LOCK_EX | LOCK_NB) != 0)
        return false;

    std::ifstream file(path);
    if (!file && errno != ENOENT)
        return false;

    const int key = dateKey(year, month, day);
    std::map<int, std::string> notes;
    std::string contents;
    std::string line;
    bool found = false;

    while (std::getline(file, line)) {
        int line_key;
        std::string note;

        if (parseLine(line, line_key, note)) {
            if (line_key == key) {
                found = true;
                continue;
            }

            notes[line_key] = note;
        }

        contents += line;
        contents += '\n';
    }

    if (file.bad())
        return false;

    const std::string note = trimNote(text);
    if (!note.empty()) {
        char date[32];
        std::snprintf(date, sizeof(date), "%04d-%02d-%02d", year, month, day);
        contents += date;
        contents += ' ';
        contents += note;
        contents += '\n';
        notes[key] = note;
    }

    if ((found || !note.empty()) && !replaceNotesFile(path, contents))
        return false;

    m_notes.swap(notes);
    return true;
}

bool ValanNotes::hasNote(int year, int month, int day) const {

    if (!validDate(year, month, day))
        return false;

    return m_notes.find(dateKey(year, month, day)) != m_notes.end();
}

std::string ValanNotes::lookup(int year, int month, int day) const {

    if (!validDate(year, month, day))
        return {};

    const auto it = m_notes.find(dateKey(year, month, day));

    if (it != m_notes.end())
        return it->second;

    return {};
}