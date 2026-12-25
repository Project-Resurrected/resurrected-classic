// filterpage: Esc > Loot Filter opens the Project Resurrected loot filter's settings instead of D2R's own filter screen.
//
// From PD2 Resurrected's settings host for D2RLoader 1.3.1 (MIT, NOTICE.md). The filter asks the plugin "aa-settings-host" for the
// service "settings" and gives it one row for each setting, with a callback that applies and saves it. The page is a layout of
// the mod (aa-settings-host/lootfilterhd.json) with PD2 Resurrected's nine rows; a row without a widget is accepted and stays
// hidden.
//
// The loader's widget service cannot read or fill a drop-down list, so that takes D2R's own functions. While the filter has rows,
// D2R's own filter stays off: its active profile is cleared, which D2R sets from lootfilter.json when a character joins. The
// file is not touched. Nothing is hooked. When the page cannot open, the button goes away: D2R's screen would set a second filter.
#include "rows.h"
#include "sig_patch.h"

#include <D2RLPlugin/api.h>

#include <atomic>
#include <cstring>
#include <deque>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace settings_host {
namespace {

// The service as the filter calls it (D2RLSettings/service.h, version 1): plain C structs, new fields at the end.
enum class Result : uint32_t { Success = 0, InvalidArgument = 1, Conflict = 2, Unavailable = 3 };
using RowHandle = uint64_t;
using ToggleApplied = void(__cdecl*)(bool value, void* userData) noexcept;
using IndexApplied = void(__cdecl*)(int32_t value, void* userData) noexcept;
using ToggleRefresh = bool(__cdecl*)(void* userData) noexcept;
using IndexRefresh = int32_t(__cdecl*)(void* userData) noexcept;

struct ToggleSpec {
    uint32_t structSize;
    uint32_t section;
    const char* pluginId;
    const char* key;
    const char* label;
    const char* tooltip;
    bool value;
    bool defaultValue;
    ToggleApplied onApplied;
    void* userData;
    ToggleRefresh onRefresh;
};
struct DropdownSpec {
    uint32_t structSize;
    uint32_t section;
    const char* pluginId;
    const char* key;
    const char* label;
    const char* tooltip;
    const char* const* options;
    uint32_t optionCount;
    int32_t selectedIndex;
    int32_t defaultIndex;
    IndexApplied onApplied;
    void* userData;
    IndexRefresh onRefresh;
};
struct ServiceV1 {
    uint32_t serviceSize;
    uint32_t serviceVersion;
    Result(__cdecl* addToggle)(const ToggleSpec*, RowHandle*) noexcept;
    void(__cdecl* removeRow)(RowHandle) noexcept;
    Result(__cdecl* addSlider)(const void*, RowHandle*) noexcept;
    Result(__cdecl* setToggle)(RowHandle, bool) noexcept;
    Result(__cdecl* setSlider)(RowHandle, int32_t) noexcept;
    Result(__cdecl* addDropdown)(const DropdownSpec*, RowHandle*) noexcept;
    Result(__cdecl* setDropdown)(RowHandle, int32_t) noexcept;
    Result(__cdecl* setDropdownOptions)(RowHandle, const char* const*, uint32_t, int32_t) noexcept;
    Result(__cdecl* addStatus)(const void*, RowHandle*) noexcept;
    Result(__cdecl* setStatus)(RowHandle, const char*) noexcept;
};
static_assert(sizeof(ToggleSpec) == 72 && sizeof(DropdownSpec) == 88 && sizeof(ServiceV1) == 88);

using sig_patch::Kind;
sig_patch::Entry FetchPanel {"panel by name", "settings", Kind::Code, 0, 0,
                             "48 8b d1 48 8b 0d ?? ?? ?? ?? 48 85 c9 0f 85 ?? ?? ?? ??"};
sig_patch::Entry FindChild {"widget by name", "settings", Kind::Code, 0, 0,
                            "40 53 55 56 57 41 54 48 83 ec 20 4c 89 7c 24 68 48 8b f2 48 8b f9 e8 ?? ?? ?? ?? 44 0f b6 80 18 01 00 "
                            "00"};
// The pattern holds the place of the list's length (0x3794), so a build that moves the fields below is not matched.
sig_patch::Entry SelectState {"drop-down select", "settings", Kind::Code, 0, 0,
                              "40 56 57 48 81 ec 88 00 00 00 48 8b 05 ?? ?? ?? ?? 48 33 c4 48 89 44 24 60 48 63 f2 48 8b f9 3b b1 94 37 00 "
                              "00 7c"};
sig_patch::Entry SetStates {"drop-down texts", "settings", Kind::Code, 0, 0,
                            "48 89 5c 24 10 48 89 6c 24 18 48 89 74 24 20 57 41 56 41 57 48 83 ec 30 48 8b 42 08 48 8b f2 48 ff c8 4c 8b f1 "
                            "48 3d f9 00 00 00 76"};
// D2R's loot filter settings and what clears the active profile, both called when a character joins.
sig_patch::Entry LootConfig {"D2R's filter settings", "settings", Kind::Rip, 12, 16,
                             "48 8b cf e8 ?? ?? ?? ?? 48 8b f8 e8 ?? ?? ?? ?? 80 3f 00 4c 8b f8 74"};
sig_patch::Entry LootClear {"D2R's filter off", "settings", Kind::Rip, 21, 25,
                            "80 7d 37 00 49 8b cf 74 0b 48 8d 55 0f e8 ?? ?? ?? ?? eb 05 e8 ?? ?? ?? ?? 80 7d 37 00"};
// 0x77e10, whether a controller is in use; 0x846020, the focus manager; 0x868230, (manager, widget) moves its focus.
sig_patch::Entry PadMode {"controller in use", "settings", Kind::Code, 0, 0, "48 83 ec 28 e8 ?? ?? ?? ?? 80 b8 c8 0d 00 00 00 75 10"};
sig_patch::Entry FocusManager {"focus manager", "settings", Kind::Code, 0, 0,
                               "48 83 ec 28 48 8b 05 ?? ?? ?? ?? 48 85 c0 75 1a 48 8d 4c 24 30 88 44 24 30 e8 ?? ?? ?? ?? 84 c0 74 01 cc 48 8b 05 ?? "
                               "?? ?? ?? 48 8b 80 d0 00 00 00"};
sig_patch::Entry FocusWidget {"widget focus", "settings", Kind::Code, 0, 0,
                              "48 89 5c 24 18 56 48 83 ec 20 48 8b da 48 8b f1 48 85 d2 75 1e 48 8d 4c 24 38 88 54 24 38 e8 ?? ?? ?? ?? 84 c0 74 43 cc"};
sig_patch::Entry* const Entries[] = {&FetchPanel, &FindChild, &SelectState, &SetStates, &LootConfig, &LootClear, &PadMode, &FocusManager, &FocusWidget};

constexpr size_t ActiveNameSize = 0x28;
constexpr size_t FocusedPanel = 0x198;    // in the focus manager
constexpr uint32_t MaxStates = 250;       // what D2R's drop-down list holds
constexpr size_t StatesAt = 0x1080;       // NativeString[MaxStates]
constexpr size_t StateCount = 0x3794;     // int32
constexpr size_t SelectedState = 0x3798;  // int32, written before the list's message goes out

// D2R's string. SetStates reads data and size only; the top bit of the capacity says the text is not D2R's to free.
struct NativeString {
    const char* data;
    size_t size;
    uint64_t capacity;
    char inline_[16];
};
static_assert(sizeof(NativeString) == 0x28);
struct NativeSpan {
    const NativeString* data;
    size_t count;
};

struct Row {
    std::string name;
    bool dropdown = false;
    bool removed = false;
    bool value = false;                // checkbox
    int32_t index = 0;                 // drop-down
    int32_t shown = -1;                // what the list showed at the last sync or pick
    std::vector<std::string> options;  // state i of the list is option i
    ToggleApplied onToggle = nullptr;
    IndexApplied onIndex = nullptr;
    ToggleRefresh refreshToggle = nullptr;
    IndexRefresh refreshIndex = nullptr;
    void* userData = nullptr;
};

const D2RL::PluginContext* g_context = nullptr;
const D2RL::WidgetService* g_widgets = nullptr;
const D2RL::PanelService* g_panels = nullptr;
D2RL::Panels::RegistrationHandle g_panel {};
std::atomic<const D2RL::PluginCommunicationService*> g_comms {nullptr};  // until "ready" is published
std::mutex g_lock;
std::deque<Row> g_rows;  // a handle is the place + 1
std::atomic<int> g_live {0};  // rows; none also when the page could not be set up, as then there is no service
std::atomic<bool> g_dirty {true};
std::atomic<bool> g_opened {false};
std::atomic<bool> g_noPage {false};  // the mod has no layout for it

auto Usable() noexcept -> bool { return g_live > 0 && !g_noPage; }

void SetIndex(Row& row, int32_t index) {
    row.index = index;
    g_dirty = true;
}

auto Find(RowHandle handle) -> Row* {
    return handle == 0 || handle > g_rows.size() || g_rows[handle - 1].removed ? nullptr : &g_rows[handle - 1];
}

auto Add(Row&& row, RowHandle* handle) -> Result {
    const std::lock_guard guard(g_lock);
    for (const Row& old : g_rows) {
        if (!old.removed && old.name == row.name) {
            return Result::Conflict;
        }
    }
    g_rows.push_back(std::move(row));
    *handle = g_rows.size();
    ++g_live;
    g_dirty = true;
    return Result::Success;
}

auto Options(const char* const* options, uint32_t count, std::vector<std::string>& out) -> bool {
    if (options == nullptr || count == 0 || count > MaxStates) {
        return false;
    }
    for (uint32_t i = 0; i < count; ++i) {
        if (options[i] == nullptr) {
            return false;
        }
        out.emplace_back(options[i]);
    }
    return true;
}

template <class Spec>
auto Valid(const Spec* spec, const RowHandle* handle) -> bool {
    return spec != nullptr && handle != nullptr && spec->structSize >= offsetof(Spec, onRefresh) && spec->pluginId != nullptr &&
           spec->key != nullptr && std::strcmp(spec->pluginId, settings_rows::FilterPlugin) == 0;
}

auto __cdecl AddToggle(const ToggleSpec* spec, RowHandle* handle) noexcept -> Result {
    if (!Valid(spec, handle)) {
        return Result::InvalidArgument;
    }
    try {
        Row row;
        row.name = settings_rows::RowName(spec->pluginId, spec->key);
        row.value = spec->value;
        row.onToggle = spec->onApplied;
        row.userData = spec->userData;
        row.refreshToggle = spec->structSize >= sizeof(ToggleSpec) ? spec->onRefresh : nullptr;
        return Add(std::move(row), handle);
    } catch (...) {
        return Result::Unavailable;
    }
}

auto __cdecl AddDropdown(const DropdownSpec* spec, RowHandle* handle) noexcept -> Result {
    if (!Valid(spec, handle)) {
        return Result::InvalidArgument;
    }
    try {
        Row row;
        if (!Options(spec->options, spec->optionCount, row.options)) {
            return Result::InvalidArgument;
        }
        row.name = settings_rows::RowName(spec->pluginId, spec->key);
        row.dropdown = true;
        SetIndex(row, spec->selectedIndex);
        row.onIndex = spec->onApplied;
        row.userData = spec->userData;
        row.refreshIndex = spec->structSize >= sizeof(DropdownSpec) ? spec->onRefresh : nullptr;
        return Add(std::move(row), handle);
    } catch (...) {
        return Result::Unavailable;
    }
}

void __cdecl RemoveRow(RowHandle handle) noexcept {
    const std::lock_guard guard(g_lock);
    if (Row* row = Find(handle)) {
        row->removed = true;
        --g_live;
        g_dirty = true;
    }
}

auto __cdecl SetToggle(RowHandle handle, bool value) noexcept -> Result {
    const std::lock_guard guard(g_lock);
    Row* row = Find(handle);
    if (row == nullptr || row->dropdown) {
        return Result::InvalidArgument;
    }
    row->value = value;
    g_dirty = true;
    return Result::Success;
}

auto __cdecl SetDropdown(RowHandle handle, int32_t index) noexcept -> Result {
    try {
        const std::lock_guard guard(g_lock);
        Row* row = Find(handle);
        if (row == nullptr || !row->dropdown) {
            return Result::InvalidArgument;
        }
        SetIndex(*row, index);
        return Result::Success;
    } catch (...) {
        return Result::Unavailable;
    }
}

auto __cdecl SetDropdownOptions(RowHandle handle, const char* const* options, uint32_t count, int32_t index) noexcept -> Result {
    try {
        std::vector<std::string> copy;
        if (!Options(options, count, copy)) {
            return Result::InvalidArgument;
        }
        const std::lock_guard guard(g_lock);
        Row* row = Find(handle);
        if (row == nullptr || !row->dropdown) {
            return Result::InvalidArgument;
        }
        row->options = std::move(copy);
        SetIndex(*row, index);
        return Result::Success;
    } catch (...) {
        return Result::Unavailable;
    }
}

auto __cdecl AddSlider(const void*, RowHandle*) noexcept -> Result { return Result::Unavailable; }
auto __cdecl SetSlider(RowHandle, int32_t) noexcept -> Result { return Result::InvalidArgument; }

// Loader 1.3.1 cannot change a text, so the filter's status has no place on the page; /filter status prints it. Refusing the row
// would make the filter log a warning.
constexpr RowHandle HiddenStatus = UINT64_MAX;
auto __cdecl AddStatus(const void* spec, RowHandle* handle) noexcept -> Result {
    if (spec == nullptr || handle == nullptr) {
        return Result::InvalidArgument;
    }
    *handle = HiddenStatus;
    return Result::Success;
}
auto __cdecl SetStatus(RowHandle handle, const char*) noexcept -> Result {
    return handle == HiddenStatus ? Result::Success : Result::InvalidArgument;
}

constexpr ServiceV1 Service {
    .serviceSize = sizeof(ServiceV1),
    .serviceVersion = 1,
    .addToggle = AddToggle,
    .removeRow = RemoveRow,
    .addSlider = AddSlider,
    .setToggle = SetToggle,
    .setSlider = SetSlider,
    .addDropdown = AddDropdown,
    .setDropdown = SetDropdown,
    .setDropdownOptions = SetDropdownOptions,
    .addStatus = AddStatus,
    .setStatus = SetStatus,
};

auto List(const Row& row) noexcept -> uint8_t* {
    void* panel = reinterpret_cast<void* (*)(const char*) noexcept>(FetchPanel.address)(settings_rows::Panel);
    const auto find = reinterpret_cast<void* (*)(void*, const char*) noexcept>(FindChild.address);
    auto* list = panel != nullptr ? static_cast<uint8_t*>(find(panel, settings_rows::DropdownWidget(row.name).c_str())) : nullptr;
    const int32_t count = list != nullptr ? *reinterpret_cast<int32_t*>(list + StateCount) : 0;
    return count > 0 && count <= static_cast<int32_t>(MaxStates) ? list : nullptr;
}

auto Selected(uint8_t* list) noexcept -> int32_t { return *reinterpret_cast<int32_t*>(list + SelectedState); }

// Only when the texts differ: it clears the pick.
void ShowOptions(uint8_t* list, const std::vector<std::string>& options) {
    const auto* states = reinterpret_cast<const NativeString*>(list + StatesAt);
    bool same = *reinterpret_cast<int32_t*>(list + StateCount) == static_cast<int32_t>(options.size());
    std::vector<NativeString> texts;
    for (size_t i = 0; i < options.size(); ++i) {
        same = same && std::string_view(states[i].data, states[i].size) == options[i];
        texts.push_back({options[i].data(), options[i].size(), 1ull << 63, {}});
    }
    if (!same) {
        const NativeSpan span {texts.data(), texts.size()};
        reinterpret_cast<void (*)(void*, const NativeSpan*) noexcept>(SetStates.address)(list, &span);
    }
}

// D2R leaves a controller on the pause menu behind the page, where A could press Save and Exit: when the page opens and again
// when its drop-down list closes.
void KeepFocus() noexcept {
    D2RL::Panels::PanelInfo page {.structSize = D2RL::Panels::PanelInfoSize};
    if (!reinterpret_cast<bool (*)() noexcept>(PadMode.address)() ||
        g_panels->getPanelInfo(g_context, g_panel, &page) != D2RL::Panels::Result::Success ||
        page.presentationState != D2RL::Panels::PresentationState::Open) {
        return;
    }
    const auto fetch = reinterpret_cast<void* (*)(const char*) noexcept>(FetchPanel.address);
    const auto find = reinterpret_cast<void* (*)(void*, const char*) noexcept>(FindChild.address);
    auto* manager = reinterpret_cast<uint8_t* (*)() noexcept>(FocusManager.address)();
    void* focused = manager != nullptr ? *reinterpret_cast<void**>(manager + FocusedPanel) : nullptr;
    if (focused == nullptr || (focused != fetch("PauseLayout") && focused != fetch("PauseLayoutGarden"))) {
        return;
    }
    void* panel = fetch(settings_rows::Panel);
    if (void* row = panel != nullptr ? find(panel, settings_rows::FirstRow) : nullptr) {
        reinterpret_cast<void (*)(void*, void*) noexcept>(FocusWidget.address)(manager, row);
    }
}

void Show(D2RL::Widgets::WidgetHandle panel, const char* name, bool shown) noexcept {
    D2RL::Widgets::WidgetHandle widget {};
    if (g_widgets->findWidget(g_context, panel, name, &widget) == D2RL::Widgets::Result::Success) {
        g_widgets->setWidgetVisible(g_context, widget, shown);
        g_widgets->setWidgetEnabled(g_context, widget, shown);  // a hidden one would still take the pointer
    }
}

// Asks the filter for its values, so that a change by chat or in the file shows. Its callbacks call the service: no lock held.
void Refresh() noexcept {
    try {
        std::vector<std::pair<RowHandle, Row>> rows;
        {
            const std::lock_guard guard(g_lock);
            for (size_t i = 0; i < g_rows.size(); ++i) {
                if (!g_rows[i].removed) {
                    rows.emplace_back(i + 1, g_rows[i]);
                }
            }
        }
        for (const auto& [handle, row] : rows) {
            if (row.refreshToggle != nullptr) {
                (void)SetToggle(handle, row.refreshToggle(row.userData));
            } else if (row.refreshIndex != nullptr) {
                (void)SetDropdown(handle, row.refreshIndex(row.userData));
            }
        }
    } catch (...) {
    }
}

void OnFrame(const D2RL::PluginContext*, const D2RL::Overlay::Frame*, void*) noexcept {
    // The filter may load first. It then waits for "ready", which cannot go out while this plugin is still loading.
    if (const D2RL::PluginCommunicationService* comms = g_comms.exchange(nullptr)) {
        const D2RL::PluginCommunication::PublishEventRequest ready {
            .structSize = D2RL::PluginCommunication::PublishEventRequestSize, .name = "ready", .eventVersion = 1};
        (void)comms->publishEvent(g_context, &ready);
    }
    D2RL::Widgets::WidgetHandle panel {};
    if (!Usable()) {
        for (const char* menu : {"PauseLayout", "PauseLayoutGarden"}) {  // Classic and expansion characters, Warlock characters
            if (g_widgets->findPanel(g_context, menu, &panel) == D2RL::Widgets::Result::Success) {
                Show(panel, "LootFilter", false);
            }
        }
        return;
    }
    // Every frame, so that the profile D2R sets when a character joins never comes into use.
    auto* config = reinterpret_cast<uint8_t* (*)() noexcept>(LootConfig.address)();
    if (config != nullptr && *reinterpret_cast<size_t*>(config + ActiveNameSize) != 0) {
        reinterpret_cast<void (*)(void*) noexcept>(LootClear.address)(config);
    }
    KeepFocus();
    if ((!g_opened && !g_dirty) || g_widgets->findPanel(g_context, settings_rows::Panel, &panel) != D2RL::Widgets::Result::Success) {
        return;
    }
    if (g_opened.exchange(false)) {
        Refresh();
    }
    g_dirty = false;
    try {
        const std::lock_guard guard(g_lock);
        for (Row& row : g_rows) {
            if (row.removed) {
                continue;
            }
            if (!row.dropdown) {
                Show(panel, settings_rows::TickWidget(row.name).c_str(), row.value);
                continue;
            }
            if (uint8_t* list = List(row)) {
                ShowOptions(list, row.options);
                if (row.index >= 0 && static_cast<size_t>(row.index) < row.options.size()) {
                    reinterpret_cast<void (*)(void*, int32_t) noexcept>(SelectState.address)(list, row.index);
                }
                row.shown = Selected(list);
            }
        }
    } catch (...) {
        g_dirty = true;
    }
}

struct Apply {
    IndexApplied onIndex = nullptr;
    int32_t index = 0;
    void* userData = nullptr;
};

// A pick's message names no row: it is the list that shows something else than before.
auto OnPick() noexcept -> bool {
    Apply apply;
    try {
        const std::lock_guard guard(g_lock);
        for (Row& row : g_rows) {
            uint8_t* list = row.dropdown && !row.removed ? List(row) : nullptr;
            if (list == nullptr || Selected(list) == row.shown) {
                continue;
            }
            row.shown = Selected(list);
            if (row.shown >= 0 && static_cast<size_t>(row.shown) < row.options.size()) {
                SetIndex(row, row.shown);
                apply = {row.onIndex, row.index, row.userData};
            }
        }
    } catch (...) {
        return false;
    }
    if (apply.onIndex == nullptr) {
        return false;
    }
    apply.onIndex(apply.index, apply.userData);  // it saves the file and may call the service: no lock held
    return true;
}

void OnClick(std::string_view name) noexcept {
    ToggleApplied onToggle = nullptr;
    void* userData = nullptr;
    bool value = false;
    try {
        const std::lock_guard guard(g_lock);
        for (Row& row : g_rows) {
            if (!row.removed && !row.dropdown && row.name == name) {
                row.value = value = !row.value;
                onToggle = row.onToggle;
                userData = row.userData;
                g_dirty = true;
            }
        }
    } catch (...) {
        return;
    }
    if (onToggle != nullptr) {
        onToggle(value, userData);
    }
}

auto OnUiMessage(const D2RL::PluginContext*, const D2RL::SharedEvents::UiMessageEvent* event, void*) noexcept
    -> D2RL::SharedEvents::UiMessageAction {
    using Action = D2RL::SharedEvents::UiMessageAction;
    if (event == nullptr || event->target == nullptr || event->command == nullptr) {
        return Action::Continue;
    }
    if (std::strcmp(event->target, "PausePanelMessage") == 0 && std::strcmp(event->command, "OpenLootFilter") == 0) {
        if (Usable()) {
            const D2RL::Panels::Result opened = g_panels->openPanel(g_context, g_panel);
            g_opened = opened == D2RL::Panels::Result::Success;
            g_noPage = opened == D2RL::Panels::Result::NotFound;
        }
        return Action::Consume;
    }
    if (!Usable() || std::strcmp(event->target, "PanelManager") != 0 || std::strcmp(event->command, "OpenPanel") != 0) {
        return Action::Continue;
    }
    if (event->text == nullptr) {
        return OnPick() ? Action::Consume : Action::Continue;
    }
    // The loader opens the page with this message too.
    const std::string_view text = event->text;
    if (!text.starts_with(settings_rows::ClickPrefix) || text == settings_rows::Panel) {
        return Action::Continue;
    }
    OnClick(text.substr(settings_rows::ClickPrefix.size()));
    return Action::Consume;
}

template <class T>
auto Query(const T*& service, bool (*has)(const T*, uint32_t), uint32_t required) noexcept -> bool {
    return g_context->QueryService(&service) == D2RL::ServiceQueryResult::Success && has(service, required);
}

}  // namespace
}  // namespace settings_host

