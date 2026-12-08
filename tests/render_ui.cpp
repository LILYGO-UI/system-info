#include "app.hpp"
#include "inventory_fixture.hpp"
#include "pages/inventory/inventory_view.hpp"

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

namespace {

constexpr int kPartialRows = 80;

std::vector<lv_color32_t> framebuffer;
int display_width = 0;

void flush_display(lv_display_t *display, const lv_area_t *area, std::uint8_t *pixels)
{
    const int width   = area->x2 - area->x1 + 1;
    const auto format = lv_display_get_color_format(display);
    const auto stride = lv_draw_buf_width_to_stride(width, format);
    assert(format == LV_COLOR_FORMAT_RGB565 || format == LV_COLOR_FORMAT_XRGB8888 ||
           format == LV_COLOR_FORMAT_ARGB8888);

    for (int y = area->y1; y <= area->y2; ++y) {
        const auto *source = pixels + static_cast<std::size_t>(y - area->y1) * stride;
        const auto destination_offset =
            static_cast<std::size_t>(y) * static_cast<std::size_t>(display_width) + static_cast<std::size_t>(area->x1);
        auto *destination = framebuffer.data() + destination_offset;
        if (format == LV_COLOR_FORMAT_RGB565) {
            for (int x = 0; x < width; ++x) {
                std::uint16_t packed;
                std::memcpy(&packed, source + x * 2, sizeof(packed));
                destination[x].red   = (((packed >> 11) & 31U) * 255U + 15U) / 31U;
                destination[x].green = (((packed >> 5) & 63U) * 255U + 31U) / 63U;
                destination[x].blue  = ((packed & 31U) * 255U + 15U) / 31U;
                destination[x].alpha = 255;
            }
        } else {
            std::memcpy(destination, source, width * sizeof(*destination));
        }
    }
    lv_display_flush_ready(display);
}

bool write_ppm(const char *path, int width, int height)
{
    std::ofstream file(path, std::ios::binary);
    if (!file) return false;

    file << "P6\n" << width << ' ' << height << "\n255\n";
    for (const auto &pixel : framebuffer) {
        file.put(static_cast<char>(pixel.red));
        file.put(static_cast<char>(pixel.green));
        file.put(static_cast<char>(pixel.blue));
    }
    return file.good();
}

lv_obj_t *label_with_text(lv_obj_t *parent, const std::string &text)
{
    if (lv_obj_check_type(parent, &lv_label_class) && text == lv_label_get_text(parent)) return parent;
    for (uint32_t i = 0; i < lv_obj_get_child_count(parent); ++i) {
        if (auto *found = label_with_text(lv_obj_get_child(parent, i), text)) return found;
    }
    return nullptr;
}

bool colors_differ(const lv_color32_t &left, const lv_color32_t &right)
{
    return left.red != right.red || left.green != right.green || left.blue != right.blue || left.alpha != right.alpha;
}

}  // namespace

