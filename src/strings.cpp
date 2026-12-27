#include "stdafx.h"
#include "strings.h"

namespace cxx
{

bool has_suffix(const char* string_a, const char* suffix_string)
{
    if (string_a == nullptr || *string_a == 0 || 
        suffix_string == nullptr ||  *suffix_string == 0)
    {
        return false;
    }

    for (; *string_a; ++string_a)
    {
        if (strcmp(string_a, suffix_string) == 0)
            return true;
    }
    return false;
}

const char* va(const char* format_string, ...)
{
    va_list argptr;

    static int scope_index = 0;
    static char string_buffers[4][16384]; // in case called by nested functions

    char *current_buffer = string_buffers[scope_index];
    scope_index = (scope_index + 1) & 3;

    va_start(argptr, format_string);
    vsprintf(current_buffer, format_string, argptr);
    va_end(argptr);

    return current_buffer;
}

void trim_left(std::string& input_string)
{
    input_string.erase(input_string.begin(), std::find_if(input_string.begin(), input_string.end(), 
        [](char ch) 
        {
            return !is_space(ch);
        }));
}

void trim_right(std::string& input_string)
{
    input_string.erase(std::find_if(input_string.rbegin(), input_string.rend(), 
        [](char ch) 
        {
            return !is_space(ch);
        }).base(), input_string.end());
}

void trim(std::string& input_string)
{
    trim_right(input_string);
    trim_left(input_string);
}

} // namespace cxx