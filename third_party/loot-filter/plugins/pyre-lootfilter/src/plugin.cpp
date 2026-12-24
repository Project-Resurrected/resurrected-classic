// loot-filter: Clean-room native loot filter plugin for D2RLoader.
// Supports filter.json v1/v2/v3, custom names, stack quantities, background/text
// colors, custom drop audio, OverlayService minimap icons, keyboard Alt pickup
// override, live auto-reload, and Controller QOL visibility integration.

#include "audio_and_pickup.h"
#include "filter_schema.h"
#include "filter_tables.h"
#include "json_value.h"
#include "label_pipeline.h"
#include "minimap_pipeline.h"
#include "profile_dropdown.h"
#include "qol_interop.h"
#include "build_admission.h"
#include "unit_cache.h"
#include "unit_reader.h"
#include "../../shared/chat_config.h"
#include <D2RLChat/native_commands.h>
#include <D2RLPlugin/api.h>
#include <D2RLSettings/settings.h>
#include <windows.h>
#include <intrin.h>
#include <Xinput.h>
#include "particle_children.h"
#include "particle_verification.h"

#include <atomic>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

namespace LootFilter {
namespace {

inline constexpr char PluginVersion[] = "1.4.0+rev.1";
inline constexpr char CommandHelp[] = "status/reload/perf/on/off/toggle/minimap/sound/alt";
static_assert(sizeof(CommandHelp) <= 64);
inline constexpr unsigned ConfigCapacity = 4096U;

struct Settings {
    bool enabled{true};
    bool autoReload{true};
    bool autoShowItemsOnJoin{true};
    bool altPickupOverride{true};
    bool lightBeams{true};
    bool lightGlows{true};
    bool minimapIcons{true};
    bool dropSounds{true};
    bool dropSound3dAttenuation{false};
    bool xrayMode{false};
    std::string selectedFilter{};
};

struct PerfCounter {
    std::atomic<std::uint64_t> calls{0};
    std::atomic<std::uint64_t> totalTicks{0};

    void Record(std::uint64_t ticks) noexcept {
        calls.fetch_add(1, std::memory_order_relaxed);
        totalTicks.fetch_add(ticks, std::memory_order_relaxed);
    }

    void Reset() noexcept {
        calls.store(0, std::memory_order_relaxed);
        totalTicks.store(0, std::memory_order_relaxed);
    }
};

std::atomic<bool> g_perfTimingEnabled{false};

// Measure intervals between SDK overlay callbacks. Keep telemetry in memory until /filter perf.
struct FrameSamples {
    std::mutex lock;
    std::array<float,4096> intervals{};
    std::size_t size{}, next{};
    LARGE_INTEGER last{};
    LARGE_INTEGER frequency{};
    std::atomic<unsigned> vanilla{}, hidden{}, custom{};
    void record() noexcept {
        std::lock_guard guard(lock);
        LARGE_INTEGER now{};
        QueryPerformanceCounter(&now);
        if (last.QuadPart && frequency.QuadPart) {
            intervals[next]=static_cast<float>(1000.0*static_cast<double>(now.QuadPart-last.QuadPart)/
                static_cast<double>(frequency.QuadPart));
            next=(next+1)%intervals.size();
            size=std::min(size+1,intervals.size());
        } else QueryPerformanceFrequency(&frequency);
        last=now;
    }
    void report(const D2RL::PluginContext* context,bool reset) noexcept {
        std::array<float,4096> values{};
        std::size_t n{};
        {
            std::lock_guard guard(lock);
            n=size;
            std::copy_n(intervals.begin(),n,values.begin());
            if (reset) {size=next=0; last={};}
        }
        std::sort(values.begin(),values.begin()+n);
        double sum{};
        for (std::size_t i=0;i<n;++i) sum+=values[i];
        char text[256]{};
        std::snprintf(text,sizeof(text),
            "PD2R frame intervals: n=%zu mean=%.2fms p95=%.2fms | audio vanilla=%u hidden=%u custom=%u",
            n,n?sum/static_cast<double>(n):0.,values[n?(n*95-1)/100:0],
            reset?vanilla.exchange(0):vanilla.load(),reset?hidden.exchange(0):hidden.load(),
            reset?custom.exchange(0):custom.load());
        context->LogInfo(text);
    }
} g_frames;

struct PerfScope {
    PerfCounter& counter;
    LARGE_INTEGER start{};
    bool timing{false};

