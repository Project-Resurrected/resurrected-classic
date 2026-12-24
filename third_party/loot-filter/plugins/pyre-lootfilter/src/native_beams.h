#pragma once
#include "pillars.h"

namespace LootFilter::NativeBeams {

// Logical ownership only. The serial distinguishes a pickup and redrop between effect updates,
// even if both native identifiers are reused. These are never game pointers or entity ids.
struct Owner {
    std::uint64_t session,serial;
    std::uint32_t id;
    std::uint64_t key;
    std::uint32_t classId{};
    bool operator==(const Owner&) const = default;
};

// The shader converts normalized sRGB. Explicit white and omitted color select
// the original graph tint, including when resetting an already colored instance.
struct Appearance {
    std::array<float,4> rgba;
    float width,height,fade;
    bool nativeColor;
    bool shaft{},fan{},tint{};
    std::array<float,4> glow{1,1,1,1};
    float glowFade{1};

    template<class Write>
    bool BindGlow(Write write) const noexcept {
        return write("GlowR",glow[0]) && write("GlowG",glow[1]) && write("GlowB",glow[2]) &&
               write("GlowTint",tint ? 1.f : 0.f) && write("Fade",glow[3]*glowFade);
    }
    bool operator==(const Appearance&) const = default;

    template<class Write>
    bool Bind(Write write) const noexcept {
        const bool silver=nativeColor || (rgba[0]==1.f && rgba[1]==1.f && rgba[2]==1.f);
        return write("BeamR",silver ? .9296403527259827f : rgba[0]) &&
               write("BeamG",silver ? .902050793170929f : rgba[1]) &&
               write("BeamB",silver ? 1.f : rgba[2]) &&
               write("BeamAlpha",rgba[3]) &&
               write("BeamWidth",3.f*width/Schema::LightBeam::ReferenceWidth) &&
               write("BeamHeight",height/Schema::LightBeam::ReferenceHeight) &&
               write("Fade",fade);
    }
};

// Serialized by the caller. The game publishes values, never renderer handles. A verified
// effect-thread adapter consumes changes via Sync and drains its instances via StopAll.
class Owners {
    struct Item {
        Owner owner{};
        Schema::LightBeam style{};
        Schema::LightGlow glow{};
        std::uint64_t start{},glowStart{},seen{};
        std::uint32_t classId{},mode{};
        bool eligibleOnce{},started{},glowStarted{},flash{},hasKey{};
    };
    struct Bound {Owner owner; Appearance appearance;};
    std::unordered_map<std::uint32_t,Item> items_;
    std::unordered_map<std::uint32_t,Bound> bound_;
    std::uint64_t session_{1},serial_{},scan_{},generation_{},tick_{};

public:
    std::uint64_t Session() const noexcept {return session_;}
    void Invalidate() noexcept {generation_=0;}
    void SceneEnded() noexcept {
        Invalidate();
        bound_.clear(); // Native registry teardown removes every component.
    }
    void Reset() noexcept {
        Invalidate();
        items_.clear();
        ++session_;
        tick_=0;
    }

    // Absence in a complete scan means removal. Failed reads suppress effects while retaining
    // the original start and flash history until a complete scan resolves ownership.
    bool Publish(const Pillars::GroundItems& scan,std::uint64_t session,std::uint64_t currentGeneration,
                 bool enabled) noexcept {
        if (session!=session_ || !scan.generation || scan.generation!=currentGeneration || scan.tick<tick_)
            return false;
        Invalidate();
        try {
            ++scan_;
            for (const auto& row:scan.rows) {
                auto& item=items_[row.id];
                if (!item.owner.serial || row.classId!=item.classId || (row.key && item.owner.key && row.key!=item.owner.key)) {
                    // Landing can replace the scene key without removing the drop.
                    // Rebind the new model while keeping the first attachment deadline.
                    const bool landing=item.owner.serial && row.classId==item.classId &&
                        item.mode==Reader::ItemModeDropping && row.mode==Reader::ItemModeOnGround;
                    if (!landing) item={};
                    item.classId=row.classId;
                    item.owner={session_,++serial_,row.id,row.key,row.classId};
                }
                // A missing key cannot select a model. Keep the clock while it is unavailable.
                item.hasKey=row.key!=0 && Reader::AllowsMode(row.mode,Reader::Purpose::VerifiedLabel);
                if (row.key) {
                    item.owner.key=row.key;
                    item.mode=row.mode;
                }
                item.seen=scan_;
                item.style=row.style;
                item.glow=row.glow;
                if (row.style.enabled && !item.eligibleOnce) {
                    item.eligibleOnce=true;
                    item.flash=enabled && row.style.color[3]>0;
                }
                if (!enabled || !row.style.enabled) item.flash=false;
            }
            for (auto it=items_.begin();it!=items_.end();)
                it=it->second.seen==scan_ ? std::next(it) : items_.erase(it);
        } catch (...) {return false;}
        generation_=scan.generation;
        tick_=scan.tick;
        return true;
    }

