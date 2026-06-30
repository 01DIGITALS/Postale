#include "theater/ScenicEventBus.h"

#include <utility>
#include <vector>

namespace postale::theater {

ScenicEventBus::SubscriptionId ScenicEventBus::subscribe(Handler handler)
{
    if (!handler) {
        return 0;
    }

    std::scoped_lock lock{mutex_};
    const SubscriptionId identifier = nextSubscriptionId_++;
    handlers_.emplace(identifier, std::move(handler));
    return identifier;
}

bool ScenicEventBus::unsubscribe(const SubscriptionId subscriptionId)
{
    std::scoped_lock lock{mutex_};
    return handlers_.erase(subscriptionId) == 1;
}

bool ScenicEventBus::publish(const ScenicEvent& event) const
{
    if (event.type == ScenicEventType::Unknown) {
        return false;
    }

    std::vector<Handler> handlers;
    {
        std::scoped_lock lock{mutex_};
        handlers.reserve(handlers_.size());
        for (const auto& [identifier, handler] : handlers_) {
            static_cast<void>(identifier);
            handlers.push_back(handler);
        }
    }

    bool deliveredWithoutErrors = true;
    for (const auto& handler : handlers) {
        try {
            handler(event);
        } catch (...) {
            deliveredWithoutErrors = false;
        }
    }
    return deliveredWithoutErrors;
}

std::size_t ScenicEventBus::subscriberCount() const
{
    std::scoped_lock lock{mutex_};
    return handlers_.size();
}

} // namespace postale::theater
