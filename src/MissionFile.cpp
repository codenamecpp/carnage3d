#include "stdafx.h"
#include "MissionFile.h"

class MissionTextReader
{
public:
    explicit MissionTextReader(const char* text)
        : mCursor(text)
    {
    }

    bool IsAtEnd()
    {
        SkipSpaces();
        return (*mCursor == '\0');
    }

    int ReadLineNumber()
    {
        SkipSpaces();
        return ReadDigits();
    }

    int ReadFlag()
    {
        char c = *mCursor;
        if (c == '\0')
            return -1;

        do
        {
            if (c == '(')
                return -1;

            c = *(++mCursor);
        } while (c == ' ');

        return (c == '(') ? -1 : (c - '0');
    }

    // the separator search does not stop at the end of the line same as the original parser
    bool ReadPosition(glm::ivec3& position)
    {
        if (!SkipPast('('))
            return false;
        SkipSpaces();
        position.x = ReadDigits();

        if (!SkipPast(','))
            return false;
        SkipSpaces();
        position.y = ReadDigits();

        if (!SkipPast(','))
            return false;
        SkipSpaces();
        position.z = ReadDigits();

        return SkipPast(')');
    }

    std::string ReadWord()
    {
        SkipSpaces();
        const char* wordStart = mCursor;
        while ((*mCursor != '\0') && !cxx::is_space(*mCursor))
        {
            ++mCursor;
        }
        return std::string(wordStart, mCursor);
    }

    bool ReadNumber(int& value)
    {
        while (*mCursor == ' ')
        {
            ++mCursor;
            SkipComment();
        }
        if (*mCursor == '\0')
            return false;

        const char nextChar = mCursor[1];
        const bool isLastChar = (nextChar == '\n') || (nextChar == '\r') || (nextChar == '\t') || (*mCursor == '(');
        if (isLastChar && (*mCursor != '-') && !IsDigit(*mCursor))
            return false;

        value = ReadDigits();
        return true;
    }

private:
    static bool IsDigit(char c) { return (c >= '0') && (c <= '9'); }

    void SkipSpaces()
    {
        while (cxx::is_space(*mCursor))
        {
            ++mCursor;
            SkipComment();
        }
    }

    void SkipComment()
    {
        if (*mCursor != '{')
            return;

        while ((*mCursor != '\0') && (*mCursor != '}'))
        {
            ++mCursor;
        }
        if (*mCursor == '}')
        {
            ++mCursor;
        }
    }

    int ReadDigits()
    {
        bool isNegative = false;
        if (*mCursor == '-')
        {
            isNegative = true;
            ++mCursor;
        }
        unsigned int value = 0;
        while (IsDigit(*mCursor))
        {
            value = (value * 10) + (*mCursor - '0');
            ++mCursor;
        }
        return (int) (isNegative ? (0u - value) : value);
    }

    bool SkipPast(char c)
    {
        const char* found = ::strchr(mCursor, c);
        if (found == nullptr)
            return false;

        mCursor = found + 1;
        return true;
    }

private:
    const char* mCursor;
};

static const int HeaderNumbersCount = 6;

static int GetExtraParamsCount(eMissionObjectType objectType)
{
    switch (objectType)
    {
        case eMissionObjectType_Door:
        case eMissionObjectType_Barrier:
        case eMissionObjectType_OneTrigger:
        case eMissionObjectType_DumMissionTrig:
        case eMissionObjectType_CorrectModTrig:
        case eMissionObjectType_CorrectCarTrig:
        case eMissionObjectType_CarDestroyTrig:
        case eMissionObjectType_BasicBarrier:
            return 1;

        case eMissionObjectType_ModelBarrier:
        case eMissionObjectType_GtaDemand:
            return 2;

        case eMissionObjectType_ModelDoor:
            return 3;

        default:
            break;
    }
    return 0;
}

