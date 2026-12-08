#include "components/components.hpp"

#include <cm0/input.h>
#include <cm0/typography.h>

namespace components {
lv_obj_t *box(lv_obj_t *parent, lv_flex_flow_t flow)
{
    auto *obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_set_size(obj, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(obj, flow);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
    return obj;
}

void fill(lv_obj_t *obj, std::uint32_t color, lv_style_selector_t selector)
{
    lv_obj_set_style_bg_color(obj, lv_color_hex(color), selector);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, selector);
}

void edge(lv_obj_t *obj, lv_border_side_t sides)
{
    lv_obj_set_style_border_width(obj, 1, 0);
    lv_obj_set_style_border_color(obj, lv_color_hex(line), 0);
    lv_obj_set_style_border_side(obj, sides, 0);
}

void scrollable(lv_obj_t *obj)
{
    lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_scroll_dir(obj, LV_DIR_VER);
    cm0_input_set_scroll_region(obj);
    lv_obj_set_scrollbar_mode(obj, LV_SCROLLBAR_MODE_AUTO);
    lv_obj_set_style_width(obj, 3, LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_color(obj, lv_color_hex(muted), LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_opa(obj, LV_OPA_50, LV_PART_SCROLLBAR);
    lv_obj_set_style_radius(obj, 2, LV_PART_SCROLLBAR);
}

lv_obj_t *label(lv_obj_t *parent, const char *value, int size, std::uint32_t color)
{
    auto *obj = lv_label_create(parent);
    if (auto *font = lilygo_ui_font_get(size)) lv_obj_set_style_text_font(obj, font, 0);
    lv_obj_set_style_text_color(obj, lv_color_hex(color), 0);
    lv_label_set_text(obj, value);
    return obj;
}

lv_obj_t *button(lv_obj_t *parent, lv_event_cb_t callback, void *owner)
{
    auto *obj = lv_button_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_set_size(obj, LV_SIZE_CONTENT, 44);
    lv_obj_set_style_radius(obj, 8, 0);
    lv_obj_set_style_pad_hor(obj, 12, 0);
    lv_obj_set_style_pad_column(obj, 9, 0);
    lv_obj_set_flex_flow(obj, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(obj, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_outline_color(obj, lv_color_hex(accent), LV_STATE_FOCUS_KEY);
    lv_obj_set_style_outline_width(obj, 2, LV_STATE_FOCUS_KEY);
    fill(obj, tint, LV_STATE_PRESSED);
    lv_obj_add_event_cb(obj, callback, LV_EVENT_CLICKED, owner);
    return obj;
}
}  // namespace components