    bool AwaitingLandingKey(std::uint32_t id,std::uint32_t classId) const noexcept {
        const auto i=items_.find(id);
        return i!=items_.end() && i->second.classId==classId && !i->second.hasKey &&
            i->second.mode==Reader::ItemModeDropping;
    }

    std::uint64_t Serial(std::uint32_t id,std::uint32_t classId,std::uint64_t key) const noexcept {
        const auto i=items_.find(id);
        if (i==items_.end() || i->second.classId!=classId || (i->second.owner.key && i->second.owner.key!=key)) return 0;
        return i->second.owner.serial;
    }

    // This contract is local to the plugin, not a native ABI. Set atomically creates or
    // updates the persistent pair. Only the persistent pair is retained.
    template<class Sink>
    void StopAll(Sink& sink) noexcept {
        for (const auto& entry:bound_) sink.Stop(entry.second.owner);
        bound_.clear();
    }

    template<class Sink>
    void Sync(Sink& sink,std::uint64_t now,std::uint64_t generation,bool enabled,bool admitted,
              bool beams=true,bool glows=true) noexcept {
        if (!enabled || !beams) for (auto& entry:items_) entry.second.flash=false;
        if (!enabled || !admitted || !generation_ || generation!=generation_ || now<tick_ ||
            now-tick_>150) {
            StopAll(sink);
            return;
        }
        auto fade=[now](bool started,std::uint64_t start,unsigned duration) {
            if (!started || !duration) return 1.f;
            if (now<start || now-start>=duration) return 0.f;
            return 1.f-static_cast<float>(now-start)/static_cast<float>(duration);
        };
        auto appearance=[&](const Item& item) {
            const auto& style=item.style;
            const auto& glow=item.glow;
            Appearance look{style.color,style.width,style.height,fade(item.started,item.start,style.durationMs),
                            style.nativeColor};
            const bool eligible=item.hasKey && style.enabled && style.color[3]>0 && look.fade>0;
            look.shaft=beams && eligible;
            if (glow.specified) {
                look.glow=glow.color;
                look.tint=glow.tint;
                look.glowFade=fade(item.glowStarted,item.glowStart,glow.durationMs);
                look.fan=glows && item.hasKey && glow.enabled && glow.color[3]>0 && look.glowFade>0;
            } else {
                look.fan=glows && eligible;
                look.glow[3]=style.color[3];
                look.glowFade=look.fade;
            }
            return look;
        };
        // Release old owners before binding any replacement.
        for (auto it=bound_.begin();it!=bound_.end();) {
            const auto found=items_.find(it->first);
            if (found!=items_.end() && found->second.owner==it->second.owner) {
                ++it;
                continue;
            }
            sink.Stop(it->second.owner);
            it=bound_.erase(it);
        }
        for (auto& [id,item]:items_) {
            const auto look=appearance(item);
            if (!look.shaft && !look.fan) {
                if (bound_.erase(id)) sink.Stop(item.owner);
                continue;
            }
            try {
                auto [it,created]=bound_.try_emplace(id,Bound{item.owner,look});
                // A reload can introduce a deadline without changing the pixels.
                const bool reuse=!created && it->second.appearance==look && sink.Alive(item.owner);
                if (!reuse && !sink.Set(item.owner,look)) {
                    if (!created) sink.Stop(item.owner);
                    bound_.erase(it);
                    continue;
                }
                // Legacy warmth shares the shaft clock, including when only glows
                // are globally enabled. An explicit glow owns its own deadline.
                if (!item.started && (look.shaft || (!item.glow.specified && look.fan))) {
                    item.started=true;
                    item.start=now;
                }
                if (!item.glowStarted && item.glow.specified && look.fan) {
                    item.glowStarted=true;
                    item.glowStart=now;
                }
                it->second.appearance=look;
            } catch (...) {continue;}
            if (look.shaft && item.flash) {
                item.flash=false;
                sink.Flash(item.owner,look);
            }
        }
    }
};
}
