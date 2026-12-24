#pragma once
#include "scene_parents.h"
#include <new>
#include <cstring>

namespace LootFilter::NativeBeams {
struct StopCommand {
    std::byte reserved[0x18]{};
    Entity entity{};
    std::uint8_t immediate{1};
};
static_assert(offsetof(StopCommand,entity)==0x18 && offsetof(StopCommand,immediate)==0x1c);

// No SDK service controls scene particle children. These targets are resolved together
// from verified callers. Resolution alone never authorizes a call.
struct ParticleApi {
    using Create=Entity(__fastcall*)(void*,const char*,const float*,Entity,const char*,std::uint8_t);
    using Component=void*(__fastcall*)(void*,Entity);
    using SetFloat=bool(__fastcall*)(void*,const void*,float);
    using Destroy=void(__fastcall*)(const StopCommand*);
    using TransformType=std::uint32_t(__fastcall*)();
    using Allocator=void*(__fastcall*)();
    Create create{};
    Component component{};
    SetFloat setFloat{};
    Destroy destroy{};
    Allocator allocator{};
    TransformType transformType{};
    bool Ready() const noexcept {return create && component && setFloat && destroy && allocator && transformType;}
};

// The engine stores the characters inline after the refcount and two size fields.
// A queued setter retains its own reference until startup or cancellation.
struct NameAllocator {
    using Allocate=void*(__fastcall*)(void*,std::size_t,std::size_t);
    using Free=void(__fastcall*)(void*,void*);
    void* allocator{};
    Allocate allocate{};
    Free freeBlock{};
    struct Header {LONG refs; std::uint32_t pad; std::size_t length,capacity;};
    static_assert(sizeof(Header)==0x18 && offsetof(Header,length)==8 && offsetof(Header,capacity)==16);
    bool Ready() const noexcept {return allocator && allocate && freeBlock;}
    bool Set(ParticleApi::SetFloat setter,void* wrapper,const char* name,float value) const noexcept {
        if (!Ready() || !setter || !wrapper || !name || !*name) return false;
        const auto size=std::strlen(name);
        void* storage=allocate(allocator,sizeof(Header)+size+1,16);
        if (!storage) return false;
        auto* block=::new(storage) Header{1,0,size,size};
        std::memcpy(static_cast<void*>(block+1),name,size+1);
        const bool applied=setter(wrapper,&block,value);
        // A deferred write retains this unique name under the job fence. A rejection
        // leaves only our reference. Never cache the latter as an accepted control.
        const auto remaining=InterlockedDecrement(&block->refs);
        if (!remaining) freeBlock(allocator,block);
        return applied || remaining>0;
    }
};

inline constexpr char ShaftPath[]="data/hd/vfx/particles/pd2r_private/beam.particles";
inline constexpr char FanPath[]="data/hd/vfx/particles/pd2r_private/aura_fanatic_fade.particles";
inline constexpr char FlashPath[]="data/hd/vfx/particles/overlays/common/valkyriestart/valkriestart_overlay.particles";

// Borrowed for one authorized mutation pass only. The scene adapter has to prove the
// current registry, mutation permission, and checked graph declarations.
// parent resolves the full entity generation from the current scene, never a unit pointer.
struct ScenePass {
    std::uint64_t epoch{};
    void* renderer{};
    void* registry{};
    Parents* parents{};
    bool authorized{},graphsVerified{};
    bool Ready() const noexcept {
        return authorized && graphsVerified && epoch && renderer && registry && parents;
    }
};

// Only generation-bearing integer ids survive the pass. Never cache a VfxComponent,
// wrapper or registry address. Scene teardown owns destruction across an epoch change.
struct Children {
    Owner owner{};
    Entity parent{NullEntity},shaft{NullEntity},fan{NullEntity};
    Appearance look{};
};
struct ChildStore {
    const RegistryIdentity registry;
    explicit ChildStore(RegistryIdentity identity) noexcept : registry(identity) {}
    std::uint64_t epoch{};
    bool identityFailure{};
    std::unordered_map<std::uint32_t,Children> rows;
    void Enter(std::uint64_t current) noexcept {
        if (epoch!=current) {rows.clear();identityFailure=false;epoch=current;}
    }
};

// Mirror the transform pool's sparse lookup without invoking its asserting getter.
// The sparse page maps to an index shared by the packed entity and transform vectors.
inline bool Attached(void* registry,std::uint32_t type,Entity id,Entity parent) noexcept {
    const auto read=[](std::uintptr_t base,std::size_t offset,auto& out) {
        return base && offset<=UINTPTR_MAX-base &&
            Reader::CopyReadable(reinterpret_cast<void*>(base+offset),&out,sizeof(out));
    };
    std::uintptr_t pools[2]{},pool{},vectors[8]{},page{};
    if (!read(reinterpret_cast<std::uintptr_t>(registry),0,pools) || pools[1]<pools[0] ||
        type>=(pools[1]-pools[0])/0x28 || !read(pools[0],std::size_t(type)*0x28+0x20,pool) ||
        !read(pool,8,vectors)) return false;
    auto contains=[&](unsigned i,std::size_t stride,std::size_t index) {
        return vectors[i] && vectors[i+1]>=vectors[i] && index<(vectors[i+1]-vectors[i])/stride;
    };
    const auto group=(id&NullEntity)>>8;
    Entity slot{},packed{},actual{};
    return contains(0,8,group) && read(vectors[0],group*8,page) && read(page,(id&255)*4,slot) &&
        slot<NullEntity && contains(3,4,slot) && contains(6,0xd0,slot) &&
        read(vectors[3],slot*4,packed) && packed==id &&
        read(vectors[6],slot*0xd0+0xc0,actual) && actual==parent;
}

class ParticleSink {
    const ParticleApi& api;
    const ScenePass& pass;
    ChildStore& store;
    const NameAllocator& names;

