#include "platform/LocalLog.h"

#include <chrono>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <system_error>

namespace postale::platform {
namespace {

std::string timestamp()
{
    const auto now = std::chrono::system_clock::now();
    const auto time = std::chrono::system_clock::to_time_t(now);
    std::tm localTime{};
#if defined(_WIN32)
    localtime_s(&localTime, &time);
#else
    localtime_r(&time, &localTime);
#endif

    std::ostringstream stream;
    stream << std::put_time(&localTime, "%Y-%m-%dT%H:%M:%S%z");
    return stream.str();
}

} // namespace

LocalLog::LocalLog(std::filesystem::path directory)
    : filePath_{std::move(directory) / "postale.log"}
{
}

bool LocalLog::write(
    const std::string_view level,
    const std::string_view message) const
{
    std::error_code error;
    std::filesystem::create_directories(filePath_.parent_path(), error);
    if (error) {
        return false;
    }

    std::ofstream stream{filePath_, std::ios::app};
    if (!stream) {
        return false;
    }

    stream << timestamp() << " [" << level << "] " << message << '\n';
    return stream.good();
}

const std::filesystem::path& LocalLog::filePath() const noexcept
{
    return filePath_;
}

} // namespace postale::platform
