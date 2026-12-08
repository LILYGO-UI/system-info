#include "app.hpp"

#include "app_identity.h"
#include "pages/inventory/inventory_view.hpp"

#include <memory>

namespace {
struct AppState {
    sysinfo::InventoryViewModel model;
    sysinfo::InventoryView view{model};
};
std::unique_ptr<AppState> app;

void app_open(const cm0_app_context_t *context)
{
    app = std::make_unique<AppState>();
    app->view.create(context->root, LILYGO_UI_SYSTEM_INFO_APP_NAME);
}

void app_close()
{
    app.reset();
}

const cm0_app_descriptor_t descriptor{
    CM0_APP_API_VERSION, sizeof(cm0_app_descriptor_t), LILYGO_UI_SYSTEM_INFO_APP_ID, app_open, app_close,
};
}  // namespace

extern "C" const cm0_app_descriptor_t *cm0_app_get_descriptor()
{
    return &descriptor;
}
