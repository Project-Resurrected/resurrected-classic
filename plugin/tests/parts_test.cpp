// All parts together: loads the three built plugins on a stand-in for the loader that records what each part reads and writes.
// No part may write where another one reads, writes or hooks, every word is used once, and every part is on by default.
// The loot filter is not started, because it calls the game while it starts: its sites come from plugin/loot-filter/pin.json.
//
// The game image is blank and every byte check passes; a part that finds its addresses by signature stays off there.
// `parts_test <game image>` runs the same on a real one, laid out as in memory (RVA = file offset): it compares the bytes,
// writes the patches as the loader does, so that a later signature must still match, and every part must be on.
#include <D2RLPlugin/api.h>
#include "build_guard.h"
#include "byte_patch.h"

#include <windows.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace {

using D2RL::PluginContext;
constexpr const char* Plugins[] = {"classic-rules", "classic-maps", "classic-ui"};
constexpr size_t ImageSize = 0x6000000;

struct Range {
    uint64_t rva;
    uint32_t size;
    bool write;
    std::string part;  // "" until the part's log line, which follows its install
};
std::vector<Range> g_ranges;
std::vector<std::string> g_words, g_status;
D2RL::ConsoleCommandCallback g_command = nullptr;
uint8_t* g_image = nullptr;
bool g_realImage = false;
int g_failed = 0;

void Check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAILED: %s\n", what.c_str());
        ++g_failed;
    }
}

auto FirstWord(const char* text) -> std::string { return std::string(text, std::strcspn(text, " ")); }

void Log(const PluginContext*, const char* line) noexcept {
    const char* body = std::strstr(line, ": ");
    const std::string word = body != nullptr ? FirstWord(body + 2) : "";
    if (std::find(g_words.begin(), g_words.end(), word) != g_words.end()) {
        for (Range& r : g_ranges) {
            r.part = r.part.empty() ? word : r.part;
        }
    }
}

auto Expect(const PluginContext*, uint64_t rva, const void* expected, uint32_t size) noexcept -> bool {
    g_ranges.push_back({rva, size, false, ""});
    return rva + size <= ImageSize && (!g_realImage || std::memcmp(g_image + rva, expected, size) == 0);
}
auto Write(const PluginContext* context, uint64_t rva, const void* expected, uint32_t expectedSize, uint32_t size) -> bool {
    g_ranges.push_back({rva, size, true, ""});
    return Expect(context, rva, expected, expectedSize);
}
auto PatchBytes(const PluginContext* c, uint64_t rva, const void* expected, uint32_t expectedSize, const void* bytes, uint32_t size) noexcept
    -> bool {
    const bool ok = Write(c, rva, expected, expectedSize, size);
    if (ok && g_realImage) {
        std::memcpy(g_image + rva, bytes, size);
    }
    return ok;
}
auto PatchFill(const PluginContext* c, uint64_t rva, const void* expected, uint32_t expectedSize, uint8_t, uint32_t size) noexcept
    -> bool {
    return Write(c, rva, expected, expectedSize, size);
}
auto PatchWrite(const PluginContext* c, uint64_t rva, const void* expected, uint32_t expectedSize, uint64_t, uint32_t size) noexcept
    -> bool {
    return Write(c, rva, expected, expectedSize, size);
}
auto PatchRel32(const PluginContext* c, uint64_t rva, const void* expected, uint32_t expectedSize, uint64_t, uint32_t size,
                D2RL::Rel32PatchKind) noexcept -> bool {
    return Write(c, rva, expected, expectedSize, size);
}
auto Hook(const PluginContext* c, const D2RL::InlineHookRegistration* hook) noexcept -> bool {
    if (void** original = D2RL::InlineHookOriginal(hook)) {
        *original = hook->target;
    }
    return Write(c, hook->rva, hook->expected, hook->expectedSize, hook->expectedSize);
}
auto Register(const PluginContext*, const D2RL::ConsoleCommandRegistration* command) noexcept -> bool {
    g_command = command->callback;
    return true;
}
void Console(const PluginContext*, const char* line, D2RL::ConsoleMessageKind) noexcept { g_status.push_back(line); }
auto OnTables(const PluginContext*, const D2RL::Lifecycle::DataTablesLoadedListener*, D2RL::Lifecycle::ListenerHandle*) noexcept
    -> D2RL::Lifecycle::Result {
    return D2RL::Lifecycle::Result::Success;
}
auto Service(const PluginContext*, D2RL::ServiceId id, uint32_t version, const void** service) noexcept -> D2RL::ServiceQueryResult {
    static const D2RL::LifecycleService lifecycle = {D2RL::LifecycleServiceSize, version, OnTables};
    if (id != D2RL::LifecycleService::Id) {
        return D2RL::ServiceQueryResult::Unavailable;
    }
    *service = &lifecycle;
    return D2RL::ServiceQueryResult::Success;
}

