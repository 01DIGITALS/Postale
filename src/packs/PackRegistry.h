#pragma once

#include "packs/PackManifest.h"
#include "packs/PackPreview.h"

#include <filesystem>
#include <string_view>
#include <vector>

namespace postale::packs {

struct InstalledPack {
    PackManifest manifest;
    PackPreview preview;
    std::filesystem::path installPath;
    std::string sourceArchiveSha256;
};

class PackRegistry {
public:
    explicit PackRegistry(std::filesystem::path userPackRoot);
    [[nodiscard]] static PackRegistry forCurrentUser();

    [[nodiscard]] bool refresh();
    [[nodiscard]] const std::vector<InstalledPack>& packs() const noexcept;
    [[nodiscard]] std::vector<InstalledPack> activePacks(
        bool safeMode) const;
    [[nodiscard]] const InstalledPack* find(
        std::string_view packId,
        std::string_view version) const;
    [[nodiscard]] const std::vector<std::string>& errors() const noexcept;

private:
    std::filesystem::path root_;
    std::vector<InstalledPack> packs_;
    std::vector<std::string> errors_;
};

} // namespace postale::packs
