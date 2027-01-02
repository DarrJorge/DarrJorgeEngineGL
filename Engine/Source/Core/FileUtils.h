#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace DarrJorge::FileUtils
{
std::string readTextFile(const std::string& path);

// Directory of the running executable, independent of the working directory; empty if it cannot be determined.
// Does not log, so the logger itself can use it.
std::filesystem::path executableDirectory();

// "<executable dir>/Resources" (copied there by the build) when it exists, otherwise the compile-time source
// folder as a development fallback. Resolved once and cached.
const std::filesystem::path& resourcesDirectory();

// Full path of a file inside the resources directory, e.g. resourcePath("Shaders/vertex.shader").
std::string resourcePath(std::string_view relativePath);

// The resolution rule behind resourcesDirectory(), separated so it can be tested.
std::filesystem::path resolveResourcesDirectory(const std::filesystem::path& executableDir, const std::filesystem::path& fallbackDir);
}  // namespace DarrJorge::FileUtils