// The loot filter's hooks and the calls it wants untouched before it starts: "hook|read <rva> <size> <bytes>" in its pin file,
// "-" for a function it finds by its bytes, all of which must be the game's.
void LootFilterSites() {
    std::ifstream pin(LOOT_FILTER_PIN);
    for (std::string line; std::getline(pin, line);) {
        std::replace_if(line.begin(), line.end(), [](char c) { return c == '"' || c == ','; }, ' ');
        std::istringstream text(line);
        std::string kind, hex;
        uint64_t rva = 0;
        uint32_t size = 0;
        text >> kind;
        if (kind != "hook" && kind != "read") {
            continue;
        }
        Check(!(text >> std::hex >> rva >> std::dec >> size >> hex).fail() && (hex == "-" || hex.size() == size * 2),
              "a loot filter site in pin.json is not readable: " + line);
        std::vector<uint8_t> bytes;
        for (size_t i = 0; hex != "-" && i + 1 < hex.size(); i += 2) {
            bytes.push_back(static_cast<uint8_t>(std::stoul(hex.substr(i, 2), nullptr, 16)));
        }
        Check(bytes.empty() || Expect(nullptr, rva, bytes.data(), size), "a loot filter site is the expected code");
        if (bytes.empty()) {
            g_ranges.push_back({rva, size, false, ""});
        }
        g_ranges.back().write = kind == "hook";
        g_ranges.back().part = "loot-filter";
    }
    Check(!g_ranges.empty(), "pin.json lists the loot filter's sites");
}

auto Stamp() -> DWORD& {
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(g_image);
    return reinterpret_cast<IMAGE_NT_HEADERS64*>(g_image + dos->e_lfanew)->FileHeader.TimeDateStamp;
}

