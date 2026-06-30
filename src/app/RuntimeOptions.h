#pragma once

#include <string_view>
#include <vector>

namespace postale::app {

struct RuntimeOptions {
    bool safeMode{false};
    bool scenicMode{true};
    bool reduceMotion{false};
    bool powerSaver{false};
    bool mute{false};
    bool previewNewMail{false};

    [[nodiscard]] static RuntimeOptions parse(
        const std::vector<std::string_view>& arguments);
};

} // namespace postale::app
