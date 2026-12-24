// Included inside the plugin's private namespace after the filter and cache declarations.
// No SDK service filters individual world meshes. This call builds a graphics matrix
// from a read-only optional item adjustment. Never change the unit, path or shared adjustment.
namespace GroundModel {
struct Adjustment {
    float position[3]{};
    float rotation[4]{0,0,0,1};
    float scale[3]{1,1,1};
};
static_assert(sizeof(Adjustment)==40 && offsetof(Adjustment,scale)==28);
using Word=std::uintptr_t;
using Transform=void(__fastcall*)(Word,Word,unsigned,Word,void*,unsigned,Word,Word,Word,
                                  const Adjustment*,Word,Word) noexcept;
inline Transform original{};
inline std::uintptr_t transformOffset{};
inline std::atomic<unsigned> sampled{}, concealed{}, revealed{};

inline bool hide(void* unit) noexcept {
    Reader::UnitHeader header{};
    if (!Reader::ReadUnitHeader(unit,header) || header.mode!=Reader::ItemModeOnGround) return false;
    const auto snapshot=g_filterStore.Pin();
    const auto* table=snapshot.rules.get();
    if (!table || !table->hiddenRules || !IsFilterActive()) return false;
    Schema::ItemFacts facts{};
    Schema::EvaluatedDecision decision{};
    const auto now=GetTickCount64();
    if (!snapshot.cache->Lookup(header.unitId,0,header.classId,table->generation,now,
                         table->usesSellPrice,facts,decision) || !decision.matched || decision.show) return false;
    if (g_padReveal.load(std::memory_order_relaxed) ||
        (g_altPickupOverride.load(std::memory_order_relaxed) && AudioAndPickup::IsKeyboardCtrlHeldCached(now))) {
        if (g_perfTimingEnabled.load(std::memory_order_relaxed)) ++revealed;
        return false;
    }
    return true;
}

inline void __fastcall transform(Word scene,Word registry,unsigned entity,Word instance,
                                void* unit,unsigned type,Word matrix,Word pose,Word flags,
                                const Adjustment* adjustment,Word extra,Word status) noexcept {
    auto call=original;
    if (!call) return;
    alignas(16) Adjustment local{};
    if (type==Reader::UnitTypeItem && unit) {
        // The fourth argument is a borrowed strong pair. Publish only the model root
        // and actual transform entity, independently of hidden-rule evaluation.
        if (g_sceneKeysVerified.load(std::memory_order_acquire) && instance) {
            const auto revision=g_parents.Revision();
            Word model{};
            unsigned root{};
            Reader::UnitHeader header{};
            std::uint64_t key{};
            if (Reader::ReadUnitHeader(unit,header) && Reader::AllowsMode(header.mode,Reader::Purpose::VerifiedLabel) &&
                Reader::CopyReadable(static_cast<const std::byte*>(unit)+offsetof(Pillars::SceneKey,key),&key,sizeof(key)) &&
                Reader::CopyReadable(reinterpret_cast<void*>(instance),&model,sizeof(model)) && model &&
                Reader::CopyReadable(reinterpret_cast<void*>(model+0xa8),&root,sizeof(root)))
                g_parents.Observe(reinterpret_cast<const void*>(registry),revision,key,header.unitId,header.classId,root,entity);
        }
        if (g_perfTimingEnabled.load(std::memory_order_relaxed)) ++sampled;
        if (hide(unit) && (!adjustment || Reader::CopyReadable(adjustment,&local,sizeof(local)))) {
            // A small positive scale avoids a singular matrix. No persistent visibility bit is set.
            for (auto& axis:local.scale) axis=0.00001f;
            adjustment=&local;
            if (g_perfTimingEnabled.load(std::memory_order_relaxed)) ++concealed;
        }
    }
    call(scene,registry,entity,instance,unit,type,matrix,pose,flags,adjustment,extra,status);
}

inline bool install(const D2RL::PluginContext* ctx) noexcept {
    constexpr unsigned char start[]={
        0x48,0x89,0x5c,0x24,0x08,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,
        0x48,0x8d,0xac,0x24,0x20,0xff,0xff,0xff,0x48,0x81,0xec,0xe0,0x01,0,0};
    constexpr unsigned char branch[]={0x83,0xfe,4,0x0f,0x85,0x5e,3,0,0,0x48,0x8b,0x45,0x88,0x48,0x85,0xc0};
    constexpr unsigned char scale[]={0xf2,0x0f,0x10,0x40,0x1c,0x8b,0x40,0x24,0xf2,0x0f,0x11,0x45,0x10,0x89,0x45,0x18};
    const auto* base=reinterpret_cast<const unsigned char*>(ctx->exeBase);
    const auto* dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    const auto* nt=reinterpret_cast<const IMAGE_NT_HEADERS64*>(base+dos->e_lfanew);
    // Resurrected Classic: loader 1.3.1's image holds the same function, once, at 0x76ba70.
    if (nt->FileHeader.TimeDateStamp!=0x6ab3782cU) return false;
    const auto* section=IMAGE_FIRST_SECTION(nt);
    const unsigned char* found=nullptr;
    for (unsigned i=0;i<nt->FileHeader.NumberOfSections;++i,++section) {
        if (!(section->Characteristics&IMAGE_SCN_MEM_EXECUTE)) continue;
        const auto* p=base+section->VirtualAddress;
        const auto* end=p+section->Misc.VirtualSize;
        while (end-p>=0x4d9) {
            const auto* hit=static_cast<const unsigned char*>(std::memchr(p,start[0],static_cast<size_t>(end-p)-0x4d8));
            if (!hit) break;
            p=hit+1;
            if (std::memcmp(hit,start,sizeof(start)) || std::memcmp(hit+0x385,branch,sizeof(branch)) ||
                std::memcmp(hit+0x4c9,scale,sizeof(scale))) continue;
            if (found) return false;
            found=hit;
        }
    }
    // The first 16 bytes are whole instructions and contain no relative operands.
    constexpr unsigned char viewOwner[]{0x49,0x8b,0x36,0x41,0x8b,0xcc,0x81,0xe1,0xff,0xff,0xf,0,
                                        0x45,0x8b,0xec,0x48,0x8b,0x56,0x30,0x48,0x8b,0x46,0x38};
    if (!found) return false;
    if (!std::memcmp(found+0x7b,viewOwner,sizeof(viewOwner))) transformOffset=found-base;
    return ctx->InstallInlineHook(static_cast<std::uint64_t>(found-base),start,16,&transform,&original) && original;
}
inline void report(const D2RL::PluginContext* ctx,bool reset) noexcept {
    char text[160]{};
    std::snprintf(text,sizeof(text),"Ground model samples=%u hidden=%u revealed=%u",
        reset?sampled.exchange(0):sampled.load(),reset?concealed.exchange(0):concealed.load(),
        reset?revealed.exchange(0):revealed.load());
    ctx->LogInfo(text);
}
} // namespace GroundModel