int main(int argc, char **argv)
{
    assert(argc == 4);
    const int width  = std::atoi(argv[1]);
    const int height = std::atoi(argv[2]);
    assert(width >= 320 && height >= 240);

    display_width = width;
    framebuffer.resize(static_cast<std::size_t>(width) * static_cast<std::size_t>(height));
    std::vector<lv_color32_t> draw_buffer(static_cast<std::size_t>(width) * kPartialRows);

    lv_init();
    auto *display = lv_display_create(width, height);
    assert(display);
    lv_display_set_buffers(display, draw_buffer.data(), nullptr,
                           static_cast<std::uint32_t>(draw_buffer.size() * sizeof(lv_color32_t)),
                           LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(display, flush_display);
    lv_display_set_default(display);

    auto *screen = lv_screen_active();
    auto find    = [screen](const char *name) { return lv_obj_find_by_name(screen, name); };
    auto text_is = [&](const char *name, const char *value) {
        auto *label = find(name);
        return label && std::string(lv_label_get_text(label)) == value;
    };
    cm0_app_context_t context{};
    context.root           = screen;
    const auto *descriptor = cm0_app_get_descriptor();
    assert(std::string(descriptor->id) == "cc.lilygo.ui.SystemInfo");
    descriptor->open(&context);
    lv_obj_update_layout(screen);
    assert(text_is("app_title", "System Information") && text_is("detail_title", "Overview"));
    descriptor->close();
    assert(!find("app_surface"));

    using namespace sysinfo;
    test::Fixture fixture;
    fixture.populate();
    {
        InventoryViewModel model{Inventory(fixture.root)};
        InventoryView view(model);
        view.create(screen, "System Information");
        lv_obj_update_layout(screen);
        auto *nav = find("navigation"), *detail = find("detail"), *menu = find("category_menu");
        assert(nav && detail && menu);
        assert(label_with_text(detail, "2 sections"));
        const bool wide = width >= 540;
        assert(lv_obj_has_flag(menu, LV_OBJ_FLAG_HIDDEN) == wide);
        auto click = [&](lv_obj_t *button) {
            assert(button && lv_obj_is_visible(button));
            lv_obj_send_event(button, LV_EVENT_CLICKED, nullptr);
            lv_obj_update_layout(screen);
        };
        auto select = [&](const Category &category) {
            if (lv_obj_has_flag(nav, LV_OBJ_FLAG_HIDDEN)) {
                assert(label_with_text(menu, "Menu"));
                click(menu);
                assert(label_with_text(menu, "Back"));
            }
            auto *item = find(category.key);
            assert(item);
            lv_obj_scroll_to_view(item, LV_ANIM_OFF);
            click(item);
            assert(text_is("detail_title", category.name));
            assert(lv_obj_has_state(item, LV_STATE_CHECKED));
            assert(!lv_obj_has_flag(detail, LV_OBJ_FLAG_HIDDEN));
            assert(std::string(lv_label_get_text(find("breadcrumb"))).find(category.name) != std::string::npos);
        };
        for (const auto &category : categories) select(category);
        fixture.put("sys/bus/spi/devices/spi0.0/modalias", "spi:spidev");
        fixture.put("etc/meshtasticd/config.d/radio.yaml", "Lora:\n  Module: lr2021\n  spidev: spidev0.0\n");
        select(categories[static_cast<size_t>(Topic::spi)]);
        auto *spi_records = find("records");
        auto *radio       = label_with_text(spi_records, "LoRa module · spi0.0");
        assert(radio && lv_obj_is_visible(radio) && label_with_text(spi_records, "LR2021"));
        fixture.put("etc/meshtasticd/config.d/radio.yaml", "Lora:\n  Module: sx1262\n  spidev: spidev0.0\n");
        click(find("refresh"));
        assert(label_with_text(spi_records, "SX1262") && !label_with_text(spi_records, "LR2021"));
        if (width > height) {
            lv_tick_inc(20);
            lv_refr_now(display);
            const auto spi_image = std::string(argv[3]) + ".spi.ppm";
            assert(write_ppm(spi_image.c_str(), width, height));
        }
        select(categories[static_cast<size_t>(Topic::power)]);
        assert(label_with_text(detail, "1 section"));
        std::filesystem::remove_all(fixture.root / "sys/class/power_supply");
        click(find("refresh"));
        assert(text_is("empty_notice", "No information reported for this category."));
        assert(text_is("detail_title", "Power"));
        // Change the parent's width without rebuilding the page. The same
        // selection must remain accessible on both sides of the breakpoint.
        auto *surface = find("app_surface");
        lv_obj_set_width(surface, wide ? 320 : 568);
        lv_obj_update_layout(screen);
        assert(lv_obj_has_flag(menu, LV_OBJ_FLAG_HIDDEN) == !wide);
        assert(text_is("detail_title", "Power"));
        lv_obj_set_width(surface, LV_PCT(100));
        lv_obj_update_layout(screen);

        select(categories[static_cast<size_t>(height > width ? Topic::overview : Topic::memory)]);
        lv_obj_scroll_to_y(nav, 0, LV_ANIM_OFF);
        auto *app_title = find("app_title");
        assert(lv_obj_get_height(app_title) == lv_obj_get_style_text_font(app_title, LV_PART_MAIN)->line_height);
        auto *records = find("records");
        assert(lv_obj_get_width(records) > 240 && lv_obj_get_height(records) > 0);
        assert(lv_obj_get_scroll_right(records) == 0 && lv_obj_get_scroll_right(nav) == 0);
        lv_tick_inc(20);
        lv_refr_now(display);
        assert(std::any_of(framebuffer.cbegin() + 1, framebuffer.cend(),
                           [](const auto &pixel) { return colors_differ(pixel, framebuffer[0]); }));
        assert(write_ppm(argv[3], width, height));
    }
    assert(!find("app_surface"));
    lv_display_delete(display);
    lilygo_ui_fonts_deinit();
    lv_deinit();
}
