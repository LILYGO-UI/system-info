#pragma once

#include <lvgl.h>
#include <cstdint>

namespace components {
inline constexpr std::uint32_t paper = 0xffffff, canvas = 0xf2f2f7, heading = 0x1a1a1a, text = 0x000000,
                               muted = 0x566477, line = 0xd8dde3, action = 0x20262d, accent = 0x285aa5, tint = 0xe4edf9;

lv_obj_t *box(lv_obj_t *parent, lv_flex_flow_t flow);
void fill(lv_obj_t *obj, std::uint32_t color, lv_style_selector_t selector = LV_PART_MAIN);
void edge(lv_obj_t *obj, lv_border_side_t sides);
void scrollable(lv_obj_t *obj);
lv_obj_t *label(lv_obj_t *parent, const char *value, int size, std::uint32_t color);
lv_obj_t *button(lv_obj_t *parent, lv_event_cb_t callback, void *owner);
}  // namespace components