    bool Current() const noexcept {return pass.authorized && pass.epoch && pass.epoch==store.epoch && store.registry.Owns(pass.registry);}
    bool Valid(Entity id) const noexcept {return Current() && NativeBeams::Valid(pass.registry,id);}
    // Component -> wrapper -> retained particle resource -> borrowed asset name.
    // Verify the exact resource and lifetime mode again before every update or stop.
    void* Wrapper(Entity id,Entity parent,const char* expected) const noexcept {
        if (!Valid(id) || !Valid(parent) || !Attached(pass.registry,api.transformType(),id,parent)) return nullptr;
        return Resource(id,expected,expected==FlashPath ? 2u : 0u);
    }
    void* Resource(Entity id,const char* expected,unsigned lifetime,void** verified=nullptr) const noexcept {
        if (!Valid(id)) return nullptr;
        void* wrapper{};
        const auto component=api.component(pass.registry,id);
        const std::byte* resource{};
        const char* path{};
        std::size_t length{};
        std::uint32_t mode{};
        if (!component || !Reader::CopyReadable(component,&wrapper,sizeof(wrapper)) || !wrapper ||
            !Reader::CopyReadable(static_cast<const std::byte*>(component)+0x20,&mode,sizeof(mode)) ||
            mode!=lifetime ||
            !Reader::CopyReadable(static_cast<const std::byte*>(wrapper)+8,&resource,sizeof(resource)) || !resource ||
            !Reader::CopyReadable(resource+8,&path,sizeof(path)) || !path ||
            !Reader::CopyReadable(resource+0x10,&length,sizeof(length))) return nullptr;
        char actual[128]{};
        const auto len=std::strlen(expected);
        if (len!=length || len>=sizeof(actual) || !Reader::CopyReadable(path,actual,len+1) || actual[len]) return nullptr;
        for (std::size_t i=0;i<len;++i) {
            char ch=actual[i];
            if (ch=='\\') ch='/';
            if (ch>='A' && ch<='Z') ch=static_cast<char>(ch-'A'+'a');
            if (ch!=expected[i]) return nullptr;
        }
        if (verified) *verified=component;
        return wrapper;
    }
    void Destroy(Entity child) const noexcept {
        StopCommand command{};
        command.entity=child;
        api.destroy(&command);
    }
    Entity Spawn(const char* path,Entity parent,bool once) const noexcept {
        alignas(16) static constexpr float identity[16]{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
        if (!Valid(parent)) return NullEntity;
        const auto child=api.create(pass.renderer,path,identity,parent,nullptr,once ? 1 : 0);
        if (child==parent || !Valid(child)) return NullEntity;
        if (once) return Wrapper(child,parent,path) ? child : NullEntity;

        // The engine transfers active mode-1 wrappers to unrelated mode-2
        // entities during destruction. Mode zero keeps the effect attached
        // for its lifetime and releases it directly when the entity dies.
        // Change only the freshly created standalone private component here,
        // under the verified owner fence, before spawning any sibling.
        if (Valid(parent) && Attached(pass.registry,api.transformType(),child,parent)) {
            void* component{};
            const auto* wrapper=static_cast<const std::byte*>(Resource(child,path,1,&component));
            std::uint8_t linked{};
            constexpr std::uint32_t owned=0;
            if (wrapper && Reader::CopyReadable(wrapper+0x28,&linked,sizeof(linked)) && !linked &&
                Reader::WriteWritable(static_cast<std::byte*>(component)+0x20,&owned,sizeof(owned)) &&
                Wrapper(child,parent,path)==wrapper) return child;

            // Roll back only a proven creation. Recheck identity and link in case
            // validation failed after the write. Never search for a replacement.
            if (wrapper && Valid(parent) && Attached(pass.registry,api.transformType(),child,parent) &&
                (Resource(child,path,1)==wrapper || Resource(child,path,0)==wrapper))
                Destroy(child);
        }
        store.identityFailure=true;
        return NullEntity;
    }
    void Release(Entity child,Entity parent,const char* path) const noexcept {
        // A complete pickup scan may arrive after the parent is gone. A child
        // still linked to its original generation or detached is ours. A child
        // with a different parent, a reused id or a different resource is not.
        if (child==parent || !Valid(child) || !Resource(child,path,0)) return;
        const auto type=api.transformType();
        if (Attached(pass.registry,type,child,parent) || Attached(pass.registry,type,child,NullEntity))
            Destroy(child);
    }
    bool Write(Entity id,Entity parent,const char* path,const char* name,float value) const noexcept {
        return names.Set(api.setFloat,Wrapper(id,parent,path),name,value);
    }
public:
    ParticleSink(const ParticleApi& functions,const ScenePass& frame,ChildStore& children,
                 const NameAllocator& allocator) noexcept
        :api(functions),pass(frame),store(children),names(allocator) {}
    bool Alive(Owner owner) const noexcept {
        if (!Current() || !pass.parents) return false;
        const auto i=store.rows.find(owner.id);
        if (i==store.rows.end() || i->second.owner!=owner) return false;
        const auto& c=i->second;
        return c.parent==pass.parents->Find(pass.registry,owner) && Valid(c.parent) &&
            (!c.look.shaft || Wrapper(c.shaft,c.parent,ShaftPath)) &&
            (!c.look.fan || Wrapper(c.fan,c.parent,FanPath));
    }
    void Stop(Owner owner) noexcept {
        if (!Current()) return;
        auto i=store.rows.find(owner.id);
        if (i==store.rows.end() || i->second.owner!=owner) return;
        const auto c=i->second;
        store.rows.erase(i);
        Release(c.fan,c.parent,FanPath);
        Release(c.shaft,c.parent,ShaftPath);
    }
    bool Set(Owner owner,const Appearance& look) noexcept {
        if (store.identityFailure || !Current() || !pass.Ready() || !api.Ready() || !names.Ready()) return false;
        const bool fresh=!Alive(owner);
        if (fresh) {
            Stop(owner);
            const auto parent=pass.parents->Find(pass.registry,owner);
            if (!Valid(parent) || store.rows.contains(owner.id)) return false;
            try {store.rows.emplace(owner.id,Children{owner,parent});}
            catch (...) {return false;}
        }
        auto& c=store.rows.at(owner.id);
        // Change only the requested child. The other emitter keeps its native
        // animation phase and handle through a toggle, expiration or rule edit.
        auto bind=[&](Entity& id,const char* path,bool active,auto controls) {
            if (!active) {
                Release(id,c.parent,path);
                id=NullEntity;
                return true;
            }
            const bool create=id==NullEntity;
            if (create) {
                id=Spawn(path,c.parent,false);
                if (id==NullEntity) return false;
            }
            std::array<float,7> previous{};
            unsigned i=0;
            controls(c.look,[&](const char*,float v){previous[i++]=v;return true;});
            i=0;
            return controls(look,[&](const char* name,float value){
                const bool changed=previous[i++]!=value;
                return (!create && !changed) || Write(id,c.parent,path,name,value);
            });
        };
        if (!bind(c.shaft,ShaftPath,look.shaft,
                  [](const Appearance& a,auto write){return a.Bind(write);}) ||
            !bind(c.fan,FanPath,look.fan,
                  [](const Appearance& a,auto write){return a.BindGlow(write);})) {
            Stop(owner);
            return false;
        }
        c.look=look;
        return true;
    }
    void Flash(Owner owner,const Appearance& look) noexcept {
        if (!look.shaft || !Alive(owner)) return;
        auto& c=store.rows.at(owner.id);
        // Stock flashes are shared. Only initialize the synchronous creation
        // result. The engine owns natural completion, including after a toggle.
        const auto flash=Spawn(FlashPath,c.parent,true);
        if (flash!=NullEntity) (void)Write(flash,c.parent,FlashPath,"Fade",look.rgba[3]*look.fade);
    }
};
}
