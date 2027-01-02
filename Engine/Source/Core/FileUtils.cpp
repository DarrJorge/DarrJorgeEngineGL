#include "FileUtils.h"
#include "EngineConfig.h"
#include "Log/Log.h"

#include <fstream>
#include <sstream>
#include <system_error>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#include <cstdint>
#include <vector>
#elif defined(__linux__)
#include <unistd.h>
#endif

using namespace DarrJorge;
namespace fs = std::filesystem;

DEFINE_LOG_CATEGORY_STATIC(LogFileUtils);

namespace
{
constexpr const char* c_resourcesFolderName = "Resources";

fs::path executablePath()
{
#if defined(_WIN32)
    std::wstring buffer(MAX_PATH, L'\0');
    for (;;)
    {
        const DWORD length = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
        if (length == 0) return {};
        if (length < buffer.size())
        {
            buffer.resize(length);
            return fs::path(buffer);
        }
        buffer.resize(buffer.size() * 2);  // truncated: retry with a larger buffer
    }
#elif defined(__APPLE__)
    uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);  // reports the required size
    std::vector<char> buffer(size);
    if (_NSGetExecutablePath(buffer.data(), &size) != 0) return {};
    return fs::path(buffer.data());
#elif defined(__linux__)
    std::error_code errorCode;
    fs::path path = fs::read_symlink("/proc/self/exe", errorCode);
    return errorCode ? fs::path{} : path;
#else
    return {};
#endif
}
}  // namespace

std::string FileUtils::readTextFile(const std::string& path)
{
    std::ifstream file(path);
    if (!file.is_open())
    {
        LOG(LogFileUtils, Error, "Failed to open file: {}", path);
        return {};
    }

    std::ostringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

fs::path FileUtils::executableDirectory()
{
    const fs::path path = executablePath();
    if (path.empty()) return {};

    // Resolves symlinks and "..", so the directory is the real install location.
    std::error_code errorCode;
    const fs::path canonical = fs::weakly_canonical(path, errorCode);
    return (errorCode ? path : canonical).parent_path();
}

fs::path FileUtils::resolveResourcesDirectory(const fs::path& executableDir, const fs::path& fallbackDir)
{
    if (!executableDir.empty())
    {
        const fs::path nextToExecutable = executableDir / c_resourcesFolderName;
        std::error_code errorCode;
        if (fs::is_directory(nextToExecutable, errorCode)) return nextToExecutable;
    }

    return fallbackDir;
}

const fs::path& FileUtils::resourcesDirectory()
{
    static const fs::path s_resourcesDirectory = []
    {
        const fs::path executableDir = executableDirectory();
        const fs::path fallbackDir = ENGINE_RESOURCES_DIR;
        const fs::path resolved = resolveResourcesDirectory(executableDir, fallbackDir);

        if (resolved == fallbackDir)
        {
            LOG(LogFileUtils, Warning, "No '{}' folder next to the executable ({}); using the source folder {}", c_resourcesFolderName,
                executableDir.string(), resolved.string());
        }
        else
        {
            LOG(LogFileUtils, Display, "Resources directory: {}", resolved.string());
        }
        return resolved;
    }();

    return s_resourcesDirectory;
}

std::string FileUtils::resourcePath(std::string_view relativePath)
{
    return (resourcesDirectory() / relativePath).string();
}
