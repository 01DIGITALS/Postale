#pragma once

#include "theater/EffectTypes.h"

#include <cstdint>
#include <functional>
#include <mutex>
#include <string>
#include <unordered_map>

namespace postale::theater {

struct ScenicEvent {
    ScenicEventType type{ScenicEventType::Unknown};
    std::string accountId;
    FolderType folderType{FolderType::Unknown};
    MessageTrustLevel messageTrustLevel{MessageTrustLevel::Unknown};
    std::uint32_t unreadCount{0};
    bool isSpam{false};
    bool isPhishingSuspected{false};
};

class ScenicEventBus {
public:
    using SubscriptionId = std::uint64_t;
    using Handler = std::function<void(const ScenicEvent&)>;

    [[nodiscard]] SubscriptionId subscribe(Handler handler);
    [[nodiscard]] bool unsubscribe(SubscriptionId subscriptionId);
    [[nodiscard]] bool publish(const ScenicEvent& event) const;
    [[nodiscard]] std::size_t subscriberCount() const;

private:
    mutable std::mutex mutex_;
    mutable std::unordered_map<SubscriptionId, Handler> handlers_;
    SubscriptionId nextSubscriptionId_{1};
};

} // namespace postale::theater
