#pragma once

#include "pages/inventory/inventory_view_model.hpp"

namespace sysinfo {
class InventoryView {
public:
    explicit InventoryView(InventoryViewModel &model) : model_(model)
    {
    }
    ~InventoryView();
    InventoryView(const InventoryView &)            = delete;
    InventoryView &operator=(const InventoryView &) = delete;
    void create(lv_obj_t *parent, const char *app_name);

private:
    void render();
    void layout();
    void build_navigation(lv_obj_t *body);
    static void click(lv_event_t *event);

    InventoryViewModel &model_;
    lv_obj_t *surface_ = nullptr, *nav_ = nullptr, *detail_ = nullptr, *content_ = nullptr;
    lv_obj_t *brand_ = nullptr, *app_title_ = nullptr, *menu_ = nullptr, *menu_label_ = nullptr;
    lv_obj_t *refresh_ = nullptr, *refresh_label_ = nullptr;
    lv_obj_t *badge_ = nullptr, *title_ = nullptr, *count_ = nullptr, *path_ = nullptr, *time_ = nullptr;
    std::array<lv_obj_t *, categories.size()> nav_items_{};
    bool show_menu_ = false;
    Topic drawn_    = Topic::count;
};
}  // namespace sysinfo
