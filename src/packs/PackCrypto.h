#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace postale::packs {

class PackCrypto {
public:
    [[nodiscard]] static std::optional<std::string> sha256(
        std::string_view data);
    [[nodiscard]] static std::optional<std::string> sha256File(
        const std::filesystem::path& filePath);
    [[nodiscard]] static bool isSha256(std::string_view value) noexcept;
};

} // namespace postale::packs
