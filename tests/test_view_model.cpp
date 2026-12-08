#include "inventory_fixture.hpp"
#include "pages/inventory/inventory_view_model.hpp"

using namespace sysinfo;
using namespace sysinfo::test;

int main()
{
    Fixture fs;
    fs.populate();
    lv_init();
    {
        InventoryViewModel model{Inventory(fs.root)};
        assert(model.selection().topic == Topic::overview);
        const auto revision = lv_subject_get_int(model.changes());
        model.select(Topic::usb);
        assert(model.selection().topic == Topic::usb && lv_subject_get_int(model.changes()) == revision + 1);
        assert(has_field(model.report(), "Product ID", "abcd"));
        fs.put("sys/bus/usb/devices/1-1/idProduct", "f00d");
        model.refresh();
        assert(has_field(model.report(), "Product ID", "f00d") && lv_subject_get_int(model.changes()) == revision + 2);
        model.select(Topic::count);
        assert(model.selection().topic == Topic::usb);
        std::filesystem::remove_all(fs.root / "sys/bus/usb/devices/1-1");
        model.refresh();
        assert(model.report().records.empty() && !model.report().notice.empty());
    }
    lv_deinit();
}
