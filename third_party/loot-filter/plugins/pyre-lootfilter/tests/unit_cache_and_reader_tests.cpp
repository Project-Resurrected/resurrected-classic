#include "audio_and_pickup.h"
#include "build_admission.h"
#include "label_pipeline.h"
#include "minimap_pipeline.h"
#include "qol_interop.h"
#include "unit_cache.h"
#include "unit_reader.h"
#include <D2RLPlugin/api.h>
#include "particle_children.h"
#include "particle_verification.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <string_view>
#include <vector>
#include <thread>
#include <future>

namespace {
void Check(bool ok, const char* name) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", name);
        std::exit(1);
    }
}

// Beam recorder with rounded fills, finite line segments and per-command 8-bit alpha.
struct Stroke {D2RL::Overlay::Point p,q; D2RL::Overlay::Color c; float t; float rounding{};};
std::vector<Stroke> strokes;
std::size_t refuseAt = 0;
D2RL::Overlay::Result RecordLine(const D2RL::PluginContext*, const D2RL::Overlay::LineRequest* q) noexcept {
    strokes.push_back({q->start, q->end, q->color, q->thickness});
    return refuseAt && strokes.size() >= refuseAt ? D2RL::Overlay::Result::Busy : D2RL::Overlay::Result::Success;
}
D2RL::OverlayService Recorder() {
    D2RL::OverlayService api{};
    api.drawLine = RecordLine;
    api.drawFilledRectangle=[](const D2RL::PluginContext*,const D2RL::Overlay::FilledRectangleRequest* q) noexcept {
        const auto& r=q->rect;
        const float x=(r.left+r.right)*.5f;
        strokes.push_back({{x,r.bottom},{x,r.top},q->color,r.right-r.left,q->rounding});
        return D2RL::Overlay::Result::Success;
    };
    strokes.clear();
    refuseAt = 0;
    return api;
}
D2RL::Overlay::Frame Frame1080(std::uint64_t n = 0) {
    D2RL::Overlay::Frame frame{};
    frame.screenWidth = 1920;
    frame.screenHeight = 1080;
    frame.frameNumber = n;
    return frame;
}
bool Covers(const Stroke& s, float x, float y) {
    if (s.rounding>0) {
        const float dx=std::max(0.f,std::abs(x-s.p.x)-.5f*s.t+s.rounding);
        const float dy=std::max({0.f,s.q.y+s.rounding-y,y-s.p.y+s.rounding});
        return dx*dx+dy*dy<=s.rounding*s.rounding;
    }
    const float dx = s.q.x - s.p.x, dy = s.q.y - s.p.y, len2 = dx * dx + dy * dy;
    if (len2 <= 0) return false;
    const float u = ((x - s.p.x) * dx + (y - s.p.y) * dy) / len2;
    if (u < 0 || u > 1) return false;
    const float cx = s.p.x + u * dx - x, cy = s.p.y + u * dy - y;
    return cx * cx + cy * cy <= .25f * s.t * s.t;
}
// Composite alpha at (x,y), and the color the strokes there blend toward.
float Alpha(float x, float y, float* rgb = nullptr) {
    float a = 0, c[3]{};
    for (const auto& s : strokes) {
        if (!Covers(s, x, y)) continue;
        const float k = std::round(255.f*s.c.alpha)/255.f;
        c[0] = c[0] * (1 - k) + s.c.red * k;
        c[1] = c[1] * (1 - k) + s.c.green * k;
        c[2] = c[2] * (1 - k) + s.c.blue * k;
        a = 1 - (1 - a) * (1 - k);
    }
    if (rgb) for (int i = 0; i < 3; ++i) rgb[i] = c[i];
    return a;
}
// True when any stroke body reaches into r.
bool Touches(const D2RL::Overlay::Rect& r) {
    for (const auto& s : strokes) {
        const float len = std::hypot(s.q.x - s.p.x, s.q.y - s.p.y);
        const int steps = static_cast<int>(len * 2) + 1;
        for (int i = 0; i <= steps; ++i) {
            const float u = static_cast<float>(i) / static_cast<float>(steps);
            const float x = s.p.x + (s.q.x - s.p.x) * u, y = s.p.y + (s.q.y - s.p.y) * u, h = .5f * s.t;
            const float pad=s.rounding>0 ? 0.f : h;
            if (x + h > r.left && x - h < r.right && y + pad > r.top && y - pad < r.bottom) return true;
        }
    }
    return false;
}
// Extent of everything drawn, strokes grown by half their thickness.
D2RL::Overlay::Rect Extent() {
    D2RL::Overlay::Rect e{1e9f, 1e9f, -1e9f, -1e9f};
    for (const auto& s : strokes) {
        const float h = .5f * s.t;
        e.left = std::min({e.left, s.p.x - h, s.q.x - h});
        e.right = std::max({e.right, s.p.x + h, s.q.x + h});
        const float pad=s.rounding>0 ? 0.f : h;
        e.top = std::min({e.top, s.p.y - pad, s.q.y - pad});
        e.bottom = std::max({e.bottom, s.p.y + pad, s.q.y + pad});
    }
    return e;
}
// Value-only recording adapter. No SDK or engine pointers are retained.
struct Effects {
    using Owner=LootFilter::NativeBeams::Owner;
    using Appearance=LootFilter::NativeBeams::Appearance;
    struct Live {Owner owner; Appearance look;};
    std::unordered_map<unsigned,Live> live;
    unsigned flashes{},sets{},stops{};
    bool reject{};
    bool Alive(Owner owner) const noexcept {return live.contains(owner.id) && live.at(owner.id).owner==owner;}
    bool Set(Owner owner,Appearance look) noexcept {
        ++sets;
        if (reject) return false;
        Check(!live.contains(owner.id) || live.at(owner.id).owner==owner,"release before id reuse");
        live[owner.id]={owner,look};
        return true;
    }
    void Stop(Owner owner) noexcept {
        Check(live.contains(owner.id) && live.at(owner.id).owner==owner,"release the exact owner once");
        live.erase(owner.id);
        ++stops;
    }
    void Flash(Owner owner,Appearance) noexcept {
        Check(live.contains(owner.id),"flash follows successful persistent admission");
        ++flashes;
    }
};

void TestSceneIdentity() {
    using namespace LootFilter::NativeBeams;
    constexpr Entity root=0x200001, parent=0x300002;
    static Entity ids[]{NullEntity,root,parent};
    struct Registry {
        std::byte pad[0x30]{};
        Entity *begin,*end;
        std::byte gap[0x30]{};
        Registry* view=this;
    };
    static_assert(offsetof(Registry,view)==0x70);
    static Registry registry{{},ids,ids+3};
    Registry other{{},ids,ids+3};
    RegistryIdentity identity{[](const void* p) noexcept {return p==&registry;}};
    Parents parents{identity};
    Owner owner{1,2,3,37,4};
    parents.Observe(&other.view,parents.Revision(),37,3,4,root,parent);
    other.view=&registry;
    parents.Observe(&other.view,parents.Revision(),37,3,4,root,parent);
    registry.view=&other;
    parents.Observe(&registry.view,parents.Revision(),37,3,4,root,parent);
    registry.view=&registry;
    Check(parents.Find(&registry,owner)==NullEntity,"reject foreign view, copied view and mismatched owner");
    parents.Observe(&registry.view,parents.Revision(),37,3,4,root,parent);
    parents.Advance();
    Check(parents.Find(&other,owner)==NullEntity,"same generation in a foreign registry cannot consume an observation");
    Check(parents.Find(&registry,owner)==parent,"stationary transform observed before initial eligibility");
    parents.Advance();
    Check(parents.Find(&registry,owner)==parent &&
          parents.Find(&registry,Owner{1,3,3,37,4})==NullEntity,"only same owner can reuse a skipped transform");
    parents.Observe(&registry.view,parents.Revision(),37,3,4,root,parent);
    parents.Observe(&registry.view,parents.Revision(),37,3,4,root,root);
    Check(parents.Find(&registry,owner)==NullEntity,"conflicting observations fail closed");
    parents.Advance();
    parents.Observe(&registry.view,parents.Revision(),37,3,4,root,parent);
    ids[1]+=0x100000;
    Check(parents.Find(&registry,owner)==NullEntity,"model retirement invalidates a still-live transform");
    ids[1]=root;
    Check(parents.Find(&registry,owner)==NullEntity,"recycling a root cannot revive an invalidated observation");
    parents.Observe(&registry.view,parents.Revision(),37,3,4,root,parent);
    ids[2]+=0x100000;
    Check(parents.Find(&registry,owner)==NullEntity,"transform retirement invalidates a still-live root");
    ids[2]=parent;
    parents.Observe(&registry.view,parents.Revision(),37,3,4,root,parent);
    parents.Reconcile(Owners{},parents.BeforeScan());
    Check(parents.Find(&registry,owner)==NullEntity,"absence in a complete scan retires associations");
    parents.Observe(&registry.view,parents.Revision(),37,3,4,root,parent);
    const auto late=parents.Revision();
    parents.Reset();
    parents.Observe(&registry.view,late,37,3,4,root,parent);
    Check(parents.Find(&registry,owner)==NullEntity,"reset removes old observations");
}

void TestParticleChildren() {
    using namespace LootFilter;
    using namespace NativeBeams;
    static std::array<Entity,32> ids{};
    struct Resource {void* pad{};const char* path{};std::size_t length{};};
    struct Wrapper {
        void* pad{};
        Resource* resource{};
        unsigned index{};
        std::byte reserved[20]{};
        std::uint8_t linked{};
    };
    static_assert(offsetof(Wrapper,linked)==0x28);
    struct Component {Wrapper* wrapper{};std::byte pad[24]{};unsigned mode{};std::byte tail[12]{};};
    static std::array<Resource,32> resources{};
    static std::array<Wrapper,32> wrappers{};
    static std::array<Component,32> components{};
    static std::array<std::unordered_map<std::string,float>,32> attrs{};
    static unsigned created{},destroyed{},writes{},freed{};
    static bool failFan{},rejectWrite{},linkedFan{},retain=true;
    static NameAllocator::Header* queued{};
    static constexpr Entity parentId=0x100001;
    ids[1]=parentId;
    struct Transform {std::byte pad[0xc0]{};Entity parent{};std::byte tail[12]{};};
    static_assert(sizeof(Transform)==0xd0);
    static Transform transforms[32]{};
    static Entity packed[32]{},page[256]{};
    Entity* pages[]{page};
    struct Pool {
        void* pad{};
        Entity **pagesBegin,**pagesEnd,**pagesCap;
        Entity *packedBegin,*packedEnd,*packedCap;
        Transform *begin,*end;
    } pool{nullptr,pages,pages+1,nullptr,packed,packed+32,nullptr,transforms,transforms+32};
    struct Entry {std::byte pad[32]{};Pool* pool;} entry{{},&pool};
    struct Registry {
        Entry *pools,*poolsEnd;
        std::byte pad[0x20]{};
        Entity* begin=ids.data();
        Entity* end=ids.data()+ids.size();
        std::byte gap[0x30]{};
        Registry* view=this;
    };
    static_assert(offsetof(Registry,view)==0x70);
    static Registry registry{};
    static_assert(sizeof(Component)==0x30);
    registry.pools=&entry;
    registry.poolsEnd=&entry+1;
    RegistryIdentity identity{[](const void* p) noexcept {return p==&registry;}};
    ParticleApi api{
        [](void*,const char* path,const float* matrix,Entity parent,const char* socket,std::uint8_t once)->Entity {
            Check(parent==parentId && !socket && matrix[0]==1 && matrix[15]==1,"identity child on verified parent");
            Check(bool(once)==(std::strcmp(path,FlashPath)==0),"only flash uses natural completion");
            if (failFan && std::strcmp(path,FanPath)==0) return NullEntity;
            const auto index=++created+1;
            ids[index]=0x200000+index;
            page[index]=index;
            packed[index]=ids[index];
            transforms[index].parent=parent;
            resources[index].path=path;
            resources[index].length=std::strlen(path);
            wrappers[index]={nullptr,&resources[index],index};
            wrappers[index].linked=linkedFan && std::strcmp(path,FanPath)==0;
            components[index].wrapper=&wrappers[index];
            components[index].mode=once+1u;
            return ids[index];
        },
        [](void*,Entity id)->void* {
            Check(ids[id&NullEntity]==id,"full entity generation checked before lookup");
            return &components[id&NullEntity];
        },
        [](void* wrapper,const void* name,float value) {
            auto* header=*static_cast<NameAllocator::Header* const*>(name);
            const auto* text=reinterpret_cast<const char*>(header+1);
            Check(header->refs==1 && header->length==std::strlen(text) && header->capacity==header->length,
                  "setter borrows the address of a game string");
            if (rejectWrite) return false;
            attrs[static_cast<Wrapper*>(wrapper)->index][text]=value;
            ++writes;
            if (retain) {
                queued=header;
                InterlockedIncrement(&queued->refs);
                retain=false;
                return false;
            }
            return true;
        },
        [](const StopCommand* cmd) {
            const auto index=cmd->entity&NullEntity;
            Check(cmd->immediate && index>1 && ids[index]==cmd->entity,"immediate stop only for live owned children");
            ids[index]=NullEntity;
            ++destroyed;
        },
        []()->void* {return ids.data();},[](){return 0u;}
    };
    NameAllocator names{ids.data(),
        [](void*,std::size_t size,std::size_t align)->void* {
            Check(align==16,"game name alignment");
            return _aligned_malloc(size,align);
        },
        [](void*,void* data) {++freed;_aligned_free(data);}
    };
    Parents parents{identity};
    ids[31]=0x40001f;
    parents.Observe(&registry.view,parents.Revision(),37,9,0,ids[31],parentId);
    parents.Advance();
    ScenePass pass{1,&registry,&registry,&parents,false,true};
    ChildStore store{identity};
    store.Enter(pass.epoch);
    ParticleSink sink(api,pass,store,names);
    Owners owners;
    Schema::LightBeam style{};
    style.enabled=true;
    style.color={1,1,1,.8f};
    style.width=63;
    style.height=610;
    Pillars::GroundItems scan{{{9,37,style,0,Reader::ItemModeDropping}},1,100};
    Check(owners.Publish(scan,owners.Session(),1,true),"particle scan published");
    owners.Sync(sink,100,1,true,pass.Ready());
    Check(!created,"unauthorized pass does no scene work");
    pass.authorized=true;
    owners.Sync(sink,100,1,true,pass.Ready());
    Check(created==3 && writes==13 && freed==12 && queued && queued->refs==1 &&
          attrs[2].size()==7 && attrs[2].at("BeamR")==.92964035f && attrs[3].at("Fade")==.8f &&
          attrs[4].at("Fade")==.8f,"initial controls and queued name survive caller release");
    Check(components[2].mode==0 && components[3].mode==0 && components[4].mode==2,
          "shaft and fan cannot transfer, stock flash retains natural lifetime");
    if (InterlockedDecrement(&queued->refs)==0) names.freeBlock(names.allocator,queued);
    queued=nullptr;
    scan.rows[0].style.color={128.f/255.f,.25f,.75f,.8f};
    scan.tick=101;
    Check(owners.Publish(scan,owners.Session(),1,true),"style edit published");
    owners.Sync(sink,101,1,true,true);
    Check(created==3 && writes==16 && freed==writes && attrs[2].at("BeamR")==128.f/255.f,
          "change only three sRGB inputs without replaying the flash");
    parents.Advance();
    ids[2]+=0x100000;
    owners.Sync(sink,102,1,true,true);
    Check(created==5 && destroyed==1 && ids[2]==0x300002,"generation reuse repairs only the owned pair");
    owners.Sync(sink,103,1,false,true);
    Check(destroyed==3 && store.rows.empty() && ids[1]==parentId,"toggle drains children and preserves the item");
    failFan=true;
    owners.Sync(sink,104,1,true,true);
    Check(store.rows.empty() && destroyed==4,"failed fan admission rolls back the shaft");
    failFan=false;
    owners.Sync(sink,105,1,true,true);
    Check(store.rows.size()==1 && created==8,"stationary toggle and failed admission recovery");
    auto& child=store.rows.at(9);
    const auto replaced=child.shaft&NullEntity;
    resources[replaced].path=FlashPath;
    resources[replaced].length=std::strlen(FlashPath);
    scan.rows[0].style.enabled=false;
    scan.tick=106;
    Check(owners.Publish(scan,owners.Session(),1,true),"temporary filter exclusion");
    owners.Sync(sink,106,1,true,true);
    Check(destroyed==5 && ids[replaced]!=NullEntity,"unrelated replacement survives identical numeric generation");
    scan.rows[0].style.enabled=true;
    scan.tick=107;
    Check(owners.Publish(scan,owners.Session(),1,true),"stationary eligibility recovery");
    rejectWrite=true;
    owners.Sync(sink,107,1,true,true);
    Check(store.rows.empty() && destroyed==6,"a rejected shaft setter rolls back before creating a fan");
    rejectWrite=false;
    owners.Sync(sink,108,1,true,true);
    Check(store.rows.size()==1 && created==11,"failed control retries without a second flash");
    const auto active=store.rows.at(9);
    const auto slot=active.shaft&NullEntity;
    transforms[slot].parent=ids[31];
    Check(!sink.Alive(active.owner),"a reparented private effect loses ownership");
    transforms[slot].parent=parentId;
    packed[slot]+=0x100000;
    Check(!sink.Alive(active.owner),"packed generation must agree with sparse slot");
    packed[slot]=active.shaft;
    page[slot]=NullEntity;
    Check(!sink.Alive(active.owner),"missing sparse membership avoids the asserting getter");
    page[slot]=slot;
    Check(sink.Alive(active.owner),"verified transform and private resource can be reused");
    Registry other{&entry,&entry+1};
    const auto writesBefore=writes;
    pass.registry=&other;
    auto changed=active.look;
    changed.fade=.125f;
    Check(!sink.Alive(active.owner) && !sink.Set(active.owner,changed),"equal generations cannot authorize a foreign write");
    sink.Stop(active.owner);
    Check(pass.epoch==store.epoch && destroyed==6 && ids[slot]==active.shaft && writes==writesBefore &&
          store.rows.size()==1,"another registry with the same epoch cannot consume or remove the pair");
    pass.registry=&registry;
    Check(sink.Alive(active.owner),"foreign pass leaves the verified owner intact");
    pass.epoch=2;
    sink.Stop(active.owner);
    Check(!sink.Set(active.owner,active.look) && destroyed==6 && ids[slot]==active.shaft,
          "matching ids in another registry cannot be written or destroyed");
    store.Enter(2);
    parents.Reset();
    owners.SceneEnded();
    owners.Sync(sink,109,1,true,true);
    Check(destroyed==6 && freed==writes+1 && ids[4]!=NullEntity && store.rows.empty(),
          "native teardown retires the pair and the shared flash remains engine-owned");
    scan.tick=110;
    Check(owners.Publish(scan,owners.Session(),1,true),"same session after registry replacement");
    owners.Sync(sink,110,1,true,true);
    Check(store.rows.empty(),"recycled ids need an observation in the new registry");
    parents.Observe(&registry.view,parents.Revision(),37,9,0,ids[31],parentId);
    owners.Sync(sink,111,1,true,true);
    Check(store.rows.size()==1 && created==13,"new registry restores the pair without replay");
    parents.Advance();
    parents.Observe(&registry.view,parents.Revision(),38,9,0,ids[31],parentId);
    scan.rows[0].mode=Reader::ItemModeOnGround;
    scan.rows[0].key=0;
    for (auto tick:{112u,113u,114u}) {
        scan.tick=tick;
        if (tick==114) scan.rows[0].key=38;
        const auto before=parents.BeforeScan();
        Check(owners.Publish(scan,owners.Session(),1,true),"landing scan accepted");
        parents.Reconcile(owners,before);
        owners.Sync(sink,tick,1,true,true);
        parents.Advance();
        Check(store.rows.size()==(tick==114 ? 1u : 0u),"only attach when the replacement key becomes available");
    }
    Check(created==15 && store.rows.at(9).owner.key==38,"single transform during missing-key gap survives until landing");
    const auto pickup=store.rows.at(9);
    const auto old=pickup.shaft&NullEntity;
    ids[29]=0x50001d;
    components[29]=components[old];
    components[29].mode=2;
    // Keep the former parent generation on the shaft. The fan is already detached.
    Check(components[old].mode==0,"pickup leaves no transferable private wrapper");
    ids[1]=NullEntity;
    transforms[pickup.fan&NullEntity].parent=NullEntity;
    auto saved=scan.rows[0];
    scan.rows.clear();
    scan.tick=115;
    Check(owners.Publish(scan,owners.Session(),1,true),"empty pickup scan");
    owners.Sync(sink,115,1,true,true);
    Check(ids[29]==0x50001d && ids[old]==NullEntity && ids[pickup.fan&NullEntity]==NullEntity && destroyed==10,
          "pickup drains detached fan and linked shaft without touching a lookalike wrapper");
    ids[1]=parentId;
    scan.rows.push_back(saved);
    parents.Reset();
    parents.Observe(&registry.view,parents.Revision(),38,9,0,ids[31],parentId);
    Check(owners.Publish(scan,owners.Session(),1,false),"redrop after pickup");
    owners.Sync(sink,115,1,true,true);
    owners.Reset();
    Check(store.rows.size()==1,"session reset retains pending scene cleanup");
    owners.Sync(sink,115,1,false,true);
    Check(store.rows.empty() && destroyed==12,"authorized pass drains after session reset");
    parents.Reset();
    parents.Observe(&registry.view,parents.Revision(),37,9,0,ids[31],parentId);
    scan.rows[0].key=37;
    scan.tick=116;
    Check(owners.Publish(scan,owners.Session(),1,true),"new session eligibility");
    pool.end=pool.begin;
    owners.Sync(sink,116,1,true,true);
    owners.Sync(sink,117,1,true,true);
    Check(store.identityFailure && created==18 && destroyed==12,
          "unverifiable creation cannot repeatedly spawn or remove unrelated effects");

    // Simulate independent channels in one scene, sharing a model class but
    // owning separate scene keys. No new transform arrives during the toggles.
    pool.end=transforms+32;
    store.Enter(3);
    pass.epoch=3;
    owners.Reset();
    parents.Reset();
    parents.Observe(&registry.view,parents.Revision(),37,9,0,ids[31],parentId);
    parents.Observe(&registry.view,parents.Revision(),40,10,0,ids[31],parentId);
    Schema::LightGlow blue{true,true,true,{35.f/255.f,100.f/255.f,1,.6f}};
    Schema::LightGlow red{true,true,true,{1,0,0,.8f}};
    scan.rows={{9,37,style,0,Reader::ItemModeOnGround,blue},{10,40,{},0,Reader::ItemModeOnGround,red}};
    auto sync=[&](bool beams,bool glows) {
        ++scan.tick;
        Check(owners.Publish(scan,owners.Session(),1,false),"publish independent channels without initial flash");
        owners.Sync(sink,scan.tick,1,true,true,beams,glows);
        parents.Advance();
    };
    sync(true,true);
    const auto pair=store.rows.at(9),peer=store.rows.at(10);
    const auto glowSlot=pair.fan&NullEntity,peerSlot=peer.fan&NullEntity;
    Check(created==21 && peer.shaft==NullEntity && attrs[glowSlot].at("GlowTint")==1 &&
          attrs[glowSlot].at("GlowR")==35.f/255.f && attrs[glowSlot].at("GlowG")==100.f/255.f &&
          attrs[glowSlot].at("GlowB")==1 && attrs[glowSlot].at("Fade")==.6f &&
          attrs[peerSlot].at("GlowR")==1 && attrs[peerSlot].at("GlowB")==0,
          "two simultaneous native fans receive distinct tint and alpha");
    sync(false,true);
    Check(store.rows.at(9).shaft==NullEntity && store.rows.at(9).fan==pair.fan &&
          store.rows.at(10).fan==peer.fan,"global beam switch preserves both glows");
    scan.rows[0].glow={};
    sync(true,true);
    const auto resumed=store.rows.at(9).shaft;
    Check(created==22 && resumed!=NullEntity && store.rows.at(9).fan==pair.fan &&
          attrs[glowSlot].at("GlowTint")==0 && attrs[glowSlot].at("Fade")==.8f,
          "stationary reactivation and reset to native warmth do not replace the fan");
    sync(true,false);
    Check(store.rows.size()==1 && store.rows.at(9).shaft==resumed && store.rows.at(9).fan==NullEntity,
          "global glow switch preserves the original shaft");
    sync(false,false);
    Check(store.rows.empty(),"no persistent or new flash effect when both channels are disabled");
    scan.rows[0].style.enabled=false;
    sync(false,true);
    const auto lone=store.rows.at(10);
    const auto index=lone.fan&NullEntity;
    ids[28]=0x50001c;
    components[28]=components[index];
    components[28].mode=2;
    components[index]={};
    ids[index]=NullEntity;

    const auto previous=destroyed;
    scan.rows.clear();
    sync(false,true);
    Check(destroyed==previous && ids[28]!=NullEntity,
          "a different entity with the same wrapper address cannot be deleted as a transferred glow");

    scan.rows.push_back(saved);
    scan.rows[0].key=37;
    parents.Reset();
    parents.Observe(&registry.view,parents.Revision(),37,9,0,ids[31],parentId);
    sync(true,true);
    const auto moved=store.rows.at(9);
    transforms[moved.fan&NullEntity].parent=ids[31];
    scan.rows.clear();
    sync(true,true);
    Check(ids[moved.fan&NullEntity]==moved.fan && ids[moved.shaft&NullEntity]==NullEntity,
          "a different valid parent forbids removal of that child only");
    scan.rows.push_back(saved);
    scan.rows[0].key=37;
    parents.Reset();
    parents.Observe(&registry.view,parents.Revision(),37,9,0,ids[31],parentId);
    linkedFan=true;
    const auto beforeRollback=destroyed;
    sync(true,true);
    Check(store.identityFailure && store.rows.empty() && destroyed==beforeRollback+2,
          "failure to arm a linked fan rolls back the proven creation and its sibling");
}

