#pragma once

#include <filesystem>
#include <string_view>

namespace postale::platform {

class AppPaths {
public:
    [[nodiscard]] static std::filesystem::path stateDirectory(
        std::string_view xdgStateHome,
        std::string_view homeDirectory);

    [[nodiscard]] static std::filesystem::path configDirectory(
        std::string_view xdgConfigHome,
        std::string_view homeDirectory);

    [[nodiscard]] static std::filesystem::path dataDirectory(
        std::string_view xdgDataHome,
        std::string_view homeDirectory);

    [[nodiscard]] static std::filesystem::path accountConfigFile();
    [[nodiscard]] static std::filesystem::path packDirectory();
    [[nodiscard]] static std::filesystem::path logDirectory();
};

} // namespace postale::platform
