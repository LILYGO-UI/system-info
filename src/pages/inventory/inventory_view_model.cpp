#include "pages/inventory/inventory_view_model.hpp"

#include <ctime>
#include <utility>

namespace sysinfo {
InventoryViewModel::InventoryViewModel(Inventory inventory) : inventory_(std::move(inventory))
{
    refresh();
}

void InventoryViewModel::select(Topic topic)
{
    if (static_cast<size_t>(topic) >= categories.size() || topic == topic_) return;
    topic_ = topic;
    refresh();
}

void InventoryViewModel::refresh()
{
    report_        = inventory_.read(topic_);
    const auto now = std::time(nullptr);
    std::tm local{};
    char time[16]{};
    if (localtime_r(&now, &local)) std::strftime(time, sizeof(time), "%H:%M:%S", &local);
    updated_at_ = time;
    changes_.set(changes_.value() == INT32_MAX ? 0 : changes_.value() + 1);
}
}  // namespace sysinfo
