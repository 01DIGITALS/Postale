#include "packs/PackPreview.h"

#include <algorithm>

namespace postale::packs {

PackPreview makePreview(const PackManifest& manifest)
{
    const bool hasPreview = std::ranges::any_of(
        manifest.assets,
        [](const PackAsset& asset) {
            return asset.path == "preview.png"
                && asset.mediaType == "image/png";
        });
    return {
        .packId = manifest.packId,
        .name = manifest.name,
        .version = manifest.version,
        .description = manifest.description,
        .author = manifest.author,
        .license = manifest.license,
        .hasPreviewImage = hasPreview,
    };
}

} // namespace postale::packs