void InstallHost(const D2RL::PluginContext* context, char* report, size_t size) noexcept {
    using namespace settings_host;
    g_context = context;
    const D2RL::PluginCommunicationService* comms = nullptr;
    const D2RL::SharedEventService* events = nullptr;
    const D2RL::OverlayService* overlay = nullptr;
    if (!Query(g_widgets, D2RL::HasWidgetServiceField, D2RL::WidgetServiceRequiredSize) ||
        !Query(g_panels, D2RL::HasPanelServiceField, D2RL::PanelServiceRequiredSize) ||
        !Query(events, D2RL::HasSharedEventServiceField, D2RL::SharedEventServiceRequiredSize) ||
        !Query(overlay, D2RL::HasOverlayServiceField, D2RL::OverlayServiceRequiredSize) ||
        !Query(comms, D2RL::HasPluginCommunicationServiceField, D2RL::PluginCommunicationServiceRequiredSize)) {
        std::snprintf(report, size, "failed: a service of the loader is missing");
        return;
    }
    const D2RL::SharedEvents::UiMessageListener listener {.structSize = D2RL::SharedEvents::UiMessageListenerSize,
                                                          .callback = OnUiMessage};
    const D2RL::Overlay::CallbackRegistration frame {.structSize = D2RL::Overlay::CallbackRegistrationSize,
                                                     .phase = D2RL::Overlay::Phase::AfterGameUi,
                                                     .callback = OnFrame};
    D2RL::SharedEvents::ListenerHandle listenerHandle = D2RL::SharedEvents::InvalidHandle;
    D2RL::Overlay::CallbackHandle frameHandle = D2RL::Overlay::InvalidCallbackHandle;
    if (events->registerUiMessageListener(context, &listener, &listenerHandle) != D2RL::SharedEvents::Result::Success ||
        overlay->registerFrameCallback(context, &frame, &frameHandle) != D2RL::Overlay::Result::Success) {
        std::snprintf(report, size, "failed: the loader refused a listener");
        return;
    }
    // From here on a failure leaves no service, so no rows, and the button goes away.
    if (!sig_patch::Resolve(context->exeBase, Entries, report, size)) {
        return;
    }
    const D2RL::Panels::PanelRegistration page {.structSize = D2RL::Panels::PanelRegistrationSize,
                                                .flags = D2RL::Panels::PanelFlags::CloseOnEscape,
                                                .localId = settings_rows::PanelId};
    const D2RL::PluginCommunication::PublishServiceRequest publish {
        .structSize = D2RL::PluginCommunication::PublishServiceRequestSize,
        .name = "settings",
        .serviceVersion = Service.serviceVersion,
        .tableSize = Service.serviceSize,
        .table = &Service,
    };
    if (g_panels->registerPanel(context, &page, &g_panel) != D2RL::Panels::Result::Success ||
        comms->publishService(context, &publish) != D2RL::PluginCommunication::Result::Success) {
        std::snprintf(report, size, "failed: the loader refused the page");
        return;
    }
    g_comms = comms;
    std::snprintf(report, size, "on: Esc > Loot Filter shows the loot filter's settings");
}