bool MissionFile::LoadSection(const std::string& fileName, int sectionNumber)
{
    Clear();

    std::string fileText;
    if (!gFiles.ReadTextFile(fileName, fileText))
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot read mission file '%s'", fileName.c_str());
        return false;
    }

    const std::string sectionName = cxx::va("[%d]", sectionNumber);
    const size_t sectionStart = fileText.find(sectionName);
    if (sectionStart == std::string::npos)
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot find mission section %s in '%s'", sectionName.c_str(), fileName.c_str());
        return false;
    }
    const size_t textStart = sectionStart + sectionName.length();
    const std::string sectionText = fileText.substr(textStart, fileText.find('[', textStart) - textStart);

    const char* cursor = sectionText.c_str();
    std::string headerFields[4];
    for (std::string& headerField: headerFields)
    {
        const char* fieldEnd = ::strchr(cursor, ',');
        if (fieldEnd == nullptr)
        {
            gConsole.LogMessage(eLogMessage_Warning, "Invalid header of mission section %s in '%s'", sectionName.c_str(), fileName.c_str());
            return false;
        }
        headerField.assign(cursor, fieldEnd);
        cxx::trim(headerField);
        cursor = fieldEnd + 1;
    }
    mMapName = headerFields[2];
    mStyleNumber = ::atoi(headerFields[3].c_str());

    MissionTextReader reader(cursor);

    for (int inumber = 0; inumber < HeaderNumbersCount; ++inumber)
    {
        reader.ReadLineNumber();
    }

    if (!ReadObjectLines(reader) || !ReadCommandLines(reader))
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot read mission section %s in '%s'", sectionName.c_str(), fileName.c_str());
        Clear();
        return false;
    }
    return true;
}

bool MissionFile::ReadObjectLines(MissionTextReader& reader)
{
    while (!reader.IsAtEnd())
    {
        const int lineNumber = reader.ReadLineNumber();
        if (lineNumber < 0)
            return true;

        if (!ReadObjectLine(reader, lineNumber))
        {
            gConsole.LogMessage(eLogMessage_Warning, "Invalid mission object line %d", lineNumber);
            return false;
        }
    }
    gConsole.LogMessage(eLogMessage_Warning, "Mission has no end of object lines");
    return false;
}

bool MissionFile::ReadCommandLines(MissionTextReader& reader)
{
    while (!reader.IsAtEnd())
    {
        MissionCommandLine commandLine;
        commandLine.mLineNumber = reader.ReadLineNumber();
        if (commandLine.mLineNumber < 0)
            return true;

        cxx::parse_enum(reader.ReadWord().c_str(), commandLine.mCommand);
        for (int& currParam: commandLine.mParams)
        {
            if (!reader.ReadNumber(currParam))
            {
                gConsole.LogMessage(eLogMessage_Warning, "Invalid mission command line %d", commandLine.mLineNumber);
                return false;
            }
        }
        mCommandLines.push_back(commandLine);
    }
    gConsole.LogMessage(eLogMessage_Warning, "Mission has no end of command lines");
    return false;
}

bool MissionFile::ReadObjectLine(MissionTextReader& reader, int lineNumber)
{
    MissionObjectLine objectLine;
    objectLine.mLineNumber = lineNumber;
    objectLine.mFlag = reader.ReadFlag();

    if (!reader.ReadPosition(objectLine.mPosition))
        return false;

    if (!cxx::parse_enum(reader.ReadWord().c_str(), objectLine.mType))
        return false;

    const int paramsCount = 2 + GetExtraParamsCount(objectLine.mType);
    for (int iparam = 0; iparam < paramsCount; ++iparam)
    {
        if (!reader.ReadNumber(objectLine.mParams[iparam]))
            return false;
    }
    mObjectLines.push_back(objectLine);
    return true;
}

const MissionObjectLine* MissionFile::GetObjectLine(int lineNumber) const
{
    for (const MissionObjectLine& currLine: mObjectLines)
    {
        if (currLine.mLineNumber == lineNumber)
            return &currLine;
    }
    return nullptr;
}

const MissionCommandLine* MissionFile::GetStartCommandLine() const
{
    for (const MissionCommandLine& currLine: mCommandLines)
    {
        if (currLine.mCommand == eMissionCommand_Startup)
            return &currLine;
    }
    return nullptr;
}

const MissionCommandLine* MissionFile::GetCommandLine(int lineNumber) const
{
    for (const MissionCommandLine& currLine: mCommandLines)
    {
        if (currLine.mLineNumber == lineNumber)
            return &currLine;
    }
    return nullptr;
}

const MissionCommandLine* MissionFile::GetNextCommandLine(const MissionCommandLine& commandLine) const
{
    const int nextLineNumber = commandLine.mParams[1];
    if (nextLineNumber < 0)
        return nullptr;

    if (nextLineNumber > 0)
        return GetCommandLine(nextLineNumber);

    const MissionCommandLine* lineBelow = &commandLine + 1;
    return (lineBelow <= &mCommandLines.back()) ? lineBelow : nullptr;
}

void MissionFile::Clear()
{
    mMapName.clear();
    mStyleNumber = 0;
    mObjectLines.clear();
    mCommandLines.clear();
}
