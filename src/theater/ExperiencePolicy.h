#pragma once

#include <cstdint>

namespace postale::theater {

enum class ExperienceMode {
    Safe,
    Classic,
    Scenic
};

struct ExperiencePreferences {
    ExperienceMode mode{ExperienceMode::Scenic};
    bool reduceMotion{false};
    bool powerSaver{false};
    bool soundsEnabled{true};
    bool externalThemesEnabled{true};
    bool customPostmenEnabled{true};
    std::uint16_t preferredAnimationDurationMs{1200};
};

struct MessageContext {
    bool suspectedPhishing{false};
    bool spamFolder{false};
};

struct ExperienceCapabilities {
    bool animationsEnabled{false};
    bool complexAnimationsEnabled{false};
    bool soundsEnabled{false};
    bool externalThemesEnabled{false};
    bool customPostmenEnabled{false};
    bool richMessagePresentationEnabled{false};
    bool messageSceneEnabled{false};
    bool remoteContentAutoLoadEnabled{false};
    std::uint16_t maximumAnimationDurationMs{0};
};

class ExperiencePolicy {
public:
    static constexpr std::uint16_t hardAnimationLimitMs = 1200;

    [[nodiscard]] static ExperienceCapabilities resolve(
        const ExperiencePreferences& preferences,
        const MessageContext& message = {});
};

} // namespace postale::theater
