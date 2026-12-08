#pragma once

#include "components/lv_subject.hpp"
#include "pages/inventory/inventory.hpp"

namespace sysinfo {
class InventoryViewModel {
public:
    explicit InventoryViewModel(Inventory inventory = Inventory{});
    void select(Topic topic);
    void refresh();

    const Category &selection() const
    {
        return categories[static_cast<size_t>(topic_)];
    }
    const Report &report() const
    {
        return report_;
    }
    const std::string &updated_at() const
    {
        return updated_at_;
    }
    lv_subject_t *changes()
    {
        return changes_.get();
    }

private:
    Inventory inventory_;
    Topic topic_ = Topic::overview;
    Report report_;
    std::string updated_at_;
    IntSubject changes_{0};
};
}  // namespace sysinfo
