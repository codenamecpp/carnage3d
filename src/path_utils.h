#pragma once

namespace cxx
{
    using enum_files_proc = std::function<void (const std::string&)>;

    // extract parent directory for element
    // @param sourcePath: Path
    std::string get_parent_directory(std::string pathto);

    // extract file extension
    // @param sourcePath: Path
    std::string get_file_extension(std::string pathto);

    // get full path to executable
    std::string get_executable_path();

    // test whether file exists in os
    // @param sourcePath: Path
    bool is_file_exists(std::string pathto);

    // find file in directory, letter case of the name is ignored
    // @param directory: Path of directory
    // @param fileName: File name, can contain subdirectories
    // @param fullPath: Out path with letter case from os
    bool find_file_ignore_case(const std::string& directory, const std::string& fileName, std::string& fullPath);

    // test whether directory exists in os
    // @param sourcePath: Path
    bool is_directory_exists(std::string pathto);

    // create directories in path
    bool ensure_path_exists(std::string pathto);

    // enumerate files and directories at specific location
    // @param pathto: Location
    // @param enumproc: Enumeration callback
    void enum_files(std::string pathto, enum_files_proc enumproc);

} // namespace cxx