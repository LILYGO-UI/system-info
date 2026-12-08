#include "pages/inventory/inventory_view.hpp"

#include "components/components.hpp"

#include <cm0/typography.h>

#include <algorithm>
#include <string_view>

namespace sysinfo {
namespace ui = components;
namespace {
// AppKit supplies the Font Awesome glyphs in the composite text font.
constexpr std::array<const char *, categories.size()> icons{"\uf108", "\uf2db", "\uf538", "\uf233", "\uf0a0",
                                                            "\uf1b2", "\uf26c", "\uf030", "\uf0e7", "\uf287",
                                                            "\uf1e6", "\uf126", "\uf1eb", "\uf796", "\uf293"};

void centered_row(lv_obj_t *row)
{
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
}

lv_obj_t *tile(lv_obj_t *parent, const char *icon, int side, int font, bool dark)
{
    auto *tile = ui::box(parent, LV_FLEX_FLOW_ROW);
    lv_obj_set_size(tile, side, side);
    lv_obj_set_style_radius(tile, side / 4, 0);
    lv_obj_set_flex_align(tile, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    ui::fill(tile, dark ? ui::accent : ui::tint);
    return ui::label(tile, icon, font, dark ? ui::paper : ui::accent);
}

void show(lv_obj_t *obj, bool visible)
{
    if (visible)
        lv_obj_remove_flag(obj, LV_OBJ_FLAG_HIDDEN);
    else
        lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
}

void record_card(lv_obj_t *parent, const Record &record)
{
    auto *block = ui::box(parent, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(block, 8, 0);
    auto *head = ui::box(block, LV_FLEX_FLOW_ROW);
    centered_row(head);
    auto *name = ui::label(head, record.title.c_str(), 18, ui::heading);
    lv_obj_set_flex_grow(name, 1);
    if (record.used_percent) {
        const auto percent = std::to_string(*record.used_percent) + "% used";
        ui::label(head, percent.c_str(), 16, ui::accent);
    }
    auto *table = ui::box(block, LV_FLEX_FLOW_COLUMN);
    ui::fill(table, ui::paper);
    ui::edge(table, LV_BORDER_SIDE_FULL);
    lv_obj_set_style_radius(table, 10, 0);
    lv_obj_set_style_pad_hor(table, 14, 0);
    if (record.used_percent) {
        auto *track = ui::box(table, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_top(track, 14, 0);
        auto *bar = lv_bar_create(track);
        lv_obj_remove_style_all(bar);
        lv_obj_set_size(bar, LV_PCT(100), 6);
        ui::fill(bar, ui::tint);
        ui::fill(bar, ui::accent, LV_PART_INDICATOR);
        lv_obj_set_style_radius(bar, 3, 0);
        lv_obj_set_style_radius(bar, 3, LV_PART_INDICATOR);
        lv_bar_set_value(bar, *record.used_percent, LV_ANIM_OFF);
    }
    for (const auto &field : record.fields) {
        auto *row = ui::box(table, LV_FLEX_FLOW_ROW);
        if (&field != &record.fields.back()) ui::edge(row, LV_BORDER_SIDE_BOTTOM);
        lv_obj_set_style_pad_ver(row, 9, 0);
        lv_obj_set_style_pad_column(row, 10, 0);
        auto *key = ui::label(row, field.key.c_str(), 18, ui::muted);
        lv_obj_set_width(key, LV_PCT(32));
        lv_obj_set_style_min_width(key, 116, 0);
        lv_obj_set_style_max_width(key, 190, 0);
        auto *value = ui::label(row, field.value.c_str(), 18, ui::text);
        lv_obj_set_flex_grow(value, 1);
    }
}
}  // namespace

InventoryView::~InventoryView()
{
    if (surface_) lv_obj_delete(surface_);  // Removes the object-bound observer before the ViewModel is destroyed.
}

void InventoryView::create(lv_obj_t *parent, const char *app_name)
{
    surface_ = ui::box(parent, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_name_static(surface_, "app_surface");
    lv_obj_set_size(surface_, LV_PCT(100), LV_PCT(100));
    ui::fill(surface_, ui::canvas);

    auto *header = ui::box(surface_, LV_FLEX_FLOW_ROW);
    centered_row(header);
    lv_obj_set_height(header, 64);
    lv_obj_set_style_pad_hor(header, 10, 0);
    lv_obj_set_style_pad_column(header, 6, 0);
    ui::fill(header, ui::paper);
    ui::edge(header, LV_BORDER_SIDE_BOTTOM);
    brand_     = lv_obj_get_parent(tile(header, "\uf2db", 36, 20, true));
    app_title_ = ui::label(header, app_name, 22, ui::heading);
    lv_obj_set_name_static(app_title_, "app_title");
    lv_obj_set_flex_grow(app_title_, 1);
    menu_ = ui::button(header, click, this);
    lv_obj_set_name_static(menu_, "category_menu");
    menu_label_ = ui::label(menu_, "Menu", 18, ui::accent);
    refresh_    = ui::button(header, click, this);
    lv_obj_set_name_static(refresh_, "refresh");
    lv_obj_set_style_min_width(refresh_, 44, 0);
    lv_obj_set_flex_align(refresh_, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    ui::fill(refresh_, ui::action);
    ui::fill(refresh_, ui::accent, LV_STATE_PRESSED);
    ui::label(refresh_, LV_SYMBOL_REFRESH, 16, ui::paper);
    refresh_label_ = ui::label(refresh_, "Refresh", 18, ui::paper);

    auto *body = ui::box(surface_, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_grow(body, 1);
    build_navigation(body);
    detail_ = ui::box(body, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_name_static(detail_, "detail");
    lv_obj_set_height(detail_, LV_PCT(100));
    lv_obj_set_flex_grow(detail_, 1);
    ui::fill(detail_, ui::paper);
    auto *hero = ui::box(detail_, LV_FLEX_FLOW_ROW);
    centered_row(hero);
    lv_obj_set_style_pad_hor(hero, 18, 0);
    lv_obj_set_style_pad_ver(hero, 14, 0);
    lv_obj_set_style_pad_column(hero, 12, 0);
    badge_ = tile(hero, icons[0], 44, 22, false);
    title_ = ui::label(hero, "", 28, ui::heading);
    lv_obj_set_name_static(title_, "detail_title");
    lv_obj_set_flex_grow(title_, 1);
    count_ = ui::label(hero, "", 16, ui::muted);

    content_ = ui::box(detail_, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_name_static(content_, "records");
    lv_obj_set_flex_grow(content_, 1);
    ui::scrollable(content_);
    lv_obj_set_style_pad_hor(content_, 18, 0);
    lv_obj_set_style_pad_row(content_, 18, 0);
    lv_obj_set_style_pad_bottom(content_, 18, 0);

    auto *footer = ui::box(surface_, LV_FLEX_FLOW_ROW);
    centered_row(footer);
    ui::edge(footer, LV_BORDER_SIDE_TOP);
    lv_obj_set_style_pad_hor(footer, 14, 0);
    lv_obj_set_style_pad_ver(footer, 6, 0);
    lv_obj_set_style_pad_column(footer, 8, 0);
    ui::label(footer, "\uf108", 16, ui::muted);
    path_ = ui::label(footer, "", 16, ui::muted);
    lv_obj_set_name_static(path_, "breadcrumb");
    lv_obj_set_flex_grow(path_, 1);
    time_ = ui::label(footer, "", 16, ui::muted);

    lv_obj_add_event_cb(
        surface_, [](lv_event_t *e) { static_cast<InventoryView *>(lv_event_get_user_data(e))->layout(); },
        LV_EVENT_SIZE_CHANGED, this);
    lv_subject_add_observer_obj(
        model_.changes(),
        [](lv_observer_t *o, lv_subject_t *) { static_cast<InventoryView *>(lv_observer_get_user_data(o))->render(); },
        surface_, this);
    layout();
}

void InventoryView::build_navigation(lv_obj_t *body)
{
    nav_ = ui::box(body, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_name_static(nav_, "navigation");
    lv_obj_set_height(nav_, LV_PCT(100));
    ui::scrollable(nav_);
    ui::fill(nav_, ui::canvas);
    ui::edge(nav_, LV_BORDER_SIDE_RIGHT);
    lv_obj_set_style_pad_hor(nav_, 7, 0);
    lv_obj_set_style_pad_bottom(nav_, 12, 0);
    std::string_view group;
    for (const auto &category : categories) {
        if (group != category.group) {
            auto *group_name = ui::label(nav_, category.group, 16, ui::muted);
            lv_obj_set_style_pad_left(group_name, 11, 0);
            lv_obj_set_style_pad_top(group_name, 12, 0);
            lv_obj_set_style_pad_bottom(group_name, 5, 0);
            group = category.group;
        }
        const auto i  = static_cast<size_t>(category.topic);
        auto *button  = ui::button(nav_, click, this);
        nav_items_[i] = button;
        lv_obj_set_name_static(button, category.key);
        lv_obj_set_width(button, LV_PCT(100));
        ui::fill(button, ui::tint, LV_STATE_CHECKED);
        auto *icon = ui::label(button, icons[i], 18, ui::muted);
        lv_obj_set_width(icon, 22);
        lv_obj_set_style_text_align(icon, LV_TEXT_ALIGN_CENTER, 0);
        ui::label(button, category.name, 18, ui::heading);
    }
}

void InventoryView::click(lv_event_t *event)
{
    auto *view   = static_cast<InventoryView *>(lv_event_get_user_data(event));
    auto *target = lv_event_get_current_target_obj(event);
    if (target == view->refresh_) {
        view->model_.refresh();
        return;
    }
    if (target == view->menu_) {
        view->show_menu_ = !view->show_menu_;
        view->layout();
        return;
    }
    for (const auto &category : categories) {
        if (target != view->nav_items_[static_cast<size_t>(category.topic)]) continue;
        view->show_menu_ = false;
        view->model_.select(category.topic);
        view->layout();
        break;
    }
}

void InventoryView::layout()
{
    const auto width = lv_obj_get_content_width(surface_);
    const bool split = width >= 540;
    if (split) show_menu_ = false;
    lv_obj_set_width(nav_, split ? std::clamp(width / 4, 178, 232) : LV_PCT(100));
    show(brand_, split);
    if (auto *font = lilygo_ui_font_get(width < 400 ? 16 : 22)) lv_obj_set_style_text_font(app_title_, font, 0);
    show(refresh_label_, split);
    show(menu_, !split);
    show(nav_, split || show_menu_);
    show(detail_, split || !show_menu_);
    show(refresh_, !show_menu_);
    lv_label_set_text(menu_label_, show_menu_ ? "Back" : "Menu");
}

void InventoryView::render()
{
    const auto &category = model_.selection();
    const auto &report   = model_.report();
    const auto scroll    = drawn_ == category.topic ? lv_obj_get_scroll_y(content_) : 0;
    drawn_               = category.topic;
    for (const auto &c : categories) {
        auto *item          = nav_items_[static_cast<size_t>(c.topic)];
        const bool selected = c.topic == category.topic;
        lv_obj_set_state(item, LV_STATE_CHECKED, selected);
        lv_obj_set_style_text_color(lv_obj_get_child(item, 0), lv_color_hex(selected ? ui::accent : ui::muted), 0);
        lv_obj_set_style_text_color(lv_obj_get_child(item, 1), lv_color_hex(selected ? ui::accent : ui::heading), 0);
    }
    lv_label_set_text(badge_, icons[static_cast<size_t>(category.topic)]);
    lv_label_set_text(title_, category.name);
    lv_label_set_text_fmt(count_, report.records.size() == 1 ? "%u section" : "%u sections",
                          static_cast<unsigned>(report.records.size()));
    show(count_, !report.records.empty());
    lv_label_set_text_fmt(path_, "%s  ›  %s", category.group, category.name);
    lv_label_set_text_fmt(time_, "Updated %s", model_.updated_at().c_str());
    lv_obj_clean(content_);
    if (!report.notice.empty()) {
        auto *empty = ui::label(content_, report.notice.c_str(), 18, ui::muted);
        lv_obj_set_name_static(empty, "empty_notice");
        lv_obj_set_width(empty, LV_PCT(100));
    }
    for (const auto &record : report.records) record_card(content_, record);
    lv_obj_scroll_to_y(content_, scroll, LV_ANIM_OFF);
}
}  // namespace sysinfo
