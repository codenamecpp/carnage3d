#include "stdafx.h"
#include "ConsoleVar.h"

//////////////////////////////////////////////////////////////////////////

Cvar::Cvar(const std::string& cvarName, const std::string& description, CvarFlags cvarFlags)
    : mName(cvarName)
    , mDescription(description)
    , mCvarFlags(cvarFlags)
{
}

Cvar::~Cvar()
{
}

void Cvar::CallWithParams(const std::string& params)
{
    if (IsVoid() || !params.empty())
    {
        // try set new value
        SetFromString(params, eCvarSetMethod_Console);
    }
    else
    {
        // print cvar info
        std::string currValue;
        GetPrintableValue(currValue);

        std::string defaultValue;
        GetPrintableDefaultValue(defaultValue);

        gConsole.LogMessage(eLogMessage_Info, "Current value: '%s', default value: '%s', description: '%s'",
            currValue.c_str(), defaultValue.c_str(), mDescription.c_str());
    }
}

bool Cvar::SetFromString(const std::string& input, eCvarSetMethod setMethod)
{
    if (setMethod == eCvarSetMethod_Console)
    {
        debug_assert(!IsHidden());
    }
    // check rom access
    if (IsReadonly() && (setMethod != eCvarSetMethod_Config))
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot change '%s', it is readonly", mName.c_str());
        return false;
    }
    // check init only access
    if (IsInit() && (setMethod == eCvarSetMethod_Console))
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot change '%s', it is write protected", mName.c_str());
        return false;
    }

    bool isChanged = false;
    bool isSuccess = DeserializeValue(input, isChanged);
    if (isSuccess && isChanged)
    {
        SetModified();

        if (IsRequiresAppRestart() && (setMethod == eCvarSetMethod_Console))
        {
            gConsole.LogMessage(eLogMessage_Info, "New value of '%s' will be applied after app restart", mName.c_str());
        }
    }
    return isSuccess;
}

void Cvar::SaveCvar(cxx::json_document_node rootNode) const
{
    std::string printableValue;
    GetPrintableValue(printableValue);

    cxx::json_document_node node = rootNode.create_string_node(mName, printableValue);
    debug_assert(node);
}

bool Cvar::LoadCvar(cxx::json_document_node rootNode)
{
    std::string printableValue;
    if (!cxx::json_get_attribute(rootNode, mName, printableValue))
        return false;

    return SetFromString(printableValue, eCvarSetMethod_Config);
}

void Cvar::PrintInfo()
{
    std::string cvarInfo;
    cvarInfo += mName;
    if (IsModified())
    {
        cvarInfo += "*";
    }
    cvarInfo += " [";
    if (IsArchive())
    {
        cvarInfo += " ";
        cvarInfo += "archieve";
    }
    if (IsReadonly())
    {
        cvarInfo += " ";
        cvarInfo += "readonly"; 
    }
    if (IsInit())
    {
        cvarInfo += " ";
        cvarInfo += "init";
    }
    if (IsHidden())
    {
        cvarInfo += " ";
        cvarInfo += "hidden";
    }
    if (IsString())
    {
        cvarInfo += " ";
        cvarInfo += "string";
    }
    if (IsBool())
    {
        cvarInfo += " ";
        cvarInfo += "bool";
    }
    if (IsEnum())
    {
        cvarInfo += " ";
        cvarInfo += "enum";
    }
    if (IsInt())
    {
        cvarInfo += " ";
        cvarInfo += "int";
    }
    if (IsFloat())
    {
        cvarInfo += " ";
        cvarInfo += "float";
    }
    if (IsPoint())
    {
        cvarInfo += " ";
        cvarInfo += "point";
    }
    cvarInfo += " ]";
    gConsole.LogMessage(eLogMessage_Info, cvarInfo.c_str());
}

//////////////////////////////////////////////////////////////////////////

CvarBoolean::CvarBoolean(const std::string& cvarName, bool cvarValue, const std::string& description, CvarFlags cvarFlags) 
    : Cvar(cvarName, description, cvarFlags | CvarFlags_TypeBool)
    , mValue(cvarValue)
    , mDefaultValue(cvarValue)
{
}

void CvarBoolean::GetPrintableValue(std::string& output) const
{
    output = mValue ? "true" : "false";
}

void CvarBoolean::GetPrintableDefaultValue(std::string& output) const
{
    output = mDefaultValue ? "true" : "false";
}

bool CvarBoolean::DeserializeValue(const std::string& input, bool& valueChanged)
{
    bool prevValue = mValue;
    if (input == "true" || input == "1")
    {
        mValue = true;
    }
    else if (input == "false" || input == "0")
    {
        mValue = false;
    }
    else 
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot parse bool value");
        return false;
    }
    valueChanged = (prevValue != mValue);
    return true;
}

//////////////////////////////////////////////////////////////////////////

CvarString::CvarString(const std::string& cvarName, const std::string& cvarValue, const std::string& description, CvarFlags cvarFlags) 
    : Cvar(cvarName, description, cvarFlags | CvarFlags_TypeString)
    , mValue(cvarValue)
    , mDefaultValue(cvarValue)
{
}

void CvarString::GetPrintableValue(std::string& output) const
{
    output = mValue;
}

void CvarString::GetPrintableDefaultValue(std::string& output) const
{
    output = mDefaultValue;
}

