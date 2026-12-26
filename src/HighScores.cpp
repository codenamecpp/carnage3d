#include "stdafx.h"
#include "HighScores.h"

static const char* const HighScoresPath = "config/high_scores.json";
static const HighScores::Entries DefaultEntries = {{ {"STEVE", 3}, {"PAUL", 2}, {"BILLY", 1} }};

void HighScores::Load()
{
    mEntries.clear();

    cxx::json_document configDocument;
    if (!gFiles.IsFileExists(HighScoresPath) || !gFiles.ReadConfig(HighScoresPath, configDocument))
        return;

    for (cxx::json_document_node missionNode = configDocument.get_root_node().first_child(); missionNode; missionNode = missionNode.next_sibling())
    {
        Entries entries = DefaultEntries;
        for (int place = 0; place < PlacesCount; ++place)
        {
            if (cxx::json_node_object entryNode = missionNode[std::to_string(place + 1)])
            {
                cxx::json_get_attribute(entryNode, "name", entries[place].mName);
                cxx::json_get_attribute(entryNode, "score", entries[place].mScore);
            }
        }
        mEntries[atoi(missionNode.get_element_name().c_str())] = entries;
    }
}

const HighScores::Entries& HighScores::GetEntries(int missionSection) const
{
    const auto found = mEntries.find(missionSection);
    return (found == mEntries.end()) ? DefaultEntries : found->second;
}

int HighScores::AddScore(int missionSection, const std::string& name, int score)
{
    Entries& entries = mEntries.emplace(missionSection, DefaultEntries).first->second;
    for (int place = 0; place < PlacesCount; ++place)
    {
        if (score > entries[place].mScore)
        {
            std::move_backward(entries.begin() + place, entries.end() - 1, entries.end());
            entries[place] = Entry { name, score };
            Save();
            return place;
        }
    }
    return -1;
}

void HighScores::Save() const
{
    cxx::json_document configDocument;
    configDocument.create_document();
    for (const auto& currMission: mEntries)
    {
        const Entries& entries = currMission.second;
        cxx::json_document_node missionNode = configDocument.get_root_node().create_object_node(std::to_string(currMission.first));
        for (int place = 0; place < PlacesCount; ++place)
        {
            cxx::json_document_node entryNode = missionNode.create_object_node(std::to_string(place + 1));
            entryNode.create_string_node("name", entries[place].mName);
            entryNode.create_numeric_node("score", entries[place].mScore);
        }
    }

    if (!gFiles.SaveConfig(HighScoresPath, configDocument))
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot save high scores");
    }
}