auto MakeImage(const char* path) -> bool {
    // A real image holds absolute pointers, so it goes where the game's own header puts it.
    void* const base = path != nullptr ? reinterpret_cast<void*>(0x140000000) : nullptr;
    g_image = static_cast<uint8_t*>(VirtualAlloc(base, ImageSize, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
    if (g_image == nullptr) {
        std::printf("FAILED: no room for the image at %p\n", base);
        return false;
    }
    if (path != nullptr) {
        std::ifstream file(path, std::ios::binary);
        file.read(reinterpret_cast<char*>(g_image), ImageSize);
        g_realImage = build_guard::ImageStamp(reinterpret_cast<uintptr_t>(g_image)) == build_guard::ExpectedImage;
        if (!g_realImage) {
            std::printf("FAILED: %s is not the game image these parts are for\n", path);
        }
        return g_realImage;
    }
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(g_image);
    dos->e_magic = IMAGE_DOS_SIGNATURE;
    dos->e_lfanew = 0x80;
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(g_image + 0x80);
    nt->Signature = IMAGE_NT_SIGNATURE;
    nt->FileHeader.TimeDateStamp = build_guard::ExpectedImage;
    nt->FileHeader.NumberOfSections = 1;
    nt->FileHeader.SizeOfOptionalHeader = sizeof(nt->OptionalHeader);
    nt->OptionalHeader.Magic = IMAGE_NT_OPTIONAL_HDR64_MAGIC;
    nt->OptionalHeader.SizeOfImage = ImageSize;
    IMAGE_SECTION_HEADER* text = IMAGE_FIRST_SECTION(nt);
    text->VirtualAddress = text->Misc.VirtualSize = 0x1000;
    text->Characteristics = IMAGE_SCN_MEM_EXECUTE | IMAGE_SCN_MEM_READ | IMAGE_SCN_CNT_CODE;
    return true;
}

// chests.cpp follows the image's two pointers to the loader's item pickers and looks for their call of the game's filter.
void MakePickers() {
    static uint8_t picker[0x180] = {};
    static const void* filter = nullptr;
    filter = g_image + 0x4445e0;
    const uint8_t load[] = {0x4c, 0x8b, 0x15}, call[] = {0x41, 0xff, 0xd2};
    const auto slot = static_cast<int32_t>(reinterpret_cast<const uint8_t*>(&filter) - (picker + 0x167));
    std::memcpy(picker + 0x160, load, sizeof(load));
    std::memcpy(picker + 0x163, &slot, sizeof(slot));
    std::memcpy(picker + 0x17a, call, sizeof(call));
    const uint8_t* const address = picker;
    for (const uint64_t rva : {0x3e2aca8, 0x3e2acb0}) {
        std::memcpy(g_image + rva, &address, sizeof(address));
    }
}

}  // namespace

int main(int argc, char** argv) {
    if (!MakeImage(argc > 1 ? argv[1] : nullptr)) {
        return 1;
    }
    MakePickers();
    D2RL::PluginApi api {};
    api.apiSize = D2RL::PluginApiSize;
    api.logInfo = api.logWarn = api.logError = Log;
    api.patchBytes = PatchBytes;
    api.patchFill = PatchFill;
    api.patchWrite = PatchWrite;
    api.patchRel32 = PatchRel32;
    api.checkExpectedBytes = Expect;
    api.registerConsoleCommand = Register;
    api.writeConsoleMessage = Console;
    api.installInlineHook = Hook;
    api.queryService = Service;
    PluginContext context {};
    context.contextSize = sizeof(context);
    context.abiVersion = D2RL_PLUGIN_ABI_VERSION;
    context.api = &api;
    context.exeBase = reinterpret_cast<uintptr_t>(g_image);
    D2RL::ConsoleCommandContext command {};
    command.contextSize = sizeof(command);
    command.plugin = &context;

    char path[MAX_PATH] = "";
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    const std::string folder(path, std::strrchr(path, '\\') + 1);
    std::vector<Range> all;
    for (const char* plugin : Plugins) {
        const HMODULE dll = LoadLibraryA((folder + plugin + ".dll").c_str());
        Check(dll != nullptr, std::string(plugin) + ".dll is not beside this test");
        if (dll == nullptr) {
            continue;
        }
        const auto info = reinterpret_cast<D2RL::GetPluginInfoFn>(GetProcAddress(dll, "D2RLoaderGetPluginInfo"));
        const auto load = reinterpret_cast<D2RL::LoadPluginFn>(GetProcAddress(dll, "D2RLoaderLoadPlugin"));
        const auto unload = reinterpret_cast<D2RL::UnloadPluginFn>(GetProcAddress(dll, "D2RLoaderUnloadPlugin"));
        const auto flags = static_cast<uint32_t>(info()->flags);
        Check((flags & static_cast<uint32_t>(D2RL::PluginFlags::ModScopedOnly)) != 0, std::string(plugin) + " loads for this mod only");

        context.activeMod = "AnotherMod";
        Check(!load(&context) && g_ranges.empty(), std::string(plugin) + " refuses another mod");

        // On another game image every part stays off. This also gives the words, which name the ranges below.
        context.activeMod = "ResurrectedClassic";
        Stamp() ^= 1;
        g_status.clear();
        Check(load(&context), std::string(plugin) + " loads on another image");
        g_command(nullptr, &command, nullptr);
        for (const std::string& line : g_status) {
            std::string word = FirstWord(line.c_str());
            std::transform(word.begin(), word.end(), word.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            Check(word == FirstWord(line.c_str()), word + ": the off file is read in lower case");
            Check(std::find(g_words.begin(), g_words.end(), word) == g_words.end(), word + " is the word of two parts");
            g_words.push_back(word);
        }
        Check(!g_status.empty() && g_ranges.empty(), std::string(plugin) + " touches nothing on another image");
        unload();
        Stamp() ^= 1;

        g_status.clear();
        g_ranges.clear();
        Check(load(&context), std::string(plugin) + " loads");
        g_command(nullptr, &command, nullptr);
        for (const std::string& line : g_status) {
            const bool noSignature = !g_realImage && line.find("failed: no signature match") != std::string::npos;
            Check(noSignature || line.compare(FirstWord(line.c_str()).size(), 4, " on:") == 0, "on by default: " + line);
        }
        unload();
        all.insert(all.end(), g_ranges.begin(), g_ranges.end());
        g_ranges.clear();
    }

    Check(!g_realImage || byte_patch::ReplacedByLoader(g_image, 0x4369ef), "0x436830, the server's mana charge, is the loader's");
    const HMODULE filter = LoadLibraryA((folder + "loot-filter.dll").c_str());
    Check(filter != nullptr, "loot-filter.dll is not beside this test");
    if (filter != nullptr) {
        const auto info = reinterpret_cast<D2RL::GetPluginInfoFn>(GetProcAddress(filter, "D2RLoaderGetPluginInfo"))();
        Check(info->abiVersion == D2RL_PLUGIN_ABI_VERSION, "the loot filter is built for this loader's plugin version");
        Check((static_cast<uint32_t>(info->flags) & static_cast<uint32_t>(D2RL::PluginFlags::ModScopedOnly)) != 0,
              "the loot filter loads for this mod only");
    }
    LootFilterSites();
    all.insert(all.end(), g_ranges.begin(), g_ranges.end());

    for (size_t i = 0; i < all.size(); ++i) {
        Check(!all[i].part.empty(), "every range has a part");
        Check(!all[i].write || !byte_patch::ReplacedByLoader(g_image, all[i].rva), all[i].part + " patches a function the loader replaced");
        for (size_t j = i + 1; j < all.size(); ++j) {
            const Range &a = all[i], &b = all[j];
            if (a.part != b.part && (a.write || b.write) && a.rva < b.rva + b.size && b.rva < a.rva + a.size) {
                char text[200];
                std::snprintf(text, sizeof(text), "%s at 0x%llx and %s at 0x%llx overlap", a.part.c_str(),
                              static_cast<unsigned long long>(a.rva), b.part.c_str(), static_cast<unsigned long long>(b.rva));
                Check(false, text);
            }
        }
    }
    const auto writes = std::count_if(all.begin(), all.end(), [](const Range& r) { return r.write; });
    std::printf("%zu parts and the loot filter, %td patches and hooks%s\n", g_words.size(), writes, g_realImage ? ", real image" : "");
    return g_failed;
}
