// classic-rules: 1.06b rules the tables cannot carry. Shared: host and client must run the same one.
#include "parts.h"

void InstallDrCap(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // dr_cap.cpp
void InstallGambling(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // gambling.cpp
void InstallVendorStock(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // vendor_stock.cpp
void InstallWornPrice(const D2RL::PluginContext* context, char* report, size_t size) noexcept;  // worn_price.cpp

#define CLASSIC_PLUGIN_FLAGS D2RL::PluginFlags::Shared | D2RL::PluginFlags::ModScopedOnly | D2RL::PluginFlags::NativeHooks
namespace {
parts::Part g_parts[] = {
    {"drcap", true, InstallDrCap},
    {"gambling", true, InstallGambling},
    {"vendorstock", true, InstallVendorStock},
    {"wornprice", true, InstallWornPrice},
};
}
#include "entry.h"
