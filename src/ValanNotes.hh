#ifndef VALANNOTES_HH
#define VALANNOTES_HH

#include <string>
#include <map>

class ValanNotes {
  public:
    bool load(const std::string &filename);
    bool setNote(const std::string &filename, int year, int month, int day,
                 const std::string &text);
    bool hasNote(int year, int month, int day) const;

    std::string lookup(int year, int month, int day) const;

  private:
    std::map<int, std::string> m_notes;
    static bool parseLine(const std::string &line, int &key, std::string &note);
    static bool validDate(int year, int month, int day);
    static int dateKey(int year, int month, int day);
};

#endif