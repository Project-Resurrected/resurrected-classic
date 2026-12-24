#pragma once
#include "native_beams.h"

namespace LootFilter::NativeBeams {
using Entity=std::uint32_t;
constexpr Entity NullEntity=0xfffff;
// The restricted transform view is embedded in the process registry. Validate
// both its location and back-reference. Retain only a verifier, never a view.
struct RegistryIdentity {
    bool (*matches)(const void*) noexcept{};
    bool Owns(const void* owner) const noexcept {return owner && matches && matches(owner);}
    bool OwnsView(const void* view) const noexcept {
        const void* owner{};
        return Reader::CopyReadable(view,&owner,sizeof(owner)) && Owns(owner) &&
            reinterpret_cast<std::uintptr_t>(view)==reinterpret_cast<std::uintptr_t>(owner)+0x70;
    }
};
inline bool Valid(void* registry,Entity id) noexcept {
    const auto index=id&NullEntity;
    if (!registry || index==NullEntity) return false;
    std::uintptr_t range[2]{};
    if (!Reader::CopyReadable(static_cast<const std::byte*>(registry)+0x30,range,sizeof(range)) ||
        !range[0] || range[1]<range[0] || index>=(range[1]-range[0])/sizeof(Entity)) return false;
    Entity current{};
    return Reader::CopyReadable(reinterpret_cast<const void*>(range[0]+index*sizeof(Entity)),
                                &current,sizeof(current)) && current==id;
}

// The native transform caller holds a strong pair. Copy only values from it.
// A model may be transformed once, before the first game scan or while hidden.
class Parents {
    const RegistryIdentity registry_;
    struct Observation {
        Entity root{},entity{};
        std::uint32_t id{},classId{};
        std::uint64_t pass{},serial{},order{};
    };
    std::unordered_map<std::uint64_t,Observation> observed_;
    std::mutex lock_;
    std::uint64_t pass_{1},order_{};
    std::atomic<std::uint64_t> revision_{1};
public:
    explicit Parents(RegistryIdentity identity) noexcept : registry_(identity) {}
    std::uint64_t Revision() const noexcept {return revision_.load(std::memory_order_acquire);}
    void Observe(const void* view,std::uint64_t revision,std::uint64_t key,std::uint32_t id,std::uint32_t classId,Entity root,Entity entity) noexcept {
        if (!registry_.OwnsView(view) || !key || (root&NullEntity)==NullEntity || (entity&NullEntity)==NullEntity) return;
        std::lock_guard guard(lock_);
        if (revision!=Revision()) return;
        try {
            auto& row=observed_[key];
            if (row.pass!=pass_) row={root,entity,id,classId,pass_,0,++order_};
            else if (row.entity!=entity || row.root!=root || row.id!=id || row.classId!=classId)
                row.entity=NullEntity;
        } catch (...) {observed_.clear();}
    }
    std::uint64_t BeforeScan() noexcept {
        std::lock_guard guard(lock_);
        return order_;
    }
    void Reconcile(const Owners& owners,std::uint64_t before) noexcept {
        std::lock_guard guard(lock_);
        for (auto it=observed_.begin();it!=observed_.end();) {
            auto& row=it->second;
            // A new model can transform once while the landing scan still
            // has no key. Hold it unbound until the next keyed decision.
            if (!row.serial && owners.AwaitingLandingKey(row.id,row.classId)) {
                ++it;
                continue;
            }
            const auto serial=owners.Serial(row.id,row.classId,it->first);
            if (row.order<=before && (!serial || (row.serial && row.serial!=serial)))
                it=observed_.erase(it);
            else {
                if (row.order<=before) row.serial=serial;
                ++it;
            }
        }
    }
    Entity Find(void* registry,Owner owner) noexcept {
        if (!registry_.Owns(registry)) return NullEntity;
        std::lock_guard guard(lock_);
        auto it=observed_.find(owner.key);
        if (it==observed_.end()) return NullEntity;
        auto& row=it->second;
        if (row.id!=owner.id || row.classId!=owner.classId || !owner.serial ||
            (row.serial && row.serial!=owner.serial) || row.entity==NullEntity) return NullEntity;
        if (!Valid(registry,row.root) || !Valid(registry,row.entity)) {
            observed_.erase(it);
            return NullEntity;
        }
        row.serial=owner.serial;
        return row.entity;
    }
    void Advance() noexcept {
        std::lock_guard guard(lock_);
        ++pass_;
    }
    void Reset() noexcept {
        std::lock_guard guard(lock_);
        revision_.fetch_add(1,std::memory_order_release);
        observed_.clear();
        ++pass_;
    }
};
}
