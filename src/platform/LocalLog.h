#pragma once

#include <filesystem>
#include <string_view>

namespace postale::platform {

class LocalLog {
public:
    explicit LocalLog(std::filesystem::path directory);

    [[nodiscard]] bool write(std::string_view level, std::string_view message) const;
    [[nodiscard]] const std::filesystem::path& filePath() const noexcept;

private:
    std::filesystem::path filePath_;
};

} // namespace postale::platform
