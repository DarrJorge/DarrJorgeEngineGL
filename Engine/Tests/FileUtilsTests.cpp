#include <gtest/gtest.h>

#include "Core/FileUtils.h"

#include <filesystem>
#include <fstream>
#include <random>
#include <string>

using namespace DarrJorge;
namespace fs = std::filesystem;

namespace
{
// A fresh, empty directory under the system temp folder, removed again on destruction.
class TempDirectory
{
public:
    TempDirectory()
    {
        std::random_device random;
        m_path = fs::temp_directory_path() / ("DJEngineFileUtilsTest-" + std::to_string(random()));
        fs::create_directories(m_path);
    }

    ~TempDirectory()
    {
        std::error_code errorCode;
        fs::remove_all(m_path, errorCode);
    }

    [[nodiscard]] const fs::path& path() const { return m_path; }

private:
    fs::path m_path;
};
}  // namespace

TEST(FileUtilsTest, ExecutableDirectoryIsTheTestRunnerFolder)
{
    const fs::path directory = FileUtils::executableDirectory();

    ASSERT_FALSE(directory.empty());
    EXPECT_TRUE(fs::is_directory(directory));
    EXPECT_TRUE(directory.is_absolute());
}

TEST(FileUtilsTest, PrefersResourcesNextToExecutable)
{
    TempDirectory executableDir;
    TempDirectory fallbackDir;
    fs::create_directory(executableDir.path() / "Resources");

    EXPECT_EQ(FileUtils::resolveResourcesDirectory(executableDir.path(), fallbackDir.path()), executableDir.path() / "Resources");
}

TEST(FileUtilsTest, FallsBackWhenNothingNextToExecutable)
{
    TempDirectory executableDir;
    TempDirectory fallbackDir;

    EXPECT_EQ(FileUtils::resolveResourcesDirectory(executableDir.path(), fallbackDir.path()), fallbackDir.path());
    EXPECT_EQ(FileUtils::resolveResourcesDirectory({}, fallbackDir.path()), fallbackDir.path());
}

TEST(FileUtilsTest, IgnoresResourcesFileThatIsNotADirectory)
{
    TempDirectory executableDir;
    TempDirectory fallbackDir;
    {
        std::ofstream file(executableDir.path() / "Resources");
        file << "not a folder";
    }

    EXPECT_EQ(FileUtils::resolveResourcesDirectory(executableDir.path(), fallbackDir.path()), fallbackDir.path());
}

TEST(FileUtilsTest, BuildCopiesResourcesNextToBinaries)
{
    // The build copies Resources next to the test runner, so the copy (not the source folder) must be used.
    EXPECT_EQ(FileUtils::resourcesDirectory(), FileUtils::executableDirectory() / "Resources");
    EXPECT_TRUE(fs::exists(FileUtils::resourcePath("Shaders/vertex.shader")));
    EXPECT_TRUE(fs::exists(FileUtils::resourcePath("Textures/circle.png")));
}
