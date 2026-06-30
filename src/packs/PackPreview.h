#pragma once

#include "packs/PackManifest.h"

#include <string>

namespace postale::packs {

struct PackPreview {
    std::string packId;
    std::string name;
    std::string version;
    std::string description;
    std::string author;
    std::string license;
    bool hasPreviewImage{false};
};

[[nodiscard]] PackPreview makePreview(const PackManifest& manifest);

} // namespace postale::packs
