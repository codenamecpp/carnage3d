#pragma once

namespace cxx
{
    // does a varargs printf into a temp buffer, not thread safe
    const char* va(const char *format_string, ...);

    // simple tokenizer for strings
    struct string_tokenizer
    {
    public:
        string_tokenizer(const std::string& source_string)
            : mSourceStringStream(source_string)
        {
        }
        bool get_next(std::string& output_string, char delimiter = '/')
        {
            output_string.clear();
            if (std::getline(mSourceStringStream, output_string, delimiter))
                return true;

            return false;
        }
    private:
        std::stringstream mSourceStringStream;
    };

    //////////////////////////////////////////////////////////////////////////

    struct arguments_parser
    {
    public:
        arguments_parser(const char* args) : mArgsCursor(args)
        { 
        }
        // Parse next argument from input stream
        // @param output: Result
        bool parse_next(int& output);
        bool parse_next(float& output);
        bool parse_next(bool& output);

    public:
        std::string mContent;
        const char* mArgsCursor;
    };

    //////////////////////////////////////////////////////////////////////////
    // test whether string has specific suffix, case sensitive
    bool has_suffix(const char* string_a, const char* suffix_string);

    inline bool is_space(char inchar)
    {
        return inchar == ' ' || inchar == '\n' || inchar == '\t' || inchar == '\r';
    }

    // erase white spaces on left and right of the input string
    void trim_left(std::string& input_string);
    void trim_right(std::string& input_string);
    void trim(std::string& input_string);

    // convert target string to upper case
    // @param string: Target string
    inline std::string upper_string(std::string string)
    {
        ::std::transform(string.begin(), string.end(), string.begin(), ::toupper);
        return string;
    }

} // namespace cxx