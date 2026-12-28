#pragma once

// Best scores of each mission, stored on disk
class HighScores final: public cxx::noncopyable
{
public:
    static const int PlacesCount = 3;

    struct Entry
    {
        std::string mName;
        int mScore = 0;
    };
    using Entries = std::array<Entry, PlacesCount>; // best score is first

    void Load();

    // @param missionSection: Section number in mission file
    const Entries& GetEntries(int missionSection) const;

    // Add new score and save all scores
    // @returns place of score, or -1 when it is too low
    int AddScore(int missionSection, const std::string& name, int score);

private:
    void Save() const;

private:
    std::map<int, Entries> mEntries;
};