    explicit PerfScope(PerfCounter& c) noexcept
        : counter(c), timing(g_perfTimingEnabled.load(std::memory_order_relaxed)) {
        if (timing) {
            QueryPerformanceCounter(&start);
        } else {
            counter.calls.fetch_add(1, std::memory_order_relaxed);
        }
    }
    ~PerfScope() noexcept {
        if (!timing) return;
        LARGE_INTEGER end{};
        QueryPerformanceCounter(&end);
        if (end.QuadPart >= start.QuadPart) {
            counter.Record(static_cast<std::uint64_t>(end.QuadPart - start.QuadPart));
        }
    }
};

const D2RL::PluginContext* g_ctx = nullptr;
const D2RL::OverlayService* g_overlay = nullptr;
D2RL::Overlay::CallbackHandle g_overlayCallbackHandle = D2RL::Overlay::InvalidCallbackHandle;
const D2RL::SharedEventService* g_sharedEvents = nullptr;
D2RL::SharedEvents::ListenerHandle g_uiMessageHandle = 0;
void EmitConsoleAndChat(const char* text,
                        D2RL::ConsoleMessageKind kind = D2RL::ConsoleMessageKind::Output) noexcept {
    if (!text || !*text) return;
    if (g_ctx) g_ctx->WriteConsoleMessage(text, kind);
}
const D2RL::ThreadService* g_uiThreads = nullptr;
using IsInGameFn = bool(__cdecl*)() noexcept;
IsInGameFn g_isInGame = nullptr;
D2RLChat::NativeCommands g_chatCommands;

std::atomic<bool> g_ready{false};
std::atomic<bool> g_clipCorrectionAdmitted{false};
std::atomic<bool> g_showItemsAdmitted{false};
std::atomic<bool> g_inGameFilterCoexistenceAdmitted{false};
Labels::ShowItemsJoinSwapTracker g_showItemsTracker{};
std::atomic<bool> g_showItemsUiTaskQueued{false};
std::atomic<bool> g_warnedMissingSoundRows{false};
std::atomic<bool> g_enabled{true};
std::atomic<bool> g_autoReload{true};
std::atomic<bool> g_autoShowItemsOnJoin{true};
std::atomic<bool> g_altPickupOverride{true};
std::atomic<bool> g_lightBeams{true};
std::atomic<bool> g_lightGlows{true};
std::atomic<bool> g_minimapIcons{true};
std::atomic<bool> g_dropSounds{true};
std::atomic<bool> g_dropSound3dAttenuation{false};
std::atomic<bool> g_xrayMode{false};
std::atomic<bool> g_padReveal{};
Pillars::Ticket g_itemTicket;
std::mutex g_dropLock;
NativeBeams::Owners g_nativeDrops;
NativeBeams::ParticleApi g_particles;
namespace SceneMutation {bool Owns(const void*) noexcept;}
constexpr NativeBeams::RegistryIdentity g_registryIdentity{SceneMutation::Owns};
NativeBeams::ChildStore g_children{g_registryIdentity};
std::atomic<bool> g_drainRequested{};
std::uint64_t g_registrySerial{};
bool g_registryEnded{};
NativeBeams::Parents g_parents{g_registryIdentity};
Pillars::NativeProjection g_projection{};
std::atomic<bool> g_sceneKeysVerified{};
// Optional diagnostics only. Snapshot native calls already forwarded to the game.
// The capture bound does not affect selection, layout, admission or rendering.
struct NativePaintAudit {
    struct Row {
        unsigned id{};
        int rect[4]{};
        char text[Labels::Rva::InnerNameBufferBytes]{};
    };
    struct Batch {
        Row rows[128]{};
        unsigned count{};
        bool pad{};
    };
    std::mutex lock;
    Batch batches[2]{};
    unsigned current{};
    void Observe(unsigned id,const void* rect,const void* text,bool pad) noexcept {
        if (!g_perfTimingEnabled.load(std::memory_order_relaxed)) return;
        std::lock_guard guard(lock);
        auto& batch=batches[current];
        if (batch.count>=std::size(batch.rows)) return;
        auto& row=batch.rows[batch.count];
        if (!Reader::CopyReadable(rect,row.rect,sizeof(row.rect)) || row.rect[2]<=0 || row.rect[3]<=0) return;
        if (!Reader::CopyReadable(text,row.text,sizeof(row.text))) return;
        row.text[sizeof(row.text)-1]=0;
        row.id=id;
        batch.pad=pad;
        ++batch.count;
    }
    void EndFrame() noexcept {
        std::lock_guard guard(lock);
        current^=1;
        batches[current].count=0;
    }
    void Report(const D2RL::PluginContext* ctx) noexcept {
        Batch batch;
        {
            std::lock_guard guard(lock);
            batch=batches[current^1];
        }
        char msg[320]{};
        std::snprintf(msg,sizeof(msg),"Native frame rows=%u pad=%u",batch.count,static_cast<unsigned>(batch.pad));
        ctx->LogInfo(msg);
        for (unsigned i=0;i<batch.count;++i) {
            const auto& row=batch.rows[i];
            std::snprintf(msg,sizeof(msg),"Paint row=%u id=%u rect=%d,%d,%d,%d text=%.120s",
                i+1,row.id,row.rect[0],row.rect[1],row.rect[2],row.rect[3],
                row.text+Labels::Rva::InnerNamePrefixBytes);
            ctx->LogInfo(msg);
        }
    }
};
NativePaintAudit g_nativePaint;

std::atomic<std::uint64_t> g_nextGeneration{1};
Cache::FilterStore g_filterStore;
struct CandidateReloadWatcher {
    std::filesystem::path path;
    Schema::LiveReloadWatcher watcher{};
};

std::filesystem::path g_filterJsonPath;
std::filesystem::path g_activeModRoot;
Schema::FilterPathInputs g_pathInputs{};
std::vector<CandidateReloadWatcher> g_candidateWatchers;
std::uint64_t g_lastWatcherPollMs{0};
bool g_lastReloadHotkeyHeld{false};

std::mutex g_profileMutex;
std::vector<Schema::FilterProfileDescriptor> g_discoveredProfiles;
std::string g_selectedFilter;
std::string g_activeShortPath;
std::string g_lastLoadError;
std::string g_lastFailedProfileLabel;
std::filesystem::path g_lastSelectedProfilePath;
std::atomic<bool> g_pendingInGameChatNotice{false};
std::string g_startupChatMessage;
bool g_startupChatIsError{false};

Reader::NativeReaders g_readers{};
Minimap::MinimapState g_minimap{};
std::uintptr_t g_soundLoaderBase{0};

PerfCounter g_perfFormatter{};
PerfCounter g_perfInnerName{};
PerfCounter g_perfPaint{};
PerfCounter g_perfGlyph{};
PerfCounter g_perfAutomap{};
PerfCounter g_perfPickup{};
PerfCounter g_perfQolVis{};

// Original trampolines stored in non-executable writable .data so structural
// validators (including Controller QOL's QolUnhoarderDispatch::ValidateStructural)
// can verify the RIP-relative load (48 8B 05 disp32) in the detour prologue.
Labels::LabelFormatterFn g_originalLabelFormatter = nullptr;
Labels::InnerNameWriterFn g_originalInnerNameWriter = nullptr;
Labels::SharedLabelPaintFn g_originalSharedLabelPaint = nullptr;
Labels::CorrectedGlyphBFn g_originalCorrectedGlyphB = nullptr;
Labels::IsHdModeFn g_isHdMode = nullptr;
Labels::LegacyCoordToScreenFn g_legacyCoordToScreen = nullptr;
Labels::DrawUiFilledRectFn g_drawUiFilledRect = nullptr;
Minimap::AutomapRenderUnitFn g_originalAutomapRenderUnit = nullptr;
Minimap::ProjectClientToAutomapFn g_projectClientToAutomap = nullptr;
AudioAndPickup::NativeDropPlayerFn g_originalDropPlayer = nullptr;
AudioAndPickup::NativeActionDispatchFn g_originalActionDispatch = nullptr;

D2RLSettings::Dropdown g_profileDropdown;
D2RLSettings::Status   g_statusSetting;
D2RLSettings::Toggle   g_lightBeamsSetting;
D2RLSettings::Toggle   g_lightGlowsSetting;
D2RLSettings::Toggle   g_minimapSetting;
D2RLSettings::Toggle   g_dropSoundsSetting;
D2RLSettings::Toggle   g_dropSound3dSetting;
D2RLSettings::Toggle   g_autoShowItemsSetting;
D2RLSettings::Toggle   g_altOverrideSetting;
D2RLSettings::Toggle   g_autoReloadSetting;

void SyncSettingsStatusAndDropdown() noexcept;
void SyncSettingsTogglesFromMemory() noexcept;

[[nodiscard]] bool IsInGameLootFilterActive() noexcept {
    return g_inGameFilterCoexistenceAdmitted.load(std::memory_order_relaxed) &&
           ProfileDropdown::IsInGameFilterActive(g_readers.exeBase);
}

[[nodiscard]] bool IsFilterActive() noexcept {
    return g_ready.load(std::memory_order_relaxed) &&
           g_enabled.load(std::memory_order_relaxed) &&
           !IsInGameLootFilterActive();
}

#include "ground_model.h"

[[nodiscard]] Settings ParseTomlConfig(std::string_view text) noexcept {
    Settings s{};
    bool inSection = false;
    for (std::size_t cursor = 0; cursor < text.size();) {
        const auto nl = text.find('\n', cursor);
        const auto end = (nl == text.npos) ? text.size() : nl;
        auto line = text.substr(cursor, end - cursor);
        if (cursor == 0 && line.starts_with("\xEF\xBB\xBF")) line.remove_prefix(3);
        const auto comment = line.find('#');
        const auto logical = ChatConfig::Trim(line.substr(0, comment));
        if (!logical.empty() && logical.front() == '[') {
            inSection = (logical == "[loot-filter]");
        } else if (inSection) {
            const auto eq = logical.find('=');
            if (eq != logical.npos) {
                const auto k = ChatConfig::Trim(logical.substr(0, eq));
                const auto v = ChatConfig::Trim(logical.substr(eq + 1));
                if (v == "true" || v == "false") {
                    const bool b = (v == "true");
                    if (k == "enabled") s.enabled = b;
                    else if (k == "auto_reload") s.autoReload = b;
                    else if (k == "auto_show_items_on_join") s.autoShowItemsOnJoin = b;
                    else if (k == "alt_pickup_override" || k == "ctrl_pickup_override") s.altPickupOverride = b;
                    else if (k == "light_beams") s.lightBeams = b;
                    else if (k == "light_glows") s.lightGlows = b;
                    else if (k == "minimap_icons") s.minimapIcons = b;
                    else if (k == "drop_sounds") s.dropSounds = b;
                    else if (k == "drop_sound_3d_attenuation" || k == "drop_sound_attenuation" ||
                             k == "positional_drop_sounds" || k == "sound_3d_attenuation") {
                        s.dropSound3dAttenuation = b;
                    }
                    else if (k == "xray_mode") s.xrayMode = b;
                } else if (k == "selected_filter" && v.size() >= 2 &&
                           ((v.front() == '"' && v.back() == '"') ||
                            (v.front() == '\'' && v.back() == '\''))) {
                    s.selectedFilter = std::string(v.substr(1, v.size() - 2));
                }
            }
        }
        cursor = (nl == text.npos) ? text.size() : nl + 1;
    }
    return s;
}

[[nodiscard]] bool IsNoneSelection(std::string_view value) noexcept {
    const auto trimmed = ChatConfig::Trim(value);
    const auto eqAscii = [](std::string_view a, std::string_view b) noexcept {
        if (a.size() != b.size()) return false;
        for (std::size_t i = 0; i < a.size(); ++i) {
            const char ca = (a[i] >= 'A' && a[i] <= 'Z') ? static_cast<char>(a[i] - 'A' + 'a') : a[i];
            const char cb = (b[i] >= 'A' && b[i] <= 'Z') ? static_cast<char>(b[i] - 'A' + 'a') : b[i];
            if (ca != cb) return false;
        }
        return true;
    };
    return eqAscii(trimmed, "none") || eqAscii(trimmed, "off") || eqAscii(trimmed, "none (off)");
}

void SyncSettingsTogglesFromMemory() noexcept;

void LoadTomlSettings() noexcept {
    char buf[ConfigCapacity]{};
    unsigned required = 0;
    Settings s{};
    if (g_ctx && g_ctx->ReadConfig(buf, sizeof(buf), &required) && required <= sizeof(buf)) {
        const auto len = strnlen_s(buf, sizeof(buf));
        if (len < sizeof(buf)) {
            s = ParseTomlConfig(std::string_view(buf, len));
        }
    }
    if (!s.selectedFilter.empty() && IsNoneSelection(s.selectedFilter)) {
        s.enabled = false;
        s.selectedFilter = "none";
    }
    g_enabled.store(s.enabled, std::memory_order_release);
    g_autoReload.store(s.autoReload, std::memory_order_release);
    g_autoShowItemsOnJoin.store(s.autoShowItemsOnJoin, std::memory_order_release);
    g_altPickupOverride.store(s.altPickupOverride, std::memory_order_release);
    g_lightBeams.store(s.lightBeams, std::memory_order_release);
    g_lightGlows.store(s.lightGlows, std::memory_order_release);
    g_minimapIcons.store(s.minimapIcons, std::memory_order_release);
    g_dropSounds.store(s.dropSounds, std::memory_order_release);
    g_dropSound3dAttenuation.store(s.dropSound3dAttenuation, std::memory_order_release);
    g_xrayMode.store(s.xrayMode, std::memory_order_release);
    {
        std::lock_guard lock(g_profileMutex);
        g_selectedFilter = s.selectedFilter;
    }
    SyncSettingsTogglesFromMemory();
}

void SavePluginConfig(bool persistSelectedFilter = false) noexcept {
    if (!g_ctx) return;
    (void)ChatConfig::Save(
        g_ctx, "loot-filter",
        {
            {"enabled", g_enabled.load()},
            {"auto_reload", g_autoReload.load()},
            {"auto_show_items_on_join", g_autoShowItemsOnJoin.load()},
            {"alt_pickup_override", g_altPickupOverride.load()},
            {"light_beams", g_lightBeams.load()},
            {"light_glows", g_lightGlows.load()},
            {"minimap_icons", g_minimapIcons.load()},
            {"drop_sounds", g_dropSounds.load()},
            {"drop_sound_3d_attenuation", g_dropSound3dAttenuation.load()},
        },
        ConfigCapacity);

    if (persistSelectedFilter) {
        std::string sel;
        {
            std::lock_guard lock(g_profileMutex);
            sel = g_selectedFilter;
        }
        char buf[ConfigCapacity]{};
        unsigned required = 0;
        if (g_ctx->ReadConfig(buf, sizeof(buf), &required) && required <= sizeof(buf)) {
            const auto len = strnlen_s(buf, sizeof(buf));
            if (len < sizeof(buf)) {
                const std::string updated = ProfileDropdown::UpdateTomlString(
                    std::string_view(buf, len), "loot-filter", "selected_filter", sel);
                if (updated.size() < ConfigCapacity) {
                    (void)g_ctx->WriteConfig(updated.c_str());
                }
            }
        }
    }
}

[[nodiscard]] Schema::FilterPathInputs BuildFilterPathInputs(const D2RL::PluginContext* ctx) {
    Schema::FilterPathInputs in{};
    if (!ctx) return in;
    if (ctx->modDirectory && ctx->modDirectory[0]) {
        in.modDirectory = ctx->modDirectory;
    }
    if (ctx->modSupportDirectory && ctx->modSupportDirectory[0]) {
        in.modSupportDirectory = ctx->modSupportDirectory;
    }
    if (ctx->pluginConfigPath && ctx->pluginConfigPath[0]) {
        in.pluginConfigPath = ctx->pluginConfigPath;
    }
    if (ctx->scopeRootDirectory && ctx->scopeRootDirectory[0]) {
        in.scopeRootDirectory = ctx->scopeRootDirectory;
    }
    if (ctx->activeMod && ctx->activeMod[0]) {
        in.activeMod = ctx->activeMod;
    }
    if (ctx->exeBase) {
        wchar_t exeBuf[4096]{};
        const DWORD len = GetModuleFileNameW(reinterpret_cast<HMODULE>(ctx->exeBase), exeBuf, 4096);
        if (len > 0 && len < 4096) {
            in.gameDirectory = std::filesystem::path(exeBuf, exeBuf + len).parent_path();
        }
    }
    return in;
}

void RefreshDiscoveredProfiles() noexcept {
    try {
        auto discovered = Schema::DiscoverFilterProfiles(g_pathInputs);
        const auto candidates = Schema::BuildFilterJsonCandidates(g_pathInputs, &discovered);

        std::lock_guard lock(g_profileMutex);
        std::vector<CandidateReloadWatcher> nextWatchers;
        nextWatchers.reserve(candidates.size());
        for (const auto& c : candidates) {
            CandidateReloadWatcher cw{.path = c};
            bool matchedExisting = false;
            for (const auto& oldCw : g_candidateWatchers) {
                if (Schema::PathEquivalent(oldCw.path, c)) {
                    cw.watcher = oldCw.watcher;
                    matchedExisting = true;
                    break;
                }
            }
            if (!matchedExisting) {
                cw.watcher.Resync(Schema::ReadFilterFileStamp(c));
            }
            nextWatchers.push_back(std::move(cw));
        }
        g_candidateWatchers = std::move(nextWatchers);
        g_discoveredProfiles = std::move(discovered);
    } catch (...) {
    }
}

[[nodiscard]] std::string FindProfileShortPath(const std::filesystem::path& p) noexcept {
    std::lock_guard lock(g_profileMutex);
    for (const auto& prof : g_discoveredProfiles) {
        if (Schema::PathEquivalent(prof.path, p)) {
            return prof.shortPath;
        }
    }
    return p.filename().generic_string();
}

[[nodiscard]] std::string FindProfileDisplayLabel(const std::filesystem::path& p) noexcept {
    std::lock_guard lock(g_profileMutex);
    for (const auto& prof : g_discoveredProfiles) {
        if (Schema::PathEquivalent(prof.path, p)) {
            return prof.displayName;
        }
    }
    return p.filename().generic_string();
}

void ResyncCandidateWatchers() noexcept {
    std::lock_guard lock(g_profileMutex);
    for (auto& cw : g_candidateWatchers) {
        cw.watcher.Resync(Schema::ReadFilterFileStamp(cw.path));
    }
}

bool ReloadFilterJson(const char* trigger,
                      const std::filesystem::path& preferredPath = {},
                      bool strictTarget = false,
                      bool reloadToml = true) noexcept {
    try {
        const std::filesystem::path requestedPath = preferredPath;
        RefreshDiscoveredProfiles();
        if (reloadToml) {
            LoadTomlSettings();
        }

        bool noneSelected = false;
        {
            std::lock_guard lock(g_profileMutex);
            noneSelected = requestedPath.empty() && IsNoneSelection(g_selectedFilter);
            if (noneSelected) {
                g_filterJsonPath.clear();
                g_activeShortPath.clear();
                g_lastLoadError.clear();
                g_lastFailedProfileLabel.clear();
                g_lastSelectedProfilePath.clear();
                g_pendingInGameChatNotice.store(false, std::memory_order_release);
            }
        }
        if (noneSelected) {
            g_filterStore.Publish(nullptr);
            g_minimap.Clear();
            ResyncCandidateWatchers();
            SyncSettingsStatusAndDropdown();
            return true;
        }

        std::vector<std::filesystem::path> ordered;
        {
            std::lock_guard lock(g_profileMutex);
            if (strictTarget && !requestedPath.empty()) {
                ordered.push_back(requestedPath.lexically_normal());
            } else {
                ordered = Schema::SelectReloadTargetCandidates(
                    g_pathInputs, g_discoveredProfiles, g_selectedFilter,
                    g_lastSelectedProfilePath, g_filterJsonPath, requestedPath);
            }
        }
        if (ordered.empty()) {
            if (g_ctx) g_ctx->LogWarn("[loot-filter] Selected profile unavailable. No substitute loaded.");
            return false;
        }

        bool anyExists = false;
        for (const auto& c : ordered) {
            if (Schema::ReadFilterFileStamp(c).exists) {
                anyExists = true;
                break;
            }
        }

        const auto nextGen = g_nextGeneration.fetch_add(1, std::memory_order_acq_rel);
        std::shared_ptr<Schema::FilterRuleTable> table;
        std::filesystem::path loadedPath;
        std::string firstHumanError;
        std::filesystem::path firstFailedPath;

        for (std::size_t i = 0; i < ordered.size(); ++i) {
            const auto& candidate = ordered[i];
            if (anyExists && !Schema::ReadFilterFileStamp(candidate).exists) {
                continue;
            }
            std::string humanErr;
            table = Schema::LoadFilterRuleTable(
                candidate, nextGen,
                [](const char* warnMsg) {
                    if (g_ctx && warnMsg) g_ctx->LogWarn(warnMsg);
                },
                g_activeModRoot, &humanErr);
            if (table) {
                loadedPath = candidate;
                break;
            }
            if (firstHumanError.empty() && !humanErr.empty()) {
                firstHumanError = std::move(humanErr);
                firstFailedPath = candidate;
            }
            if (!anyExists || strictTarget || ordered.size() == 1U) break;
        }

        if (!table) {
            ResyncCandidateWatchers();
            if (anyExists || strictTarget || ordered.size() == 1U) {
                const auto failedPath =
                    !firstFailedPath.empty() ? firstFailedPath : ordered.front();
                const std::string failedLabel = FindProfileDisplayLabel(failedPath);
                const std::string errReason =
                    !firstHumanError.empty()
                        ? firstHumanError
                        : "Filter file could not be read or parsed.";
                const bool preservedPrevious = (g_filterStore.CurrentRules() != nullptr);
                char consoleErr[512]{};
                std::snprintf(consoleErr, sizeof(consoleErr),
                              "loot-filter ERROR (%s): %s%s",
                              failedPath.filename().generic_string().c_str(),
                              errReason.c_str(),
                              preservedPrevious ? " [last-valid-rules-preserved]" : "");
                const bool inGameNow = (g_isInGame != nullptr && g_isInGame());
                {
                    std::lock_guard lock(g_profileMutex);
                    g_lastLoadError = errReason;
                    g_lastFailedProfileLabel = failedLabel;
                    if (!failedPath.empty()) {
                        g_lastSelectedProfilePath = failedPath;
                    }
                    if ((!inGameNow || (trigger && std::strcmp(trigger, "startup") == 0)) &&
                        g_enabled.load(std::memory_order_relaxed)) {
                        g_startupChatMessage = consoleErr;
                        g_startupChatIsError = true;
                        g_pendingInGameChatNotice.store(true, std::memory_order_release);
                    } else {
                        g_pendingInGameChatNotice.store(false, std::memory_order_release);
                    }
                }
                if (g_ctx) {
                    if (inGameNow) {
                        g_ctx->WriteConsoleMessage(consoleErr, D2RL::ConsoleMessageKind::Warning);
                    }
                    g_ctx->LogWarn(consoleErr);
                }
            }
            SyncSettingsStatusAndDropdown();
            return false;
        }

        const std::string shortPath = FindProfileShortPath(loadedPath);
        const std::string displayName =
            !table->filterName.empty() ? table->filterName
                                       : loadedPath.filename().generic_string();
        char chatMsg[320]{};
        std::snprintf(chatMsg, sizeof(chatMsg),
                      "loot-filter: loaded '%s' (%zu rules, schema v%u) [%s].",
                      displayName.c_str(), table->rules.size(), table->schema,
                      shortPath.c_str());
        const bool inGameNow = (g_isInGame != nullptr && g_isInGame());
        {
            std::lock_guard lock(g_profileMutex);
            g_filterJsonPath = loadedPath;
            g_activeShortPath = shortPath;
            g_lastLoadError.clear();
            g_lastFailedProfileLabel.clear();
            g_lastSelectedProfilePath = loadedPath;
            if ((!inGameNow || (trigger && std::strcmp(trigger, "startup") == 0)) &&
                g_enabled.load(std::memory_order_relaxed)) {
                g_startupChatMessage = chatMsg;
                g_startupChatIsError = false;
                g_pendingInGameChatNotice.store(true, std::memory_order_release);
            } else {
                g_pendingInGameChatNotice.store(false, std::memory_order_release);
            }
        }
        table->xrayMode = g_xrayMode.load(std::memory_order_acquire);
        g_filterStore.Publish(table);
        g_minimap.Clear();
        ResyncCandidateWatchers();
        SyncSettingsStatusAndDropdown();

        if (g_ctx) {
            char msg[384]{};
            std::snprintf(msg, sizeof(msg),
                          "[loot-filter] Loaded %s (%s): schema v%u, %zu rules "
                          "(%zu hide, %zu bg, %zu text, %zu border, %zu sound, %zu minimap, %zu stat) [gen=%llu].",
                          shortPath.c_str(), trigger ? trigger : "init", table->schema,
                          table->rules.size(), table->hiddenRules, table->backgroundRules,
                          table->textColorRules, table->borderColorRules, table->soundRules,
                          table->minimapIconRules, table->statRules,
                          static_cast<unsigned long long>(table->generation));
            g_ctx->LogInfo(msg);
            if (inGameNow && (!trigger || std::strcmp(trigger, "startup") != 0)) {
                g_ctx->WriteConsoleMessage(chatMsg);
            }
        }
        return true;
    } catch (...) {
        if (g_ctx) g_ctx->LogWarn("[loot-filter] Exception while loading filter.json; previous rules preserved.");
        return false;
    }
}

void PollLiveReloadAndHotkeys() noexcept {
    if (!g_enabled.load(std::memory_order_relaxed)) return;
    const auto nowMs = GetTickCount64();

    // Check Ctrl+Shift+F9 manual reload chord only when F9 is physically down
    if ((GetAsyncKeyState(VK_F9) & 0x8000) != 0) {
        DWORD fgPid = 0;
        (void)GetWindowThreadProcessId(GetForegroundWindow(), &fgPid);
        if (fgPid == GetCurrentProcessId()) {
            const bool chord = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0 &&
                               (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
            if (chord && !g_lastReloadHotkeyHeld) {
                std::filesystem::path targetPath;
                {
                    std::lock_guard lock(g_profileMutex);
                    targetPath = !g_lastSelectedProfilePath.empty() ? g_lastSelectedProfilePath
                                                                    : g_filterJsonPath;
                }
                (void)ReloadFilterJson("Ctrl+Shift+F9", targetPath);
            }
            g_lastReloadHotkeyHeld = chord;
        } else {
            g_lastReloadHotkeyHeld = false;
        }
    } else {
        g_lastReloadHotkeyHeld = false;
    }

    if (!g_autoReload.load(std::memory_order_relaxed)) return;
    if (nowMs < g_lastWatcherPollMs || (nowMs - g_lastWatcherPollMs) < 350U) return;
    g_lastWatcherPollMs = nowMs;

    std::filesystem::path changedPath;
    {
        std::lock_guard lock(g_profileMutex);
        if (g_candidateWatchers.empty()) return;
        std::filesystem::path activeTarget =
            !g_lastSelectedProfilePath.empty() ? g_lastSelectedProfilePath : g_filterJsonPath;
        if (activeTarget.empty()) {
            activeTarget = Schema::ResolveConfiguredProfilePath(
                g_selectedFilter, g_discoveredProfiles);
        }
        if (activeTarget.empty() && !g_selectedFilter.empty()) return;
        for (auto& cw : g_candidateWatchers) {
            if (!activeTarget.empty() && !Schema::PathEquivalent(cw.path, activeTarget)) {
                continue;
            }
            const auto stamp = Schema::ReadFilterFileStamp(cw.path);
            if (cw.watcher.Observe(stamp, nowMs, 600U)) {
                changedPath = cw.path;
                break;
            }
        }
    }
    if (!changedPath.empty()) {
        (void)ReloadFilterJson("auto-reload", changedPath);
    }
}

// ============================================================================
// Hook 1: 0x1FA9F0 (LabelFormatter)
// ============================================================================
std::uint8_t __fastcall DetourLabelFormatter(
    void* unit, void* dest, void* record, std::uint32_t flags,
    std::uint64_t stack5, std::uint64_t stack6) noexcept {
    const auto orig = g_originalLabelFormatter;
    if (!orig) return 0;

    if (!IsFilterActive() || !unit || !dest) {
        return orig(unit, dest, record, flags, stack5, stack6);
    }

    const auto caller = reinterpret_cast<std::uintptr_t>(_ReturnAddress());
    const auto base = g_readers.exeBase;
    const bool firstCall = (caller == base + Labels::Rva::LabelFormatterCall1 + Labels::Rva::DirectCallBytes);
    const bool secondCall = (caller == base + Labels::Rva::LabelFormatterCall2 + Labels::Rva::DirectCallBytes);
    const bool controllerCall = (caller == base + Labels::Rva::ControllerFormatterReturn);

    if (!firstCall && !secondCall && !controllerCall) {
        return orig(unit, dest, record, flags, stack5, stack6);
    }

    bool paired = false;
    void* const effectiveRecord = Labels::ResolveEffectiveFormatterRecord(
        firstCall, secondCall, controllerCall, dest, record, paired);
    if (!paired) {
        return orig(unit, dest, record, flags, stack5, stack6);
    }

    PerfScope perf(g_perfFormatter);
    const auto snapshot = g_filterStore.Pin();
    const auto* table = snapshot.rules.get();
    const auto prevScope = Labels::g_activeFormatter;
    Labels::g_activeFormatter = {};

    if (table) {
        Reader::UnitHeader hdr{};
        if (Reader::ReadUnitHeader(unit, hdr) &&
            Reader::AllowsMode(hdr.mode, Reader::Purpose::VerifiedLabel)) {
            Schema::ItemFacts facts{};
            Schema::EvaluatedDecision decision{};
            const bool matched = g_readers.EvaluateUnit(
                unit, 0, table, *snapshot.cache, Reader::Purpose::VerifiedLabel, facts, decision);

            if (matched && decision.show && decision.hasMinimapIcon &&
                g_minimapIcons.load(std::memory_order_relaxed)) {
                (void)g_minimap.ObserveEvaluatedGroundUnit(unit, hdr, facts, decision,
                                                           table->generation, g_ctx);
            }

            // Reject hidden items directly in LabelFormatter (0x1FA9F0 -> return 0) so they
            // never consume a native slot (the loader owns the display limit) or
            // occupy space in the 16-step screen-space collision solver (0x1516A90 / 0x15190A0).
            if (matched && !decision.show) {
                const bool ctrlOverride =
                    (firstCall || secondCall) &&
                    g_altPickupOverride.load(std::memory_order_relaxed) &&
                    AudioAndPickup::IsKeyboardCtrlHeldCached(GetTickCount64());
                if (!ctrlOverride && !(controllerCall && g_padReveal.load())) {
                    Labels::ResetRejectedFormatterRecord(
                        effectiveRecord, dest, firstCall || secondCall);
                    Labels::g_activeFormatter = prevScope;
                    return 0;
                }
            }

            const std::uint32_t qty =
                (!Tables::IsGoldCode(facts.code) && facts.quantityKnown) ? facts.quantity : 1U;

            Labels::g_activeFormatter = Labels::ActiveFormatterScope{
                .unit = unit,
                .dest = dest,
                .unitId = hdr.unitId,
                .quantity = qty,
                .hasDecision = matched,
                .decision = decision,
            };
        }
    }

    const auto res = orig(unit, dest, record, flags, stack5, stack6);
    Labels::g_activeFormatter = prevScope;
    return res;
}

// ============================================================================
// Hook 2: 0xCBEB0 (InnerNameWriter)
// ============================================================================
std::uint64_t __fastcall DetourInnerNameWriter(
    void* unit, void* output, std::uint32_t bufferSize, void* outMetadata) noexcept {
    const auto orig = g_originalInnerNameWriter;
    if (!orig) return 0;

    const auto result = orig(unit, output, bufferSize, outMetadata);
    const auto caller = reinterpret_cast<std::uintptr_t>(_ReturnAddress());
    if (caller != g_readers.exeBase + Labels::Rva::InnerNameWriterCaller + Labels::Rva::DirectCallBytes ||
        !unit || !output || bufferSize != Labels::Rva::InnerNameBufferBytes) {
        return result;
    }

    const auto& scope = Labels::g_activeFormatter;
    if (scope.unit != unit || scope.dest != output || !scope.unitId) {
        return result;
    }

    const bool hasCustomName = scope.hasDecision && scope.decision.hasName && scope.decision.bytes > 1;
    const bool hasStackQty = scope.quantity > 1U;
    if (!hasCustomName && !hasStackQty) {
        return result;
    }

    PerfScope perf(g_perfInnerName);
    const auto outputAddr = reinterpret_cast<std::uintptr_t>(output);
    if (outputAddr < Labels::Rva::GroundTextOffset ||
        outputAddr > UINTPTR_MAX - Labels::Rva::InnerNameBufferBytes) {
        return result;
    }

    constexpr std::size_t kCapacity =
        Labels::Rva::InnerNameBufferBytes - Labels::Rva::InnerNamePrefixBytes;
    const auto textAddr = outputAddr + Labels::Rva::InnerNamePrefixBytes;
    std::array<char, kCapacity> currentBuf{};
    if (!Reader::CopyReadable(reinterpret_cast<const void*>(textAddr), currentBuf.data(),
                              currentBuf.size())) {
        return result;
    }
    const auto* nul = static_cast<const char*>(
        std::memchr(currentBuf.data(), '\0', currentBuf.size()));
    if (!nul || nul == currentBuf.data()) {
        return result;
    }

    const std::string_view nativeName(currentBuf.data(),
                                      static_cast<std::size_t>(nul - currentBuf.data()));
    std::array<char, Labels::Rva::InnerNameBufferBytes> expandedBuf{};
    std::size_t expandedLen = 0;
    std::string_view baseName = nativeName;
    if (hasCustomName) {
        const std::string_view configuredName(scope.decision.name.data(),
                                              scope.decision.bytes - 1U);
        if (Cache::QuantityFormat::ExpandNameTemplate(configuredName, nativeName,
                                                      expandedBuf.data(), kCapacity, expandedLen)) {
            baseName = std::string_view(expandedBuf.data(), expandedLen);
        } else {
            baseName = configuredName;
        }
    }

    std::array<char, Labels::Rva::InnerNameBufferBytes> formatted{};
    const char* replacement = baseName.data();
    std::size_t replacementBytes = baseName.size() + 1U;

    if (hasStackQty) {
        std::size_t formattedLen = 0;
        if (Cache::QuantityFormat::Append(baseName, scope.quantity, formatted.data(), kCapacity,
                                          formattedLen)) {
            replacement = formatted.data();
            replacementBytes = formattedLen + 1U;
        } else if (!hasCustomName) {
            return result;
        }
    }

    if (replacementBytes <= kCapacity) {
        (void)Reader::WriteWritable(reinterpret_cast<void*>(textAddr), replacement,
                                    replacementBytes);
    }
    return result;
}

// ============================================================================
// Hook 3: 0x1FA8E0 (SharedLabelPaint)
// ============================================================================
void __fastcall DetourSharedLabelPaint(void* rect, void* textArg, void* colorArg) noexcept {
    const auto orig = g_originalSharedLabelPaint;
    if (!orig) return;

    const auto caller = reinterpret_cast<std::uintptr_t>(_ReturnAddress());
    const auto base = g_readers.exeBase;
    const bool isKeyboardGroundCall = (caller == base + Labels::Rva::KeyboardPaintReturn);
    const bool isGroundCall = isKeyboardGroundCall ||
                              (caller == base + Labels::Rva::ControllerPaintReturn);
    if (!isGroundCall || !IsFilterActive()) {
        orig(rect, textArg, colorArg);
        return;
    }

    const auto snapshot = g_filterStore.Pin();
    const auto* table = snapshot.rules.get();
    if (!table) {
        orig(rect, textArg, colorArg);
        return;
    }

    PerfScope perf(g_perfPaint);
    const auto recAddr = reinterpret_cast<std::uintptr_t>(rect);
    const auto textAddr = reinterpret_cast<std::uintptr_t>(textArg);
    const auto colAddr = reinterpret_cast<std::uintptr_t>(colorArg);
    const bool paired = rect && textArg && colorArg &&
                        recAddr <= UINTPTR_MAX - 0x80U &&
                        textAddr == recAddr + Labels::Rva::GroundTextOffset &&
                        colAddr == recAddr + Labels::Rva::GroundColorOffset;

    if (!paired) {
        orig(rect, textArg, colorArg);
        return;
    }

    std::uint32_t recordId = 0;
    if (!Reader::CopyReadable(reinterpret_cast<const void*>(recAddr + Labels::Rva::GroundRecordIdOffset),
                              &recordId, sizeof(recordId)) ||
        recordId == 0) {
        orig(rect, textArg, colorArg);
        return;
    }

    const auto nowMs = GetTickCount64();
    Schema::ItemFacts facts{};
    Schema::EvaluatedDecision decision{};
    if (!snapshot.cache->LookupByUnitId(recordId, table->generation, nowMs,
                                table->usesSellPrice, facts, decision) ||
        !decision.matched) {
        g_nativePaint.Observe(recordId,rect,textArg,!isKeyboardGroundCall);
        orig(rect, textArg, colorArg);
        return;
    }

    // Conceal ground label when rule has show:false (unless keyboard Ctrl override is held)
    if (!decision.show) {
        if (!(!isKeyboardGroundCall && g_padReveal.load()) && !(isKeyboardGroundCall &&
              g_altPickupOverride.load(std::memory_order_relaxed) &&
              AudioAndPickup::IsKeyboardCtrlHeldCached(nowMs))) {
            return;
        }
    }

    void* forwardedColor = colorArg;
    std::array<float, 4> customBg{};
    if (decision.hasBackground) {
        std::array<float, 4> nativeRgba{};
        if (Reader::CopyReadable(colorArg, nativeRgba.data(), sizeof(nativeRgba)) &&
            Labels::IsKnownNativeBlackBackground(nativeRgba)) {
            customBg = decision.background;
            forwardedColor = customBg.data();
        }
    }

    const float* const prevGlyphColor = Labels::g_activeGlyphColor;
    std::array<float, 4> customText{};
    if (decision.hasTextColor) {
        customText = decision.textColor;
        Labels::g_activeGlyphColor = customText.data();
    } else {
        Labels::g_activeGlyphColor = nullptr;
    }

    g_nativePaint.Observe(recordId,rect,textArg,!isKeyboardGroundCall);
    orig(rect, textArg, forwardedColor);
    Labels::g_activeGlyphColor = prevGlyphColor;

    if (decision.hasBorderColor) {
        Labels::DrawLabelBorder(rect, decision.borderColor, g_isHdMode,
                                g_legacyCoordToScreen, g_drawUiFilledRect);
    }
}

// ============================================================================
// Hook 4: 0x658510 (CorrectedGlyphB)
// ============================================================================
std::uint64_t __fastcall DetourCorrectedGlyphB(
    void* glyphContext, float x, float y, const float* nativeRgba) noexcept {
    const auto orig = g_originalCorrectedGlyphB;
    if (!orig) return 0;

    const float* const overrideColor = Labels::g_activeGlyphColor;
    if (!overrideColor) {
        return orig(glyphContext, x, y, nativeRgba);
    }

    const auto caller = reinterpret_cast<std::uintptr_t>(_ReturnAddress());
    if (caller != g_readers.exeBase + Labels::Rva::CorrectedGlyphBCaller + Labels::Rva::DirectCallBytes ||
        !nativeRgba) {
        return orig(glyphContext, x, y, nativeRgba);
    }

    PerfScope perf(g_perfGlyph);
    std::array<float, 4> before{};
    if (!Reader::CopyReadable(nativeRgba, before.data(), sizeof(before))) {
        return orig(glyphContext, x, y, nativeRgba);
    }
    for (float c : before) {
        if (!std::isfinite(c) || c < 0.0f || c > 1.001f) {
            return orig(glyphContext, x, y, nativeRgba);
        }
    }
    return orig(glyphContext, x, y, overrideColor);
}

// ============================================================================
// Hook 5: 0xD76E0 (AutomapRenderUnit) + Overlay Frame & Game-Join Callbacks
// ============================================================================
void FlushPendingInGameChatNotice() noexcept {
    if (!g_ctx || !g_pendingInGameChatNotice.exchange(false, std::memory_order_acq_rel)) {
        return;
    }
    std::string msg;
    bool isErr = false;
    {
        std::lock_guard lock(g_profileMutex);
        msg = g_startupChatMessage;
        isErr = g_startupChatIsError;
    }
    if (!msg.empty()) {
        g_ctx->WriteConsoleMessage(
            msg.c_str(),
            isErr ? D2RL::ConsoleMessageKind::Warning : D2RL::ConsoleMessageKind::Output);
    }
}

thread_local bool g_updatingShowItems = false;

void ResetGameJoinShowItemsState(bool endSession=true) noexcept {
    {
        std::lock_guard guard(g_dropLock);
        g_itemTicket.Cancel();
        g_filterStore.EndSession();
        if (endSession) {g_nativeDrops.Reset();g_parents.Reset();}
        else g_nativeDrops.Invalidate();
    }
    g_showItemsTracker.ResetForGameJoin();
}

void CheckControllerToKeyboardSwap() noexcept {
    g_showItemsTracker.ObserveControllerMode(
        g_readers.exeBase, g_showItemsAdmitted.load(std::memory_order_relaxed));
}

void TryApplyGameJoinActionsOnUiThread() noexcept {
    if (g_updatingShowItems || !g_ready.load(std::memory_order_relaxed) || !g_readers.exeBase) {
        return;
    }
    if (g_isInGame && !g_isInGame()) {
        ResetGameJoinShowItemsState();
        return;
    }
    const bool admitted = g_showItemsAdmitted.load(std::memory_order_relaxed);
    bool shouldAutoShow = false;
    if (g_showItemsTracker.pendingJoin.load(std::memory_order_acquire)) {
        shouldAutoShow = admitted &&
                         g_enabled.load(std::memory_order_relaxed) &&
                         !IsInGameLootFilterActive() &&
                         g_autoShowItemsOnJoin.load(std::memory_order_relaxed) &&
                         g_filterStore.CurrentRules() != nullptr;
        if (shouldAutoShow) {
            std::lock_guard lock(g_profileMutex);
            if (IsNoneSelection(g_selectedFilter)) {
                shouldAutoShow = false;
            }
        }
    }
    const bool altKeyHeld = AudioAndPickup::IsKeyboardAltHeld(
        GetAsyncKeyState(VK_LMENU), GetAsyncKeyState(VK_RMENU));
    g_updatingShowItems = true;
    const std::uint8_t events = g_showItemsTracker.StepOnUiThread(
        g_readers.exeBase, admitted, g_readers.IsLocalPlayerReady(),
        shouldAutoShow, GetTickCount64(), altKeyHeld);
    g_updatingShowItems = false;

    if ((events & static_cast<std::uint8_t>(Labels::ShowItemsStepEvents::AttemptedJoinEnable)) != 0U ||
        g_pendingInGameChatNotice.load(std::memory_order_relaxed)) {
        FlushPendingInGameChatNotice();
    }
    if (g_ctx) {
        if ((events & static_cast<std::uint8_t>(Labels::ShowItemsStepEvents::EnabledOnJoin)) != 0U) {
            g_ctx->LogInfo("[loot-filter] Enabled ground item labels on game join.");
        }
        if ((events & static_cast<std::uint8_t>(Labels::ShowItemsStepEvents::JoinTimedOut)) != 0U) {
            g_ctx->LogWarn(
                "[loot-filter] Timed out waiting to enable ground item labels on game join.");
        }
        if ((events & static_cast<std::uint8_t>(Labels::ShowItemsStepEvents::SwapTimedOut)) != 0U) {
            g_ctx->LogWarn(
                "[loot-filter] Timed out waiting to reopen ground item labels after input mode switch.");
        }
    }
}

void QueueGameJoinUiTask() noexcept {
    if (!g_uiThreads || !g_uiThreads->runOnUiThread || !g_ctx) {
        return;
    }
    if (!g_showItemsUiTaskQueued.exchange(true, std::memory_order_acq_rel)) {
        if (g_uiThreads->runOnUiThread(
                g_ctx,
                [](const D2RL::PluginContext*, void*) noexcept {
                    g_showItemsUiTaskQueued.store(false, std::memory_order_release);
                    TryApplyGameJoinActionsOnUiThread();
                },
                nullptr) != D2RL::Threads::Result::Success) {
            g_showItemsUiTaskQueued.store(false, std::memory_order_release);
        }
    }
}

auto __cdecl OnUiMessageEvent(const D2RL::PluginContext*,
                              const D2RL::SharedEvents::UiMessageEvent* event,
                              void*) noexcept -> D2RL::SharedEvents::UiMessageAction {
    if (!event || event->structSize < D2RL::SharedEvents::UiMessageEventRequiredSize) {
        return D2RL::SharedEvents::UiMessageAction::Continue;
    }
    if (g_isInGame && !g_isInGame()) {
        ResetGameJoinShowItemsState();
        return D2RL::SharedEvents::UiMessageAction::Continue;
    }
    CheckControllerToKeyboardSwap();
    if (g_showItemsTracker.HasPendingWork() ||
        g_pendingInGameChatNotice.load(std::memory_order_relaxed)) {
        QueueGameJoinUiTask();
    }
    return D2RL::SharedEvents::UiMessageAction::Continue;
}

void __fastcall DetourAutomapRenderUnit(void* unit, void* automapContext) noexcept {
    const auto orig = g_originalAutomapRenderUnit;
    if (!orig) return;

    orig(unit, automapContext);

    if (!g_ready.load(std::memory_order_relaxed) || !unit) {
        return;
    }

    std::uint32_t unitType = 0xFFFFFFFFU;
    if (!Reader::CopyReadable(unit, &unitType, sizeof(unitType))) return;

    if (unitType == 0U && g_pendingInGameChatNotice.load(std::memory_order_relaxed)) {
        FlushPendingInGameChatNotice();
    }

    if (!g_enabled.load(std::memory_order_relaxed) ||
        IsInGameLootFilterActive() ||
        !g_minimapIcons.load(std::memory_order_relaxed) ||
        !automapContext || !g_projectClientToAutomap) {
        return;
    }

    const auto snapshot = g_filterStore.Pin();
    const auto* table = snapshot.rules.get();
    if (!table || table->minimapIconRules == 0) return;

    PerfScope perf(g_perfAutomap);
    if (unitType == Reader::UnitTypeItem) {
        (void)g_minimap.ObserveGroundUnit(unit, table, g_readers, *snapshot.cache, g_ctx);
        g_minimap.ProjectAndPublish(automapContext, g_projectClientToAutomap, g_readers.exeBase,
                                    table->generation, false, g_ctx);
    } else if (unitType == 0U) {
        // Player unit pass: discover any ground items directly from the client item table
        // and project all active ground item markers into the current automap clip.
        g_minimap.ScanClientGroundItems(g_readers.exeBase, table, g_readers, *snapshot.cache, g_ctx);
        g_minimap.ProjectAndPublish(automapContext, g_projectClientToAutomap, g_readers.exeBase,
                                    table->generation, true, g_ctx);
    }
}

// Unique match across the executable sections of the verified 1.4.0 image (ADR 0004 stamp); null otherwise.
const unsigned char* ImageUnique(const D2RL::PluginContext* ctx,const std::int16_t* pattern,std::size_t size) noexcept {
    const auto* base=reinterpret_cast<const unsigned char*>(ctx->exeBase);
    const auto* dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    const auto* nt=reinterpret_cast<const IMAGE_NT_HEADERS64*>(base+dos->e_lfanew);
    if (nt->FileHeader.TimeDateStamp!=0x69a774a9U) return nullptr;
    const auto* section=IMAGE_FIRST_SECTION(nt);
    const unsigned char* found=nullptr;
    bool twice=false;
    for (unsigned i=0;i<nt->FileHeader.NumberOfSections && !twice;++i,++section) {
        if (!(section->Characteristics&IMAGE_SCN_MEM_EXECUTE)) continue;
        const auto* hit=Pillars::FindUnique(base+section->VirtualAddress,section->Misc.VirtualSize,pattern,size,
                                            found,&twice);
        if (hit) found=hit;
    }
    return twice ? nullptr : found;
}
template<std::size_t N> const unsigned char* ImageUnique(const D2RL::PluginContext* ctx,const std::int16_t (&pattern)[N]) noexcept {
    return ImageUnique(ctx,pattern,N);
}
// True when [p, p+size) lies inside one section of the loaded image, executable when code is set. Decoded rel32
// targets are checked before any byte there is read.
bool InImage(const D2RL::PluginContext* ctx,const unsigned char* p,std::size_t size,bool code) noexcept {
    const auto* base=reinterpret_cast<const unsigned char*>(ctx->exeBase);
    const auto* nt=reinterpret_cast<const IMAGE_NT_HEADERS64*>(base+reinterpret_cast<const IMAGE_DOS_HEADER*>(base)->e_lfanew);
    const auto* section=IMAGE_FIRST_SECTION(nt);
    for (unsigned i=0;i<nt->FileHeader.NumberOfSections;++i,++section) {
        if (code && !(section->Characteristics&IMAGE_SCN_MEM_EXECUTE)) continue;
        const auto* begin=base+section->VirtualAddress;
        if (p>=begin && size<=section->Misc.VirtualSize && p<=begin+section->Misc.VirtualSize-size) return true;
    }
    return false;
}
// Target of the rel32 operand that ends at instruction+length.
const unsigned char* RelTarget(const unsigned char* instruction,std::size_t length) noexcept {
    std::int32_t rel{};
    std::memcpy(&rel,instruction+length-4,sizeof(rel));
    return instruction+length+rel;
}
template<std::size_t N> bool Starts(const unsigned char* p,const unsigned char (&bytes)[N]) noexcept {
    return std::memcmp(p,bytes,N)==0;
}

// Native HD ground projection, read from the label formatter's own calls (1.4.0: scene root 0x685750, unit
// projector 0x76a7d0, renderer 0xe21140, active camera 0xe20be0). Each call site matches once and each target
// must start with its known, undetoured entry; otherwise projection stays off.
Pillars::NativeProjection ResolveNativeProjection(const D2RL::PluginContext* ctx) noexcept {
    constexpr std::int16_t sceneCall[]{0x48,0xC7,0x45,0xE8,0,0,0,0,0xE8,-1,-1,-1,-1,0x48,0x8B,0x48,0x20,0x48,0x85,0xC9};
    constexpr std::int16_t projectCall[]{0x45,0x0F,0xB6,0xCE,0x4C,0x8D,0x45,0xE8,0x49,0x8B,0xD7,0xE8,-1,-1,-1,-1,
                                         0x84,0xC0};
    constexpr std::int16_t getterCalls[]{0x8B,0xCF,0xE8,-1,-1,-1,-1,0x48,0x8B,0xD8,0xE8,-1,-1,-1,-1,0x48,0x8B,0xC8,
                                         0xE8,-1,-1,-1,-1,0x0F,0x10,0x53,0x30,0x4C,0x8B,0xE8};
    constexpr unsigned char tlsGetter[]{0x48,0x83,0xEC,0x28,0x65,0x48,0x8B,0x04,0x25,0x58,0,0,0};
    constexpr unsigned char projectEntry[]{0x4C,0x8B,0xDC,0x55,0x56,0x57,0x41,0x57,0x49,0x8D,0x6B,0xA8,0x48,0x81,
                                           0xEC,0x38,0x01,0,0};
    constexpr unsigned char cameraEntry[]{0x40,0x53,0x48,0x81,0xEC,0,0x01,0,0};
    const auto* scene=ImageUnique(ctx,sceneCall);
    const auto* project=ImageUnique(ctx,projectCall);
    const auto* getters=ImageUnique(ctx,getterCalls);
    if (!scene || !project || !getters) return {};
    const auto* sceneRoot=RelTarget(scene+8,5);
    const auto* projectUnit=RelTarget(project+11,5);
    const auto* renderer=RelTarget(getters+10,5);
    const auto* camera=RelTarget(getters+18,5);
    if (!InImage(ctx,sceneRoot,sizeof(tlsGetter),true) || !InImage(ctx,projectUnit,sizeof(projectEntry),true) ||
        !InImage(ctx,renderer,sizeof(tlsGetter),true) || !InImage(ctx,camera,sizeof(cameraEntry),true)) return {};
    if (!Starts(sceneRoot,tlsGetter) || !Starts(projectUnit,projectEntry) || !Starts(renderer,tlsGetter) ||
        !Starts(camera,cameraEntry)) return {};
    // At elevation zero the only read of argument two is the 64-bit scene registry key.
    // Check its load, the elevation test and the jump directly to camera projection. Never
    // enter the elevated path (it would require an actual unit on the UI thread).
    constexpr unsigned char keyLoad[]{0x4c,0x8b,0x82,0xd8,0,0,0,0x41,0xb1,1};
    constexpr unsigned char zeroTest[]{0x45,0x84,0xff,0x0f,0x84};
    constexpr unsigned char ground[]{0x4c,0x8b,0x44,0x24,0x40,0x48,0x8d,0x55,0x80,0x49,0x8b,0xcd,0xe8};
    if (!InImage(ctx,projectUnit,0x120,true) || !Starts(projectUnit+0x39,keyLoad) ||
        !Starts(projectUnit+0x117,zeroTest)) return {};
    const auto* groundPath=RelTarget(projectUnit+0x11a,6);
    if (!InImage(ctx,groundPath,sizeof(ground),true) || !Starts(groundPath,ground)) return {};
    return {reinterpret_cast<Pillars::NativeProjection::SceneRootFn>(sceneRoot),
            reinterpret_cast<Pillars::NativeProjection::ProjectUnitFn>(projectUnit),
            reinterpret_cast<Pillars::NativeProjection::RendererFn>(renderer),
            reinterpret_cast<Pillars::NativeProjection::CameraFn>(camera)};
}

// The VfxComponent prologue occurs in several pools. Require the same direct
// target in both callers and verify its component stride on the admitted image.
NativeBeams::ParticleApi ResolveParticleApi(const D2RL::PluginContext* ctx) noexcept {
    using Api=NativeBeams::ParticleApi;
    constexpr std::int16_t createEntry[]{
        0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x6c,0x24,0x18,0x56,0x57,0x41,0x54,0x41,0x56,
        0x41,0x57,0x48,0x83,0xec,0x40,0x45,0x8b,0xf9,0x4d,0x8b,0xe0,0x48,0x8b,0xfa,0x48,
        0x8b,0xd9,0xe8,-1,-1,-1,-1,0x48,0x8b,0xc8,0xe8,-1,-1,-1,-1,0x48,
        0x8b,0xe8};
    constexpr std::int16_t callerEntry[]{
        0x4d,0x85,0xc0,0x0f,0x84,-1,-1,-1,-1,0x48,0x89,0x5c,0x24,0x08,0x48,0x89,
        0x74,0x24,0x10,0x57,0x48,0x83,0xec,0x30,0x41,0x8b,0xd9,0x49,0x8b,0xf8,0x8b,0xf2,
        0xe8,-1,-1,-1,-1,0x48,0x8b,0xc8,0xe8,-1,-1,-1,-1,0x44,0x8b,0xd3,
        0x41,0x81,0xe2,0xff,0xff,0x0f,0x00};
    constexpr std::int16_t floatEntry[]{
        0x40,0x53,0x56,0x48,0x81,0xec,0x88,0x00,0x00,0x00,0x48,0x8b,0x05,-1,-1,-1,
        -1,0x48,0x33,0xc4,0x48,0x89,0x44,0x24,0x78,0x48,0x8b,0xd9,0xf3,0x0f,0x11,0x54,
        0x24,0x38,0x48,0x8b,0x49,0x10,0x48,0x8b,0xf2,0x48,0x85,0xc9,0x74,-1,0xe8,-1,
        -1,-1,-1,0xeb,-1};
    constexpr std::int16_t stopEntry[]{
        0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x20,0x48,0x8b,0xf9,0xe8,-1,-1,
        -1,-1,0x48,0x8b,0xc8,0xe8,-1,-1,-1,-1,0x8b,0x57,0x18,0x48,0x8b,0xd8,
        0x8b,0xc2,0x25,0xff,0xff,0x0f,0x00,0x48,0x8b,0x4b,0x30,0x4c,0x8b,0x43,0x38,0x4c,
        0x2b,0xc1,0x49,0xc1,0xf8,0x02,0x49,0x3b,0xc0,0x73,-1,0x39,0x14,0x81,0x75,-1,
        0x48,0x8b,0xcb,0xe8,-1,-1,-1,-1,0x48,0x85,0xc0,0x74,-1,0x80,0x7f,0x1c,
        0x00,0x74,-1,0xc7,0x40,0x20,0x00,0x00,0x00,0x00,0x48,0x8b,0xcb,0x8b,0x57,0x18,
        0x48,0x8b,0x5c,0x24,0x30,0x48,0x83,0xc4,0x20,0x5f,0xe9,-1,-1,-1,-1,0x48,
        0x83,0x38,0x00};
    constexpr std::int16_t nameEntry[]{
        0x40,0x53,0x48,0x83,0xec,0x40,0x49,0x83,0x39,0x00,0x49,0x8b,0xd8,0x0f,0x84,-1,
        -1,-1,-1,0x48,0x89,0x6c,0x24,0x50,0x48,0x89,0x74,0x24,0x58,0x41,0x8b,0x71,
        0x0c,0x48,0x89,0x7c,0x24,0x38,0x4c,0x89,0x74,0x24,0x30,0x85,0xf6,0x75,-1,0x41,
        0x8b,0x71,0x08,0x48,0x8b,0x01,0x48,0x8b,0x08};
    constexpr std::int16_t releaseEntry[]{
        0x48,0x3b,0xca,0x74,-1,0x48,0x89,0x5c,0x24,0x18,0x56,0x48,0x83,0xec,0x20,0x48,
        0x8b,0xf2,0x48,0x89,0x7c,0x24,0x38,0x48,0x8b,0xd9,0x66,0x0f,0x1f,0x44,0x00,0x00,
        0x48,0x8b,0x3b,0x83,0x3f,0x00,0x75,-1,0x48,0x8d,0x4c,0x24,0x30,0xc6,0x44,0x24,
        0x30,0x00,0xe8,-1,-1,-1,-1};
    const auto* constructor=ImageUnique(ctx,nameEntry);
    const auto* release=ImageUnique(ctx,releaseEntry);
    const auto* create=ImageUnique(ctx,createEntry);
    const auto* caller=ImageUnique(ctx,callerEntry);
    const auto* set=ImageUnique(ctx,floatEntry);
    const auto* stop=ImageUnique(ctx,stopEntry);
    if (!create || !caller || !set || !stop || !InImage(ctx,caller,0x9a,true) ||
        !InImage(ctx,create,0x1bc,true) || !InImage(ctx,set,0x154,true) || !constructor || !release ||
        !InImage(ctx,constructor,0x10b,true) || !InImage(ctx,release,0x5c,true)) return {};
    constexpr unsigned char allocate[]{0x48,0x8d,0x53,0x19,0x41,0xb8,0x10,0,0,0,0x48,0x8b,8,0x4c,0x8b,0x49,8,
                                       0x48,0x8b,0xc8,0x41,0xff,0xd1};
    constexpr unsigned char freeCall[]{0x4c,0x8b,0,0x41,0xff,0x50,0x20};
    constexpr unsigned char accessor[]{0x48,0x83,0xec,0x28,0x65,0x48,0x8b,4,0x25,0x58,0,0,0};
    // AL=1 for immediate success. Queued and rejected paths clear AL.
    constexpr unsigned char applied[]{0x84,0xc0,0x74,7,0xb0,1,0xe9,0xcd,0,0,0};
    constexpr unsigned char pending[]{0x32,0xc0};
    if (!Starts(set+0x7c,applied) || !Starts(set+0x152,pending)) return {};
    if (set[0x140]!=0xe8 || constructor[0xef]!=0xe8 || release[0x4a]!=0xe8 ||
        !Starts(constructor+0xf4,allocate) || !Starts(set+0x14b,freeCall) || !Starts(release+0x55,freeCall)) return {};
    const auto* allocator=RelTarget(set+0x140,5);
    if (allocator!=RelTarget(constructor+0xef,5) || allocator!=RelTarget(release+0x4a,5) ||
        !InImage(ctx,allocator,sizeof(accessor),true) || !Starts(allocator,accessor)) return {};
    constexpr unsigned char componentEntry[]{0x48,0x89,0x5c,0x24,8,0x48,0x89,0x74,0x24,0x18,0x57,0x48,0x83,0xec,0x20};
    constexpr unsigned char stride[]{0x48,0x8d,4,0x40,0x48,0xc1,0xe0,4,0x48,3,0x47,0x38};
    constexpr unsigned char scalar[]{0x41,0xb8,0x1f,0,0,0,0x48,0x8b,0xcf,0x8b,0x10,0xe8};
    constexpr unsigned char immediate[]{0x80,0x7f,0x1c,0,0x74,0x1c,0xc7,0x40,0x20,0,0,0,0};
    constexpr unsigned char lifetime[]{0x0f,0xb6,0x8c,0x24,0x98,0,0,0,0xff,0xc1,0x89,0x48,0x20,0x4c,0x89,0x30};
    if (caller[0x79]!=0xe8 || caller[0x95]!=0xe8 || stop[0x43]!=0xe8 ||
        RelTarget(caller+0x95,5)!=set || !Starts(set+0x6c,scalar) ||
        !Starts(stop+0x4d,immediate) || !Starts(create+0x1a3,lifetime)) return {};
    const auto* component=RelTarget(caller+0x79,5);
    if (component!=RelTarget(stop+0x43,5) || !InImage(ctx,component,0xab,true) ||
        !Starts(component,componentEntry) || !Starts(component+0x9f,stride)) return {};
    // Cross-check the wrapper constructor and its retained resource name against
    // the native creation path. A resource pointer stays local to the scene pass.
    constexpr unsigned char resourceName[]{0x48,0x8b,0x49,8,0xe8};
    constexpr unsigned char retainResource[]{0x48,0x8b,0x0a,0x48,0x8b,0xfa,0x48,0x89,0x4b,8,0x48,0x85,0xc9,
                                             0x74,0xd,0xb8,1,0,0,0,0xf0,0x0f,0xc1,0x81,0xc4,0,0,0};
    if (create[0xac]!=0xe8) return {};
    const auto* factory=RelTarget(create+0xac,5);
    if (!InImage(ctx,factory,0x42,true) || !Starts(factory+0x31,resourceName) || factory[0x3d]!=0xe8) return {};
    const auto* wrap=RelTarget(factory+0x3d,5);
    if (!InImage(ctx,wrap,0x3c,true) || wrap[0x37]!=0xe8) return {};
    const auto* init=RelTarget(wrap+0x37,5);
    if (!InImage(ctx,init,0x10+sizeof(retainResource),true) || !Starts(init+0x10,retainResource)) return {};
    // Follow the creator's transform insertion and parent assignment, then the
    // pool's type getter. Never call the asserting transform getter on a stale id.
    constexpr unsigned char strideAndBase[]{
        0x48,0x69,0xc0,0xd0,0x0,0x0,0x0,0x48,0x3,0x45,0x38};
    constexpr unsigned char parentStore[]{
        0x45,0x89,0xbd,0xc0,0x0,0x0,0x0};
    constexpr unsigned char poolAt[]{
        0x49,0x8b,0x44,0x6,0x20};
    constexpr unsigned char typeRead[]{
        0x8b,0x5};
    if (create[0x113]!=0xe8 || create[0x127]!=0xe8) return {};
    const auto* insert=RelTarget(create+0x113,5);
    const auto* attach=RelTarget(create+0x127,5);
    if (!InImage(ctx,insert,0xb6,true) || insert[0x54]!=0xe8 || !Starts(insert+0xab,strideAndBase) ||
        !InImage(ctx,attach,0x434,true) || !Starts(attach+0x42d,parentStore)) return {};
    const auto* pool=RelTarget(insert+0x54,5);
    if (!InImage(ctx,pool,0x1ee,true) || pool[0x10]!=0xe8 || !Starts(pool+0x1e9,poolAt)) return {};
    const auto* type=RelTarget(pool+0x10,5);
    if (!InImage(ctx,type,0x32,true) || !Starts(type,accessor) || !Starts(type+0x27,typeRead)) return {};
    // Verify that mode zero skips the lifetime loop and its destruction
    // branch releases the existing wrapper directly through this renderer.
    constexpr std::int16_t destroyLookup[]{
        0x48,0x8b,0xce,0xe8,-1,-1,-1,-1,0x8b,0xd7,0x48,0x8b,0xc8,0x48,0x8b,0xd8,
        0xe8,-1,-1,-1,-1,0x48,0x8d,0x3c,0x40,0x48,0xc1,0xe7,0x4,0x48,0x3,0x7b,
        0x38,0x48,0x8b,0x7,0x48,0x85,0xc0};
    constexpr std::int16_t lifetimeLoop[]{
        0x48,0x8b,0x18,0x48,0x8b,0x45,0x7,0x48,0x83,0xc3,0xd0,0x48,0x3,0xd9,0x48,0x8b,
        0x0,0x44,0x8b,0x74,0xb0,0xfc,0x8b,0x43,0x20,0x85,0xc0,0xf,0x84,-1,-1,-1,
        -1,0xf3,0xf,0x10,0x43,0x24,0xf,0x2f,0xc7,0x72,0xc,0xf3,0x41,0xf,0x58,0x44,
        0x24,0x8,0xf3,0xf,0x11,0x43,0x24,0x83,0xf8,0x1,0xf,0x84,-1,-1,-1,-1,
        0x83,0xf8,0x2,0x74,0x12};
    constexpr unsigned char linkedCheck[]{
        0x80,0x78,0x28,0x0,0x74,0x2c,0x83,0x7f,0x20,0x0,0x74,0x14};
    constexpr unsigned char modeCheck[]{
        0x83,0x7f,0x20,0x0,0xf,0x84};
    constexpr unsigned char clearWrapper[]{
        0x48,0xc7,0x7,0x0,0x0,0x0,0x0};
    const auto* dispose=ImageUnique(ctx,destroyLookup);
    const auto* loop=ImageUnique(ctx,lifetimeLoop);
    if (!dispose || !loop || !InImage(ctx,dispose,0x312,true) ||
        !Starts(dispose+0x2d,linkedCheck) || !Starts(dispose+0x5f,modeCheck) ||
        RelTarget(dispose+0x63,6)!=dispose+0x2f3 || dispose[0x2fb]!=0xe8 ||
        RelTarget(dispose+0x2fb,5)!=reinterpret_cast<const unsigned char*>(g_projection.renderer) ||
        !Starts(dispose+0x30b,clearWrapper) || RelTarget(loop+0x1b,6)!=RelTarget(loop+0x3a,6) ||
        component[0x4f]!=0xe8 || RelTarget(component+0x4f,5)!=RelTarget(dispose+3,5) ||
        component[0x9a]!=0xe8 || RelTarget(component+0x9a,5)!=RelTarget(dispose+16,5)) return {};
    return {reinterpret_cast<Api::Create>(create),reinterpret_cast<Api::Component>(component),
            reinterpret_cast<Api::SetFloat>(set),reinterpret_cast<Api::Destroy>(stop),
            reinterpret_cast<Api::Allocator>(allocator),reinterpret_cast<Api::TransformType>(type)};
}

// The SDK game callback publishes eligibility and presence even while beams are toggled off.
void __cdecl ReadDrops(const D2RL::PluginContext*,void* data) noexcept {
    const auto token=reinterpret_cast<std::uint64_t>(data);
    std::uint64_t session{};
    {
        std::lock_guard guard(g_dropLock);
        if (!g_itemTicket.Owns(token)) return;
        session=g_nativeDrops.Session();
    }
    const auto snapshot=g_filterStore.Pin();
    const auto before=g_parents.BeforeScan();
    Pillars::GroundItems next;
    const bool ok=snapshot.rules && g_ready.load() && g_itemTicket.Owns(token) &&
        next.Read(*snapshot.rules,g_readers,*snapshot.cache,true);
    std::lock_guard guard(g_dropLock);
    if (!g_itemTicket.Owns(token) || session!=g_nativeDrops.Session()) return;
    const auto current=g_filterStore.CurrentRules();
    if (!ok || current!=snapshot.rules || !g_ready.load() ||
        !g_nativeDrops.Publish(next,session,current->generation,g_enabled.load() && g_lightBeams.load()))
        g_nativeDrops.Invalidate();
    else g_parents.Reconcile(g_nativeDrops,before);
    g_itemTicket.Finish(token);
}

// Only a verified mutable scene pass may call this. Neither a model transform
// nor a game update establishes mutation permission. Drain before teardown.
void SyncNativeBeams(NativeBeams::ScenePass pass,bool hdWorld,bool drain) noexcept {
    if (!pass.authorized || !g_registryIdentity.Owns(pass.registry) || !g_particles.Ready()) return;
    std::lock_guard guard(g_dropLock);
    if (g_registryEnded) return;
    // A late plugin load may first see an already initialized registry. Only a
    // verified writable owner pass can bootstrap that first empty lifetime.
    if (!g_registrySerial) g_children.Enter(++g_registrySerial);
    pass.epoch=g_children.epoch;
    drain=drain || g_drainRequested.load(std::memory_order_acquire);
    NativeBeams::NameAllocator names{};
    if (!drain && pass.Ready()) {
        auto* allocator=g_particles.allocator();
        const unsigned char* vtable{};
        const unsigned char* slots[5]{};
        if (Reader::CopyReadable(allocator,&vtable,sizeof(vtable)) && InImage(g_ctx,vtable,sizeof(slots),false) &&
            Reader::CopyReadable(vtable,slots,sizeof(slots)) && InImage(g_ctx,slots[1],1,true) &&
            InImage(g_ctx,slots[4],1,true)) {
            names={allocator,reinterpret_cast<NativeBeams::NameAllocator::Allocate>(slots[1]),
                   reinterpret_cast<NativeBeams::NameAllocator::Free>(slots[4])};
        }
    }
    NativeBeams::ParticleSink sink(g_particles,pass,g_children,names);
    const auto rules=g_filterStore.CurrentRules();
    const bool enabled=!drain && !g_children.identityFailure && IsFilterActive() && hdWorld;
    g_nativeDrops.Sync(sink,GetTickCount64(),rules ? rules->generation : 0,enabled,
                       pass.Ready() && g_sceneKeysVerified && names.Ready(),
                       g_lightBeams.load(),g_lightGlows.load());
    if (enabled && g_children.identityFailure && g_ctx)
        g_ctx->LogWarn("Native particle ownership could not be confirmed; suspended until registry reset");
}

bool VerifiedParticleFiles(const std::filesystem::path& root) noexcept {
    return NativeBeams::VerifiedParticleFiles(root);
}

namespace SceneMutation {
using Gate=void(__fastcall*)(void*,std::uint8_t);
using ThreadToken=std::uint64_t(__fastcall*)();
Gate original{};
using Lifecycle=std::uintptr_t(__fastcall*)(void*);
Lifecycle initialize{},teardown{};
ThreadToken currentThread{};
// Both return paths of the verified singleton getter resolve to one image
// location. Compare the caller argument without invoking lazy initialization.
std::uintptr_t registryOffset{};
bool Owns(const void* registry) noexcept {
    return registry && g_ctx && registryOffset &&
        reinterpret_cast<std::uintptr_t>(registry)==g_ctx->exeBase+registryOffset;
}
const unsigned char* translationReturn{};

// A session transition can occur inside one registry lifetime. Conversely, these
// calls replace registry storage even if the singleton address never changes.
void EndRegistry() noexcept {
    std::lock_guard guard(g_dropLock);
    g_registryEnded=true;
    g_itemTicket.Cancel();
    g_nativeDrops.SceneEnded();
    g_children.Enter(0);
    g_parents.Reset();
}
std::uintptr_t __fastcall Initialize(void* registry) noexcept {
    const bool ours=Owns(registry);
    if (ours) EndRegistry();
    const auto result=initialize(registry);
    if (ours) {
        std::lock_guard guard(g_dropLock);
        g_parents.Reset();
        g_children.Enter(++g_registrySerial);
        g_registryEnded=false;
    }
    return result;
}
std::uintptr_t __fastcall Teardown(void* registry) noexcept {
    if (Owns(registry)) EndRegistry();
    return teardown(registry);
}

template<std::size_t N>
const unsigned char* UniqueEntry(const D2RL::PluginContext* ctx,const unsigned char (&bytes)[N]) noexcept {
    std::int16_t pattern[N]{};
    for (std::size_t i=0;i<N;++i) pattern[i]=bytes[i];
    return ImageUnique(ctx,pattern);
}

// No SDK callback guarantees a writable scene registry. Run after the VFX job fence
// and terrain wait, just before translation disables writes. Never set the flag here.
void __fastcall BeforeGate(void* registry,std::uint8_t allow) noexcept {
    const auto call=original;
    if (!call) return;
    if (!allow && _ReturnAddress()==translationReturn && g_sceneKeysVerified.load(std::memory_order_acquire) &&
        Owns(registry)) {
        std::uint64_t owner{};
        std::uint8_t writable{};
        auto* base=static_cast<const std::byte*>(registry);
        if (Reader::CopyReadable(base+0xa0,&owner,sizeof(owner)) && owner && owner==currentThread() &&
            Reader::CopyReadable(base+0x110,&writable,sizeof(writable)) && writable) {
            NativeBeams::ScenePass pass{};
            pass.registry=registry;
            pass.authorized=true;
            pass.graphsVerified=true;
            pass.parents=&g_parents;
            const bool world=g_ready.load() && g_isInGame && g_isInGame() && g_isHdMode && g_isHdMode();
            if (world) pass.renderer=g_projection.renderer();
            SyncNativeBeams(pass,world,!world);
            g_parents.Advance();
        }
    }
    call(registry,allow);
}

bool Install(const D2RL::PluginContext* ctx) noexcept {
    constexpr std::int16_t gateEntry[]{
        0x40,0x53,0x55,0x41,0x57,0x48,0x83,0xec,0x20,0x48,0x8b,0xe9,0x88,0x91,0x10,0x01,
        0x00,0x00,0x48,0x83,0xc1,0x78,0xe8,-1,-1,-1,-1,0x45,0x33,0xff,0x4c,0x39,
        0xbd,0x88,0x00,0x00,0x00,0x74,-1,0x4c,0x89,0x74,0x24,0x50,0x45,0x8b,0xf7,0x4c,
        0x39,0xbd,0x80,0x00,0x00,0x00,0x76,-1,0x48,0x89,0x74,0x24,0x40,0x48,0x89,0x7c,
        0x24,0x48,0x0f,0x1f,0x40,0x00,0x66,0x66,0x0f,0x1f,0x84,0x00,0x00,0x00,0x00,0x00};
    constexpr std::int16_t translation[]{
        0xe8,-1,-1,-1,-1,0xe8,-1,-1,-1,-1,0xe8,-1,-1,-1,-1,0xe8,
        -1,-1,-1,-1,0x33,0xd2,0x48,0x8b,0xc8,0xe8,-1,-1,-1,-1,0xe8,-1,
        -1,-1,-1,0xb8,0x03,0x00,0x00,0x00,0x87,0x05,-1,-1,-1,-1,0xe8,-1,
        -1,-1,-1,0x4c,0x8b,0xf0};
    const auto* gate=ImageUnique(ctx,gateEntry);
    const auto* site=ImageUnique(ctx,translation);
    const auto* projector=reinterpret_cast<const unsigned char*>(g_projection.projectUnit);
    const auto* create=reinterpret_cast<const unsigned char*>(g_particles.create);
    const auto* stop=reinterpret_cast<const unsigned char*>(g_particles.destroy);
    constexpr unsigned char rootRead[]{0x41,0x8b,0xbe,0xa8,0,0,0};
    if (!gate || !site || RelTarget(site+25,5)!=gate || !Starts(projector+0xba,rootRead)) return false;
    const auto* fence=RelTarget(site+5,5);
    const auto* registry=RelTarget(site+15,5);
    const auto* guard=RelTarget(create+0x2a,5);
    constexpr unsigned char reopen[]{0xb2,1,0x48,0x8b,0xc8,0x48,0x8b,0x5c,0x24,0x50,0x48,0x83,0xc4,0x20,
                                      0x41,0x5e,0x5f,0x5e,0xe9};
    constexpr unsigned char tls[]{0x48,0x83,0xec,0x28,0x65,0x48,0x8b,4,0x25,0x58,0,0,0};
    constexpr unsigned char ownerCheck[]{0x48,0x3b,0x83,0xa0,0,0,0};
    constexpr unsigned char writeCheck[]{0x80,0xbb,0x10,1,0,0,0};
    if (!InImage(ctx,fence,0x16c,true) || fence[0x150]!=0xe8 || !Starts(fence+0x155,reopen) ||
        RelTarget(fence+0x167,5)!=gate || RelTarget(fence+0x150,5)!=registry ||
        !InImage(ctx,registry,sizeof(tls),true) || !Starts(registry,tls) ||
        RelTarget(create+0x22,5)!=registry || RelTarget(stop+0x0d,5)!=registry ||
        RelTarget(stop+0x15,5)!=guard || !InImage(ctx,guard,0x32,true) || guard[9]!=0xe8 ||
        !Starts(guard+0xe,ownerCheck) || !Starts(guard+0x2b,writeCheck)) return false;
    const auto* token=RelTarget(guard+9,5);
    constexpr unsigned char threadEntry[]{0x48,0x83,0xec,0x28,0xff,0x15};
    constexpr unsigned char threadExit[]{0x8b,0xc0,0x48,0x83,0xc4,0x28,0xc3};
    if (!InImage(ctx,token,17,true) || !Starts(token,threadEntry) || !Starts(token+10,threadExit)) return false;
    constexpr unsigned char initEntry[]{
        0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x6c,0x24,0x18,0x57,0x48,0x81,0xec,0xb0,0x0,
        0x0,0x0,0x48,0x8d,0x44,0x24,0x48};
    constexpr unsigned char endEntry[]{
        0x48,0x89,0x5c,0x24,0x8,0x48,0x89,0x6c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x57,
        0x48,0x83,0xec,0x20,0x48,0x8b,0x51,0x8};
    constexpr unsigned char ownerStore[]{
        0x48,0x89,0x83,0xa0,0x0,0x0,0x0};
    constexpr unsigned char recycle[]{
        0x41,0x81,0xc0,0x0,0x0,0x10,0x0,0x44,0xb,0x47,0x60,0x45,0x89,0x4,0x92,0x89,
        0x57,0x60};
    const auto* begin=UniqueEntry(ctx,initEntry);
    const auto* end=UniqueEntry(ctx,endEntry);
    if (!begin || !end || !InImage(ctx,begin,0xcc,true) || !InImage(ctx,end,0xd9,true) ||
        begin[0xc0]!=0xe8 || RelTarget(begin+0xc0,5)!=token ||
        !Starts(begin+0xc5,ownerStore) || !Starts(end+0xc7,recycle)) return false;
    currentThread=reinterpret_cast<ThreadToken>(token);
    constexpr unsigned char lea[]{0x48,0x8d,0x05};
    constexpr unsigned char finish[]{0x48,0x83,0xc4,0x28,0xc3};
    constexpr unsigned char viewEntry[]{0x48,0x8d,0x41,0x70,0xc3};
    if (!InImage(ctx,registry,0xd5,true) || !Starts(registry+0x27,lea) || !Starts(registry+0xc4,lea) ||
        !Starts(registry+0x2e,finish) || !Starts(registry+0xcb,finish) || !Starts(registry+0xd0,viewEntry)) return false;
    const auto* singleton=RelTarget(registry+0x27,7);
    if (singleton!=RelTarget(registry+0xc4,7) || !InImage(ctx,singleton,0x118,false)) return false;
    // Both native transform callers obtain the restricted view from this
    // singleton and pass it in RDX. Cross-check the selected transform hook.
    constexpr std::int16_t firstView[]{
        0xe8,-1,-1,-1,-1,0x48,0x8b,0xc8,0xe8,-1,-1,-1,-1,0x8b,0x74,0x24,
        0x60,0x48,0x8d,0x4c,0x24,0x78,0x48,0x89,0x4c,0x24,0x58,0x4c,0x8d,0x4c,0x24,0x68,
        0x48,0x8b,0x4d,0xb8,0x44,0x8b,0xc6,0x48,0x89,0x4c,0x24,0x50,0x48,0x8b,0xd0,0x48,
        0x8b,0x4d,0xa8,0x48,0x89,0x4c,0x24,0x48,0x48,0x8b,0x4d,0xa0,0x48,0x89,0x4c,0x24,
        0x40,0x48,0x8b,0x4d,0x98,0x4c,0x89,0x64,0x24,0x38,0x48,0x89,0x4c,0x24,0x30,0x48,
        0x8b,0xcf,0x89,0x5c,0x24,0x28,0x4c,0x89,0x6c,0x24,0x20,0xe8,-1,-1,-1,-1};
    constexpr std::int16_t secondView[]{
        0xe8,-1,-1,-1,-1,0x48,0x8b,0xc8,0xe8,-1,-1,-1,-1,0x48,0x8d,0x4c,
        0x24,0x60,0x45,0x8b,0xc4,0x48,0x89,0x4c,0x24,0x58,0x4c,0x8d,0x4d,0x90,0x48,0x8b,
        0x4d,0x88,0x48,0x8b,0xd0,0x48,0x89,0x4c,0x24,0x50,0x48,0x8b,0x4d,0xb8,0x48,0x89,
        0x7c,0x24,0x48,0x48,0x89,0x4c,0x24,0x40,0x48,0x8b,0x4d,0xe0,0x48,0x89,0x4c,0x24,
        0x38,0x48,0x8b,0x4d,0xe8,0x48,0x89,0x4c,0x24,0x30,0x48,0x8b,0xcb,0x89,0x74,0x24,
        0x28,0x4c,0x89,0x74,0x24,0x20,0xe8,-1,-1,-1,-1};
    const auto verifyView=[&](const unsigned char* siteStart,std::size_t call) {
        return siteStart && RelTarget(siteStart,5)==registry && RelTarget(siteStart+8,5)==registry+0xd0 &&
            RelTarget(siteStart+call,5)==reinterpret_cast<const unsigned char*>(ctx->exeBase)+GroundModel::transformOffset;
    };
    if (!GroundModel::transformOffset || !verifyView(ImageUnique(ctx,firstView),0x5b) ||
        !verifyView(ImageUnique(ctx,secondView),0x56)) return false;
    registryOffset=reinterpret_cast<std::uintptr_t>(singleton)-ctx->exeBase;
    translationReturn=site+30;
    // Both lifecycle prologues end on whole, position-independent instructions.
    const auto* image=reinterpret_cast<const unsigned char*>(ctx->exeBase);
    if (!ctx->InstallInlineHook(static_cast<std::uint64_t>(end-image),endEntry,sizeof(endEntry),
            reinterpret_cast<void*>(&Teardown),reinterpret_cast<void**>(&teardown)) || !teardown ||
        !ctx->InstallInlineHook(static_cast<std::uint64_t>(begin-image),initEntry,sizeof(initEntry),
            reinterpret_cast<void*>(&Initialize),reinterpret_cast<void**>(&initialize)) || !initialize) return false;
    // The first 18 bytes are complete position-independent instructions.
    constexpr unsigned char entry[]{0x40,0x53,0x55,0x41,0x57,0x48,0x83,0xec,0x20,0x48,0x8b,0xe9,
                                    0x88,0x91,0x10,1,0,0};
    return Starts(gate,entry) && ctx->InstallInlineHook(
        static_cast<std::uint64_t>(gate-reinterpret_cast<const unsigned char*>(ctx->exeBase)),entry,sizeof(entry),
        reinterpret_cast<void*>(&BeforeGate),reinterpret_cast<void**>(&original)) && original;
}
} // namespace SceneMutation

void __cdecl OnOverlayFrame(const D2RL::PluginContext* ctx, const D2RL::Overlay::Frame* frame,
                            void*) noexcept {
    if (g_perfTimingEnabled.load(std::memory_order_relaxed)) g_frames.record();
    PollLiveReloadAndHotkeys();
    XINPUT_STATE state{};
    const bool reveal = g_altPickupOverride.load() && XInputGetState(0,&state)==ERROR_SUCCESS &&
                        (state.Gamepad.wButtons & XINPUT_GAMEPAD_LEFT_SHOULDER);
    g_padReveal.store(reveal,std::memory_order_relaxed);
    const auto rules=g_filterStore.CurrentRules();
    if (g_perfTimingEnabled.load(std::memory_order_relaxed)) g_nativePaint.EndFrame();
    // The overlay schedules reads only. Native effects must never double up with
    // a projected pillar. No emitter is attached until the effect adapter is admitted.
    if (IsFilterActive() && rules && frame && g_sceneKeysVerified && g_particles.Ready() &&
        g_isInGame && g_isInGame() && g_uiThreads && g_uiThreads->runOnGameThread) {
        const auto token=frame->frameNumber+1;
        if (g_itemTicket.Claim(token) &&
            g_uiThreads->runOnGameThread(ctx,ReadDrops,reinterpret_cast<void*>(token))!=D2RL::Threads::Result::Success) {
            std::lock_guard guard(g_dropLock);
            if (g_itemTicket.Owns(token)) g_nativeDrops.Invalidate();
            g_itemTicket.Finish(token);
            static std::atomic<bool> warned{};
            if (!warned.exchange(true)) ctx->LogWarn("Game callback refused: beams require a local game or host");
        }
    }
    if (g_isInGame && !g_isInGame()) {
        ResetGameJoinShowItemsState();
    } else {
        CheckControllerToKeyboardSwap();
        if (g_showItemsTracker.HasPendingWork() ||
            g_pendingInGameChatNotice.load(std::memory_order_relaxed)) {
            QueueGameJoinUiTask();
        }
    }
    if (!IsFilterActive() ||
        !g_minimapIcons.load(std::memory_order_relaxed) || !g_overlay) {
        if (IsInGameLootFilterActive()) {
            g_minimap.Clear();
        }
        return;
    }
    Minimap::OverlayRender::RenderMarkerFrame(
        ctx, g_overlay, frame, g_readers.exeBase,
        g_clipCorrectionAdmitted.load(std::memory_order_relaxed), g_minimap);
}

// ============================================================================
// Hook 6: 0x1C8130 (NativeDropPlayer)
// ============================================================================
void __fastcall DetourNativeDropPlayer(void* unit) noexcept {
    const auto orig = g_originalDropPlayer;
    if (!orig) return;

    if (IsFilterActive() && unit) {
        const auto snapshot = g_filterStore.Pin();
        const auto* table = snapshot.rules.get();
        if (table && table->minimapIconRules > 0 &&
            g_minimapIcons.load(std::memory_order_relaxed)) {
            (void)g_minimap.ObserveGroundUnit(unit, table, g_readers, *snapshot.cache, g_ctx);
        }
        if (table) {
            const auto caller = reinterpret_cast<std::uintptr_t>(_ReturnAddress());
            const auto callerRva = caller >= g_readers.exeBase ? (caller - g_readers.exeBase) : 0;
            bool missingCustomSound = false;
            const auto action = AudioAndPickup::EvaluateDropSound(
                unit, callerRva, g_soundLoaderBase,
                g_dropSounds.load(std::memory_order_relaxed), table, g_readers, *snapshot.cache,
                g_dropSound3dAttenuation.load(std::memory_order_relaxed), &missingCustomSound);
            if (g_perfTimingEnabled.load(std::memory_order_relaxed)) {
                if (action==AudioAndPickup::DropSoundAction::PlayedCustom) ++g_frames.custom;
                else if (action==AudioAndPickup::DropSoundAction::SuppressHidden) ++g_frames.hidden;
                else ++g_frames.vanilla;
            }
            if (missingCustomSound &&
                !g_warnedMissingSoundRows.exchange(true, std::memory_order_acq_rel) && g_ctx) {
                g_ctx->LogWarn(
                    "[loot-filter] Custom Filter01..16 sound rows not found in loaded Sounds "
                    "table (< 12008 rows); falling back to vanilla drop sounds.");
            }
            if (action == AudioAndPickup::DropSoundAction::PlayedCustom ||
                action == AudioAndPickup::DropSoundAction::SuppressHidden) {
                return;
            }
        }
    }
    orig(unit);
}

// ============================================================================
// Hook 7: 0xFABE0 (NativeActionDispatch - Mouse Pickup Guard)
// ============================================================================
__declspec(noinline) bool ShouldBlockActionDispatchHelper(
    std::uint32_t action, void* player, std::uint32_t type, std::uint32_t unitId) noexcept {
    if (!IsFilterActive()) {
        return false;
    }
    if (action == AudioAndPickup::Rva::PickupActionId && type == Reader::UnitTypeItem && unitId) {
        PerfScope perf(g_perfPickup);
        const auto snapshot = g_filterStore.Pin();
        const auto* table = snapshot.rules.get();
        if (!table) return false;
        if (AudioAndPickup::ShouldBlockMouseGroundPickup(
                action, player, type, unitId,
                g_altPickupOverride.load(std::memory_order_relaxed),
                g_readers.exeBase, table, g_readers, *snapshot.cache)) {
            return true;
        }
        Schema::ItemFacts cachedFacts{};
        Schema::EvaluatedDecision cachedDecision{};
        if (table &&
            snapshot.cache->LookupByUnitId(unitId, table->generation, GetTickCount64(),
                                   table->usesSellPrice, cachedFacts, cachedDecision) &&
            Tables::IsGoldCode(cachedFacts.code)) {
            return false;
        }
        // Item pickup is proceeding: invalidate cached state for this unitId so if the player
        // modifies and re-drops the item later, it is re-evaluated fresh.
        snapshot.cache->ForgetUnit(unitId);
        g_minimap.ForgetUnit(unitId);
    }
    return false;
}

// Keep DetourNativeActionDispatch compact so the RIP-relative load of
// g_originalActionDispatch sits within the first 160 bytes of the function
// for Controller QOL's QolUnhoarderDispatch::ValidateDispatchTrampolineOnly.
void __fastcall DetourNativeActionDispatch(
    std::uint32_t action, void* player, std::uint32_t type, std::uint32_t unitId) noexcept {
    if (!ShouldBlockActionDispatchHelper(action, player, type, unitId)) {
        if (const auto orig = g_originalActionDispatch) {
            orig(action, player, type, unitId);
        }
    }
}

// ============================================================================
// Esc > Loot Filter Settings & Status Integration (D2RL::Settings)
// & Native D2R 3.x In-Game Loot Filter Coexistence
// ============================================================================
[[nodiscard]] std::string BuildCurrentStatusText() {
    const auto table = g_filterStore.CurrentRules();
    bool enabled = g_enabled.load(std::memory_order_relaxed);
    std::string activeShort;
    std::string lastErr;
    std::string failedLabel;
    {
        std::lock_guard lock(g_profileMutex);
        if (IsNoneSelection(g_selectedFilter)) {
            enabled = false;
        }
        activeShort = g_activeShortPath;
        lastErr = g_lastLoadError;
        failedLabel = g_lastFailedProfileLabel;
    }
    std::string activeInGame;
    if (g_inGameFilterCoexistenceAdmitted.load(std::memory_order_relaxed)) {
        activeInGame = ProfileDropdown::ReadActiveInGameFilterName(g_readers.exeBase);
    }
    return ProfileDropdown::BuildPanelStatusText(
        enabled, table.get(), activeShort, lastErr, failedLabel, activeInGame);
}

void BuildProfileDropdownChoices(std::vector<std::string>& outLabels,
                                 std::vector<std::string>& outConfigVals,
                                 std::int32_t& outSelectedIndex) {
    outLabels.clear();
    outConfigVals.clear();
    outSelectedIndex = 0;

    const bool enabled = g_enabled.load(std::memory_order_relaxed);
    std::lock_guard lock(g_profileMutex);
    outLabels.reserve(g_discoveredProfiles.size() + 1U);
    outConfigVals.reserve(g_discoveredProfiles.size() + 1U);
    outLabels.emplace_back("None (Off)");
    outConfigVals.emplace_back("none");

    const bool noneSelected = IsNoneSelection(g_selectedFilter);
    const auto targetPath =
        !g_lastSelectedProfilePath.empty() ? g_lastSelectedProfilePath : g_filterJsonPath;
    for (std::size_t i = 0; i < g_discoveredProfiles.size(); ++i) {
        outLabels.push_back(g_discoveredProfiles[i].displayName);
        outConfigVals.push_back(g_discoveredProfiles[i].shortPath);
        if (enabled && !noneSelected && !targetPath.empty() &&
            Schema::PathEquivalent(g_discoveredProfiles[i].path, targetPath)) {
            outSelectedIndex = static_cast<std::int32_t>(i + 1U);
        }
    }
}

void SyncSettingsStatusAndDropdown() noexcept {
    try {
        g_statusSetting.SetText(BuildCurrentStatusText());

        std::vector<std::string> labels;
        std::vector<std::string> configVals;
        std::int32_t selectedIndex = 0;
        BuildProfileDropdownChoices(labels, configVals, selectedIndex);

        std::vector<const char*> labelPtrs;
        std::vector<const char*> cfgPtrs;
        labelPtrs.reserve(labels.size());
        cfgPtrs.reserve(configVals.size());
        for (const auto& s : labels) labelPtrs.push_back(s.c_str());
        for (const auto& s : configVals) cfgPtrs.push_back(s.c_str());
        (void)g_profileDropdown.SetOptions(
            labelPtrs.data(), cfgPtrs.data(),
            static_cast<std::uint32_t>(labelPtrs.size()), selectedIndex, false);
    } catch (...) {
    }
}

void SyncSettingsTogglesFromMemory() noexcept {
    (void)g_lightBeamsSetting.ReloadFromConfig(false);
    g_lightBeamsSetting.SetValue(g_lightBeams.load(std::memory_order_relaxed), false, false);
    (void)g_lightGlowsSetting.ReloadFromConfig(false);
    g_lightGlowsSetting.SetValue(g_lightGlows.load(std::memory_order_relaxed), false, false);
    (void)g_minimapSetting.ReloadFromConfig(false);
    g_minimapSetting.SetValue(g_minimapIcons.load(std::memory_order_relaxed), false, false);
    (void)g_dropSoundsSetting.ReloadFromConfig(false);
    g_dropSoundsSetting.SetValue(g_dropSounds.load(std::memory_order_relaxed), false, false);
    (void)g_dropSound3dSetting.ReloadFromConfig(false);
    g_dropSound3dSetting.SetValue(g_dropSound3dAttenuation.load(std::memory_order_relaxed), false, false);
    (void)g_autoShowItemsSetting.ReloadFromConfig(false);
    g_autoShowItemsSetting.SetValue(g_autoShowItemsOnJoin.load(std::memory_order_relaxed), false, false);
    (void)g_altOverrideSetting.ReloadFromConfig(false);
    g_altOverrideSetting.SetValue(g_altPickupOverride.load(std::memory_order_relaxed), false, false);
    (void)g_autoReloadSetting.ReloadFromConfig(false);
    g_autoReloadSetting.SetValue(g_autoReload.load(std::memory_order_relaxed), false, false);
}

void OnProfileDropdownRefresh() noexcept {
    RefreshDiscoveredProfiles();
    SyncSettingsStatusAndDropdown();
}

void OnStatusRowRefresh() noexcept {
    try {
        g_statusSetting.SetText(BuildCurrentStatusText());
    } catch (...) {
    }
}

void OnProfileDropdownApplied(std::int32_t selectedIndex) noexcept {
    try {
        if (selectedIndex <= 0) {
            g_enabled.store(false, std::memory_order_release);
            const char* const disabledMsg =
                "loot-filter: disabled via Esc > Loot Filter (None selected).";
            const bool inGameNow = (g_isInGame != nullptr && g_isInGame());
            {
                std::lock_guard lock(g_profileMutex);
                g_selectedFilter = "none";
                g_filterJsonPath.clear();
                g_activeShortPath.clear();
                g_lastLoadError.clear();
                g_lastFailedProfileLabel.clear();
                g_lastSelectedProfilePath.clear();
                if (!inGameNow) {
                    g_startupChatMessage = disabledMsg;
                    g_startupChatIsError = false;
                    g_pendingInGameChatNotice.store(true, std::memory_order_release);
                } else {
                    g_pendingInGameChatNotice.store(false, std::memory_order_release);
                }
            }
            g_filterStore.Publish(nullptr);
            ResetGameJoinShowItemsState(false);
            g_minimap.Clear();
            SavePluginConfig(true);
            if (g_ctx) {
                if (inGameNow) {
                    g_ctx->WriteConsoleMessage(disabledMsg);
                }
                g_ctx->LogInfo(disabledMsg);
            }
            SyncSettingsStatusAndDropdown();
            return;
        }

        Schema::FilterProfileDescriptor chosen{};
        bool found = false;
        {
            std::lock_guard lock(g_profileMutex);
            const auto idx = static_cast<std::size_t>(selectedIndex - 1);
            if (idx < g_discoveredProfiles.size()) {
                chosen = g_discoveredProfiles[idx];
                found = true;
                g_lastSelectedProfilePath = chosen.path;
                g_selectedFilter = chosen.shortPath;
            }
        }
        if (!found) return;

        g_enabled.store(true, std::memory_order_release);
        SavePluginConfig(true);
        (void)ReloadFilterJson("options", chosen.path, /*strictTarget=*/true,
                               /*reloadToml=*/false);
    } catch (...) {
    }
}

void OnLightBeamsSettingChanged(bool value) noexcept {
    g_lightBeams.store(value, std::memory_order_release);
}

void OnLightGlowsSettingChanged(bool value) noexcept {
    g_lightGlows.store(value, std::memory_order_release);
}

void OnMinimapSettingChanged(bool value) noexcept {
    g_minimapIcons.store(value, std::memory_order_release);
    if (!value) g_minimap.Clear();
}

void OnDropSoundsSettingChanged(bool value) noexcept {
    g_dropSounds.store(value, std::memory_order_release);
}

void OnDropSound3dSettingChanged(bool value) noexcept {
    g_dropSound3dAttenuation.store(value, std::memory_order_release);
}

void OnAutoShowItemsSettingChanged(bool value) noexcept {
    g_autoShowItemsOnJoin.store(value, std::memory_order_release);
}

void OnAltOverrideSettingChanged(bool value) noexcept {
    g_altPickupOverride.store(value, std::memory_order_release);
}

void OnAutoReloadSettingChanged(bool value) noexcept {
    g_autoReload.store(value, std::memory_order_release);
}

void RegisterPluginSettings(const D2RL::PluginContext* context) noexcept {
    try {
        std::vector<std::string> labels;
        std::vector<std::string> configVals;
        std::int32_t selectedIndex = 0;
        BuildProfileDropdownChoices(labels, configVals, selectedIndex);

        std::vector<const char*> labelPtrs;
        std::vector<const char*> cfgPtrs;
        labelPtrs.reserve(labels.size());
        cfgPtrs.reserve(configVals.size());
        for (const auto& s : labels) labelPtrs.push_back(s.c_str());
        for (const auto& s : configVals) cfgPtrs.push_back(s.c_str());

        (void)g_profileDropdown.Register(context, {
            .key          = "selected_filter",
            .label        = "Loot Filter Profile",
            .tooltip      = "Select an active loot filter profile from d2rloader/config/filter/, or None (Off) to disable filtering.",
            .section      = D2RLSettings::Section::LootFilter,
            .options      = labelPtrs.data(),
            .optionCount  = static_cast<std::uint32_t>(labelPtrs.size()),
            .configValues = cfgPtrs.data(),
            .defaultValue = selectedIndex,
            .onChanged    = &OnProfileDropdownApplied,
            .onRefresh    = &OnProfileDropdownRefresh,
            .tomlSection  = "loot-filter",
            .saveToConfig = false,
        });
        g_profileDropdown.SetValue(selectedIndex, false, false);

        const std::string initialStatus = BuildCurrentStatusText();
        (void)g_statusSetting.Register(context, {
            .key         = "status",
            .label       = "Loot Filter Status",
            .tooltip     = "Shows the currently loaded loot filter profile, active rule count, or any parse/validation error.",
            .section     = D2RLSettings::Section::LootFilter,
            .initialText = initialStatus.c_str(),
            .onRefresh   = &OnStatusRowRefresh,
        });

        (void)g_lightBeamsSetting.Register(context, {
            .key          = "light_beams",
            .label        = "Loot Filter Light Beams",
            .tooltip      = "Draw light beams above ground items that match a filter rule with lightBeam.",
            .section      = D2RLSettings::Section::LootFilter,
            .defaultValue = true,
            .onChanged    = &OnLightBeamsSettingChanged,
            .tomlSection  = "loot-filter",
        });

        (void)g_lightGlowsSetting.Register(context, {
            .key          = "light_glows",
            .label        = "Loot Filter Light Glows",
            .tooltip      = "Show circular glows on matching drops, including the warm base of legacy beams.",
            .section      = D2RLSettings::Section::LootFilter,
            .defaultValue = true,
            .onChanged    = &OnLightGlowsSettingChanged,
            .tomlSection  = "loot-filter",
        });

        (void)g_minimapSetting.Register(context, {
            .key          = "minimap_icons",
            .label        = "Loot Filter Minimap Icons",
            .tooltip      = "Draw custom minimap icons for ground items that match a filter rule with minimapIcon.",
            .section      = D2RLSettings::Section::LootFilter,
            .defaultValue = true,
            .onChanged    = &OnMinimapSettingChanged,
            .tomlSection  = "loot-filter",
        });

        (void)g_dropSoundsSetting.Register(context, {
            .key          = "drop_sounds",
            .label        = "Loot Filter Drop Sounds",
            .tooltip      = "Play custom drop alert sounds for ground items that match a filter rule with dropSound.",
            .section      = D2RLSettings::Section::LootFilter,
            .defaultValue = true,
            .onChanged    = &OnDropSoundsSettingChanged,
            .tomlSection  = "loot-filter",
        });

        (void)g_dropSound3dSetting.Register(context, {
            .key          = "drop_sound_3d_attenuation",
            .label        = "Loot Filter 3D Drop Audio",
            .tooltip      = "Use 3D positional distance attenuation for custom filter drop sounds instead of full-volume 2D alerts.",
            .section      = D2RLSettings::Section::LootFilter,
            .defaultValue = false,
            .onChanged    = &OnDropSound3dSettingChanged,
            .tomlSection  = "loot-filter",
        });

        (void)g_autoShowItemsSetting.Register(context, {
            .key          = "auto_show_items_on_join",
            .label        = "Loot Filter Auto-Show Items",
            .tooltip      = "Automatically enable ground item labels when joining a game in Toggle Show Items mode.",
            .section      = D2RLSettings::Section::LootFilter,
            .defaultValue = true,
            .onChanged    = &OnAutoShowItemsSettingChanged,
            .tomlSection  = "loot-filter",
        });

        (void)g_altOverrideSetting.Register(context, {
            .key          = "alt_pickup_override",
            .label        = "Loot Filter Ctrl Override",
            .tooltip      = "Hold Keyboard Ctrl while Show Items is active to temporarily reveal and pick up hidden items.",
            .section      = D2RLSettings::Section::LootFilter,
            .defaultValue = true,
            .onChanged    = &OnAltOverrideSettingChanged,
            .tomlSection  = "loot-filter",
        });

        (void)g_autoReloadSetting.Register(context, {
            .key          = "auto_reload",
            .label        = "Loot Filter Auto-Reload",
            .tooltip      = "Automatically reload the active filter JSON file when it is saved on disk.",
            .section      = D2RLSettings::Section::LootFilter,
            .defaultValue = true,
            .onChanged    = &OnAutoReloadSettingChanged,
            .tomlSection  = "loot-filter",
        });

        SyncSettingsTogglesFromMemory();
    } catch (...) {
    }
}

void ShutdownPluginSettings() noexcept {
    g_autoReloadSetting.Shutdown();
    g_altOverrideSetting.Shutdown();
    g_autoShowItemsSetting.Shutdown();
    g_dropSound3dSetting.Shutdown();
    g_dropSoundsSetting.Shutdown();
    g_minimapSetting.Shutdown();
    g_lightBeamsSetting.Shutdown();
    g_lightGlowsSetting.Shutdown();
    g_statusSetting.Shutdown();
    g_profileDropdown.Shutdown();
}

// ============================================================================
// Controller QOL Visibility Callbacks
// ============================================================================
QolInterop::LabelVisibility::Decision __cdecl QueryLabelVisibilityCallback(
    const void* unit, std::uint32_t guid) noexcept {
    PerfScope perf(g_perfQolVis);
    const auto snapshot = g_filterStore.Pin();
    const auto* table = snapshot.rules.get();
    const bool active = IsFilterActive();
    if (active && g_padReveal.load()) return QolInterop::LabelVisibility::Decision::CannotHide;
    if (!table) return QolInterop::LabelVisibility::Decision::CannotHide;
    return QolInterop::EvaluateLabelPreflight(unit, guid, active, table, g_readers, *snapshot.cache);
}

QolInterop::GroundVisibility::Decision __cdecl QueryGroundVisibilityCallback(
    const void* unit, std::uint32_t guid, std::uint32_t code) noexcept {
    PerfScope perf(g_perfQolVis);
    const auto snapshot = g_filterStore.Pin();
    const auto* table = snapshot.rules.get();
    const bool active = IsFilterActive();
    if (!table) return QolInterop::GroundVisibility::Decision::Visible;
    return QolInterop::EvaluateGroundVisibility(unit, guid, code, active, table, g_readers,
                                                *snapshot.cache);
}

const QolInterop::GroundVisibility::Service g_groundVisService{
    .size = sizeof(QolInterop::GroundVisibility::Service),
    .version = QolInterop::GroundVisibility::Version,
    .query = &QueryGroundVisibilityCallback,
};

const QolInterop::LabelVisibility::Service g_labelVisService{
    .size = sizeof(QolInterop::LabelVisibility::Service),
    .version = QolInterop::LabelVisibility::Version,
    .query = &QueryLabelVisibilityCallback,
};

// ============================================================================
// Console & Chat Command (/filter)
// ============================================================================
void WriteStatusMessage() noexcept {
    if (!g_ctx) return;
    const auto table = g_filterStore.CurrentRules();
    std::string activeShort;
    std::string lastErr;
    {
        std::lock_guard lock(g_profileMutex);
        activeShort = g_activeShortPath;
        lastErr = g_lastLoadError;
    }
    std::string stateText;
    if (!g_ready.load()) {
        stateText = "INACTIVE (unsupported build or conflict)";
    } else if (IsInGameLootFilterActive()) {
        const std::string inGameName =
            ProfileDropdown::ReadActiveInGameFilterName(g_readers.exeBase);
        stateText = !inGameName.empty()
                        ? ("OFF (in-game .fltr active: " + inGameName + ")")
                        : "OFF (in-game .fltr active)";
    } else {
        stateText = g_enabled.load() ? "ON" : "OFF";
    }
    char msg[448]{};
    std::snprintf(
        msg, sizeof(msg),
        "loot-filter %s: %s | file=%s | rules=%zu (v%u, gen=%llu, hide=%zu, bg=%zu, text=%zu, "
        "border=%zu, sound=%zu, minimap=%zu) | minimap=%s | sound=%s (3d=%s) | altOverride=%s | autoReload=%s",
        PluginVersion,
        stateText.c_str(),
        !activeShort.empty() ? activeShort.c_str() : "none",
        table ? table->rules.size() : 0U, table ? table->schema : 0U,
        table ? static_cast<unsigned long long>(table->generation) : 0ULL,
        table ? table->hiddenRules : 0U, table ? table->backgroundRules : 0U,
        table ? table->textColorRules : 0U, table ? table->borderColorRules : 0U,
        table ? table->soundRules : 0U, table ? table->minimapIconRules : 0U,
        g_minimapIcons.load() ? "on" : "off",
        g_dropSounds.load() ? "on" : "off",
        g_dropSound3dAttenuation.load() ? "on" : "off",
        g_altPickupOverride.load() ? "on" : "off",
        g_autoReload.load() ? "on" : "off");
    EmitConsoleAndChat(msg);
    g_ctx->LogInfo(msg);
    if (!lastErr.empty()) {
        std::string errLine = "loot-filter last load error: " + lastErr;
        EmitConsoleAndChat(errLine.c_str(), D2RL::ConsoleMessageKind::Warning);
    }
}

void WritePerfMessage(bool resetAfter) noexcept {
    if (!g_ctx) return;
    LARGE_INTEGER freq{};
    QueryPerformanceFrequency(&freq);
    const double toUs = freq.QuadPart > 0 ? (1000000.0 / static_cast<double>(freq.QuadPart)) : 0.0;

    const auto fmtCalls = g_perfFormatter.calls.load();
    const auto nameCalls = g_perfInnerName.calls.load();
    const auto paintCalls = g_perfPaint.calls.load();
    const auto glyphCalls = g_perfGlyph.calls.load();
    const auto mapCalls = g_perfAutomap.calls.load();
    const auto pickCalls = g_perfPickup.calls.load();
    const auto qolCalls = g_perfQolVis.calls.load();

    char msg[384]{};
    std::snprintf(
        msg, sizeof(msg),
        "loot-filter perf: fmt=%llu (%.1fus) | name=%llu (%.1fus) | paint=%llu (%.1fus) | "
        "glyph=%llu (%.1fus) | map=%llu (%.1fus) | pickup=%llu (%.1fus) | qol=%llu (%.1fus) | padReveal=%u%s",
        static_cast<unsigned long long>(fmtCalls),
        static_cast<double>(g_perfFormatter.totalTicks.load()) * toUs,
        static_cast<unsigned long long>(nameCalls),
        static_cast<double>(g_perfInnerName.totalTicks.load()) * toUs,
        static_cast<unsigned long long>(paintCalls),
        static_cast<double>(g_perfPaint.totalTicks.load()) * toUs,
        static_cast<unsigned long long>(glyphCalls),
        static_cast<double>(g_perfGlyph.totalTicks.load()) * toUs,
        static_cast<unsigned long long>(mapCalls),
        static_cast<double>(g_perfAutomap.totalTicks.load()) * toUs,
        static_cast<unsigned long long>(pickCalls),
        static_cast<double>(g_perfPickup.totalTicks.load()) * toUs,
        static_cast<unsigned long long>(qolCalls),
        static_cast<double>(g_perfQolVis.totalTicks.load()) * toUs,
        static_cast<unsigned>(g_padReveal.load()),resetAfter ? " [reset]" : "");
    EmitConsoleAndChat(msg);
    g_ctx->LogInfo(msg);

    GroundModel::report(g_ctx,resetAfter);
    g_frames.report(g_ctx,resetAfter);
    if (resetAfter) {
        g_perfFormatter.Reset();
        g_perfInnerName.Reset();
        g_perfPaint.Reset();
        g_perfGlyph.Reset();
        g_perfAutomap.Reset();
        g_perfPickup.Reset();
        g_perfQolVis.Reset();
    }
}

D2RL::ConsoleCommandResult __cdecl FilterConsoleCommand(
    D2R::Game::Client*, const D2RL::ConsoleCommandContext* command, void*) noexcept {
    if (!command || command->contextSize < D2RL::ConsoleCommandContextSize ||
        command->plugin != g_ctx || command->argsLength > 64 ||
        (!command->args && command->argsLength)) {
        return D2RL::ConsoleCommandResult::Failed;
    }

    const auto arg = ChatConfig::Trim(
        std::string_view(command->args ? command->args : "", command->argsLength));

    if (!g_ready.load()) {
        EmitConsoleAndChat(
            "loot-filter: inactive (unsupported game build).",
            D2RL::ConsoleMessageKind::Warning);
        return D2RL::ConsoleCommandResult::Failed;
    }

    if (arg == "labels") {
        if (g_perfTimingEnabled.load()) g_nativePaint.Report(g_ctx);
        return D2RL::ConsoleCommandResult::Handled;
    }
    if (arg == "status") {
        WriteStatusMessage();
        return D2RL::ConsoleCommandResult::Handled;
    }
    if (arg == "reload") {
        std::filesystem::path targetPath;
        {
            std::lock_guard lock(g_profileMutex);
            targetPath = !g_lastSelectedProfilePath.empty() ? g_lastSelectedProfilePath
                                                            : g_filterJsonPath;
        }
        if (ReloadFilterJson("command", targetPath)) {
            WriteStatusMessage();
            return D2RL::ConsoleCommandResult::Handled;
        }
        return D2RL::ConsoleCommandResult::Failed;
    }
    if (arg == "perf" || arg == "perf reset" || arg == "perf on" || arg == "perf off") {
        if (arg == "perf off") {
            g_perfTimingEnabled.store(false, std::memory_order_relaxed);
        } else {
            g_perfTimingEnabled.store(true, std::memory_order_relaxed);
        }
        WritePerfMessage(arg == "perf reset");
        return D2RL::ConsoleCommandResult::Handled;
    }

    bool saveNeeded = false;
    bool persistSelected = false;
    bool enabledTurnedOn = false;
    bool enabledTurnedOff = false;
    if (arg.empty() || arg == "toggle") {
        const bool next = !g_enabled.load();
        g_enabled.store(next);
        enabledTurnedOn = next;
        enabledTurnedOff = !next;
        saveNeeded = true;
    } else if (arg == "on") {
        g_enabled.store(true);
        enabledTurnedOn = true;
        saveNeeded = true;
    } else if (arg == "off") {
        g_enabled.store(false);
        enabledTurnedOff = true;
        saveNeeded = true;
    } else if (arg == "minimap" || arg == "minimap on" || arg == "minimap off") {
        const bool next = (arg == "minimap") ? !g_minimapIcons.load() : (arg == "minimap on");
        g_minimapIcons.store(next);
        if (!next) g_minimap.Clear();
        saveNeeded = true;
    } else if (arg == "sound" || arg == "sound on" || arg == "sound off") {
        const bool next = (arg == "sound") ? !g_dropSounds.load() : (arg == "sound on");
        g_dropSounds.store(next);
        saveNeeded = true;
    } else if (arg == "sound3d" || arg == "sound3d on" || arg == "sound3d off" ||
               arg == "attenuation" || arg == "attenuation on" || arg == "attenuation off") {
        const bool next = (arg == "sound3d" || arg == "attenuation")
                              ? !g_dropSound3dAttenuation.load()
                              : (arg == "sound3d on" || arg == "attenuation on");
        g_dropSound3dAttenuation.store(next);
        saveNeeded = true;
    } else if (arg == "alt" || arg == "alt on" || arg == "alt off" ||
               arg == "ctrl" || arg == "ctrl on" || arg == "ctrl off") {
        const bool next = (arg == "alt" || arg == "ctrl")
                              ? !g_altPickupOverride.load()
                              : (arg == "alt on" || arg == "ctrl on");
        g_altPickupOverride.store(next);
        saveNeeded = true;
    } else if (arg == "autoreload" || arg == "autoreload on" || arg == "autoreload off") {
        const bool next = (arg == "autoreload") ? !g_autoReload.load() : (arg == "autoreload on");
        g_autoReload.store(next);
        saveNeeded = true;
    } else {
        EmitConsoleAndChat(
            "Usage: /filter [status|reload|perf|on|off|toggle|minimap|sound|sound3d|alt|autoreload]",
            D2RL::ConsoleMessageKind::Warning);
        return D2RL::ConsoleCommandResult::InvalidArguments;
    }

    if (enabledTurnedOff) {
        g_pendingInGameChatNotice.store(false, std::memory_order_release);
        ResetGameJoinShowItemsState(false);
        g_minimap.Clear();
    } else if (enabledTurnedOn) {
        if (g_filterStore.CurrentRules() == nullptr) {
            {
                std::lock_guard lock(g_profileMutex);
                if (IsNoneSelection(g_selectedFilter)) {
                    g_selectedFilter.clear();
                    persistSelected = true;
                }
            }
            Schema::EnsureFilterDirectoriesExist(g_pathInputs);
            (void)ReloadFilterJson("command", {}, /*strictTarget=*/false, /*reloadToml=*/false);
            {
                std::lock_guard lock(g_profileMutex);
                if (!g_activeShortPath.empty()) {
                    g_selectedFilter = g_activeShortPath;
                    persistSelected = true;
                }
            }
        }
    }

    if (saveNeeded) {
        SavePluginConfig(persistSelected);
        SyncSettingsTogglesFromMemory();
        SyncSettingsStatusAndDropdown();
    }
    WriteStatusMessage();
    return D2RL::ConsoleCommandResult::Handled;
}

void NativeChatFilterCommand(const char* args, void*) noexcept {
    if (!g_ctx) return;
    const auto len = args ? strnlen_s(args, 65) : 0;
    if (len > 64) return;
    const D2RL::ConsoleCommandContext cmd{
        .contextSize = D2RL::ConsoleCommandContextSize,
        .argsLength = static_cast<std::uint32_t>(len),
        .args = args,
        .plugin = g_ctx,
    };
    (void)FilterConsoleCommand(nullptr, &cmd, nullptr);
}

} // namespace
} // namespace LootFilter

D2RL_PLUGIN_EXPORT auto D2RLoaderGetPluginInfo() noexcept -> const D2RL::PluginInfo* {
    static constexpr D2RL::PluginInfo kInfo{
        .infoSize = D2RL::PluginInfoSize,
        .abiVersion = D2RL_PLUGIN_ABI_VERSION,
        .id = "loot-filter",
        .name = "loot-filter",
        .version = LootFilter::PluginVersion,
        .author = "PyreFly, Lukaszpg (adapted by Resurrected Classic)",
        .description = "Ground loot filter with light beams, drop sounds and minimap icons.",
        .flags = D2RL::PluginFlags::Client | D2RL::PluginFlags::ModScopedOnly | D2RL::PluginFlags::NativeHooks,
    };
    return &kInfo;
}

D2RL_PLUGIN_EXPORT auto D2RLoaderLoadPlugin(const D2RL::PluginContext* context) noexcept -> bool {
    using namespace LootFilter;
    if (!context || !context->GetApi()) return false;
    g_ctx = context;

    if (GetModuleHandleW(L"unhoarder.dll") || GetModuleHandleW(L"pyre-lootfilter.dll")) {
        g_ctx->LogWarn("[loot-filter] Another filter is loaded. Refusing duplicate registration.");
        return false;
    }
    LoadTomlSettings();
    if (!g_ctx->RegisterConsoleCommand("filter", &FilterConsoleCommand, CommandHelp)) {
        return false;
    }

    if (!IsSupportedBuildVersion(D2RL::GetBuildVersion(g_ctx))) {
        g_ctx->LogWarn(
            "[loot-filter] Unsupported or missing game buildVersion; native loot display preserved.");
        return true;
    }
    if (!g_ctx->exeBase) {
        g_ctx->LogWarn("[loot-filter] Missing exeBase; native loot display preserved.");
        return true;
    }

    const HMODULE d2rCoreMod = GetModuleHandleW(L"D2RCore.dll");
    // Verify core label pipeline witnesses before installing any hooks
    if (!g_ctx->CheckExpectedBytes(Labels::Rva::LabelFormatter,
                                   Labels::Witnesses::LabelFormatterEntry.data(),
                                   static_cast<std::uint32_t>(Labels::Witnesses::LabelFormatterEntry.size())) ||
        !g_ctx->CheckExpectedBytes(Labels::Rva::LabelFormatterCall1,
                                   Labels::Witnesses::LabelFormatterCall1Bytes.data(),
                                   static_cast<std::uint32_t>(Labels::Witnesses::LabelFormatterCall1Bytes.size())) ||
        !g_ctx->CheckExpectedBytes(Labels::Rva::LabelFormatterCall2,
                                   Labels::Witnesses::LabelFormatterCall2Bytes.data(),
                                   static_cast<std::uint32_t>(Labels::Witnesses::LabelFormatterCall2Bytes.size())) ||
        !g_ctx->CheckExpectedBytes(Labels::Rva::InnerNameWriter,
                                   Labels::Witnesses::InnerNameWriterEntry.data(),
                                   static_cast<std::uint32_t>(Labels::Witnesses::InnerNameWriterEntry.size())) ||
        !g_ctx->CheckExpectedBytes(Labels::Rva::InnerNameWriterCaller,
                                   Labels::Witnesses::InnerNameCallBytes.data(),
                                   static_cast<std::uint32_t>(Labels::Witnesses::InnerNameCallBytes.size())) ||
        !g_ctx->CheckExpectedBytes(Labels::Rva::SharedLabelPaint,
                                   Labels::Witnesses::SharedLabelPaintEntry.data(),
                                   static_cast<std::uint32_t>(Labels::Witnesses::SharedLabelPaintEntry.size())) ||
        !g_ctx->CheckExpectedBytes(Labels::Rva::CorrectedGlyphB,
                                   Labels::Witnesses::CorrectedGlyphBEntry.data(),
                                   static_cast<std::uint32_t>(Labels::Witnesses::CorrectedGlyphBEntry.size())) ||
        !g_ctx->CheckExpectedBytes(Labels::Rva::CorrectedGlyphBCaller,
                                   Labels::Witnesses::CorrectedGlyphBCallBytes.data(),
                                   static_cast<std::uint32_t>(Labels::Witnesses::CorrectedGlyphBCallBytes.size()))) {
        g_ctx->LogWarn("[loot-filter] Label pipeline byte witness mismatch; refusing to arm.");
        return true;
    }

    g_readers.Initialize(g_ctx->exeBase);
    g_isInGame = d2rCoreMod ? reinterpret_cast<IsInGameFn>(GetProcAddress(d2rCoreMod, "IsInGame")) : nullptr;
    const bool showItemsGuardsOk =
        g_ctx->CheckExpectedBytes(
            Labels::Rva::SetShowItemsState,
            Labels::Witnesses::SetShowItemsStateEntry.data(),
            static_cast<std::uint32_t>(Labels::Witnesses::SetShowItemsStateEntry.size())) &&
        g_ctx->CheckExpectedBytes(
            Labels::Rva::RefreshShowItemsUi,
            Labels::Witnesses::RefreshShowItemsUiEntry.data(),
            static_cast<std::uint32_t>(Labels::Witnesses::RefreshShowItemsUiEntry.size())) &&
        g_ctx->CheckExpectedBytes(
            Labels::Rva::IsControllerMode,
            Labels::Witnesses::IsControllerModeEntry.data(),
            static_cast<std::uint32_t>(Labels::Witnesses::IsControllerModeEntry.size())) &&
        g_ctx->CheckExpectedBytes(
            Labels::Rva::IsLoadingScreenActive,
            Labels::Witnesses::IsLoadingScreenActiveEntry.data(),
            static_cast<std::uint32_t>(Labels::Witnesses::IsLoadingScreenActiveEntry.size())) &&
        g_ctx->CheckExpectedBytes(
            Labels::Rva::FindUiStatePanel,
            Labels::Witnesses::FindUiStatePanelEntry.data(),
            static_cast<std::uint32_t>(Labels::Witnesses::FindUiStatePanelEntry.size()));
    g_showItemsAdmitted.store(showItemsGuardsOk, std::memory_order_relaxed);
    if (!showItemsGuardsOk) {
        g_ctx->LogWarn("[loot-filter] Show-items placard byte witnesses failed; default-on placards unavailable.");
    }
    if (g_ctx->CheckExpectedBytes(Labels::Rva::SharedPaintIsHdCall,
                                  Labels::Witnesses::SharedPaintIsHdCallBytes.data(),
                                  static_cast<std::uint32_t>(Labels::Witnesses::SharedPaintIsHdCallBytes.size())) &&
        g_ctx->CheckExpectedBytes(Labels::Rva::SharedPaintLegacyCoordCall,
                                  Labels::Witnesses::SharedPaintLegacyCoordCallBytes.data(),
                                  static_cast<std::uint32_t>(Labels::Witnesses::SharedPaintLegacyCoordCallBytes.size())) &&
        g_ctx->CheckExpectedBytes(Labels::Rva::SharedPaintRectCall,
                                  Labels::Witnesses::SharedPaintRectCallBytes.data(),
                                  static_cast<std::uint32_t>(Labels::Witnesses::SharedPaintRectCallBytes.size())) &&
        g_ctx->CheckExpectedBytes(Labels::Rva::DrawUiFilledRect,
                                  Labels::Witnesses::DrawUiFilledRectEntry.data(),
                                  static_cast<std::uint32_t>(Labels::Witnesses::DrawUiFilledRectEntry.size()))) {
        g_isHdMode = reinterpret_cast<Labels::IsHdModeFn>(
            g_ctx->exeBase + Labels::Rva::IsHdMode);
        g_legacyCoordToScreen = reinterpret_cast<Labels::LegacyCoordToScreenFn>(
            g_ctx->exeBase + Labels::Rva::LegacyCoordToScreen);
        g_drawUiFilledRect = reinterpret_cast<Labels::DrawUiFilledRectFn>(
            g_ctx->exeBase + Labels::Rva::DrawUiFilledRect);
    } else {
        g_ctx->LogWarn("[loot-filter] Label border UI rect witnesses failed; tooltip borders unavailable.");
    }

    g_pathInputs = BuildFilterPathInputs(g_ctx);
    g_activeModRoot = Schema::ResolveActiveModRoot(g_pathInputs);
    Schema::EnsureFilterDirectoriesExist(g_pathInputs);

    // Verify native D2R 3.x LootFilterConfig witness for active .fltr check
    const bool inGameFilterGuardsOk =
        g_ctx->CheckExpectedBytes(
            ProfileDropdown::Rva::GetLootFilterConfig,
            ProfileDropdown::Witnesses::GetLootFilterConfigEntry.data(),
            static_cast<std::uint32_t>(ProfileDropdown::Witnesses::GetLootFilterConfigEntry.size()));
    g_inGameFilterCoexistenceAdmitted.store(inGameFilterGuardsOk, std::memory_order_relaxed);
    if (!inGameFilterGuardsOk) {
        g_ctx->LogWarn(
            "[loot-filter] In-game LootFilterConfig byte witness failed; .fltr check unavailable.");
    } else {
        const std::uintptr_t singletonAddr =
            ProfileDropdown::ResolveLootFilterConfigSingleton(g_ctx->exeBase);
        if (singletonAddr >= g_ctx->exeBase) {
            D2RL::LogInfoF(
                g_ctx,
                "[loot-filter] In-game LootFilterConfig singleton resolved at RVA=0x%llX.",
                static_cast<unsigned long long>(singletonAddr - g_ctx->exeBase));
        }
        if (ProfileDropdown::IsInGameFilterActive(g_ctx->exeBase)) {
            const std::string inGameName =
                ProfileDropdown::ReadActiveInGameFilterName(g_ctx->exeBase);
            D2RL::LogInfoF(
                g_ctx,
                "[loot-filter] In-game .fltr filter is currently active at startup (%s); loot-filter will yield until disabled.",
                !inGameName.empty() ? inGameName.c_str() : "unnamed");
        }
    }

    if (g_enabled.load(std::memory_order_relaxed)) {
        (void)ReloadFilterJson("startup");
    } else {
        RefreshDiscoveredProfiles();
        g_ctx->LogInfo("[loot-filter] Disabled via config (enabled = false).");
    }

    // Install core label pipeline hooks
    if (!g_ctx->InstallInlineHook(
            Labels::Rva::LabelFormatter, Labels::Witnesses::LabelFormatterEntry.data(),
            static_cast<std::uint32_t>(Labels::Witnesses::LabelFormatterEntry.size()),
            &DetourLabelFormatter, &g_originalLabelFormatter) ||
        !g_originalLabelFormatter ||
        !g_ctx->InstallInlineHook(
            Labels::Rva::InnerNameWriter, Labels::Witnesses::InnerNameWriterEntry.data(),
            static_cast<std::uint32_t>(Labels::Witnesses::InnerNameWriterEntry.size()),
            &DetourInnerNameWriter, &g_originalInnerNameWriter) ||
        !g_originalInnerNameWriter ||
        !g_ctx->InstallInlineHook(
            Labels::Rva::SharedLabelPaint, Labels::Witnesses::SharedLabelPaintEntry.data(),
            static_cast<std::uint32_t>(Labels::Witnesses::SharedLabelPaintEntry.size()),
            &DetourSharedLabelPaint, &g_originalSharedLabelPaint) ||
        !g_originalSharedLabelPaint ||
        !g_ctx->InstallInlineHook(
            Labels::Rva::CorrectedGlyphB, Labels::Witnesses::CorrectedGlyphBEntry.data(),
            static_cast<std::uint32_t>(Labels::Witnesses::CorrectedGlyphBEntry.size()),
            &DetourCorrectedGlyphB, &g_originalCorrectedGlyphB) ||
        !g_originalCorrectedGlyphB) {
        g_ctx->LogWarn("[loot-filter] Failed to install core label pipeline hooks.");
        return true;
    }

    // Install Automap observer + OverlayService callback for minimap icons and live reload
    if (g_ctx->CheckExpectedBytes(Minimap::Rva::AutomapRenderUnit,
                                  Minimap::Witnesses::AutomapRenderUnitEntry.data(),
                                  static_cast<std::uint32_t>(Minimap::Witnesses::AutomapRenderUnitEntry.size())) &&
        g_ctx->CheckExpectedBytes(Minimap::Rva::ProjectClientToAutomap,
                                  Minimap::Witnesses::ProjectClientToAutomapEntry.data(),
                                  static_cast<std::uint32_t>(Minimap::Witnesses::ProjectClientToAutomapEntry.size()))) {
        g_projectClientToAutomap = reinterpret_cast<Minimap::ProjectClientToAutomapFn>(
            g_ctx->exeBase + Minimap::Rva::ProjectClientToAutomap);
        if (!g_ctx->InstallInlineHook(
                Minimap::Rva::AutomapRenderUnit,
                Minimap::Witnesses::AutomapRenderUnitEntry.data(),
                static_cast<std::uint32_t>(Minimap::Witnesses::AutomapRenderUnitEntry.size()),
                &DetourAutomapRenderUnit, &g_originalAutomapRenderUnit)) {
            g_ctx->LogWarn("[loot-filter] Automap hook refused; minimap icons unavailable.");
        }
    }

    const D2RL::OverlayService* overlaySvc = nullptr;
    if (g_ctx->QueryService(&overlaySvc) == D2RL::ServiceQueryResult::Success &&
        D2RL::HasOverlayServiceField(overlaySvc, D2RL::OverlayServiceRequiredSize) &&
        overlaySvc->registerFrameCallback != nullptr) {
        g_overlay = overlaySvc;
        g_clipCorrectionAdmitted.store(
            g_overlay->pushClip != nullptr && g_overlay->popClip != nullptr,
            std::memory_order_relaxed);
        const D2RL::Overlay::CallbackRegistration reg{
            .structSize = D2RL::Overlay::CallbackRegistrationSize,
            .flags = 0,
            .phase = D2RL::Overlay::Phase::AfterGameUi,
            .priority = 0,
            .callback = &OnOverlayFrame,
            .userData = nullptr,
        };
        const auto regRes = g_overlay->registerFrameCallback(g_ctx, &reg, &g_overlayCallbackHandle);
        if (regRes != D2RL::Overlay::Result::Success ||
            g_overlayCallbackHandle == D2RL::Overlay::InvalidCallbackHandle) {
            g_overlay = nullptr;
            g_overlayCallbackHandle = D2RL::Overlay::InvalidCallbackHandle;
            g_clipCorrectionAdmitted.store(false,std::memory_order_relaxed);
            g_ctx->LogWarn("[loot-filter] OverlayService::registerFrameCallback failed.");
        }
    } else {
        g_clipCorrectionAdmitted.store(false, std::memory_order_relaxed);
        g_ctx->LogWarn("[loot-filter] OverlayService unavailable; minimap icons will not draw.");
    }

    // Install custom drop sound hook
    g_soundLoaderBase = AudioAndPickup::QualifyNamedSoundLoaderBase(g_ctx->exeBase);
    if (g_soundLoaderBase != 0 &&
        g_ctx->CheckExpectedBytes(AudioAndPickup::Rva::NativeDropPlayer,
                                  AudioAndPickup::Witnesses::NativeDropPlayerEntry.data(),
                                  static_cast<std::uint32_t>(AudioAndPickup::Witnesses::NativeDropPlayerEntry.size()))) {
        (void)g_ctx->InstallInlineHook(
            AudioAndPickup::Rva::NativeDropPlayer,
            AudioAndPickup::Witnesses::NativeDropPlayerEntry.data(),
            static_cast<std::uint32_t>(AudioAndPickup::Witnesses::NativeDropPlayerEntry.size()),
            &DetourNativeDropPlayer, &g_originalDropPlayer);
    }

    // Install mouse ground pickup guard hook (with Alt override)
    if (g_ctx->CheckExpectedBytes(AudioAndPickup::Rva::NativeActionDispatch,
                                  AudioAndPickup::Witnesses::NativeActionDispatchEntry.data(),
                                  static_cast<std::uint32_t>(AudioAndPickup::Witnesses::NativeActionDispatchEntry.size()))) {
        (void)g_ctx->InstallInlineHook(
            AudioAndPickup::Rva::NativeActionDispatch,
            AudioAndPickup::Witnesses::NativeActionDispatchEntry.data(),
            static_cast<std::uint32_t>(AudioAndPickup::Witnesses::NativeActionDispatchEntry.size()),
            &DetourNativeActionDispatch, &g_originalActionDispatch);
    }

    // Register Esc > Loot Filter rows via D2RL::Settings
    RegisterPluginSettings(g_ctx);

    // Publish Controller QOL visibility services
    if (QolInterop::PublishVisibilityServices(g_ctx, g_groundVisService, g_labelVisService)) {
        g_ctx->LogInfo("[loot-filter] Published Controller QOL visibility services.");
    }

    if (g_ctx->QueryService(&g_uiThreads) != D2RL::ServiceQueryResult::Success ||
        !D2RL::HasThreadServiceField(g_uiThreads, D2RL::ThreadServiceRequiredSize) ||
        !g_uiThreads->runOnUiThread) {
        g_uiThreads = nullptr;
    }

    const D2RL::SharedEventService* sharedEvtSvc = nullptr;
    if (g_ctx->QueryService(&sharedEvtSvc) == D2RL::ServiceQueryResult::Success &&
        D2RL::HasSharedEventServiceField(sharedEvtSvc, D2RL::SharedEventServiceRequiredSize) &&
        sharedEvtSvc->registerUiMessageListener != nullptr) {
        g_sharedEvents = sharedEvtSvc;
        const D2RL::SharedEvents::UiMessageListener uiListener{
            .structSize = D2RL::SharedEvents::UiMessageListenerSize,
            .priority = 0,
            .callback = &OnUiMessageEvent,
        };
        if (g_sharedEvents->registerUiMessageListener(g_ctx, &uiListener, &g_uiMessageHandle) !=
            D2RL::SharedEvents::Result::Success) {
            g_uiMessageHandle = 0;
        }
    }

    ResetGameJoinShowItemsState();
    // Reuse the image and key-load witnesses. No native projector call is needed.
    const bool models=GroundModel::install(g_ctx);
    if (models) g_ctx->LogInfo("Ground model transform verified");
    else g_ctx->LogWarn("Ground model visibility unavailable: transform not verified");
    g_projection=ResolveNativeProjection(g_ctx);
    g_particles=ResolveParticleApi(g_ctx);
    if (!models || !g_projection.Ready() || !g_particles.Ready())
        g_ctx->LogWarn("Scene identity or particle targets not verified: light beams stay off");
    else if (!VerifiedParticleFiles(g_activeModRoot))
        g_ctx->LogWarn("Private particle graphs missing or unverified: light beams stay off");
    else if (!g_uiThreads || !g_uiThreads->runOnGameThread || !g_overlay ||
             g_overlayCallbackHandle==D2RL::Overlay::InvalidCallbackHandle || !g_isInGame || !g_isHdMode ||
             !SceneMutation::Install(g_ctx))
        g_ctx->LogWarn("Scene write boundary or game callbacks unavailable: light beams stay off");
    else {
        g_sceneKeysVerified.store(true,std::memory_order_release);
        g_ctx->LogInfo("Native particle ownership admitted at the translation write boundary");
    }
    g_ready.store(true, std::memory_order_release);

    try {
        // Plugin ABI 4 has no chat command service: use the native registration.
        if (!g_chatCommands.Start(g_ctx) ||
                   !g_chatCommands.Register("filter", &NativeChatFilterCommand, nullptr, CommandHelp)) {
            g_ctx->LogWarn("[loot-filter] Native chat command (/filter) unavailable; console command remains active.");
        }
    } catch (...) {
        g_ctx->LogWarn("[loot-filter] Native chat command registration failed; console command remains active.");
    }

    g_ctx->LogInfo("[loot-filter] Ready.");
    return true;
}

D2RL_PLUGIN_EXPORT void D2RLoaderUnloadPlugin() noexcept {
    using namespace LootFilter;
    // The SDK offers no synchronous translation-fence callback at unload. Request
    // a drain while callbacks are still admitted. Never wait on the owner thread
    // or perform structural writes here. Remaining components belong to teardown.
    g_drainRequested.store(true,std::memory_order_release);
    ShutdownPluginSettings();
    g_chatCommands.Stop();
    g_clipCorrectionAdmitted.store(false, std::memory_order_relaxed);
    {
        std::lock_guard guard(g_dropLock);
        g_sceneKeysVerified.store(false,std::memory_order_release);
        if (!g_children.rows.empty() && g_ctx)
            g_ctx->LogWarn("No scene drain before unload; remaining particles require native registry teardown");
    }
    g_ready.store(false, std::memory_order_release);
    ResetGameJoinShowItemsState();
    g_enabled.store(false, std::memory_order_release);
    g_pendingInGameChatNotice.store(false, std::memory_order_release);
    g_showItemsTracker.ClearAll();
    g_showItemsUiTaskQueued.store(false, std::memory_order_release);
    g_warnedMissingSoundRows.store(false, std::memory_order_release);
    if (g_sharedEvents && g_sharedEvents->unregisterUiMessageListener &&
        g_uiMessageHandle != 0 && g_ctx) {
        (void)g_sharedEvents->unregisterUiMessageListener(g_ctx, g_uiMessageHandle);
    }
    g_uiMessageHandle = 0;
    g_sharedEvents = nullptr;
    g_uiThreads = nullptr;
    g_isInGame = nullptr;
    if (g_overlay && g_overlay->unregisterFrameCallback &&
        g_overlayCallbackHandle != D2RL::Overlay::InvalidCallbackHandle && g_ctx) {
        (void)g_overlay->unregisterFrameCallback(g_ctx, g_overlayCallbackHandle);
    }
    g_overlayCallbackHandle = D2RL::Overlay::InvalidCallbackHandle;
    g_overlay = nullptr;
    g_minimap.Clear();
    g_activeModRoot.clear();
    {
        std::lock_guard lock(g_profileMutex);
        g_candidateWatchers.clear();
        g_filterJsonPath.clear();
        g_discoveredProfiles.clear();
        g_selectedFilter.clear();
        g_activeShortPath.clear();
        g_lastLoadError.clear();
        g_lastFailedProfileLabel.clear();
        g_lastSelectedProfilePath.clear();
        g_startupChatMessage.clear();
        g_startupChatIsError = false;
    }
    g_filterStore.Publish(nullptr);
}