void TestIndependentGlow() {
    using namespace LootFilter;
    Schema::LightBeam beam{};
    beam.enabled=true;
    beam.color={1,.4f,0,.8f};
    beam.durationMs=100;
    Schema::LightGlow blue{true,true,true,{0,.5f,1,.4f},40};
    Schema::LightGlow off{true,false};
    {
        NativeBeams::Owners reload;
        Effects live;
        auto persistent=beam;
        persistent.durationMs=0;
        persistent.color[3]=1;
        Pillars::GroundItems row{{{1,10,persistent}},1,100};
        Check(reload.Publish(row,reload.Session(),1,true),"legacy warmth before reload");
        reload.Sync(live,100,1,true,true);
        row.rows[0].glow={true,true,false,{1,1,1,1},40};
        row.generation=2;
        row.tick=120;
        Check(reload.Publish(row,reload.Session(),2,true),"same appearance with independent glow duration");
        reload.Sync(live,120,2,true,true);
        reload.Sync(live,140,2,true,true);
        Check(live.live.at(1).look.glowFade==.5f,"reused glow starts its own timer at reload");
        reload.Sync(live,160,2,true,true);
        Check(live.live.at(1).look.shaft && !live.live.at(1).look.fan && live.flashes==1,
              "reused glow expires without restarting the shaft or flash");
    }
    for (bool beamRule:{false,true}) for (bool glowRule:{false,true})
    for (bool beams:{false,true}) for (bool glows:{false,true}) {
        NativeBeams::Owners owners;
        Effects fx;
        Pillars::GroundItems scan{{{1,10,beamRule ? beam : Schema::LightBeam{},0,
                                    Reader::ItemModeOnGround,glowRule ? blue : off}},1,100};
        Check(owners.Publish(scan,owners.Session(),1,beams),"independent channel eligibility");
        owners.Sync(fx,100,1,true,true,beams,glows);
        const bool shaft=beams && beamRule,fan=glows && glowRule;
        Check(fx.live.contains(1)==(shaft || fan) && fx.flashes==unsigned(shaft),
              "all combinations require both the global switch and the rule");
        if (shaft || fan) {
            const auto& look=fx.live.at(1).look;
            Check(look.shaft==shaft && look.fan==fan,"only selected native channels are live");
        }
        owners.Sync(fx,101,1,true,true,false,false);
        owners.Sync(fx,102,1,true,true,true,true);
        Check(fx.live.contains(1)==(beamRule || glowRule) && fx.flashes==unsigned(shaft),
              "existing drops reactivate without a delayed or replayed flash");
    }
    NativeBeams::Owners owners;
    Effects fx;
    Pillars::GroundItems scan{{{1,10,beam,0,Reader::ItemModeOnGround,blue},{2,11,beam}},1,100};
    Check(owners.Publish(scan,owners.Session(),1,true),"two effect clocks");
    owners.Sync(fx,100,1,true,true,true,false);
    owners.Sync(fx,130,1,true,true,false,true);
    Check(fx.live.at(1).look.glowFade==1 && !fx.live.at(1).look.shaft &&
          fx.live.at(2).look.glowFade==.7f && fx.live.at(2).look.glow[3]==.8f &&
          !fx.live.at(2).look.tint,"explicit clock begins on attachment and legacy warmth tracks the shaft");
    owners.Sync(fx,150,1,true,true);
    const auto& look=fx.live.at(1).look;
    Check(look.glowFade==.5f && look.fade==.5f && look.glow[3]==.4f && look.rgba[3]==.8f,
          "independent tint and alpha remain distinct through a fade");
    owners.Sync(fx,170,1,true,true);
    Check(fx.live.at(1).look.shaft && !fx.live.at(1).look.fan && fx.live.at(2).look.fan,
          "explicit glow ends without removing the shaft or a neighbor");
    owners.Sync(fx,200,1,true,true);
    Check(fx.live.empty() && fx.flashes==2,"legacy glow expires with its beam");
    scan.rows[0].glow.durationMs=0;
    scan.tick=201;
    Check(owners.Publish(scan,owners.Session(),1,true),"independent persistent glow");
    owners.Sync(fx,201,1,true,true);
    Check(fx.live.size()==1 && fx.live.at(1).look.fan && !fx.live.at(1).look.shaft && fx.flashes==2,
          "persistent explicit glow outlives a timed beam");
}

void TestDropping() {
    using namespace LootFilter;
    for (bool enabled:{false,true}) for (bool gap:{false,true}) {
        NativeBeams::Owners owners;
        Effects fx;
        Schema::LightBeam style{};
        style.enabled=true;
        style.durationMs=10;
        style.color={1,1,1,1};
        Pillars::GroundItems scan{{{7,35,style,8,Reader::ItemModeDropping}},1,100};
        const auto tick=[&](std::uint64_t now,bool on) {
            scan.tick=now;
            Check(owners.Publish(scan,owners.Session(),1,on),"dropping scan accepted");
            owners.Sync(fx,now,1,on,true);
        };
        fx.reject=true;
        tick(100,enabled);
        fx.reject=false;
        tick(200,true);
        Check(fx.live.size()==1 && fx.live.at(7).look.fade==1 && fx.flashes==unsigned(enabled),
              "duration waits for first successful attachment even in dropping mode");
        scan.rows[0].mode=Reader::ItemModeOnGround;
        if (gap) {
            scan.rows[0].key=0;
            tick(201,true);
            tick(202,true);
            Check(fx.live.empty() && fx.flashes==unsigned(enabled),"missing key suppresses attachment");
        }
        scan.rows[0].key=36;
        tick(203,true);
        Check(fx.live.at(7).owner.key==36 && fx.live.at(7).look.fade==.7f && fx.flashes==unsigned(enabled),
              "direct and delayed landings keep the first attachment clock and flash history");
        tick(204,false);
        tick(205,true);
        Check(fx.live.at(7).look.fade==.5f && fx.flashes==unsigned(enabled),
              "landing and toggling neither restart the clock nor replay a flash");
        tick(209,true);
        Check(fx.live.contains(7) && fx.flashes==unsigned(enabled),"original deadline still pending");
        tick(210,true);
        Check(fx.live.empty(),"first attachment fixes the expiration deadline");
    }
}

void TestNativeBeams() {
    using namespace LootFilter;
    NativeBeams::Owners owners;
    Effects fx;
    const auto session=owners.Session();
    Schema::LightBeam orange{},blue{};
    orange.enabled=true;
    orange.color={1,.5f,.025f,.75f};
    orange.width=63;
    orange.height=610;
    orange.durationMs=400;
    blue=orange;
    blue.color={.125f,.3f,1,.62f};
    blue.width=42;
    blue.height=915;
    blue.durationMs=0;
    Pillars::GroundItems scan;
    scan.generation=4;
    scan.tick=1000;
    scan.rows={{1,101,orange},{2,202,blue},{3,303,{}}};
    auto publish=[&](std::uint64_t now,bool enabled=true) {
        scan.tick=now;
        Check(owners.Publish(scan,owners.Session(),scan.generation,enabled),"current scan publishes");
    };
    auto sync=[&](std::uint64_t now,bool enabled=true,bool admitted=true) {
        owners.Sync(fx,now,scan.generation,enabled,admitted);
    };
    publish(1000);
    sync(1000,true,false);
    Check(!fx.sets && !fx.flashes,"unverified effects cannot bind");
    sync(1000);
    Check(fx.live.size()==2 && !fx.live.contains(3) && fx.flashes==2,"only eligible scene instances bind");
    const auto first=fx.live.at(1).owner;
    const auto peer=fx.live.at(2).look;
    auto inputs=[](NativeBeams::Appearance look) {
        std::unordered_map<std::string,float> fields;
        Check(look.Bind([&](const char* name,float v){return fields.emplace(name,v).second;}),
              "each control has a unique name");
        return fields;
    };
    auto controls=inputs(fx.live.at(1).look);
    Check(controls.size()==7 && controls.at("BeamR")==1 &&
          controls.at("BeamG")==.5f &&
          controls.at("BeamB")==.025f &&
          controls.at("BeamAlpha")==.75f && controls.at("Fade")==1 &&
          controls.at("BeamWidth")==3 && controls.at("BeamHeight")==1,
          "normalized sRGB, independent opacity and native dimensions");
    Check(inputs(peer).at("BeamWidth")==2 && inputs(peer).at("BeamHeight")==1.5f &&
          inputs(peer).at("BeamB")==1,"second drop has independent attributes");
    Check(!peer.Bind([](const char* name,float){return std::strcmp(name,"BeamWidth")!=0;}),
          "a missing graph attribute rejects the binding");
    sync(1000);
    Check(fx.sets==2 && fx.flashes==2,"unchanged instances are not recreated");
    scan.generation++;
    scan.rows[0].style.nativeColor=true;
    publish(1100);
    sync(1100);
    controls=inputs(fx.live.at(1).look);
    Check(controls.at("BeamR")==.92964035f && controls.at("Fade")==.75f && controls.at("BeamAlpha")==.75f &&
          fx.live.at(2).look==peer && fx.live.at(1).owner==first && fx.flashes==2,
          "reload restores native tint without restarting a timed drop or disturbing a peer");
    Check(!owners.Publish(scan,session,scan.generation+1,true),"stale rules cannot publish");
    sync(1120,false);
    Check(fx.live.empty(),"toggle removes persistent instances");
    publish(1200,false);
    sync(1200);
    Check(fx.live.at(1).look.fade==.5f && fx.flashes==2,"reactivation uses original clock without another flash");
    scan.rows[0].style.enabled=false;
    scan.rows[1].key=0;
    publish(1250);
    sync(1250);
    Check(fx.live.empty(),"hidden and missing scene keys release immediately");
    scan.rows[0].style.enabled=true;
    scan.rows[1].key=202;
    publish(1300);
    sync(1300);
    Check(fx.live.at(1).look.fade==.25f && fx.flashes==2,"restored eligibility preserves history");
    sync(1400);
    Check(!fx.live.contains(1) && fx.live.contains(2),"duration expires at the exact deadline");
    scan.rows[1].key=204;
    publish(1410);
    sync(1410);
    Check(fx.live.at(2).owner.key==204 && fx.flashes==3,"new scene owner replaces reused id");
    auto replacement=fx.live.at(2).owner;
    scan.rows.clear();
    publish(1420);
    scan.rows={{2,204,blue}};
    publish(1430);
    sync(1430);
    Check(fx.live.at(2).owner!=replacement && fx.flashes==4,"pickup between render updates retires the old owner");
    owners.Invalidate();
    sync(1431);
    Check(fx.live.empty(),"failed scan fails closed");
    publish(1440);
    sync(1440);
    Check(fx.flashes==4,"recovery never replays a flash");
    sync(1591);
    Check(fx.live.empty(),"stale snapshot cannot retain effects");
    owners.Reset();
    Check(!owners.Publish(scan,session,scan.generation,true),"late game callback from previous session rejected");
    publish(1600);
    fx.reject=true;
    sync(1600);
    Check(fx.live.empty() && fx.flashes==4,"failed attach owns nothing and cannot flash");
    fx.reject=false;
    sync(1601);
    Check(fx.live.at(2).owner.session!=session && fx.flashes==5,"new session admits reused scene key once");
    owners.Reset();
    sync(1602);
    Check(fx.live.empty(),"session teardown drains the owned instances");
    scan.rows={{1,0,orange}};
    publish(1700,false);
    scan.rows[0].key=500;
    publish(1800);
    sync(1800);
    Check(fx.live.at(1).look.fade==1.f && fx.flashes==5,"first attachment starts time without replay after disabled eligibility");
    owners.StopAll(fx);
    Check(fx.live.empty(),"explicit shutdown releases all bindings");
}

