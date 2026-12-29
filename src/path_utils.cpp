#include "stdafx.h"
#include "path_utils.h"

#include <filesystem>

namespace filesystem = std::filesystem;

namespace cxx
{

std::string get_parent_directory(std::string pathto)
{
    filesystem::path sourcePath {pathto};
    return sourcePath.parent_path().generic_string();
}

std::string get_file_extension(std::string pathto)
{
    filesystem::path sourcePath {pathto};
    return sourcePath.extension().generic_string();
}

std::string get_executable_path()
{
#if (OS_NAME == OS_WINDOWS)
    char buffer[MAX_PATH + 1];
    int count = ::GetModuleFileNameA(NULL, buffer, MAX_PATH);
    return std::string(buffer, (count > 0) ? count : 0);
#elif (OS_NAME == OS_LINUX)
    char buffer[PATH_MAX];
    ssize_t count = readlink("/proc/self/exe", buffer, PATH_MAX);
    return std::string(buffer, (count > 0) ? count : 0);
#elif (OS_NAME == OS_MACOS)
    char buffer[PATH_MAX];
    uint32_t count = sizeof(buffer);
    if (_NSGetExecutablePath(buffer, &count) == 0) {
        char resolved[PATH_MAX];
        if (realpath(buffer, resolved) != nullptr)
        {
            return std::string(resolved);
        }
        return std::string(buffer);
    }
    return std::string();
#elif defined(__EMSCRIPTEN__)
    return std::string(); // game data is in root directory
#else
    debug_assert(false);
    return std::string();
#endif
}

bool is_file_exists(std::string pathto)
{
    filesystem::path sourcePath {pathto};
    return filesystem::is_regular_file(pathto);
}

bool find_file_ignore_case(const std::string& directory, const std::string& fileName, std::string& fullPath)
{
    filesystem::path currentPath {directory};
    for (const filesystem::path& namePart: filesystem::path {fileName})
    {
        // exact name has priority
        if (filesystem::exists(currentPath / namePart))
        {
            currentPath /= namePart;
            continue;
        }

        if (!filesystem::is_directory(currentPath))
            return false;

        bool isFound = false;
        for (const filesystem::directory_entry& entry: filesystem::directory_iterator(currentPath))
        {
            if (cxx_stricmp(entry.path().filename().string().c_str(), namePart.string().c_str()) == 0)
            {
                currentPath = entry.path();
                isFound = true;
                break;
            }
        }
        if (!isFound)
            return false;
    }

    if (!filesystem::is_regular_file(currentPath))
        return false;

    fullPath = currentPath.generic_string();
    return true;
}

bool is_directory_exists(std::string pathto)
{
    filesystem::path sourcePath {pathto};
    return filesystem::is_directory(pathto);
}

bool ensure_path_exists(std::string pathto)
{
    filesystem::path sourcePath {pathto};
    return filesystem::create_directories(sourcePath);
}

void enum_files(std::string pathto, enum_files_proc enumproc)
{
    filesystem::path sourcePath {pathto};
    if (!filesystem::exists(sourcePath))
        return;

    filesystem::directory_iterator iter_directory_end;
    for (filesystem::directory_iterator iter_directory(sourcePath);
        iter_directory != iter_directory_end; ++iter_directory)
    {
        const filesystem::path& currentFile = iter_directory->path();
        enumproc(currentFile.filename().generic_string());
    }
}

} // namespace cxx