bool CvarString::DeserializeValue(const std::string& input, bool& valueChanged)
{
    valueChanged = (input != mValue);
    if (valueChanged)
    {
        mValue = input;
    }
    return true;
}

//////////////////////////////////////////////////////////////////////////

CvarInt::CvarInt(const std::string& cvarName, int cvarValue, int cvarMin, int cvarMax, const std::string& description, CvarFlags cvarFlags)
    : Cvar(cvarName, description, cvarFlags | CvarFlags_TypeInt)
    , mValue(cvarValue)
    , mDefaultValue(cvarValue)
    , mMinValue(cvarMin)
    , mMaxValue(cvarMax)
{
}

CvarInt::CvarInt(const std::string& cvarName, int cvarValue, const std::string& description, CvarFlags cvarFlags)
    : Cvar(cvarName, description, cvarFlags | CvarFlags_TypeInt)
    , mValue(cvarValue)
    , mDefaultValue(cvarValue)
    , mMinValue(std::numeric_limits<int>::min())
    , mMaxValue(std::numeric_limits<int>::max())
{
}

void CvarInt::GetPrintableValue(std::string& output) const
{
    output = cxx::va("%d", mValue);
}

void CvarInt::GetPrintableDefaultValue(std::string& output) const
{
    output = cxx::va("%d", mDefaultValue);
}

bool CvarInt::DeserializeValue(const std::string& input, bool& valueChanged)
{
    int prevValue = mValue;
    int newValue = 0;
    if (::sscanf(input.c_str(), "%d", &newValue) < 1)
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot parse integer value");
        return false;
    }
    mValue = glm::clamp(newValue, mMinValue, mMaxValue);
    if (mValue != newValue)
    {
        gConsole.LogMessage(eLogMessage_Debug, "Integer value %d is not within range [%d..%d]", newValue, mMinValue, mMaxValue);
    }
    valueChanged = (prevValue != mValue);
    return true;
}

//////////////////////////////////////////////////////////////////////////

CvarFloat::CvarFloat(const std::string& cvarName, float cvarValue, float cvarMin, float cvarMax, const std::string& description, CvarFlags cvarFlags)
    : Cvar(cvarName, description, cvarFlags | CvarFlags_TypeFloat)
    , mValue(cvarValue)
    , mDefaultValue(cvarValue)
    , mMinValue(cvarMin)
    , mMaxValue(cvarMax)
{
}

CvarFloat::CvarFloat(const std::string& cvarName, float cvarValue, const std::string& description, CvarFlags cvarFlags)
    : Cvar(cvarName, description, cvarFlags | CvarFlags_TypeFloat)
    , mValue(cvarValue)
    , mDefaultValue(cvarValue)
    , mMinValue(std::numeric_limits<float>::min())
    , mMaxValue(std::numeric_limits<float>::max())
{
}

void CvarFloat::GetPrintableValue(std::string& output) const
{
    output = cxx::va("%.3f", mValue);
}

void CvarFloat::GetPrintableDefaultValue(std::string& output) const
{
    output = cxx::va("%.3f", mDefaultValue);
}

bool CvarFloat::DeserializeValue(const std::string& input, bool& valueChanged)
{
    float prevValue = mValue;
    float newValue = 0;
    if (::sscanf(input.c_str(), "%f", &newValue) == 0)
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot parse float value");
        return false;
    }
    mValue = glm::clamp(newValue, mMinValue, mMaxValue);
    if (mValue != newValue)
    {
        gConsole.LogMessage(eLogMessage_Debug, "Float value %.3f is not within range [%.3f..%.3f]", newValue, mMinValue, mMaxValue);
    }
    valueChanged = (prevValue != mValue);
    return true;
}

//////////////////////////////////////////////////////////////////////////

CvarPoint::CvarPoint(const std::string& cvarName, const Point& cvarValue, const std::string& description, CvarFlags cvarFlags)
    : Cvar(cvarName, description, cvarFlags | CvarFlags_TypePoint)
    , mValue(cvarValue)
    , mDefaultValue(cvarValue)
{
}

void CvarPoint::GetPrintableValue(std::string& output) const
{
    output = cxx::va("%d %d", mValue.x, mValue.y);
}

void CvarPoint::GetPrintableDefaultValue(std::string& output) const
{
    output = cxx::va("%d %d", mDefaultValue.x, mDefaultValue.y);
}

bool CvarPoint::DeserializeValue(const std::string& input, bool& valueChanged)
{
    Point prevValue = mValue;
    Point newValue;
    if (::sscanf(input.c_str(), "%d %d", &newValue.x, &newValue.y) < 2)
    {
        gConsole.LogMessage(eLogMessage_Warning, "Cannot parse point2 value, expect 2 ints, for example: 0 42");
        return false;
    }

    valueChanged = (prevValue != newValue);
    if (valueChanged)
    {
        mValue = newValue;
    }
    return true;
}

//////////////////////////////////////////////////////////////////////////

CvarVoid::CvarVoid(const std::string& cvarName, const std::string& description, CvarFlags cvarFlags)
    : Cvar(cvarName, description, cvarFlags | CvarFlags_TypeVoid)
{
}

void CvarVoid::GetPrintableValue(std::string& output) const
{
    output.clear();
}

void CvarVoid::GetPrintableDefaultValue(std::string& output) const
{
    output.clear();
}

bool CvarVoid::DeserializeValue(const std::string& input, bool& valueChanged)
{
    valueChanged = true;
    return true;
}