void TestParticleVerification() {
    using namespace LootFilter::NativeBeams;
    namespace fs = std::filesystem;

    constexpr std::string_view shaftBytes = "pd2r-shaft-graph-v1";
    constexpr std::string_view fanBytes = "pd2r-fan-graph-v1";
    constexpr std::string_view shaftDigest =
        "5699b1640d386accb59f0d6d4fb790e0c6cfc3bc20937aa07f8ef5df29c97cfd";
    constexpr std::string_view fanDigest =
        "dce83ba7090cd6f497702e839c0d0960be6137b61914c6a529d4c30f41e6397d";

    Check(ShaftDigest.size() == 64 && FanDigest.size() == 64,
          "production particle digests have full SHA-256 hex length");
    Check(ResolveParticleContentRoot({}).empty() &&
              !VerifiedParticleFiles({}, shaftDigest, fanDigest),
          "empty mod root fails closed");

    const auto base = fs::temp_directory_path() /
                      (L"loot_filter_particle_verify_" + std::to_wstring(GetCurrentProcessId()));
    std::error_code ec{};
    fs::remove_all(base, ec);
    struct Cleanup {
        fs::path dir;
        ~Cleanup() {
            std::error_code ignore{};
            fs::remove_all(dir, ignore);
        }
    } cleanup{base};

    auto writeFile = [](const fs::path& path, std::string_view data) {
        fs::create_directories(path.parent_path());
        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        Check(static_cast<bool>(out), "open test particle fixture for write");
        out.write(data.data(), static_cast<std::streamsize>(data.size()));
        Check(static_cast<bool>(out), "write test particle fixture");
    };

    Check(!VerifiedParticleFiles(base / L"missing_mod", shaftDigest, fanDigest),
          "nonexistent mod root fails closed");

    // 1. Packed installation: regular <mod>.mpq file with sibling loose data/.
    const auto packedRoot = base / L"packed" / L"pd2r";
    writeFile(packedRoot / L"pd2r.mpq", std::string_view("MPQ\x1a\x20\x00\x00\x00", 8));
    writeFile(packedRoot / ShaftPath, shaftBytes);
    writeFile(packedRoot / FanPath, fanBytes);
    Check(ResolveParticleContentRoot(packedRoot) == packedRoot,
          "regular .mpq file resolves particle lookup to sibling mod root");
    Check(ResolveParticleContentRoot(packedRoot / L"") == packedRoot,
          "trailing separator on mod root normalizes before .mpq check");
    Check(VerifiedParticleFiles(packedRoot, shaftDigest, fanDigest),
          "packed .mpq file with verified sibling data passes");
    Check(!VerifiedParticleFiles(packedRoot),
          "packed .mpq with non-production test payloads fails production digests");
    Check(!VerifiedParticleFiles(packedRoot, "short", fanDigest),
          "malformed digest fails closed");

    writeFile(packedRoot / ShaftPath, "tampered-shaft");
    Check(!VerifiedParticleFiles(packedRoot, shaftDigest, fanDigest),
          "packed .mpq rejects tampered shaft graph");
    writeFile(packedRoot / ShaftPath, shaftBytes);
    writeFile(packedRoot / FanPath, "tampered-fan");
    Check(!VerifiedParticleFiles(packedRoot, shaftDigest, fanDigest),
          "packed .mpq rejects tampered fan graph");
    fs::remove(packedRoot / FanPath, ec);
    Check(!VerifiedParticleFiles(packedRoot, shaftDigest, fanDigest),
          "packed .mpq rejects missing fan graph");
    writeFile(packedRoot / FanPath, fanBytes);
    fs::remove(packedRoot / ShaftPath, ec);
    Check(!VerifiedParticleFiles(packedRoot, shaftDigest, fanDigest),
          "packed .mpq rejects missing shaft graph");

    // 2. Unpacked installation: <mod>.mpq directory with internal data/ preferred over siblings.
    const auto unpackedRoot = base / L"unpacked" / L"pd2r";
    const auto unpackedMpq = unpackedRoot / L"pd2r.mpq";
    writeFile(unpackedMpq / ShaftPath, shaftBytes);
    writeFile(unpackedMpq / FanPath, fanBytes);
    Check(ResolveParticleContentRoot(unpackedRoot) == unpackedMpq,
          ".mpq directory resolves particle lookup inside .mpq directory");
    Check(VerifiedParticleFiles(unpackedRoot, shaftDigest, fanDigest),
          "unpacked .mpq directory with verified internal data passes");

    writeFile(unpackedRoot / ShaftPath, "tampered-sibling-shaft");
    writeFile(unpackedRoot / FanPath, "tampered-sibling-fan");
    Check(VerifiedParticleFiles(unpackedRoot, shaftDigest, fanDigest),
          "unpacked .mpq directory prefers valid internal data over tampered siblings");

    writeFile(unpackedRoot / ShaftPath, shaftBytes);
    writeFile(unpackedRoot / FanPath, fanBytes);
    writeFile(unpackedMpq / ShaftPath, "tampered-internal-shaft");
    Check(!VerifiedParticleFiles(unpackedRoot, shaftDigest, fanDigest),
          "unpacked .mpq directory rejects tampered internal graph despite valid siblings");

    fs::remove(unpackedMpq / ShaftPath, ec);
    Check(!VerifiedParticleFiles(unpackedRoot, shaftDigest, fanDigest),
          "unpacked .mpq directory rejects missing internal graph despite valid siblings");

    // 3. Existing alternate loose layout: no .mpq file or directory, loose data directly under root.
    const auto looseRoot = base / L"loose" / L"pd2r";
    writeFile(looseRoot / ShaftPath, shaftBytes);
    writeFile(looseRoot / FanPath, fanBytes);
    Check(ResolveParticleContentRoot(looseRoot) == looseRoot,
          "alternate layout without .mpq resolves directly to mod root");
    Check(VerifiedParticleFiles(looseRoot, shaftDigest, fanDigest),
          "alternate layout with verified loose data passes");
    writeFile(looseRoot / FanPath, "tampered-loose-fan");
    Check(!VerifiedParticleFiles(looseRoot, shaftDigest, fanDigest),
          "alternate layout rejects tampered graph");
    fs::remove(looseRoot / FanPath, ec);
    Check(!VerifiedParticleFiles(looseRoot, shaftDigest, fanDigest),
          "alternate layout rejects missing graph");
}
} // namespace

