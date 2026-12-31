#pragma once

#include "GameDefs.h"

// Class is responsible for reading and storing game messages
class GameTextsManager final: public cxx::noncopyable
{
public:
    bool Initialize();
    void Deinit();

    // Loads game texts from source file
    bool LoadTexts(const std::string& fileName);

    // Find game text by text identifier
    // @returns default error message on nothing found
    const std::string& GetText(std::string_view textID) const;
    bool HasText(std::string_view textID) const { return FindText(textID) != nullptr; }
    const std::string& GetCrimeText(eCrime crime) const;

    // get game text by id with formatting
    template<typename... TArgs>
    bool GetTextF(std::string_view textID, std::string& outtext, const TArgs& ... args) const;

private:
    const std::string* FindText(std::string_view textID) const;

private:
    std::map<std::string, std::string, std::less<>> mStrings;
    std::string mErrorString;
};

//////////////////////////////////////////////////////////////////////////

template<typename... TArgs>
bool GameTextsManager::GetTextF(std::string_view textID, std::string& outtext, const TArgs& ... args) const
{
    outtext.clear();

    const std::string* resultString = FindText(textID);
    if (resultString == nullptr)
    {
        outtext = mErrorString;
        return false;
    }

    const int stringLength = std::snprintf(nullptr, 0, resultString->c_str(), args...);
    if (stringLength < 0)
    {
        outtext = mErrorString;
        return false;
    }

    outtext.resize(stringLength + 1); // adding 0 to end
    std::snprintf(outtext.data(), outtext.size(), resultString->c_str(), args...);
    outtext.pop_back(); // discard trailing 0
    return true;
}

//////////////////////////////////////////////////////////////////////////

extern GameTextsManager gGameTexts;

//////////////////////////////////////////////////////////////////////////