#include "Logger.h"

#include <chrono>
#include <ctime>

namespace sc3k::hotkeys
{

Logger& Logger::Get()
{
    static Logger instance;
    return instance;
}

bool Logger::Initialize(const std::filesystem::path& path)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (stream_.is_open())
    {
        stream_.close();
    }
    std::error_code ec;
    if (path.has_parent_path())
    {
        std::filesystem::create_directories(path.parent_path(), ec);
    }
    stream_.open(path, std::ios::trunc);
    return stream_.is_open();
}

void Logger::Shutdown()
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (stream_.is_open())
    {
        stream_.flush();
        stream_.close();
    }
}

void Logger::SetLevel(LogLevel level)
{
    std::lock_guard<std::mutex> lock(mutex_);
    level_ = level;
}

void Logger::Error(std::string_view msg) { Write("ERROR", msg, false); }
void Logger::Warning(std::string_view msg) { Write("WARN ", msg, false); }
void Logger::Info(std::string_view msg) { Write("INFO ", msg, false); }
void Logger::Verbose(std::string_view msg) { Write("DEBUG", msg, true); }

void Logger::Write(const char* tag, std::string_view msg, bool verboseOnly)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (level_ == LogLevel::Off) return;
    if (verboseOnly && level_ != LogLevel::Verbose) return;
    if (!stream_.is_open()) return;

    const auto now = std::chrono::system_clock::now();
    const std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tmBuf{};
#if defined(_WIN32)
    localtime_s(&tmBuf, &t);
#else
    localtime_r(&t, &tmBuf);
#endif
    char ts[32] = {};
    std::strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", &tmBuf);
    stream_ << '[' << ts << "] [" << tag << "] " << msg << '\n';
    stream_.flush();
}

} // namespace sc3k::hotkeys