int main() {
    using namespace LootFilter;
    TestIndependentGlow();
    TestDropping();
    TestNativeBeams();
    TestSceneIdentity();
    TestParticleChildren();
    TestParticleVerification();

    {
        namespace O=D2RL::Overlay;
        std::array<Pillars::Span,Pillars::MaxCovers+2> spans{};
        const O::Rect view{0,0,100,100};
        const O::Rect label[]{{40,-10,60,10}};
        unsigned n=Pillars::Visible({-50,0},{150,0},view,label,1,0,spans.data(),12);
        Check(n==2 && std::abs(spans[0].t0-.25f)<1e-4f && std::abs(spans[0].t1-.45f)<1e-4f &&
              std::abs(spans[1].t0-.55f)<1e-4f && std::abs(spans[1].t1-.75f)<1e-4f,
              "a ray stops at the view edge and skips the label");
        n=Pillars::Visible({120,10},{150,40},view,nullptr,0,1,spans.data(),12);
        Check(n==0,"a ray wholly behind a panel draws nothing");
        O::Rect gap{};
        float shift{};
        Check(Pillars::GroundArea(1440,1080,3,1440,{3,false,true},false,shift,gap) &&
              gap.left==699 && gap.right==743,"both panels leave a narrow world strip");
        for (float pad : {23.f,22.f}) {
            Check(!Pillars::Visible({680,100},{760,200},gap,nullptr,0,pad,spans.data(),12),
                  "a diagonal cannot cross an inverted or empty horizontal inset");
            Check(!Pillars::Visible({760,200},{680,100},gap,nullptr,0,pad,spans.data(),12),
                  "reversing diagonal endpoints cannot reopen an empty inset");
            Check(!Pillars::Visible({100,680},{200,760},{0,699,1080,743},nullptr,0,1,spans.data(),12,pad),
                  "an inverted or empty vertical inset rejects the stroke");
        }
        Check(Pillars::Visible({760,200},{680,100},gap,nullptr,0,21,spans.data(),12)==1,
              "a reversed diagonal still fits a positive inset");
        auto api=Recorder();
        Pillars::Layer layer;
        Schema::LightBeam wide{};
        wide.width=128;
        auto frame=Frame1080();
        frame.screenWidth=1440;
        layer.ObserveScreen(1,1,721,750,1440,1080,wide,1000);
        layer.Publish(0,3);
        layer.Draw(nullptr,&api,frame,1,1000,0,&gap,nullptr,0,3);
        Check(!strokes.empty() && Extent().left>=gap.left && Extent().right<=gap.right,
              "a wide beam fits between both panels without crossing either edge");
    }

    {
        Pillars::Ticket ticket;
        Check(ticket.Claim(10) && !ticket.Claim(11) && ticket.Claim(131),"lost callbacks can be replaced");
        ticket.Finish(10);
        Check(!ticket.Owns(10) && ticket.Owns(131),"late callback cannot displace its replacement");
        ticket.Cancel();
        Check(!ticket.Owns(131),"session reset cancels the outstanding callback");
    }

    {
        // Default white beam at ground (960,540): a narrow, uneven shaft of soft wisps, warm air above the drop and
        // a few irregular warm rays, all from anti-aliased lines with small composite steps.
        auto api = Recorder();
        const auto frame = Frame1080();
        Schema::LightBeam style{};
        style.color = {1.f, 1.f, 1.f, 1.f};
        Pillars::Layer layer;
        layer.ObserveScreen(1, 1, 960.f, 540.f, 1920.f, 1080.f, style, 1000);
        layer.Publish();
        layer.Draw(nullptr, &api, frame, 1, 1000);
        Check(!strokes.empty() && strokes.size() <= 200, "one unobstructed beam costs at most 200 commands");
        bool sane = true;
        for (const auto& s : strokes)
            sane = sane && s.c.alpha > 0 && s.c.alpha < .2f && s.t > 0 && s.t <= 3.25f * style.width &&
                   std::isfinite(s.p.x + s.p.y + s.q.x + s.q.y);
        Check(sane, "faint, finite strokes");
        const float row = 540.f - .38f * style.height;
        float profile[121]{}, peak = 0;
        unsigned peaks = 0, lit = 0;
        for (int i = 0; i <= 120; ++i) profile[i] = Alpha(900.f + i, row);
        for (int i = 1; i < 120; ++i) {
            peak = std::max(peak, profile[i]);
            lit += profile[i] > .02f;
            if (i >= 2 && i <= 118 && profile[i] > profile[i - 1] && profile[i] >= profile[i + 1] &&
                profile[i] > profile[i - 2] + .02f && profile[i] > profile[i + 2] + .02f) ++peaks;
        }
        Check(peaks >= 3, "several distinct wisps across the shaft");
        Check(peak > .25f && peak < .7f, "restrained peak intensity");
        Check(lit >= 14 && lit <= 34, "the shaft is narrow, about 0.7 widths");
        float skew = 0;
        for (int d = 1; d <= 20; ++d) skew += std::abs(profile[60 + d] - profile[60 - d]);
        Check(skew > .2f, "the wisps are not mirror images");
        // Down the brightest column the light fades in from the tip without a cap or band.
        int best = 0;
        for (int i = 0; i <= 120; ++i) if (profile[i] > profile[best]) best = i;
        float last = 0, jump = 0;
        for (float y = 540.f - style.height - 4.f; y < 540.f; y += 1.f) {
            const float a = Alpha(900.f + best, y);
            jump = std::max(jump, std::abs(a - last));
            last = a;
        }
        Check(jump < .08f, "the shaft fades in along its length in small steps");
        // Warm air just above the drop, and nothing lying flat on the ground.
        float rgb[3]{};
        Check(Alpha(961.f, 525.f, rgb) > .1f && rgb[2] < rgb[0] - .05f, "white light gives warm air above the drop");
        unsigned flat = 0, slanted = 0;
        for (const auto& s : strokes) {
            const float dx = std::abs(s.q.x - s.p.x), dy = std::abs(s.q.y - s.p.y);
            flat += dy < .5f * dx;
            slanted += s.c.blue < s.c.red - .05f && dx > .35f * dy && dx < 1.2f * dy;
        }
        Check(!flat, "no discs, bands or caps lying on the ground");
        Check(slanted >= 8, "warm rays splay up from the drop");
        const auto bounds = Pillars::BeamReach(style, 1.f);
        const auto e = Extent();
        Check(e.left >= 960.f - bounds.half && e.right <= 960.f + bounds.half && e.top >= 540.f - bounds.up &&
                  e.bottom <= 540.f + bounds.down,
              "everything stays inside the cover and culling bounds");

        // Blue keeps blue wisps and blue-leaning air.
        api = Recorder();
        style.color = {.14f, .39f, 1.f, 1.f};
        Pillars::Layer blue;
        blue.ObserveScreen(1, 1, 960.f, 540.f, 1920.f, 1080.f, style, 1000);
        blue.Publish();
        blue.Draw(nullptr, &api, frame, 1, 1000);
        Check(Alpha(900.f + best, row, rgb) > .1f && rgb[2] > rgb[0] + .2f, "blue wisps stay blue");
        Check(Alpha(961.f, 525.f, rgb) > .05f && rgb[2] > rgb[0] + .1f, "blue air stays distinguishable");

        // The reference scale: width 63, height 610 is about 40 px across.
        api = Recorder();
        style.color = {1.f, 1.f, 1.f, 1.f};
        style.width = 63;
        style.height = 610;
        Pillars::Layer wide;
        wide.ObserveScreen(1, 1, 960.f, 900.f, 1920.f, 1080.f, style, 1000);
        wide.Publish();
        wide.Draw(nullptr, &api, frame, 1, 1000);
        // Effective width is integrated contrast / peak contrast. Use broad physical bounds
        // across the shaft so a cluster of tall, bright hairlines cannot pass on extent alone.
        auto section=[&](float rise,float low,float high,float minPeak,float maxPeak) {
            float total{},maximum{},variation{},previous{};
            for (int i=-34;i<=34;++i) {
                const float a=Alpha(960.f+i,900.f-rise);
                total+=a;
                maximum=std::max(maximum,a);
                variation+=std::abs(a-previous);
                previous=a;
            }
            Check(maximum>=minPeak && maximum<=maxPeak && total>=low*maximum && total<=high*maximum,
                  "quantized cross-section stays inside the taper and brightness envelope");
            if (rise==230) Check(variation/maximum>2.3f && variation/maximum<4.f,"soft separated lower peaks");
        };
        section(530,10,20,.11f,.21f);
        section(460,14,23,.24f,.37f);
        section(380,22,32,.37f,.51f);
        section(310,29,39,.46f,.60f);
        section(230,30,40,.40f,.54f);
        section(185,29,40,.29f,.43f);
        section(150,27,41,.21f,.35f);
        lit = 0;
        for (int x = 860; x <= 1060; ++x) lit += Alpha(static_cast<float>(x), 900.f - 300.f) > .02f;
        Check(lit >= 30 && lit <= 61, "a 63-wide preset has faint shoulders within a width");
        const int label[4]{825,862,270,26};
        wide.CoverLabel(1,label,1000);
        api=Recorder();
        wide.Draw(nullptr,&api,frame,1,1000);
        Check(!Touches({823,860,1097,890}) && Alpha(960,850,rgb)>.28f && rgb[0]>rgb[2]+.08f,
              "warm fan extends to the foreground label without painting over it");
    }

    {
        // Many beams, panels and staleness.
        auto api = Recorder();
        auto frame = Frame1080();
        Schema::LightBeam style{};
        style.durationMs = 50;
        style.width = 128;
        style.height = 10;
        Pillars::Layer layer;
        layer.ObserveScreen(1, 1, 1075.f, 520.f, 1920.f, 1080.f, style, 2000);
        layer.Publish();
        layer.Draw(nullptr, &api, frame, 1, 1999);
        Check(!strokes.empty(), "a future anchor survives an earlier frame");
        api = Recorder();
        layer.ObserveScreen(1, 1, 1075.f, 520.f, 1920.f, 1080.f, style, 1999);
        layer.Publish();
        layer.Draw(nullptr, &api, frame, 1, 2050);
        Check(strokes.empty(), "a late observation does not restart an expired beam");
        style.durationMs = 0;
        style.width = 32;
        style.height = 370;
        for (unsigned id = 1; id <= 40; ++id)
            layer.ObserveScreen(id, 2, 40.f + 45.f * static_cast<float>(id), 600.f, 1920.f, 1080.f, style, 2100);
        layer.Publish();
        api = Recorder();
        layer.Draw(nullptr, &api, frame, 2, 2101);
        unsigned seen = 0;
        for (unsigned id = 1; id <= 40; ++id) seen += Alpha(40.f + 45.f * static_cast<float>(id) - 1.f, 590.f) > .05f;
        Check(strokes.size()<=8000,"forty separate drops stay within the command budget");
        Check(seen == 40, "all 40 ground items draw without any labels");
        // The inventory panel's left edge cuts the beams themselves, not an overlay clip.
        api = Recorder();
        const D2RL::Overlay::Rect area{0, 0, 760, 1080};
        layer.Draw(nullptr, &api, frame, 2, 2102, -360.f, &area);
        Check(!strokes.empty() && Extent().right <= 760.f, "nothing crosses the panel edge");
        api = Recorder();
        frame.frameNumber = Pillars::MaxAgeFrames + 1;
        layer.Draw(nullptr, &api, frame, 2, 2103);
        Check(strokes.empty(), "a refresh older than one overlay frame is not drawn");
    }

    {
        // Labels are only covers. A label that reflows or vanishes while the world stands still never moves a beam.
        auto api = Recorder();
        const auto frame = Frame1080();
        Schema::LightBeam style{};
        Pillars::Layer layer;
        layer.ObserveScreen(1, 1, 960.f, 540.f, 1920.f, 1080.f, style, 1000);
        layer.Publish();
        layer.Draw(nullptr, &api, frame, 1, 1000);
        const float before = Alpha(955.f, 300.f);
        const int moved[4]{900, 500, 120, 20};
        layer.CoverLabel(5, moved, 1010);
        api = Recorder();
        layer.Draw(nullptr, &api, frame, 1, 1010);
        Check(!Touches({898, 498, 1022, 522}) && Alpha(955.f, 300.f) == before, "a label reflow cuts but never moves");
        api = Recorder();
        layer.Draw(nullptr, &api, frame, 1, 1200);
        Check(Alpha(955.f, 300.f) == before, "a lost label never moves the beam");
    }

    {
        // 13 and 65 labels stacked over a wide, short beam plus the HUD: nothing touches any of them. Without
        // them the warm air reaches its full size.
        const auto frame = Frame1080();
        Schema::LightBeam style{};
        style.width = 128;
        style.height = 10;
        const D2RL::Overlay::Rect hud[]{{700, 560, 1220, 600}};
        for (unsigned count : {13u, 65u}) {
            auto api = Recorder();
            Pillars::Layer layer;
            std::vector<D2RL::Overlay::Rect> boxes;
            for (unsigned i = 0; i < count; ++i) {
                const int r[4]{840 + static_cast<int>(i % 5) * 50, 380 + static_cast<int>(i / 5) * 14, 46, 10};
                layer.CoverLabel(100 + i, r, 1000);
                boxes.push_back({r[0] - 2.f, r[1] - 2.f, r[0] + r[2] + 2.f, r[1] + r[3] + 2.f});
            }
            layer.ObserveScreen(1, 1, 960.f, 540.f, 1920.f, 1080.f, style, 1000);
            layer.Publish();
            layer.Draw(nullptr, &api, frame, 1, 1000, 0, nullptr, hud, 1);
            bool clear = !Touches(hud[0]);
            for (const auto& b : boxes) clear = clear && !Touches(b);
            Check(!strokes.empty() && clear, "no stroke crosses a label or the HUD");
        }
        auto api = Recorder();
        Pillars::Layer open;
        open.ObserveScreen(1, 1, 960.f, 540.f, 1920.f, 1080.f, style, 1000);
        open.Publish();
        open.Draw(nullptr, &api, frame, 1, 1000);
        const float fan = Pillars::BeamFan(128.f, 1.f);
        const auto e = Extent();
        Check(e.top <= 540.f - 1.9f * fan && e.left <= 960.f - .9f * 128.f, "the warm air reaches its full size");
        // A label that found no cover slot may be under any beam: none is drawn until it is gone.
        Pillars::Layer layer;
        for (unsigned i = 0; i < 257; ++i) {
            const int r[4]{static_cast<int>(i), 0, 4, 4};
            layer.CoverLabel(1000 + i, r, 1000);
        }
        layer.ObserveScreen(1, 1, 960.f, 540.f, 1920.f, 1080.f, style, 1000);
        layer.Publish();
        api = Recorder();
        layer.Draw(nullptr, &api, frame, 1, 1000);
        Check(strokes.empty(), "cover overflow suppresses beams");
        layer.ObserveScreen(1, 1, 960.f, 540.f, 1920.f, 1080.f, style, 1100);
        layer.Publish();
        api = Recorder();
        layer.Draw(nullptr, &api, frame, 1, 1100);
        Check(!strokes.empty(), "beams return once the overflowing labels are gone");
    }

    {
        // A refused command stops the frame; a ninth drop far off screen leaves the visible beams unchanged; a pile
        // glows only a little more than one beam.
        auto api = Recorder();
        refuseAt = 1;
        const auto frame = Frame1080();
        Schema::LightBeam style{};
        Pillars::Layer layer;
        for (unsigned id = 1; id <= 3; ++id)
            layer.ObserveScreen(id, 1, 300.f * static_cast<float>(id), 540.f, 1920.f, 1080.f, style, 1000);
        layer.Publish();
        layer.Draw(nullptr, &api, frame, 1, 1000);
        Check(strokes.size() == 1, "a refused command stops further submissions");
        Pillars::Layer pile;
        auto observePile = [&](unsigned count) {
            for (unsigned id = 1; id <= count; ++id)
                pile.ObserveScreen(id, 1, id <= 8 ? 962.f : 3000.f, 540.f, 1920.f,
                                   1080.f, style, 1000);
            pile.Publish();
            api = Recorder();
            pile.Draw(nullptr, &api, frame, 1, 1000);
            return strokes;
        };
        const auto eight = observePile(8);
        const auto nine = observePile(9);
        bool same = eight.size() == nine.size();
        for (std::size_t i = 0; same && i < eight.size(); ++i)
            same = eight[i].p.x == nine[i].p.x && eight[i].p.y == nine[i].p.y && eight[i].c.alpha == nine[i].c.alpha;
        Check(same, "an extra off-screen drop does not change the visible beams");
        float pileMax = 0;
        for (int x = 930; x < 1010; ++x) pileMax = std::max(pileMax, Alpha(static_cast<float>(x), 400.f));
        api = Recorder();
        Pillars::Layer single;
        single.ObserveScreen(1, 1, 962.f, 540.f, 1920.f, 1080.f, style, 1000);
        single.Publish();
        single.Draw(nullptr, &api, frame, 1, 1000);
        float oneMax = 0;
        for (int x = 930; x < 1010; ++x) oneMax = std::max(oneMax, Alpha(static_cast<float>(x), 400.f));
        Check(pileMax < 1.6f * oneMax, "eight overlapping beams do not build up much past one");
        // Warm rays point outward from the drop, every layer included.
        bool outward = true;
        for (const auto& s : strokes) {
            const float dx = s.q.x - s.p.x, dy = s.q.y - s.p.y;
            if (s.c.blue < s.c.red - .05f && std::abs(dx) > .1f * std::abs(dy))
                outward = outward && std::hypot(s.q.x - 962.f, s.q.y - 540.f) > std::hypot(s.p.x - 962.f, s.p.y - 540.f);
        }
        Check(outward, "every ray layer runs outward from the drop");
        const auto singleCount = strokes.size();
        auto quantizedPeak = [] {
            int best = 0;
            for (int x = 930; x < 1010; ++x)
                best = std::max(best, static_cast<int>(std::lround(255.f * Alpha(static_cast<float>(x), 400.f))));
            return best;
        };
        const int onePeak = quantizedPeak();
        for (unsigned count : {32u, 64u, 128u, 256u}) {
            Pillars::Layer heap;
            for (unsigned id = 1; id <= count; ++id) heap.ObserveScreen(id, 1, 962.f, 540.f, 1920.f, 1080.f, style, 1000);
            heap.Publish();
            api = Recorder();
            heap.Draw(nullptr, &api, frame, 1, 1000);
            const int peak8 = quantizedPeak();
            bool visible = true;
            for (const auto& s : strokes) visible = visible && std::lround(255.f * s.c.alpha) >= 1;
            Check(visible && peak8 >= onePeak && peak8 < 1.6f * onePeak && strokes.size() == singleCount,
                  "coincident drops draw as one visible beam, every layer above 8-bit zero");
        }
        Pillars::Layer mixed;
        auto orange=style;
        orange.color={1,.38f,.05f,1};
        auto broad=style;
        broad.width*=1.5f;
        for (unsigned id=1;id<=300;++id) mixed.ObserveScreen(id,1,962,540,1920,1080,style,1000);
        mixed.ObserveScreen(301,1,962,540,1920,1080,orange,1000);
        mixed.ObserveScreen(302,1,962,540,1920,1080,broad,1000);
        mixed.ObserveScreen(303,1,963,540,1920,1080,style,1000);
        mixed.Publish();
        api=Recorder();
        mixed.Draw(nullptr,&api,frame,1,1000);
        Check(strokes.size()==4*singleCount,"only coincident, compatible beams share a draw");
        Check(strokes[singleCount].c.red>strokes[singleCount].c.blue+.5f,"orange survives a mixed pile");
        Pillars::Layer transparent;
        auto invisible=orange;
        invisible.color[3]=0;
        transparent.ObserveScreen(1,1,962,540,1920,1080,invisible,1000);
        transparent.Publish();
        api=Recorder();
        transparent.Draw(nullptr,&api,frame,1,1000);
        Check(strokes.empty(),"zero opacity emits no geometry");
        invisible.color[3]=.025f;
        transparent.ObserveScreen(1,1,962,540,1920,1080,invisible,1001);
        transparent.Publish();
        transparent.Draw(nullptr,&api,frame,1,1001);
        Check(quantizedPeak()>0 && quantizedPeak()<10,"low opacity survives per-stroke quantization");
        // A transparent or expiring neighbour never dims the visible beam.
        Schema::LightBeam faint = style;
        faint.color[3] = .1f;
        Pillars::Layer pair;
        pair.ObserveScreen(1, 1, 962.f, 540.f, 1920.f, 1080.f, style, 1000);
        pair.ObserveScreen(2, 1, 963.f, 540.f, 1920.f, 1080.f, faint, 1000);
        Schema::LightBeam fading = style;
        fading.durationMs = 100;
        pair.ObserveScreen(3, 1, 961.f, 540.f, 1920.f, 1080.f, fading, 905);
        pair.Publish();
        api = Recorder();
        pair.Draw(nullptr, &api, frame, 1, 1000);
        Check(quantizedPeak() >= onePeak, "faint and expiring neighbours do not dim a beam");
        // Drops half a width apart stay distinct beams.
        Pillars::Layer apart;
        apart.ObserveScreen(1, 1, 940.f, 540.f, 1920.f, 1080.f, style, 1000);
        apart.ObserveScreen(2, 1, 990.f, 540.f, 1920.f, 1080.f, style, 1000);
        apart.Publish();
        api = Recorder();
        apart.Draw(nullptr, &api, frame, 1, 1000);
        Check(strokes.size() == 2 * singleCount && Alpha(939.f, 400.f) > .05f && Alpha(989.f, 400.f) > .05f,
              "nearby but separate drops keep their own beams");
    }

    {
        // Ground coverage per frame: the game's shift state moves beams on the frame a panel opens, switches or
        // closes; the lagging widget read only widens the cover; anything uncertain draws nothing.
        float shift{};
        D2RL::Overlay::Rect area{};
        const Pillars::WidgetView none{0,false,true};
        Check(Pillars::GroundArea(1920,1080,0,1440,none,false,shift,area) && shift==0 && area.left==0 &&
              area.right==1920,"no panel");
        Check(Pillars::GroundArea(1920,1080,1,1440,none,false,shift,area) && shift==-360 &&
              std::abs(area.right-(1920-697.f))<.01f,"inventory opening frame uses the native state");
        const Pillars::WidgetView right{2,false,true};
        Check(Pillars::GroundArea(1920,1080,0,1440,right,false,shift,area) && shift==0 &&
              std::abs(area.right-(1920-697.f))<.01f,"closing frame: centered, still cut while the widget lags");
        Check(Pillars::GroundArea(1920,1080,2,1440,right,false,shift,area) && shift==360 &&
              std::abs(area.left-699.f)<.01f && std::abs(area.right-(1920-697.f))<.01f,"switching sides cuts both");
        Check(Pillars::GroundArea(1920,1080,3,1440,none,false,shift,area) && shift==0,"both panels center the view");
        Check(Pillars::GroundArea(2560,1080,1,1440,none,false,shift,area) && shift==-360 &&
              std::abs(area.right-(2560-697.f))<.01f,"ultrawide uses the native width and edge-anchored panels");
        Check(!Pillars::GroundArea(1920,1080,0,1440,{0,true,true},false,shift,area),"menus cover the world");
        Check(!Pillars::GroundArea(1920,1080,0,1440,{0,false,false},false,shift,area),"stale or failed widget read");
        Check(!Pillars::GroundArea(1920,1080,7,1440,none,false,shift,area),"unknown native state");
        Check(!Pillars::GroundArea(1920,1080,1,0,none,false,shift,area),"invalid native width");
        Check(!Pillars::GroundArea(1920,1080,1,1440,none,true,shift,area),"controller panels cover the world");
        // Before the deferred widget read sees an inventory that opened this frame, only the game's own shift
        // state knows; without it nothing is drawn, even with a fresh, settled-looking widget view.
        Check(!Pillars::GroundArea(1920,1080,-1,0,none,false,shift,area) &&
                  !Pillars::GroundArea(1920,1080,-1,0,right,false,shift,area),
              "without the native shift state no beams are drawn");
        Check(Pillars::GroundArea(1920,1080,1,1440,none,false,shift,area) && shift==-360,
              "the native state alone covers the opening frame before the widget read");
    }

    {
        // Native projection: viewport pixels map to the overlay by scale only, the panel shift is already in the
        // camera, and a viewport of another shape or an unusable point draws nothing.
        auto api = Recorder();
        auto frame = Frame1080();
        Schema::LightBeam style{};
        Pillars::Layer layer;
        layer.ObserveScreen(1, 1, 2000.f, 1200.f, 3840.f, 2160.f, style, 1000);
        layer.Publish();
        layer.Draw(nullptr, &api, frame, 1, 1000, -360.f);
        // The widest fill is centered on the native projection.
        const Stroke* widest = nullptr;
        for (const auto& s : strokes) if (!widest || s.t > widest->t) widest = &s;
        const float fan = Pillars::BeamFan(32.f, 1.f);
        Check(widest && std::abs(widest->p.x - 1000.f) < .01f && std::abs(widest->p.y - 600.f) < fan,
              "a 4K viewport point lands at half scale with no extra panel shift");
        api = Recorder();
        Pillars::Layer narrow;
        narrow.ObserveScreen(1, 1, 1000.f, 600.f, 1440.f, 1080.f, style, 1000);
        narrow.Publish();
        narrow.Draw(nullptr, &api, frame, 1, 1000);
        Check(strokes.empty(), "a viewport of another shape draws nothing");
        Pillars::Layer bad;
        bad.ObserveScreen(1, 1, NAN, 600.f, 1920.f, 1080.f, style, 1000);
        bad.ObserveScreen(2, 1, 9000.f, 600.f, 1920.f, 1080.f, style, 1000);
        bad.Publish();
        bad.Draw(nullptr, &api, frame, 1, 1000);
        Check(strokes.empty(), "non-finite or far projections are ignored");
        Check(Pillars::UsablePoint(-100, -100, 1920, 1080) && !Pillars::UsablePoint(0, 0, 0, 1080), "usable point bounds");

        // Each scan replaces the drawn set: a failed projection, a missing item or an ineligible one is gone
        // on the next frame, while the duration keeps counting from the first sighting.
        style.durationMs = 500;
        auto drawn = [&](Pillars::Layer& l, std::uint64_t now, int epoch = 0, std::uint64_t seq = 0) {
            api = Recorder();
            l.Draw(nullptr, &api, frame, 1, now, 0, nullptr, nullptr, 0, epoch, seq);
            return !strokes.empty();
        };
        Pillars::Layer moving;
        moving.ObserveScreen(1, 1, 960.f, 540.f, 1920.f, 1080.f, style, 1000);
        moving.Publish();
        Check(drawn(moving, 1000), "a projected item draws");
        moving.ObserveScreen(1, 1, NAN, 540.f, 1920.f, 1080.f, style, 1100);
        moving.Publish();
        Check(!drawn(moving, 1100), "a failed projection drops the old position at once");
        moving.ObserveScreen(1, 1, 960.f, 540.f, 1920.f, 1080.f, style, 1200);
        moving.Publish();
        Check(drawn(moving, 1200), "the item returns on its next projection");
        moving.Publish();
        Check(!drawn(moving, 1250), "an item missing from the scan, or no longer eligible, is not drawn");
        moving.Keep(1, 1, style, 1300);
        moving.Publish();
        Check(!drawn(moving, 1300), "an item kept while beams are off is not drawn");
        moving.ObserveScreen(1, 1, 960.f, 540.f, 1920.f, 1080.f, style, 1400);
        moving.Publish();
        Check(drawn(moving, 1400) && !drawn(moving, 1500), "the duration runs from the first sighting across gaps");
        // A scan taken under another panel state is not drawn until a scan under the current state arrives.
        style.durationMs = 0;
        Pillars::Layer panel;
        panel.ObserveScreen(1, 1, 960.f, 540.f, 1920.f, 1080.f, style, 1000);
        panel.Publish(0, 0);
        Check(drawn(panel, 1000, 0) && !drawn(panel, 1000, 1), "a panel change suppresses the old scan");
        panel.ObserveScreen(1, 1, 1200.f, 540.f, 1920.f, 1080.f, style, 1010);
        panel.Publish(0, 1);
        Check(drawn(panel, 1010, 1), "the scan under the new panel state draws");
        // Draw only the refresh the overlay checked.
        const auto checked = panel.Latest(0).seq;
        panel.ObserveScreen(1, 1, 1200.f, 540.f, 1920.f, 1080.f, style, 1020);
        panel.Publish(0, 1);
        Check(!drawn(panel, 1020, 1, checked) && drawn(panel, 1020, 1, panel.Latest(0).seq),
              "a refresh published after the view was checked is not mixed in");
        Check(!drawn(panel,1021,1,panel.Latest(0).seq),"a consumed UI snapshot cannot be replayed");
        // Off-screen or expired anchors never take a slot from a visible beam.
        Pillars::Layer crowd;
        Schema::LightBeam brief = style;
        brief.durationMs = 10;
        for (unsigned id = 1; id <= Pillars::Layer::MaxBeams; ++id)
            crowd.ObserveScreen(id, 1, -1500.f, 540.f, 1920.f, 1080.f, style, 1000);
        for (unsigned id = 1000; id < 1000 + Pillars::Layer::MaxBeams; ++id)
            crowd.ObserveScreen(id, 1, 960.f, 300.f, 1920.f, 1080.f, brief, 900);
        crowd.ObserveScreen(5000, 1, 960.f, 540.f, 1920.f, 1080.f, style, 1000);
        crowd.Publish();
        Check(drawn(crowd, 1000) && Alpha(961.f, 525.f) > .1f,
              "a visible beam draws behind 256 off-screen and 256 expired anchors");
    }

    {
        // One refresh publishes the widget view and the scan together. SDK UI work is deferred: the overlay queues
        // a task in frame n, it runs before frame n+1, and frame n+1 draws it.
        Pillars::Layer layer;
        Check(!layer.Latest(5).widgets.fresh, "nothing is fresh before the first refresh");
        layer.Publish(10, 0, true, 2);
        auto snap = layer.Latest(11);
        Check(snap.widgets.fresh && snap.widgets.sides == 2 && !snap.widgets.covered,
              "a refresh queued last frame is used; age zero is not required");
        Check(layer.Latest(10 + Pillars::MaxAgeFrames).widgets.fresh &&
                  !layer.Latest(11 + Pillars::MaxAgeFrames).widgets.fresh,
              "a refresh repeated because no newer one completed is rejected");
        layer.Publish(14, 0, false, 2);
        Check(!layer.Latest(14).widgets.fresh, "a failed refresh invalidates the previous view at once");
        layer.Publish(20, 0, true, 1);
        layer.Publish(21, 0, true, 2 | 4);
        snap = layer.Latest(21);
        Check(snap.widgets.fresh && snap.widgets.sides == 2 && snap.widgets.covered,
              "a menu read never mixes with the previous sides");
        layer.Invalidate(22, 0);
        Check(!layer.Latest(22).widgets.fresh, "a refused UI task invalidates the view");

        Reader::NativeReaders readers{};
        static Cache::UnitEvaluationCache cache{};
        Schema::FilterRuleTable table{};
        table.generation=42;
        table.beamRules=1;
        Pillars::GroundItems items;
        Check(!items.Read(table,readers,cache),"no table address fails closed");
        static std::array<std::uintptr_t, Minimap::ClientItemHashBucketCount> heads{};
        readers.exeBase = reinterpret_cast<std::uintptr_t>(heads.data()) - Minimap::ClientItemHashTableRva;
        Check(items.Read(table,readers,cache) && items.rows.empty(),"empty game scan publishes no keys");
        // Seed a cache hit to exercise the scan without invoking native game functions.
        alignas(16) std::array<std::uint8_t,Minimap::UnitHashNextOffset+8> unit{};
        const Reader::UnitHeader header{.type=Reader::UnitTypeItem,.classId=310,.unitId=11,
                                        .mode=Reader::ItemModeOnGround};
        std::memcpy(unit.data(),&header,sizeof(header));
        const std::uint64_t key=123;
        std::memcpy(unit.data()+offsetof(Pillars::SceneKey,key),&key,sizeof(key));
        heads[0]=reinterpret_cast<std::uintptr_t>(unit.data());
        Schema::ItemFacts facts{};
        facts.code=Tables::PackCode("key");
        Schema::EvaluatedDecision decision{};
        decision.matched=true;
        decision.beam.enabled=true;
        cache.Store(11,facts.code,310,42,GetTickCount64(),facts,decision);
        Check(items.Read(table,readers,cache) && items.rows.size()==1 && items.rows[0].key==key,
              "game scan copies the scene key and eligible style");
        // A native scan must not trust a previous drop's id/class cache entry.
        readers.getItemCode=[](void*) noexcept {return Tables::PackCode("key");};
        Schema::FilterRule hide{};
        hide.code=facts.code;
        hide.show=false;
        table.rules={hide};
        Pillars::GroundItems tracked;
        Check(tracked.Read(table,readers,cache,true) && tracked.rows.size()==1 &&
              !tracked.rows.front().style.enabled && tracked.rows.front().key==key,
              "reused id keeps presence but cannot inherit the previous owner's beam");
        unit.fill(0);
        heads[0]=0;
        static unsigned sceneQueries{},cameraQueries{};
        static std::uint8_t root[0x40]{};
        static float camera[100]{};
        camera[0x150/4]=1920;camera[0x154/4]=1080;
        const auto sceneValue=reinterpret_cast<std::uintptr_t>(camera);
        std::memcpy(root+0x20,&sceneValue,sizeof(sceneValue));
        static float position=900;
        Pillars::NativeProjection projection{
            []() noexcept -> void* { ++sceneQueries; return root; },
            [](void*,void* input,float* xy,std::uint8_t elevated) noexcept {
                if (elevated || static_cast<Pillars::SceneKey*>(input)->key!=123) return false;
                xy[0]=position;xy[1]=600;return true;
            },
            []() noexcept -> void* { return root; },
            [](void*) noexcept -> void* { ++cameraQueries; return camera; }};
        layer.SetProjection(projection);
        items.rows.push_back({12,456,{}});
        auto api=Recorder();
        auto frame=Frame1080(41);
        layer.Project(items,40,1,true,2);
        layer.Draw(nullptr,&api,frame,42,items.tick,0,nullptr,nullptr,0,1);
        Check(Alpha(900,430)>.1f && strokes.size()<=200,"only a resolvable copied key draws without a label");
        position-=45;
        api=Recorder();
        layer.Project(items,40,1,true,2);
        layer.Draw(nullptr,&api,frame,42,items.tick,0,nullptr,nullptr,0,1);
        Check(Alpha(855,430)>.1f && !Alpha(900,430),"new camera replaces the prior projection on the same scan");
        layer.Project(items,42,1,false,4);
        Check(layer.Latest(42).widgets.covered && sceneQueries==2,"menu skips projection");
        layer.Project(items,43,1,false,0);
        Check(sceneQueries==2,"toggle off skips projection");
        projection.renderer=[]() noexcept -> void* {return nullptr;};
        void* scene{};
        float w{},h{};
        Check(!Pillars::Layer::NativeScene(projection,scene,w,h) && cameraQueries==2,"missing renderer skips camera");
    }

    {
        // The warm air's lowest layer lies inside the bounds used to pick covers: a 128-wide beam on the ground at
        // Y812 of 1080 reaches below Y820, so a label from Y820 must still be cut out.
        const auto frame = Frame1080();
        Schema::LightBeam style{};
        style.width = 128;
        auto api = Recorder();
        Pillars::Layer open;
        open.ObserveScreen(2, 1, 960.f, 812.f, 1920.f, 1080.f, style, 1000);
        open.Publish();
        open.Draw(nullptr, &api, frame, 1, 1000);
        const float lowest = Extent().bottom;
        Check(lowest > 820.f && lowest <= 812.f + Pillars::BeamReach(style, 1.f).down,
              "the drawn extent, with any line caps, reaches below Y820 and stays inside the cover bounds");
        api = Recorder();
        Pillars::Layer layer;
        const int label[4]{900, 822, 120, 20};
        layer.CoverLabel(1, label, 1000);
        layer.ObserveScreen(2, 1, 960.f, 812.f, 1920.f, 1080.f, style, 1000);
        layer.Publish();
        layer.Draw(nullptr, &api, frame, 1, 1000);
        Check(!strokes.empty() && !Touches({898, 820, 1022, 844}), "a label low under the drop stays in front");
    }

    {
        Cache::FilterStore store;
        auto rules=std::make_shared<Schema::FilterRuleTable>();
        rules->generation=17;
        rules->rules.resize(1);
        rules->rules.front().beam.enabled=true;
        std::weak_ptr<const Schema::FilterRuleTable> old=rules;
        store.Publish(std::move(rules));
        {
            const auto paint=store.Pin();
            const auto projection=store.CurrentRules();
            std::thread writer([&] {
                store.Publish(nullptr);
                for (unsigned i=0;i<64;++i) {
                    auto replacement=std::make_shared<Schema::FilterRuleTable>();
                    replacement->generation=18+i;
                    store.Publish(std::move(replacement));
                }
                store.Publish(nullptr);
            });
            writer.join();
            Check(!store.CurrentRules() && !store.Pin().rules && !old.expired(),
                  "disable drops publication but preserves live readers across reloads");
            Check(paint.rules==projection && projection->generation==17 && paint.rules->rules[0].beam.enabled,
                  "paint and projection retain their original rule table");
        }
        Check(old.expired(),"the last reader releases a retired table");

        auto same=std::make_shared<Schema::FilterRuleTable>();
        same->generation=91;
        store.Publish(same);
        Schema::ItemFacts facts{};
        facts.code=Tables::PackCode("key");
        Schema::EvaluatedDecision beam{},hidden{},result{};
        beam.matched=beam.beam.enabled=true;
        hidden.matched=true;
        hidden.show=false;
        const auto first=store.Pin();
        first.cache->Store(11,facts.code,310,91,1000,facts,beam);
        std::promise<void> resume;
        std::thread delayed([scan=store.Pin(),ready=resume.get_future(),facts,beam] {
            ready.wait();
            scan.cache->Store(11,facts.code,310,91,1002,facts,beam);
        });
        store.EndSession();
        const auto second=store.Pin();
        Schema::ItemFacts out{};
        Check(first.rules==second.rules && !second.cache->Lookup(11,0,310,91,1001,false,out,result) &&
              !second.cache->LookupByUnitId(11,91,1001,false,out,result),
              "the same class and unit id start fresh even inside the previous TTL");
        second.cache->Store(11,facts.code,310,91,1001,facts,hidden);
        resume.set_value();
        delayed.join();
        const auto current=store.Pin();
        Check(current.cache->Lookup(11,0,310,91,1003,false,out,result) && !result.show && !result.beam.enabled &&
              current.cache->LookupByUnitId(11,91,1003,false,out,result) && !result.show,
              "a delayed scan cannot overwrite eligibility or label paint in the new session");
    }

    // 1. UnitEvaluationCache hit, miss, TTL, sellPrice TTL, ForgetUnit, and generation invalidation
    {
        static Cache::UnitEvaluationCache cache{};
        cache.Clear();
        Schema::ItemFacts fIn{};
        fIn.code = Tables::PackCode("7cr");
        fIn.socketsKnown = true;
        fIn.sockets = 4;
        fIn.sellPriceKnown = true;
        fIn.sellPrice = 35000;
        fIn.sellPriceObservedMs = 1000;

        Schema::EvaluatedDecision dIn{};
        dIn.matched = true;
        dIn.show = true;
        dIn.hasName = true;
        std::memcpy(dIn.name.data(), "Test Blade", 11);
        dIn.bytes = 11;

        cache.Store(101, fIn.code, 200, 7, 1000, fIn, dIn);

        Schema::ItemFacts fOut{};
        Schema::EvaluatedDecision dOut{};
        Check(cache.Lookup(101, fIn.code, 200, 7, 1500, true, fOut, dOut) &&
                  dOut.matched && fOut.sockets == 4,
              "cache hit within sellPrice TTL (500ms <= 1000ms)");
        Check(!cache.Lookup(101, fIn.code, 200, 7, 2100, true, fOut, dOut),
              "cache miss when sellPrice TTL expired (1100ms > 1000ms)");
        Check(cache.Lookup(101, fIn.code, 200, 7, 2100, false, fOut, dOut),
              "cache hit when ruleTableUsesSellPrice is false (1100ms <= 2500ms)");
        Check(!cache.Lookup(101, fIn.code, 200, 8, 1500, false, fOut, dOut),
              "cache miss on newer filter generation");

        Check(cache.LookupByUnitId(101, 7, 1500, false, fOut, dOut),
              "LookupByUnitId finds cached entry in O(1)");
        cache.ForgetUnit(101);
        Check(!cache.LookupByUnitId(101, 7, 1500, false, fOut, dOut),
              "ForgetUnit invalidates unit immediately");
    }

    // 2. ReadStatFromStatListEx on synthetic UnitAny + StatListEx
    {
        struct SyntheticStatEntry {
            std::uint64_t key;
            std::int32_t value;
            std::uint32_t pad;
        };
        const std::array<SyntheticStatEntry, 2> stats{{
            {(static_cast<std::uint64_t>(Reader::StatIdQuantity) << 32U) | 0U, 12, 0},
            {(static_cast<std::uint64_t>(Reader::StatIdNumSockets) << 32U) | 0U, 4, 0},
        }};

        alignas(16) std::array<std::uint8_t, 0x100> statList{};
        const std::uint32_t ownerType = Reader::UnitTypeItem;
        const std::uint32_t ownerId = 555U;
        const std::uint32_t listFlags = 0x80000000U; // extended StatListEx (uses +0xA8)
        std::memcpy(statList.data() + 0x08U, &ownerType, 4);
        std::memcpy(statList.data() + 0x0CU, &ownerId, 4);
        std::memcpy(statList.data() + 0x1CU, &listFlags, 4);

        const auto dataPtr = reinterpret_cast<std::uintptr_t>(stats.data());
        const std::uint64_t count = stats.size();
        const std::uint64_t cap = stats.size();
        std::memcpy(statList.data() + 0xA8U, &dataPtr, 8);
        std::memcpy(statList.data() + 0xB0U, &count, 8);
        std::memcpy(statList.data() + 0xB8U, &cap, 8);

        alignas(16) std::array<std::uint8_t, 0x100> unit{};
        const auto statListPtr = reinterpret_cast<std::uintptr_t>(statList.data());
        std::memcpy(unit.data() + 0x88U, &statListPtr, 8);

        std::int32_t sockets = -1, qty = -1, missing = -1;
        Check(Reader::ReadStatFromStatListEx(unit.data(), ownerId, Reader::StatIdNumSockets, 0,
                                             sockets) &&
                  sockets == 4,
              "ReadStatFromStatListEx reads STAT_ITEM_NUMSOCKETS = 4");
        Check(Reader::ReadStatFromStatListEx(unit.data(), ownerId, Reader::StatIdQuantity, 0,
                                             qty) &&
                  qty == 12,
              "ReadStatFromStatListEx reads STAT_QUANTITY = 12");
        Check(Reader::ReadStatFromStatListEx(unit.data(), ownerId, 999U, 0, missing) &&
                  missing == 0,
              "ReadStatFromStatListEx returns 0 for absent stat");
        Check(!Reader::ReadStatFromStatListEx(unit.data(), 999U, Reader::StatIdNumSockets, 0,
                                              sockets),
              "ReadStatFromStatListEx rejects mismatched ownerId");

        // Test ReadAllStatsFromStatListEx with aggregate (+0xA8), ValShift=8 maxhp (7),
        // layered singleSkill (107, layer 112 = Blessed Hammer), and child list (+0x90 -> +0x30)
        // consumed op=13 enhancedDefense (16).
        const std::array<SyntheticStatEntry, 6> aggStats{{
            {(7ULL << 32U) | 0U, 40 * 256, 0},   // +40 Life (ValShift=8 -> 10240)
            {(39ULL << 32U) | 0U, 45, 0},        // +45 Fire Resist
            {(41ULL << 32U) | 0U, 45, 0},        // +45 Light Resist
            {(43ULL << 32U) | 0U, 45, 0},        // +45 Cold Resist
            {(45ULL << 32U) | 0U, 45, 0},        // +45 Poison Resist
            {(107ULL << 32U) | 112U, 3, 0},      // +3 Blessed Hammer (skill 112)
        }};
        const std::array<SyntheticStatEntry, 1> childStats{{
            {(16ULL << 32U) | 0U, 15, 0},        // +15% Enhanced Defense (op=13 in child list)
        }};

        alignas(16) std::array<std::uint8_t, 0x100> childList{};
        const auto childDataPtr = reinterpret_cast<std::uintptr_t>(childStats.data());
        const std::uint64_t childCount = childStats.size();
        const std::uint64_t childCap = childStats.size();
        std::memcpy(childList.data() + 0x30U, &childDataPtr, 8);
        std::memcpy(childList.data() + 0x38U, &childCount, 8);
        std::memcpy(childList.data() + 0x40U, &childCap, 8);

        const auto aggDataPtr = reinterpret_cast<std::uintptr_t>(aggStats.data());
        const std::uint64_t aggCount = aggStats.size();
        const std::uint64_t aggCap = aggStats.size();
        const auto childListPtr = reinterpret_cast<std::uintptr_t>(childList.data());
        std::memcpy(statList.data() + 0x90U, &childListPtr, 8);
        std::memcpy(statList.data() + 0xA8U, &aggDataPtr, 8);
        std::memcpy(statList.data() + 0xB0U, &aggCount, 8);
        std::memcpy(statList.data() + 0xB8U, &aggCap, 8);

        Schema::ItemFacts snap{};
        Check(Reader::ReadAllStatsFromStatListEx(unit.data(), ownerId, snap) && snap.statsKnown,
              "ReadAllStatsFromStatListEx snapshots aggregate + child StatListEx");
        Check(snap.GetStat(7, 0) == 40,
              "ReadAllStatsFromStatListEx normalizes ValShift=8 maxhp (40*256 -> 40)");
        Check(snap.GetStat(39, 0) == 45 && snap.GetStat(41, 0) == 45 &&
                  snap.GetStat(43, 0) == 45 && snap.GetStat(45, 0) == 45,
              "ReadAllStatsFromStatListEx reads all four elemental resistances");
        Check(snap.GetStat(107, 112) == 3,
              "ReadAllStatsFromStatListEx reads layered singleSkill(112) = 3");
        Check(snap.GetStat(16, 0) == 15,
              "ReadAllStatsFromStatListEx recovers op=13 enhancedDefense(16) = 15 from child list");
    }

    // 3. QuantityFormat::Append, ExpandNameTemplate, and MatchesRuleName
    {
        std::array<char, 64> out{};
        std::size_t len = 0;
        Check(Cache::QuantityFormat::Append("Flawless Amethyst", 12, out.data(), out.size(), len) &&
                  std::string_view(out.data(), len) == "12x Flawless Amethyst",
              "QuantityFormat::Append formats stack count");
        Check(!Cache::QuantityFormat::Append("12x Flawless Amethyst", 12, out.data(), out.size(),
                                             len),
              "QuantityFormat::Append refuses double prefixing");
        Check(Cache::QuantityFormat::MatchesRuleName("12x Flawless Amethyst", "Flawless Amethyst",
                                                     12),
              "MatchesRuleName accepts quantity-prefixed custom name");

        std::array<char, 64> expanded{};
        std::size_t expLen = 0;
        Check(Cache::QuantityFormat::ExpandNameTemplate("** {name} [GG] **", "Shako",
                                                        expanded.data(), expanded.size(), expLen) &&
                  std::string_view(expanded.data(), expLen) == "** Shako [GG] **",
              "ExpandNameTemplate expands {name} token with native item name");
        Check(Cache::QuantityFormat::ExpandNameTemplate("{NAME}!", "Ber Rune",
                                                        expanded.data(), expanded.size(), expLen) &&
                  std::string_view(expanded.data(), expLen) == "Ber Rune!",
              "ExpandNameTemplate is case-insensitive ({NAME})");
        Check(!Cache::QuantityFormat::ExpandNameTemplate("Static Name", "Ber Rune",
                                                         expanded.data(), expanded.size(), expLen),
              "ExpandNameTemplate returns false when no {name} token is present");
    }

    // 3b. Zero-native-call cache hit with wildcard code (knownCode == 0) & DropSoundAction::SuppressHidden
    {
        static Cache::UnitEvaluationCache cache{};
        cache.Clear();
        Schema::ItemFacts fIn{};
        fIn.code = Tables::PackCode("uap");
        fIn.quantityKnown = true;
        fIn.quantity = 1;
        Schema::EvaluatedDecision dIn{};
        dIn.matched = true;
        dIn.show = false; // Hidden item!
        cache.Store(777, fIn.code, 310, 5, GetTickCount64(), fIn, dIn);

        Schema::ItemFacts fOut{};
        Schema::EvaluatedDecision dOut{};
        Check(cache.Lookup(777, 0, 310, 5, GetTickCount64(), false, fOut, dOut) &&
                  dOut.matched && !dOut.show && fOut.code == Tables::PackCode("uap"),
              "cache.Lookup with code=0 matches by (unitId, classId, generation) with zero native calls");

        alignas(16) Reader::UnitHeader fakeUnit{
            .type = Reader::UnitTypeItem,
            .classId = 310,
            .unitId = 777,
            .mode = Reader::ItemModeDropping,
            .itemData = 0x10000,
        };
        Schema::FilterRuleTable table{};
        table.generation = 5;
        table.hiddenRules = 1;
        Reader::NativeReaders readers{}; // getItemCode is null -> proves cache hit avoids calling getItemCode!
        const auto dropAction = AudioAndPickup::EvaluateDropSound(
            &fakeUnit, AudioAndPickup::Rva::DropCallerReturn1, 0, true, &table, readers, cache);
        Check(dropAction == AudioAndPickup::DropSoundAction::SuppressHidden,
              "EvaluateDropSound returns SuppressHidden for hidden items so vanilla drop sound is silenced");

        // Even if a decision has hasDropSound=true and hasMinimapIcon=true while show=false,
        // EvaluateDropSound and MinimapState must suppress both.
        dIn.hasDropSound = true;
        std::memcpy(dIn.dropSound.data(), "Filter01", 9);
        dIn.hasMinimapIcon = true;
        cache.Store(777, fIn.code, 310, 5, GetTickCount64(), fIn, dIn);
        table.soundRules = 1;
        table.minimapIconRules = 1;

        static bool customSoundCalled = false;
        customSoundCalled = false;
        const auto dropActionWithSound = AudioAndPickup::EvaluateDropSound(
            &fakeUnit, AudioAndPickup::Rva::DropCallerReturn1, 0x10000, true, &table, readers, cache);
        Check(dropActionWithSound == AudioAndPickup::DropSoundAction::SuppressHidden &&
                  !customSoundCalled,
              "EvaluateDropSound suppresses custom dropSound when decision.show is false");

        Minimap::MinimapState minimap{};
        Check(!minimap.ObserveEvaluatedGroundUnit(&fakeUnit, fakeUnit, fIn, dIn, 5) &&
                  !minimap.ObserveGroundUnit(&fakeUnit, &table, readers, cache),
              "MinimapState refuses to observe or track hidden items even if hasMinimapIcon is set");

        Check(AudioAndPickup::ShouldBlockEvaluatedGroundPickup(fOut, dOut),
              "ShouldBlockEvaluatedGroundPickup blocks hidden non-gold items");
    }

    // 3b2. Verify EvaluateDropSound passes nullptr unit by default (dropSound3dAttenuation = false)
    // and passes unit when dropSound3dAttenuation = true.
    {
        static Cache::UnitEvaluationCache cache{};
        cache.Clear();
        Schema::ItemFacts fIn{};
        fIn.code = Tables::PackCode("rin");
        Schema::EvaluatedDecision dIn{};
        dIn.matched = true;
        dIn.show = true;
        dIn.hasDropSound = true;
        std::memcpy(dIn.dropSound.data(), "Filter06", 9);
        cache.Store(778, fIn.code, 311, 6, GetTickCount64(), fIn, dIn);

        alignas(16) Reader::UnitHeader fakeUnit{
            .type = Reader::UnitTypeItem,
            .classId = 311,
            .unitId = 778,
            .mode = Reader::ItemModeDropping,
            .itemData = 0x10000,
        };
        Schema::FilterRuleTable table{};
        table.generation = 6;
        table.soundRules = 1;
        Reader::NativeReaders readers{};

        static void* s_lastSoundUnit = reinterpret_cast<void*>(0xDEAD);
        static const char* s_lastSoundName = nullptr;
        const AudioAndPickup::PlayNamedSoundFn mockPlay =
            +[](const char* name, void* u, int, int) noexcept -> void* {
            s_lastSoundName = name;
            s_lastSoundUnit = u;
            return reinterpret_cast<void*>(1);
        };
        const auto mockLoaderBase =
            reinterpret_cast<std::uintptr_t>(mockPlay) - AudioAndPickup::Rva::LoaderPlayNamedSound;

        s_lastSoundUnit = reinterpret_cast<void*>(0xDEAD);
        s_lastSoundName = nullptr;
        Check(AudioAndPickup::EvaluateDropSound(
                  &fakeUnit, AudioAndPickup::Rva::DropCallerReturn1, mockLoaderBase, true,
                  &table, readers, cache, false) == AudioAndPickup::DropSoundAction::PlayedCustom &&
                  s_lastSoundUnit == nullptr && s_lastSoundName != nullptr &&
                  std::strcmp(s_lastSoundName, "Filter06") == 0,
              "EvaluateDropSound with dropSound3dAttenuation=false passes nullptr unit (full non-positional volume)");

        s_lastSoundUnit = nullptr;
        Check(AudioAndPickup::EvaluateDropSound(
                  &fakeUnit, AudioAndPickup::Rva::DropCallerReturn1, mockLoaderBase, true,
                  &table, readers, cache, true) == AudioAndPickup::DropSoundAction::PlayedCustom &&
                  s_lastSoundUnit == &fakeUnit,
              "EvaluateDropSound with dropSound3dAttenuation=true forwards unit pointer for 3D positional falloff");
    }

    // 3c. Gold (gld) STAT_GOLD (stat 14) quantity evaluation & never-block-pickup invariant
    {
        struct SyntheticStatEntry {
            std::uint64_t key;
            std::int32_t value;
            std::uint32_t pad;
        };
        const std::array<SyntheticStatEntry, 1> goldStats{{
            {(static_cast<std::uint64_t>(Reader::StatIdGold) << 32U) | 0U, 2400, 0},
        }};

        alignas(16) std::array<std::uint8_t, 0x100> statList{};
        const std::uint32_t ownerType = Reader::UnitTypeItem;
        const std::uint32_t ownerId = 888U;
        const std::uint32_t listFlags = 0x80000000U;
        std::memcpy(statList.data() + 0x08U, &ownerType, 4);
        std::memcpy(statList.data() + 0x0CU, &ownerId, 4);
        std::memcpy(statList.data() + 0x1CU, &listFlags, 4);

        const auto dataPtr = reinterpret_cast<std::uintptr_t>(goldStats.data());
        const std::uint64_t count = goldStats.size();
        const std::uint64_t cap = goldStats.size();
        std::memcpy(statList.data() + 0xA8U, &dataPtr, 8);
        std::memcpy(statList.data() + 0xB0U, &count, 8);
        std::memcpy(statList.data() + 0xB8U, &cap, 8);

        // Player-dropped gold can have quality=0, itemLevel=0 in ItemData; verify an earlier
        // rarity-conditioned rule does not abort evaluation before reaching the Gold rule.
        alignas(16) std::array<std::uint8_t, 0x40> zeroItemData{};
        alignas(16) std::array<std::uint8_t, 0x100> goldUnit{};
        Reader::UnitHeader hdr{
            .type = Reader::UnitTypeItem,
            .classId = 523U,
            .unitId = ownerId,
            .mode = Reader::ItemModeOnGround,
            .itemData = reinterpret_cast<std::uintptr_t>(zeroItemData.data()),
        };
        std::memcpy(goldUnit.data(), &hdr, sizeof(hdr));
        const auto statListPtr = reinterpret_cast<std::uintptr_t>(statList.data());
        std::memcpy(goldUnit.data() + 0x88U, &statListPtr, 8);

        Schema::FilterRule rareRule{};
        rareRule.usesConditions = true;
        rareRule.conditions.qualities = {6U}; // rare
        rareRule.show = true;

        Schema::FilterRule hideSmallGold{};
        hideSmallGold.usesConditions = true;
        hideSmallGold.conditions.codes = {Tables::GoldItemCode};
        hideSmallGold.conditions.quantity.enabled = true;
        hideSmallGold.conditions.quantity.hasMax = true;
        hideSmallGold.conditions.quantity.max = 5000U;
        hideSmallGold.conditions.quantity.maxInclusive = false;
        hideSmallGold.show = false;

        Schema::FilterRuleTable table{};
        table.generation = 12;
        table.hiddenRules = 1;
        table.usesQuantity = true;
        table.usesQuality = true;
        table.rules = {rareRule, hideSmallGold};

        static Cache::UnitEvaluationCache cache{};
        cache.Clear();
        Reader::NativeReaders readers{};
        Schema::ItemFacts facts{};
        Schema::EvaluatedDecision decision{};

        Check(readers.EvaluateUnit(goldUnit.data(), Tables::GoldItemCode, &table, cache,
                                   Reader::Purpose::StrictGround, facts, decision) &&
                  decision.matched && !decision.show && facts.quantityKnown &&
                  facts.quantity == 2400U,
              "EvaluateUnit reads STAT_GOLD (14) = 2400 for gold and resolves hide rule (< 5000)");
        Check(!AudioAndPickup::ShouldBlockEvaluatedGroundPickup(facts, decision),
              "Gold pickup is NEVER blocked even when hidden by filter rules (decision.show == false)");

        // Also verify a large gold pile (125000 > 65535) is read from STAT_GOLD (14) and stays visible
        const std::array<SyntheticStatEntry, 1> bigGoldStats{{
            {(static_cast<std::uint64_t>(Reader::StatIdGold) << 32U) | 0U, 125000, 0},
        }};
        const auto bigDataPtr = reinterpret_cast<std::uintptr_t>(bigGoldStats.data());
        std::memcpy(statList.data() + 0xA8U, &bigDataPtr, 8);
        cache.Clear();

        Check(!readers.EvaluateUnit(goldUnit.data(), Tables::GoldItemCode, &table, cache,
                                    Reader::Purpose::StrictGround, facts, decision) &&
                  decision.show && facts.quantityKnown && facts.quantity == 125000U,
              "EvaluateUnit reads STAT_GOLD (14) = 125000 (> 65535) for gold and keeps it visible");

        // An unreadable quantity stays unknown and is read again on the very next evaluation.
        cache.Clear();
        // A stat list owned by another unit reads as unreadable, as while the engine is still building it.
        const std::uint32_t otherOwner = 889U;
        std::memcpy(statList.data() + 0x0CU, &otherOwner, 4);
        (void)readers.EvaluateUnit(goldUnit.data(), Tables::GoldItemCode, &table, cache,
                                   Reader::Purpose::StrictGround, facts, decision);
        Check(!facts.quantityKnown, "an unreadable quantity is not reported as a known 1");
        Schema::ItemFacts paintFacts{};
        Schema::EvaluatedDecision paintDecision{};
        Check(cache.LookupByUnitId(ownerId, 12, GetTickCount64(), false, paintFacts, paintDecision) &&
                  !cache.Lookup(ownerId, 0, 523U, 12, GetTickCount64(), false, paintFacts, paintDecision),
              "a partial decision serves label paint but never satisfies an evaluation");
        std::memcpy(statList.data() + 0x0CU, &ownerId, 4);
        Check(!readers.EvaluateUnit(goldUnit.data(), Tables::GoldItemCode, &table, cache,
                                    Reader::Purpose::StrictGround, facts, decision) &&
                  facts.quantityKnown && facts.quantity == 125000U,
              "the next evaluation reads the now readable quantity at once");
        Check(cache.Lookup(ownerId, 0, 523U, 12, GetTickCount64(), false, paintFacts, paintDecision),
              "the complete decision is cached");

        // A pile whose gold is not set yet (no stat list, an empty list, a native zero) is not a known pile of
        // one: it cannot hide as small gold, and the next scan reads it with no cache clear.
        const std::array<SyntheticStatEntry, 1> noGold{{
            {(static_cast<std::uint64_t>(Reader::StatIdGold) << 32U) | 0U, 0, 0},
        }};
        auto evaluateZeroThenValid = [&](auto makeZero, auto makeValid, const char* path) {
            cache.Clear();
            makeZero();
            const bool zeroHides = readers.EvaluateUnit(goldUnit.data(), Tables::GoldItemCode, &table, cache,
                                                        Reader::Purpose::StrictGround, facts, decision) &&
                                   !decision.show;
            Check(!zeroHides && !facts.quantityKnown, path);
            makeValid();
            Check(readers.EvaluateUnit(goldUnit.data(), Tables::GoldItemCode, &table, cache,
                                       Reader::Purpose::StrictGround, facts, decision) &&
                      !decision.show && facts.quantityKnown && facts.quantity == 2400U,
                  "the next scan reads the real amount without a cache clear");
        };
        const auto goldDataPtr = reinterpret_cast<std::uintptr_t>(goldStats.data());
        const auto noGoldPtr = reinterpret_cast<std::uintptr_t>(noGold.data());
        const std::uintptr_t noList{};
        const std::uint64_t none{}, one = 1U;
        evaluateZeroThenValid([&] { std::memcpy(goldUnit.data() + 0x88U, &noList, 8); },
                              [&] { std::memcpy(goldUnit.data() + 0x88U, &statListPtr, 8);
                                    std::memcpy(statList.data() + 0xA8U, &goldDataPtr, 8); },
                              "gold with no stat list yet stays unknown");
        evaluateZeroThenValid([&] { std::memcpy(statList.data() + 0xB0U, &none, 8); },
                              [&] { std::memcpy(statList.data() + 0xB0U, &one, 8); },
                              "gold with an empty stat list stays unknown");
        evaluateZeroThenValid([&] { std::memcpy(statList.data() + 0xA8U, &noGoldPtr, 8); },
                              [&] { std::memcpy(statList.data() + 0xA8U, &goldDataPtr, 8); },
                              "gold whose stat reads zero stays unknown");
        // Through the native accessor as well.
        static std::int64_t nativeGold{};
        readers.getUnitStat = [](void*, std::int32_t stat, std::int32_t) noexcept -> std::int64_t {
            return stat == static_cast<std::int32_t>(Reader::StatIdGold) ? nativeGold : 0;
        };
        evaluateZeroThenValid([&] { nativeGold = 0; }, [&] { nativeGold = 2400; },
                              "gold the native accessor reports as zero stays unknown");
        readers.getUnitStat = nullptr;
        Schema::FilterRule hideLarge{};
        hideLarge.usesConditions=true;
        hideLarge.conditions.codes={Tables::GoldItemCode};
        hideLarge.show=false;
        Schema::StatCondition amount{};
        amount.statId=Reader::StatIdGold;
        amount.value.enabled=amount.value.hasMin=true;
        amount.value.min=5000;
        hideLarge.conditions.stats={amount};
        Schema::FilterRule beam{};
        beam.code=Tables::GoldItemCode;
        beam.show=beam.beam.enabled=true;
        Schema::FilterRuleTable mixed{};
        mixed.generation=13;
        mixed.beamRules=mixed.hiddenRules=mixed.statRules=1;
        bool decided{};
        auto evaluateGold=[&](std::uintptr_t data) {
            std::memcpy(statList.data()+0xA8U,&data,8);
            return readers.EvaluateUnit(goldUnit.data(),Tables::GoldItemCode,&mixed,cache,
                                        Reader::Purpose::VerifiedLabel,facts,decision,&decided);
        };
        for (bool continuing : {false,true}) {
            auto prior=beam;
            prior.continueEvaluation=true;
            mixed.rules={hideLarge,beam};
            if (continuing) mixed.rules.insert(mixed.rules.begin(),prior);
            for (bool large : {false,true}) {
                cache.Clear();
                const bool matched=evaluateGold(noGoldPtr);
                Check(matched==continuing && !decided && decision.unresolved,
                      "unknown stats.gold defers a fallback or continuing beam");
                Check(evaluateGold(large ? bigDataPtr : goldDataPtr) && decided && decision.show!=large &&
                      (large || decision.beam.enabled),"next read resolves high or low gold without a cache clear");
            }
        }
        mixed.rules={beam,hideLarge};
        cache.Clear();
        Check(evaluateGold(noGoldPtr) && decided && decision.beam.enabled,
              "an unreached gold threshold cannot delay a terminal beam");
        auto unrelated=hideLarge;
        unrelated.conditions.stats.front().statId=Reader::StatIdNumSockets;
        mixed.rules={unrelated,beam};
        cache.Clear();
        Check(evaluateGold(noGoldPtr) && decided && decision.beam.enabled,
              "other readable stats stay usable when a gold amount is missing");

    }

    // 3d. Beam eligibility: rule data decides, label-only data does not; a stack whose stat list is not attached
    // yet is not a stack of one.
    {
        struct SyntheticStatEntry {
            std::uint64_t key;
            std::int32_t value;
            std::uint32_t pad;
        };
        constexpr std::uint32_t keyId = 4242U;
        const std::array<SyntheticStatEntry, 1> tenKeys{{
            {(static_cast<std::uint64_t>(Reader::StatIdQuantity) << 32U) | 0U, 10, 0},
        }};
        alignas(16) std::array<std::uint8_t, 0x100> statList{};
        const std::uint32_t ownerType = Reader::UnitTypeItem, listFlags = 0x80000000U;
        std::memcpy(statList.data() + 0x08U, &ownerType, 4);
        std::memcpy(statList.data() + 0x0CU, &keyId, 4);
        std::memcpy(statList.data() + 0x1CU, &listFlags, 4);
        const auto dataPtr = reinterpret_cast<std::uintptr_t>(tenKeys.data());
        const std::uint64_t one = 1U, none = 0U;
        std::memcpy(statList.data() + 0xA8U, &dataPtr, 8);
        std::memcpy(statList.data() + 0xB0U, &one, 8);
        std::memcpy(statList.data() + 0xB8U, &one, 8);
        alignas(16) std::array<std::uint8_t, 0x40> itemData{};
        alignas(16) std::array<std::uint8_t, 0x100> unit{};
        const Reader::UnitHeader hdr{.type = Reader::UnitTypeItem, .classId = 600U, .unitId = keyId,
                                     .mode = Reader::ItemModeOnGround,
                                     .itemData = reinterpret_cast<std::uintptr_t>(itemData.data())};
        std::memcpy(unit.data(), &hdr, sizeof(hdr));
        const auto listPtr = reinterpret_cast<std::uintptr_t>(statList.data());
        const std::uintptr_t noList{};
        const std::uint32_t keyCode = Tables::PackCode("key");
        static Cache::UnitEvaluationCache cache{};
        Reader::NativeReaders readers{};
        Schema::ItemFacts facts{};
        Schema::EvaluatedDecision decision{};
        bool decided{};
        auto evaluate = [&](const Schema::FilterRuleTable& t) {
            return readers.EvaluateUnit(unit.data(), keyCode, &t, cache, Reader::Purpose::StrictGround, facts,
                                        decision, &decided);
        };

        // A code-only beam rule decides without the quantity; an unreadable label quantity only retries the
        // cache entry, so the beam is eligible at once and recovers its label text next scan.
        Schema::FilterRule codeOnly{};
        codeOnly.usesConditions = true;
        codeOnly.conditions.codes = {keyCode};
        codeOnly.show = true;
        codeOnly.beam.enabled = true;
        codeOnly.beam.durationMs = 300;
        Schema::FilterRuleTable byCode{};
        byCode.generation = 21;
        byCode.beamRules = 1;
        byCode.rules = {codeOnly};
        cache.Clear();
        std::memcpy(unit.data() + 0x88U, &noList, 8);
        Check(evaluate(byCode) && decision.show && decision.beam.enabled && decided && !facts.quantityKnown,
              "a code-only beam is decided even when the label quantity is unreadable");
        Check(!cache.Lookup(keyId, 0, 600U, 21, GetTickCount64(), false, facts, decision),
              "the unreadable label quantity is read again next scan");
        std::memcpy(unit.data() + 0x88U, &listPtr, 8);
        Check(evaluate(byCode) && decided && facts.quantityKnown && facts.quantity == 10U &&
                  cache.Lookup(keyId, 0, 600U, 21, GetTickCount64(), false, facts, decision),
              "the label quantity recovers on the next scan and the entry is cached");

        // A quantity rule stays undecided until the stat list exists, then reads the real stack; with a list,
        // a missing stat is one item.
        Schema::FilterRule bigStack = codeOnly;
        bigStack.conditions.quantity.enabled = true;
        bigStack.conditions.quantity.hasMin = true;
        bigStack.conditions.quantity.min = 5U;
        Schema::FilterRuleTable byQuantity = byCode;
        byQuantity.generation = 22;
        byQuantity.usesQuantity = true;
        byQuantity.rules = {bigStack};
        cache.Clear();
        std::memcpy(unit.data() + 0x88U, &noList, 8);
        auto unrelated=bigStack;
        unrelated.conditions.codes={Tables::PackCode("gld")};
        byQuantity.rules={unrelated,codeOnly,bigStack};
        Check(evaluate(byQuantity) && decided && decision.beam.enabled,"unrelated and unreachable quantity rules do not defer a beam");
        cache.Clear();
        auto continuing=codeOnly;
        continuing.continueEvaluation=true;
        byQuantity.rules={continuing,bigStack};
        Check(evaluate(byQuantity) && !decided && decision.unresolved,"a reached quantity rule defers a continuing match");
        cache.Clear();
        byQuantity.rules={bigStack};
        (void)evaluate(byQuantity);
        Check(!decided && !facts.quantityKnown, "a stack without its stat list is not a known stack of one");
        std::memcpy(unit.data() + 0x88U, &listPtr, 8);
        Check(evaluate(byQuantity) && decided && decision.beam.enabled && facts.quantity == 10U,
              "the real stack decides the quantity rule on the next scan");
        cache.Clear();
        std::memcpy(statList.data() + 0xB0U, &none, 8);
        Check(!evaluate(byQuantity) && decided && facts.quantityKnown && facts.quantity == 1U,
              "with a stat list, a missing quantity is a single item");
    }

    // 4. Labels::IsKnownNativeBlackBackground & ResolveEffectiveFormatterRecord
    {
        Check(Labels::IsKnownNativeBlackBackground({0.0f, 0.0f, 0.0f, 0.68f}),
              "accepts 0.68 native black alpha");
        Check(Labels::IsKnownNativeBlackBackground({0.0f, 0.0f, 0.0f, 0.85f}),
              "accepts 0.85 player-configured black alpha");
        Check(!Labels::IsKnownNativeBlackBackground({0.0f, 0.0f, 0.0f, 0.0f}),
              "rejects 0.0 invisible alpha");
        Check(!Labels::IsKnownNativeBlackBackground({0.2f, 0.0f, 0.0f, 0.8f}),
              "rejects non-black tint");

        alignas(16) std::array<std::uint8_t, 0x100> dummyRecord{};
        void* rec = dummyRecord.data();
        void* dest = dummyRecord.data() + Labels::Rva::GroundTextOffset;
        bool paired = false;
        Check(Labels::ResolveEffectiveFormatterRecord(true, false, false, dest, rec, paired) ==
                  rec &&
              paired,
              "callsite 1 resolves paired record");
        Check(Labels::ResolveEffectiveFormatterRecord(false, true, false, dest, rec, paired) ==
                  rec &&
              paired,
              "callsite 2 resolves record from dest - 0x24");
        Check(Labels::ResolveEffectiveFormatterRecord(false, false, true, dest, nullptr, paired) ==
                  rec &&
              paired,
              "controller callsite resolves record from dest - 0x24 even when r8 is null");

        const std::uint32_t nonZeroDim[2]{120U, 24U};
        const std::uint32_t validId = 4242U;
        std::memcpy(dummyRecord.data() + 0x08U, nonZeroDim, sizeof(nonZeroDim));
        std::memcpy(dummyRecord.data() + Labels::Rva::GroundRecordIdOffset, &validId,
                    sizeof(validId));
        std::memcpy(dest, "Hidden Item", 12);
        Labels::ResetRejectedFormatterRecord(rec, dest, true);
        std::uint32_t afterW = 1, afterH = 1, afterId = 0;
        std::memcpy(&afterW, dummyRecord.data() + 0x08U, 4);
        std::memcpy(&afterH, dummyRecord.data() + 0x0CU, 4);
        std::memcpy(&afterId, dummyRecord.data() + Labels::Rva::GroundRecordIdOffset, 4);
        Check(*static_cast<const char*>(dest) == '\0' && afterW == 0U && afterH == 0U &&
                  afterId == 0xFFFFFFFFU,
              "ResetRejectedFormatterRecord clears dest and restores unallocated record header");

        static int borderRectCalls = 0;
        static std::array<std::array<std::int32_t, 4>, 4> capturedEdges{};
        borderRectCalls = 0;
        const std::int32_t labelBox[4]{100, 50, 80, 24};
        const std::array<float, 4> borderRgba{1.0f, 0.84f, 0.0f, 1.0f};
        Labels::DrawLabelBorder(
            labelBox, borderRgba,
            +[]() noexcept -> bool { return true; },
            +[](std::uint64_t pt) noexcept -> std::uint64_t { return pt; },
            +[](std::int32_t l, std::int32_t t, std::int32_t r, std::int32_t b,
                const float*, std::int32_t filled) noexcept {
                if (filled == 1 && borderRectCalls < 4) {
                    capturedEdges[static_cast<std::size_t>(borderRectCalls)] = {l, t, r, b};
                }
                ++borderRectCalls;
            });
        Check(borderRectCalls == 4 &&
                  capturedEdges[0] == std::array<std::int32_t, 4>{99, 49, 181, 51} &&
                  capturedEdges[1] == std::array<std::int32_t, 4>{99, 73, 181, 75} &&
                  capturedEdges[2] == std::array<std::int32_t, 4>{99, 51, 101, 73} &&
                  capturedEdges[3] == std::array<std::int32_t, 4>{179, 51, 181, 73},
              "DrawLabelBorder emits 4 non-overlapping 2px perimeter strips around label rect");
    }

    // 5. AudioAndPickup::IsKeyboardAltHeld
    {
        Check(!AudioAndPickup::IsKeyboardAltHeld(0, 0), "Alt not held when both 0");
        Check(!AudioAndPickup::IsKeyboardAltHeld(1, 1),
              "Alt low bit (transition history) ignored when key is currently up");
        Check(AudioAndPickup::IsKeyboardAltHeld(static_cast<short>(0x8000), 0),
              "Left Alt high bit detected");
        Check(AudioAndPickup::IsKeyboardAltHeld(0, static_cast<short>(0x8000)),
              "Right Alt high bit detected");
    }

    // 6. Minimap coordinate projection helpers
    {
        Minimap::Point client{};
        Check(Minimap::WorldSubtileToClient(100, 50, client) && client.x == 800 &&
                  client.y == 1200,
              "WorldSubtileToClient isometric transform");
        const Minimap::ClipRect clip{100, 100, 400, 300};
        Check(Minimap::Contains(clip, {250, 250}) && !Minimap::Contains(clip, {50, 250}),
              "Minimap ClipRect bounds check");
    }

    // 7. ShowItemsJoinSwapTracker & synthetic exeBase label placard state machine
    {
        static std::uint8_t s_states[2]{0U, 0U};
        static bool s_isController = false;
        static bool s_isLoading = false;
        static bool s_refusePanelOpen = false;
        static std::uint8_t* s_uiStateTable = nullptr;
        static std::array<std::uint8_t, 0x80> s_fakePanel{};
        static int s_setShowItemsCalls = 0;
        static int s_refreshShowItemsCalls = 0;

        constexpr std::size_t kReserveBytes = 48ULL * 1024ULL * 1024ULL;
        void* const baseMem = VirtualAlloc(nullptr, kReserveBytes, MEM_RESERVE, PAGE_NOACCESS);
        Check(baseMem != nullptr, "VirtualAlloc reserves synthetic exeBase region");
        if (baseMem) {
            const auto exeBase = reinterpret_cast<std::uintptr_t>(baseMem);
            const auto commitPage = [&](std::uintptr_t rva, DWORD prot) {
                const std::uintptr_t pageBase = (exeBase + rva) & ~static_cast<std::uintptr_t>(0xFFFU);
                Check(VirtualAlloc(reinterpret_cast<void*>(pageBase), 4096, MEM_COMMIT, prot) != nullptr,
                      "VirtualAlloc commits synthetic RVA page");
            };
            const auto writeAbsJump = [&](std::uintptr_t rva, const void* targetFn) {
                commitPage(rva, PAGE_EXECUTE_READWRITE);
                auto* const dst = reinterpret_cast<std::uint8_t*>(exeBase + rva);
                dst[0] = 0xFFU;
                dst[1] = 0x25U;
                dst[2] = 0x00U;
                dst[3] = 0x00U;
                dst[4] = 0x00U;
                dst[5] = 0x00U;
                std::memcpy(dst + 6, &targetFn, sizeof(targetFn));
            };

            commitPage(Labels::Rva::ShowItemsStatesPtr, PAGE_READWRITE);
            commitPage(Labels::Rva::NativeUiStateTable, PAGE_READWRITE);
            s_uiStateTable = reinterpret_cast<std::uint8_t*>(exeBase + Labels::Rva::NativeUiStateTable);

            auto* const statesPtrSlot =
                reinterpret_cast<std::uint8_t**>(exeBase + Labels::Rva::ShowItemsStatesPtr);
            auto* const statesCountSlot =
                reinterpret_cast<std::uintptr_t*>(exeBase + Labels::Rva::ShowItemsStatesCount);
            *statesPtrSlot = s_states;
            *statesCountSlot = 2U;

            const Labels::SetShowItemsStateFn fnSetState =
                +[](std::uint8_t idx, bool val) noexcept {
                    ++s_setShowItemsCalls;
                    if (idx < 2U) {
                        s_states[idx] = val ? 1U : 0U;
                    }
                };
            const Labels::RefreshShowItemsUiFn fnRefreshUi = +[]() noexcept {
                ++s_refreshShowItemsCalls;
                if (s_isController || s_isLoading) {
                    return;
                }
                if (s_states[0] != 0U) {
                    if (!s_refusePanelOpen) {
                        s_uiStateTable[Labels::Rva::NativeUiItemLabelPanelIndex] = 1U;
                        s_fakePanel[Labels::Rva::OffsetWidgetIsVisible] = 1U;
                    }
                } else {
                    s_uiStateTable[Labels::Rva::NativeUiItemLabelPanelIndex] = 0U;
                    s_fakePanel[Labels::Rva::OffsetWidgetIsVisible] = 0U;
                }
            };
            const Labels::IsControllerModeFn fnIsController = +[]() noexcept -> bool {
                return s_isController;
            };
            const Labels::IsLoadingScreenActiveFn fnIsLoading = +[]() noexcept -> bool {
                return s_isLoading;
            };
            const Labels::FindUiStatePanelFn fnFindPanel = +[](int idx) noexcept -> void* {
                if (idx == static_cast<int>(Labels::Rva::NativeUiItemLabelPanelIndex) &&
                    s_uiStateTable[Labels::Rva::NativeUiItemLabelPanelIndex] != 0U) {
                    return s_fakePanel.data();
                }
                return nullptr;
            };

            writeAbsJump(Labels::Rva::SetShowItemsState, reinterpret_cast<const void*>(fnSetState));
            writeAbsJump(Labels::Rva::RefreshShowItemsUi, reinterpret_cast<const void*>(fnRefreshUi));
            writeAbsJump(Labels::Rva::IsControllerMode, reinterpret_cast<const void*>(fnIsController));
            writeAbsJump(Labels::Rva::IsLoadingScreenActive, reinterpret_cast<const void*>(fnIsLoading));
            writeAbsJump(Labels::Rva::FindUiStatePanel, reinterpret_cast<const void*>(fnFindPanel));

            // 7a. Loading screen gate & normal join settle with native post-load state+panel reset
            Labels::ShowItemsJoinSwapTracker tracker{};
            s_states[0] = 0U;
            s_states[1] = 0U;
            s_isController = false;
            s_isLoading = true;
            s_refusePanelOpen = false;
            s_uiStateTable[Labels::Rva::NativeUiItemLabelPanelIndex] = 0U;
            s_fakePanel[Labels::Rva::OffsetWidgetIsVisible] = 0U;
            s_setShowItemsCalls = 0;
            s_refreshShowItemsCalls = 0;

            Check(tracker.StepOnUiThread(exeBase, true, true, true, 15000ULL, false) == 0U &&
                      s_refreshShowItemsCalls == 0 && tracker.pendingJoin.load(),
                  "StepOnUiThread waits while IsLoadingScreenActive is true without starting timer");

            s_isLoading = false;
            const std::uint8_t evJoin =
                tracker.StepOnUiThread(exeBase, true, true, true, 16000ULL, false);
            Check((evJoin & static_cast<std::uint8_t>(Labels::ShowItemsStepEvents::EnabledOnJoin)) != 0U &&
                      Labels::IsItemLabelDisplayActive(exeBase) && tracker.pendingJoin.load(),
                  "StepOnUiThread enables ShowItemsPanel once loading clears and enters settle window");

            // Simulate native post-join HUD initialization resetting BOTH ShowItemsState[0] = 0
            // and closing ShowItemsPanel at +80ms while Alt is NOT held (altKeyHeld = false)
            s_states[0] = 0U;
            s_uiStateTable[Labels::Rva::NativeUiItemLabelPanelIndex] = 0U;
            s_fakePanel[Labels::Rva::OffsetWidgetIsVisible] = 0U;
            const std::uint8_t evReopen =
                tracker.StepOnUiThread(exeBase, true, true, true, 16080ULL, false);
            Check(Labels::IsItemLabelDisplayActive(exeBase) &&
                      Labels::ReadFilteredLabelState(exeBase) == 1 &&
                      tracker.pendingJoin.load() &&
                      (evReopen & static_cast<std::uint8_t>(Labels::ShowItemsStepEvents::EnabledOnJoin)) == 0U,
                  "StepOnUiThread immediately recovers when native post-join init resets ShowItemsState[0] and panel");

            // Still settling at +900ms after recovery (16080 + 900 = 16980 < 16080 + 1000)
            (void)tracker.StepOnUiThread(exeBase, true, true, true, 16980ULL, false);
            Check(tracker.pendingJoin.load() && Labels::IsItemLabelDisplayActive(exeBase),
                  "StepOnUiThread keeps pendingJoin active until full 1000ms settle window after recovery");

            (void)tracker.StepOnUiThread(exeBase, true, true, true, 17080ULL, false);
            Check(!tracker.pendingJoin.load() && Labels::IsItemLabelDisplayActive(exeBase),
                  "StepOnUiThread clears pendingJoin after 1000ms continuous settle window completes");

            // 7b. Manual Alt key press during settle window is respected immediately
            tracker.ResetForGameJoin();
            s_states[0] = 0U;
            s_uiStateTable[Labels::Rva::NativeUiItemLabelPanelIndex] = 0U;
            s_fakePanel[Labels::Rva::OffsetWidgetIsVisible] = 0U;
            (void)tracker.StepOnUiThread(exeBase, true, true, true, 20000ULL, false);
            Check(Labels::IsItemLabelDisplayActive(exeBase) && tracker.pendingJoin.load(),
                  "Join enables labels at start of settle window");

            // Player manually presses Alt (altKeyHeld = true) to toggle labels off at +100ms
            s_states[0] = 0U;
            s_uiStateTable[Labels::Rva::NativeUiItemLabelPanelIndex] = 0U;
            s_fakePanel[Labels::Rva::OffsetWidgetIsVisible] = 0U;
            (void)tracker.StepOnUiThread(exeBase, true, true, true, 20100ULL, true);
            Check(!tracker.pendingJoin.load() && Labels::ReadFilteredLabelState(exeBase) == 0 &&
                      !Labels::IsItemLabelDisplayActive(exeBase),
                  "Manual Alt press during settle window immediately cancels pendingJoin without re-enabling");

            // Subsequent ticks with Alt released do not re-enable
            (void)tracker.StepOnUiThread(exeBase, true, true, true, 20400ULL, false);
            Check(!tracker.pendingJoin.load() && !Labels::IsItemLabelDisplayActive(exeBase),
                  "Cancelled pendingJoin remains cleared after Alt release");

            // 7c. Bounded retry spacing (250ms) and 10s deadline when panel refuses to open
            tracker.ResetForGameJoin();
            s_states[0] = 0U;
            s_uiStateTable[Labels::Rva::NativeUiItemLabelPanelIndex] = 0U;
            s_fakePanel[Labels::Rva::OffsetWidgetIsVisible] = 0U;
            s_refusePanelOpen = true;
            s_refreshShowItemsCalls = 0;

            std::uint8_t timeoutEvents = 0U;
            for (std::uint64_t t = 30000ULL; t <= 40000ULL; t += 50ULL) {
                timeoutEvents |= tracker.StepOnUiThread(exeBase, true, true, true, t);
            }
            // 40 attempts across 10,000ms (2 calls to RefreshShowItemsUi per attempt = 80 calls)
            Check((timeoutEvents & static_cast<std::uint8_t>(Labels::ShowItemsStepEvents::JoinTimedOut)) != 0U &&
                      !tracker.pendingJoin.load() && s_refreshShowItemsCalls == 80,
                  "Unbounded retry guard spaces attempts by 250ms and stops with JoinTimedOut at 10s");

            const int callsAfterTimeout = s_refreshShowItemsCalls;
            (void)tracker.StepOnUiThread(exeBase, true, true, true, 41000ULL);
            Check(s_refreshShowItemsCalls == callsAfterTimeout,
                  "No further EnableShowItemsPlacards attempts occur after 10s deadline expires");

            // 7d. Controller -> Keyboard+Mouse swap reopens ShowItemsPanel even when shouldAutoShow is false
            s_refusePanelOpen = false;
            s_isController = true;
            s_states[0] = 1U;
            s_uiStateTable[Labels::Rva::NativeUiItemLabelPanelIndex] = 0U;
            s_fakePanel[Labels::Rva::OffsetWidgetIsVisible] = 0U;
            tracker.ObserveControllerMode(exeBase, true);
            Check(!tracker.pendingControllerSwap.load(),
                  "Observing controller mode records controller state without queuing swap");

            // Switch to Keyboard+Mouse while ShowItemsState[0] == 1 and ShowItemsPanel is closed
            s_isController = false;
            tracker.ObserveControllerMode(exeBase, true);
            Check(tracker.pendingControllerSwap.load() && !tracker.pendingJoin.load(),
                  "Controller -> KBM transition arms pendingControllerSwap independently of pendingJoin");

            const std::uint8_t evSwap = tracker.StepOnUiThread(exeBase, true, true, false, 50000ULL);
            Check(!tracker.pendingControllerSwap.load() &&
                      Labels::IsItemLabelDisplayActive(exeBase) &&
                      (evSwap & static_cast<std::uint8_t>(Labels::ShowItemsStepEvents::EnabledOnJoin)) == 0U,
                  "Controller -> KBM swap reopens ShowItemsPanel even when shouldAutoShow is false and does not log join");

            (void)VirtualFree(baseMem, 0, MEM_RELEASE);
        }
    }

    // 8. Extended vs standard StatListEx flags & O(log N) binary search edge cases
    {
        struct SyntheticStatEntry {
            std::uint64_t key;
            std::int32_t value;
            std::uint32_t pad;
        };
        const auto makeKey = [](std::uint32_t statId, std::uint32_t layer) noexcept {
            return (static_cast<std::uint64_t>(statId) << 32U) | layer;
        };

        const std::array<SyntheticStatEntry, 6> primaryStats{{
            {makeKey(6U, 0U), 100, 0},
            {makeKey(14U, 0U), 777, 0},
            {makeKey(70U, 0U), 3, 0},
            {makeKey(107U, 0U), 1, 0},
            {makeKey(107U, 50U), 2, 0},
            {makeKey(107U, 112U), -5, 0},
        }};
        const std::array<SyntheticStatEntry, 7> extendedStats{{
            {makeKey(0U, 0U), 15, 0},
            {makeKey(14U, 0U), 9999, 0},
            {makeKey(39U, 0U), 45, 0},
            {makeKey(107U, 0U), 4, 0},
            {makeKey(107U, 50U), 7, 0},
            {makeKey(107U, 112U), 9, 0},
            {makeKey(194U, 0U), 6, 0},
        }};

        alignas(16) std::array<std::uint8_t, 0x100> statList{};
        alignas(16) std::array<std::uint8_t, 0x100> unit{};
        const std::uint32_t ownerType = Reader::UnitTypeItem;
        const std::uint32_t ownerId = 4242U;
        std::memcpy(statList.data() + 0x08U, &ownerType, 4);
        std::memcpy(statList.data() + 0x0CU, &ownerId, 4);

        const auto setVec = [&](std::size_t off, const SyntheticStatEntry* ptr, std::uint64_t count) {
            const auto addr = reinterpret_cast<std::uintptr_t>(ptr);
            std::memcpy(statList.data() + off, &addr, 8);
            std::memcpy(statList.data() + off + 8U, &count, 8);
            std::memcpy(statList.data() + off + 16U, &count, 8);
        };
        setVec(0x30U, primaryStats.data(), primaryStats.size());
        setVec(0xA8U, extendedStats.data(), extendedStats.size());
        const auto statListPtr = reinterpret_cast<std::uintptr_t>(statList.data());
        std::memcpy(unit.data() + 0x88U, &statListPtr, 8);

        // 8a. Extended flags with extra low/high bits read +0xA8 instead of +0x30
        for (const std::uint32_t extFlags :
             {0x80000001U, 0x80000040U, 0xC0000000U, 0xA0000000U}) {
            std::memcpy(statList.data() + 0x1CU, &extFlags, 4);
            std::int32_t val = -1;
            Check(Reader::ReadStatFromStatListEx(unit.data(), ownerId, 0U, 0U, val) && val == 15,
                  "extended StatListEx binary search finds first element");
            Check(Reader::ReadStatFromStatListEx(unit.data(), ownerId, 107U, 50U, val) && val == 7,
                  "extended StatListEx binary search finds middle multi-layer element");
            Check(Reader::ReadStatFromStatListEx(unit.data(), ownerId, 194U, 0U, val) && val == 6,
                  "extended StatListEx binary search finds last element");
            Check(Reader::ReadStatFromStatListEx(unit.data(), ownerId, 14U, 0U, val) && val == 9999,
                  "extended StatListEx reads +0xA8 rather than +0x30");
            Check(Reader::ReadStatFromStatListEx(unit.data(), ownerId, 107U, 25U, val) && val == 0,
                  "extended StatListEx returns 0 for missing middle layer");
            Check(Reader::ReadStatFromStatListEx(unit.data(), ownerId, 500U, 0U, val) && val == 0,
                  "extended StatListEx returns 0 for missing high key");
        }

        // 8b. Extended flag falls back to +0x30 when +0xA8 is empty
        {
            const std::uint32_t extFlags = 0x80000001U;
            std::memcpy(statList.data() + 0x1CU, &extFlags, 4);
            setVec(0xA8U, extendedStats.data(), 0U);
            std::int32_t val = 0;
            Check(Reader::ReadStatFromStatListEx(unit.data(), ownerId, 14U, 0U, val) && val == 777,
                  "extended StatListEx with empty +0xA8 falls back to +0x30");
            Check(Reader::ReadStatFromStatListEx(unit.data(), ownerId, 107U, 112U, val) &&
                      val == -5,
                  "primary StatListEx preserves negative int32 stat values");
            setVec(0xA8U, extendedStats.data(), extendedStats.size());
        }

        // 8c. Standard flags (bit 31 clear) read +0x30 instead of +0xA8
        for (const std::uint32_t stdFlags : {0x00000000U, 0x00000040U}) {
            std::memcpy(statList.data() + 0x1CU, &stdFlags, 4);
            std::int32_t val = -1;
            Check(Reader::ReadStatFromStatListEx(unit.data(), ownerId, 14U, 0U, val) && val == 777,
                  "standard StatListEx reads +0x30 rather than +0xA8");
            Check(Reader::ReadStatFromStatListEx(unit.data(), ownerId, 194U, 0U, val) && val == 0,
                  "standard StatListEx ignores entries present only in +0xA8");
            Check(Reader::ReadStatFromStatListEx(unit.data(), ownerId, 1U, 0U, val) && val == 0,
                  "standard StatListEx returns 0 for missing low key");
        }

        // 8d. Single-element and empty vector edge cases
        {
            const std::uint32_t stdFlags = 0x00000000U;
            std::memcpy(statList.data() + 0x1CU, &stdFlags, 4);
            setVec(0x30U, primaryStats.data(), 0U);
            std::int32_t val = 99;
            Check(Reader::ReadStatFromStatListEx(unit.data(), ownerId, 14U, 0U, val) && val == 0,
                  "empty StatListEx vector returns true with outValue == 0");

            const std::array<SyntheticStatEntry, 1> singleStat{{
                {makeKey(41U, 3U), 33, 0},
            }};
            setVec(0x30U, singleStat.data(), 1U);
            Check(Reader::ReadStatFromStatListEx(unit.data(), ownerId, 41U, 3U, val) && val == 33,
                  "single-element StatListEx binary search matches exact key");
            Check(Reader::ReadStatFromStatListEx(unit.data(), ownerId, 41U, 2U, val) && val == 0,
                  "single-element StatListEx binary search misses key before");
            Check(Reader::ReadStatFromStatListEx(unit.data(), ownerId, 41U, 4U, val) && val == 0,
                  "single-element StatListEx binary search misses key after");
        }

        // 8e. Boundary count == 512 (stack bulk copy), count == 600 (SEH binary fallback), count == 5000 (rejected)
        {
            const std::uint32_t extFlags = 0x80000001U;
            std::memcpy(statList.data() + 0x1CU, &extFlags, 4);
            std::vector<SyntheticStatEntry> largeStats(600U);
            for (std::uint32_t i = 0; i < 600U; ++i) {
                largeStats[i] = {makeKey(i * 2U, 1U), static_cast<std::int32_t>(i + 100U), 0};
            }
            setVec(0xA8U, largeStats.data(), 512U);
            std::int32_t val = -1;
            Check(Reader::ReadStatFromStatListEx(unit.data(), ownerId, 0U, 1U, val) && val == 100 &&
                      Reader::ReadStatFromStatListEx(unit.data(), ownerId, 1022U, 1U, val) &&
                      val == 611 &&
                      Reader::ReadStatFromStatListEx(unit.data(), ownerId, 1021U, 1U, val) &&
                      val == 0,
                  "512-entry stack-buffered StatListEx binary search hits first/last and misses absent");

            setVec(0xA8U, largeStats.data(), 600U);
            Check(Reader::ReadStatFromStatListEx(unit.data(), ownerId, 1198U, 1U, val) &&
                      val == 699 &&
                      Reader::ReadStatFromStatListEx(unit.data(), ownerId, 1024U, 1U, val) &&
                      val == 612 &&
                      Reader::ReadStatFromStatListEx(unit.data(), ownerId, 1199U, 1U, val) &&
                      val == 0,
                  "600-entry (> kMaxStackStats) StatListEx falls back to bounded SEH O(log N) binary search");

            setVec(0xA8U, largeStats.data(), 5000U);
            Check(!Reader::ReadStatFromStatListEx(unit.data(), ownerId, 0U, 1U, val),
                  "oversized (> kMaxStatListEntries) StatListEx rejects corrupt count");
        }
    }

    // 9. ClampOverlayColor NaN and [0.0f, 1.0f] channel clamping
    {
        const float qnan = std::numeric_limits<float>::quiet_NaN();
        const float pinf = std::numeric_limits<float>::infinity();
        const float ninf = -std::numeric_limits<float>::infinity();

        const auto clamped = Minimap::OverlayRender::ClampOverlayColor(
            D2RL::Overlay::Color{qnan, -0.25f, 1.75f, 0.5f});
        Check(clamped.red == 0.0f && clamped.green == 0.0f && clamped.blue == 1.0f &&
                  clamped.alpha == 0.5f && !std::isnan(clamped.red),
              "ClampOverlayColor clamps NaN, negative, and >1.0 channels to [0.0f, 1.0f]");

        const auto clampedInf = Minimap::OverlayRender::ClampOverlayColor(
            D2RL::Overlay::Color{ninf, pinf, -0.0f, 255.0f});
        Check(clampedInf.red == 0.0f && !std::signbit(clampedInf.red) &&
                  clampedInf.green == 1.0f && clampedInf.blue == 0.0f &&
                  !std::signbit(clampedInf.blue) && clampedInf.alpha == 1.0f,
              "ClampOverlayColor clamps infinities and normalizes -0.0f to +0.0f");

        static int s_drawCalls = 0;
        static D2RL::Overlay::Color s_lastColor{};
        s_drawCalls = 0;
        s_lastColor = {};
        D2RL::OverlayService mockOverlay{};
        mockOverlay.drawLine = +[](const D2RL::PluginContext*, const D2RL::Overlay::LineRequest* req) noexcept {
            ++s_drawCalls;
            s_lastColor = req->color;
            return D2RL::Overlay::Result::Success;
        };
        mockOverlay.drawFilledRectangle =
            +[](const D2RL::PluginContext*, const D2RL::Overlay::FilledRectangleRequest* req) noexcept {
            ++s_drawCalls;
            s_lastColor = req->color;
            return D2RL::Overlay::Result::Success;
        };
        mockOverlay.drawRectangle =
            +[](const D2RL::PluginContext*, const D2RL::Overlay::RectangleRequest* req) noexcept {
            ++s_drawCalls;
            s_lastColor = req->color;
            return D2RL::Overlay::Result::Success;
        };

        Minimap::ScreenMarker badMarker{
            .x = 200.0f,
            .y = 200.0f,
            .unitId = 1U,
            .shape = Schema::MinimapShape::Square,
            .borderColor = {qnan, -2.0f, 3.0f, 1.5f},
            .fillColor = {0.25f, 1.2f, -0.1f, 0.8f},
            .sizePx = 16.0f,
        };
        Minimap::OverlayRender::DrawMarker(nullptr, &mockOverlay, {}, badMarker);
        Check(s_drawCalls == 2 && s_lastColor.red == 0.0f && s_lastColor.green == 0.0f &&
                  s_lastColor.blue == 1.0f && s_lastColor.alpha == 1.0f,
              "DrawMarker clamps Square border/fill colors before OverlayService dispatch");

        Minimap::OverlayRender::DrawLine(
            nullptr, &mockOverlay, {}, 0.0f, 0.0f, 10.0f, 10.0f,
            D2RL::Overlay::Color{qnan, -5.0f, 5.0f, 2.0f}, 2.0f);
        Check(s_drawCalls == 3 && s_lastColor.red == 0.0f && s_lastColor.green == 0.0f &&
                  s_lastColor.blue == 1.0f && s_lastColor.alpha == 1.0f,
              "DrawLine clamps direct Overlay::Color inputs before OverlayService::drawLine");
    }

    // 10. Build admission ("3.3"/"3.4" boundary check) & Steam D2RCore 1.3.1-beta PE/code guard
    {
        Check(IsSupportedBuildVersion("3.3"), "admits '3.3'");
        Check(IsSupportedBuildVersion("3.3.93847"), "admits '3.3.93847'");
        Check(IsSupportedBuildVersion("3.3.94995"), "admits '3.3.94995'");
        Check(IsSupportedBuildVersion("3.4"), "admits '3.4'");
        Check(IsSupportedBuildVersion("3.4.95032"), "admits '3.4.95032'");
        Check(!IsSupportedBuildVersion(nullptr), "rejects nullptr buildVersion");
        Check(!IsSupportedBuildVersion(""), "rejects empty buildVersion");
        Check(!IsSupportedBuildVersion("3"), "rejects truncated '3'");
        Check(!IsSupportedBuildVersion("3."), "rejects '3.'");
        Check(!IsSupportedBuildVersion("3.30"), "rejects '3.30' boundary");
        Check(!IsSupportedBuildVersion("3.30.94995"), "rejects '3.30.94995' boundary");
        Check(!IsSupportedBuildVersion("3.40"), "rejects '3.40' boundary");
        Check(!IsSupportedBuildVersion("3.3-beta"), "rejects '3.3-beta' boundary");
        Check(!IsSupportedBuildVersion("3.2.92777"), "rejects older '3.2.92777'");
        Check(!IsSupportedBuildVersion("3.5.0"), "rejects newer '3.5.0'");

        void* const coreMem = VirtualAlloc(
            nullptr, D2RCore131Beta::SizeOfImage, MEM_RESERVE, PAGE_NOACCESS);
        Check(coreMem != nullptr, "VirtualAlloc reserves synthetic D2RCore image");
        if (coreMem) {
            const auto coreBase = reinterpret_cast<std::uintptr_t>(coreMem);
            const auto commitRvaPage = [&](std::uintptr_t rva) {
                const std::uintptr_t pageBase =
                    (coreBase + rva) & ~static_cast<std::uintptr_t>(0xFFFU);
                Check(VirtualAlloc(reinterpret_cast<void*>(pageBase), 4096U, MEM_COMMIT,
                                   PAGE_READWRITE) != nullptr,
                      "VirtualAlloc commits synthetic D2RCore page");
            };
            commitRvaPage(0U);
            commitRvaPage(D2RCore131Beta::CompilerManifestCheckRva);
            commitRvaPage(D2RCore131Beta::VersionBlockRva);

            auto* const dos = reinterpret_cast<IMAGE_DOS_HEADER*>(coreBase);
            dos->e_magic = IMAGE_DOS_SIGNATURE;
            dos->e_lfanew = 0x100L;
            auto* const nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(coreBase + 0x100U);
            nt->Signature = IMAGE_NT_SIGNATURE;
            nt->FileHeader.Machine = IMAGE_FILE_MACHINE_AMD64;
            nt->FileHeader.TimeDateStamp = D2RCore131Beta::TimeDateStamp;
            nt->OptionalHeader.Magic = IMAGE_NT_OPTIONAL_HDR64_MAGIC;
            nt->OptionalHeader.SizeOfImage = D2RCore131Beta::SizeOfImage;

            std::memcpy(reinterpret_cast<void*>(coreBase + D2RCore131Beta::CompilerManifestCheckRva),
                        D2RCore131Beta::CompilerManifestCheckBytes.data(),
                        D2RCore131Beta::CompilerManifestCheckBytes.size());

            const auto resetVersionBlock = [&](const char* verStr) {
                const auto block = coreBase + D2RCore131Beta::VersionBlockRva;
                std::memset(reinterpret_cast<void*>(block), 0, D2RCore131Beta::VersionBlockBytes);
                const std::uint64_t verLen = std::strlen(verStr);
                const std::uint64_t narrowCap = D2RCore131Beta::NarrowSsoCapacity;
                const std::uint64_t wideCap = D2RCore131Beta::WideSsoCapacity;
                std::memcpy(reinterpret_cast<void*>(block + D2RCore131Beta::NarrowVerBufOffset),
                            verStr, verLen + 1U);
                std::memcpy(reinterpret_cast<void*>(block + D2RCore131Beta::NarrowVerLenOffset),
                            &verLen, sizeof(verLen));
                std::memcpy(reinterpret_cast<void*>(block + D2RCore131Beta::NarrowVerCapOffset),
                            &narrowCap, sizeof(narrowCap));
                std::memcpy(reinterpret_cast<void*>(block + D2RCore131Beta::WideBuildCapOffset),
                            &wideCap, sizeof(wideCap));
                std::memcpy(reinterpret_cast<void*>(block + D2RCore131Beta::NarrowBuildCapOffset),
                            &narrowCap, sizeof(narrowCap));
            };

            // Wrong SizeOfImage refuses without writing .data
            resetVersionBlock("3.3.94995");
            nt->OptionalHeader.SizeOfImage = 0xB9D000U;
            Check(!TryApplySteamGameBuildHotfix(coreBase) &&
                      *reinterpret_cast<const std::uint64_t*>(
                          coreBase + D2RCore131Beta::VersionBlockRva +
                          D2RCore131Beta::NarrowBuildLenOffset) == 0ULL,
                  "Steam hotfix refuses mismatched SizeOfImage without modifying .data");
            nt->OptionalHeader.SizeOfImage = D2RCore131Beta::SizeOfImage;

            // Wrong TimeDateStamp refuses without writing .data
            nt->FileHeader.TimeDateStamp = 0x12345678U;
            Check(!TryApplySteamGameBuildHotfix(coreBase),
                  "Steam hotfix refuses mismatched TimeDateStamp");
            nt->FileHeader.TimeDateStamp = D2RCore131Beta::TimeDateStamp;

            // Wrong D2RCore+0x75270 byte witness refuses without writing .data
            auto* const witnessPtr = reinterpret_cast<std::uint8_t*>(
                coreBase + D2RCore131Beta::CompilerManifestCheckRva);
            witnessPtr[5] ^= 0xFFU;
            Check(!TryApplySteamGameBuildHotfix(coreBase),
                  "Steam hotfix refuses mismatched D2RCore+0x75270 code bytes");
            witnessPtr[5] = D2RCore131Beta::CompilerManifestCheckBytes[5];

            // Matching D2RCore 1.3.1-beta PE + code witness populates Steam 3.3.94995 gameBuild
            SteamHotfixResult report{};
            Check(TryApplySteamGameBuildHotfix(coreBase, &report) &&
                      std::strcmp(report.gameBuild.data(), "94995") == 0 &&
                      std::strcmp(reinterpret_cast<const char*>(
                                      coreBase + D2RCore131Beta::VersionBlockRva +
                                      D2RCore131Beta::NarrowBuildBufOffset),
                                  "94995") == 0 &&
                      std::wcscmp(reinterpret_cast<const wchar_t*>(
                                      coreBase + D2RCore131Beta::VersionBlockRva +
                                      D2RCore131Beta::WideBuildBufOffset),
                                  L"94995") == 0 &&
                      *reinterpret_cast<const std::uint64_t*>(
                          coreBase + D2RCore131Beta::VersionBlockRva +
                          D2RCore131Beta::NarrowBuildLenOffset) == 5ULL,
                  "Steam hotfix populates 3.3.94995 gameBuild when PE and +0x75270 witnesses match");

            // Already-populated gameBuild is left untouched
            Check(!TryApplySteamGameBuildHotfix(coreBase),
                  "Steam hotfix is idempotent when gameBuild is already populated");

            // Matching 3.4.95041 populates "95041"
            resetVersionBlock("3.4.95041");
            Check(TryApplySteamGameBuildHotfix(coreBase, &report) &&
                      std::strcmp(report.gameBuild.data(), "95041") == 0,
                  "Steam hotfix also populates 3.4.95041 gameBuild on matching D2RCore 1.3.1-beta");

            (void)VirtualFree(coreMem, 0, MEM_RELEASE);
        }
    }

    std::puts("loot-filter cache, StatListEx reader, label, pickup, minimap, and admission tests pass.");
    return 0;
}
