#include "Log.h"

#include "spdlog/spdlog.h"
#include "spdlog/sinks/stdout_color_sinks.h"
#include "spdlog/sinks/basic_file_sink.h"

#include "Core/FileUtils.h"

#include <filesystem>
#include <chrono>
#include <unordered_map>

using namespace DarrJorge;
namespace fs = std::filesystem;

namespace
{
const std::unordered_map<LogVerbosity, spdlog::level::level_enum> c_verbosityMap = {{LogVerbosity::NoLogging, spdlog::level::off},
    {LogVerbosity::Display, spdlog::level::info}, {LogVerbosity::Warning, spdlog::level::warn}, {LogVerbosity::Error, spdlog::level::err},
    {LogVerbosity::Log, spdlog::level::info}, {LogVerbosity::Fatal, spdlog::level::critical}};

constexpr const char* c_logPattern = "[%H:%M:%S.%e] [%^%l%$] %v";
const fs::path c_logDirectory = "logs";
constexpr const char* c_logFilePrefix = "Log";
constexpr const char* c_logFileExtension = "txt";
constexpr const char* c_timestampFormat = "{:%Y.%d.%m-%H.%M.%S}";
constexpr size_t c_maxHistoryEntries = 500;
}  // namespace

// pImpl
class Log::Impl
{
public:
    Impl()
    {
        auto consoleLink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
        m_consoleLogger = std::make_unique<spdlog::logger>("console", consoleLink);
        m_consoleLogger->set_pattern(c_logPattern);

        auto fileLink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(makeLogFile().string());
        m_fileLogger = std::make_unique<spdlog::logger>("file", fileLink);
        m_fileLogger->set_pattern(c_logPattern);
    }
    void log(LogVerbosity verbosity, const std::string& message)
    {
        const auto spdLevel = c_verbosityMap.at(verbosity);

        if (verbosity != LogVerbosity::Log && m_consoleLogger->should_log(spdLevel))
        {
            m_consoleLogger->log(spdLevel, message);
        }

        if (m_fileLogger->should_log(spdLevel))
        {
            m_fileLogger->log(spdLevel, message);
        }

        m_history.push_back(message);
        if (m_history.size() > c_maxHistoryEntries)
        {
            m_history.pop_front();
        }

        if (verbosity == LogVerbosity::Fatal)
        {
            PLATFORM_BREAK();
        }
    }

    [[nodiscard]] const std::deque<std::string>& history() const { return m_history; }

private:
    std::unique_ptr<spdlog::logger> m_consoleLogger;
    std::unique_ptr<spdlog::logger> m_fileLogger;
    std::deque<std::string> m_history;

    fs::path makeLogFile() const
    {
        const auto now = std::chrono::system_clock::now();
        const auto nowSeconds = std::chrono::floor<std::chrono::seconds>(now);
        const auto timestamp = std::format(c_timestampFormat, nowSeconds);
        const auto filename = std::format("{}-{}.{}", c_logFilePrefix, timestamp, c_logFileExtension);

        // Next to the executable, so logs do not scatter across whatever the working directory happens to be.
        const fs::path executableDir = FileUtils::executableDirectory();
        const fs::path logDir = executableDir.empty() ? c_logDirectory : executableDir / c_logDirectory;

        std::error_code errorCode;
        fs::create_directories(logDir, errorCode);
        if (errorCode)
        {
            m_consoleLogger->log(spdlog::level::err, std::format("Failed to create log directory: {}", logDir.string()));

            const auto defaultLogDir = fs::current_path() / filename;
            m_consoleLogger->log(spdlog::level::warn, std::format("Will write to file in current directory: {}", defaultLogDir.string()));

            return fs::path(filename);
        }

        return logDir / filename;
    }
};

// interface
Log::Log() : m_impl(std::make_unique<Impl>()) {}
Log::~Log() = default;

void Log::log(
    const LogCategory& category, LogVerbosity verbosity, const std::string& message, bool showLocation, const std::source_location location)
{
    const std::string formatMsg = showLocation
                                      ? std::format("[{}] [{}:{}] {}", category.name(), location.function_name(), location.line(), message)
                                      : std::format("[{}] {}", category.name(), message);

    m_impl->log(verbosity, formatMsg);
}

const std::deque<std::string>& Log::history() const
{
    return m_impl->history();
}