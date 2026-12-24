#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace LootFilter::Pillars {
namespace O=D2RL::Overlay;

struct Anchor {
    // Native path: the game's projection of the item as a fraction of the camera viewport, and that viewport's
    // aspect ratio. Panel shifts are already part of the camera.
    float u{}, v{}, aspect{};
    // start drives the duration fade and survives scans that miss the item; scan is the published scan that
    // placed it, and only anchors of the latest published scan are drawn.
    std::uint64_t start{}, last{}, generation{}, scan{};
    Schema::LightBeam style{};
};

// Label paint may have sampled a later tick than the overlay callback.
constexpr std::uint64_t Elapsed(std::uint64_t now,std::uint64_t then) noexcept {
    return now>then ? now-then : 0;
}

// Ground labels painted within this window still count as on screen.
constexpr std::uint64_t CoverMs=60;
// Every label and HUD hole a stroke overlaps is honoured. A stroke that would need more pieces than this is
// not drawn at all, so a label is never painted over.
constexpr unsigned MaxCovers=96;
// Parameter ranges of segment a->b that lie inside view (shrunk by pad) and outside every hole (grown by pad).
// Lines are clipped here, not with pushClip, so they can never escape a panel edge or cross a label.
// Returns cap+1 when the ranges do not fit.
struct Span {float t0{},t1{};};
inline unsigned Visible(O::Point a,O::Point b,O::Rect view,const O::Rect* holes,unsigned n,float pad,
                        Span* out,unsigned cap,float verticalPad=-1.f) noexcept {
    auto inside=[&](const O::Rect& r,float grow,float& t0,float& t1){
        const float gy=verticalPad<0 ? grow : std::copysign(verticalPad,grow);
        t0=0;t1=1;
        const float d[2]{b.x-a.x,b.y-a.y},p[2]{a.x,a.y};
        const float lo[2]{r.left-grow,r.top-gy},hi[2]{r.right+grow,r.bottom+gy};
        for (int i=0;i<2;++i) {
            // Sorting entry/exit times is valid only for a nonempty inset.
            if (!(lo[i]<hi[i])) return false;
            if (std::abs(d[i])<1e-6f) {if (p[i]<lo[i] || p[i]>hi[i]) return false; continue;}
            float u=(lo[i]-p[i])/d[i],v=(hi[i]-p[i])/d[i];
            if (u>v) std::swap(u,v);
            t0=std::max(t0,u);t1=std::min(t1,v);
            if (t0>=t1) return false;
        }
        return true;
    };
    float t0{},t1{};
    if (!inside(view,-pad,t0,t1)) return 0;
    unsigned m=0;
    if (cap) out[m++]={t0,t1};
    for (unsigned i=0;i<n;++i) {
        if (!inside(holes[i],pad,t0,t1)) continue;
        for (unsigned j=0;j<m;) {
            const auto s=out[j];
            if (t1<=s.t0 || t0>=s.t1) {++j;continue;}
            if (t0>s.t0 && t1<s.t1) {
                if (m>=cap) return cap+1;
                out[j]={s.t0,t0};
                out[m++]={t1,s.t1};
                ++j;
            } else if (t0>s.t0) {out[j].t1=t0;++j;}
            else if (t1<s.t1) {out[j].t0=t1;++j;}
            else out[j]=out[--m];
        }
    }
    return m;
}

// Unique wildcard match (-1 is any byte) in [p, p+n); null when absent or found more than once.
inline const unsigned char* FindUnique(const unsigned char* p,std::size_t n,const std::int16_t* pattern,
                                       std::size_t m,const unsigned char* found=nullptr,bool* twice=nullptr) noexcept {
    for (std::size_t i=0;m && i+m<=n;++i) {
        if (p[i]!=pattern[0]) continue;
        bool same=true;
        for (std::size_t k=1;k<m && same;++k) same=pattern[k]<0 || p[i+k]==pattern[k];
        if (!same) continue;
        if (found) {if (twice) *twice=true; return nullptr;}
        found=p+i;
    }
    return found;
}

// The SDK has no service that projects a world position, so beams use the game's own HD unit projector, the one
// its ground label formatter calls before label layout. It returns an item's model translation through the
// active camera in viewport pixels, so zoom, camera smoothing and panel shifts are all included.
struct NativeProjection {
    using SceneRootFn=void*(__fastcall*)();
    using ProjectUnitFn=bool(__fastcall*)(void* scene,void* unit,float* out,std::uint8_t elevated);
    using RendererFn=void*(__fastcall*)();
    using CameraFn=void*(__fastcall*)(void* renderer);
    SceneRootFn sceneRoot{};
    ProjectUnitFn projectUnit{};
    RendererFn renderer{};
    CameraFn camera{};
    bool Ready() const noexcept {return sceneRoot && projectUnit && renderer && camera;}
};
// A projected point is usable when finite and within one viewport of the screen.
inline bool UsablePoint(float x,float y,float w,float h) noexcept {
    return std::isfinite(x) && std::isfinite(y) && w>0 && h>0 && x>=-w && x<=2.f*w && y>=-h && y<=2.f*h;
}

// Ground projection uses only the scalar render key that indexes the scene registry. The
// elevated branch also inspects unit fields and must never be called with this value object.
struct SceneKey {
    std::uint8_t reserved[0xd8]{};
    std::uint64_t key{};
};
static_assert(offsetof(SceneKey,key)==0xd8);

struct Drop {
    std::uint32_t id;
    std::uint64_t key;
    Schema::LightBeam style;
    std::uint32_t classId{},mode{Reader::ItemModeOnGround};
    Schema::LightGlow glow{};
};
struct GroundItems {
    std::vector<Drop> rows;
    std::uint64_t generation{},tick{};
    // SDK game callback only. No unit, item data, player path or render object escapes this function.
    bool Read(const Schema::FilterRuleTable& table,const Reader::NativeReaders& readers,
              Cache::UnitEvaluationCache& cache,bool trackPresence=false) noexcept {
        rows.clear();
        generation=table.generation;
        tick=GetTickCount64();
        std::array<std::uintptr_t,Minimap::ClientItemHashBucketCount> heads{};
        if (!readers.exeBase || !Reader::CopyReadable(reinterpret_cast<void*>(
                readers.exeBase+Minimap::ClientItemHashTableRva),heads.data(),sizeof(heads))) return false;
        for (auto addr:heads) {
            for (unsigned step=0;addr && step<128;++step) {
                auto unit=reinterpret_cast<void*>(addr);
                Reader::UnitHeader hdr{},after{};
                std::uintptr_t next{};
                if (!Reader::ReadUnitHeader(unit,hdr) ||
                    !Reader::CopyReadable(reinterpret_cast<void*>(addr+Minimap::UnitHashNextOffset),
                                          &next,sizeof(next)) || next==addr) return false;
                const auto keyAddress=addr+offsetof(SceneKey,key);
                addr=next;
                if (!Reader::AllowsMode(hdr.mode,Reader::Purpose::VerifiedLabel)) continue;
                Schema::ItemFacts facts{};
                Schema::EvaluatedDecision choice{};
                bool decided{};
                std::uint64_t key{};
                // Native ownership needs a distinction between an item leaving the ground and
                // one still present but temporarily hidden, undecided or without a beam rule.
                const bool eligible=(table.beamRules || table.glowRules) && readers.EvaluateUnit(unit,0,&table,cache,
                    Reader::Purpose::VerifiedLabel,facts,choice,&decided,!trackPresence) &&
                    decided && choice.show && (choice.beam.enabled || choice.glow.enabled);
                if (!eligible && !trackPresence) continue;
                if (!Reader::CopyReadable(reinterpret_cast<void*>(keyAddress),&key,sizeof(key)) ||
                    !Reader::ReadUnitHeader(unit,after) || after!=hdr) return false;
                try {rows.push_back({hdr.unitId,key,eligible ? choice.beam : Schema::LightBeam{},hdr.classId,hdr.mode,
                                     eligible ? choice.glow : Schema::LightGlow{}});}
                catch (...) {return false;}
            }
            if (addr) return false;
        }
        return true;
    }
};

// What the last widget read saw: side panel bits (1 left, 2 right), a covering menu, and whether that read is
// recent and succeeded.
struct WidgetView {std::uint8_t sides{}; bool covered{}, fresh{};};
// Screen area the world shows through and the camera shift, for this frame. nativeState is the game's view
// shift (0 none, 1 right panel, 2 left panel, 3 both, -1 unavailable) read this frame, nativeWidth its logical
// width, whose quarter is the shift. Widget sides lag by up to one UI refresh, so they only widen the cover.
// Returns false, drawing no beams, whenever coverage is uncertain.
inline bool GroundArea(float w,float h,int nativeState,float nativeWidth,WidgetView widgets,bool controller,
                       float& shift,O::Rect& area) noexcept {
    if (widgets.covered || !widgets.fresh || !(w>0) || !(h>0)) return false;
    bool left=(widgets.sides&1)!=0,right=(widgets.sides&2)!=0;
    // Without the game's own shift state this frame, a panel opening before the next widget read would be
    // painted over, so no beams are drawn.
    if (nativeState<0 || nativeState>3 || !(nativeWidth>0) || nativeWidth>4.f*w) return false;
    left=left || (nativeState&2);
    right=right || (nativeState&1);
    shift=nativeState==1 ? -.25f*nativeWidth : nativeState==2 ? .25f*nativeWidth : 0.f;
    if (controller && (left || right)) return false;
    // Side panels are 1162 layout units wide at 236 from the screen edge plus the 236-unit hinge (2160 high).
    const float u=h/2160.f;
    area={left ? 1398.f*u : 0.f,0,right ? w-1394.f*u : w,h};
    return true;
}
// Allow for the longest oblique ray and the full antialias fringe, including line caps.
inline float BeamFan(float width,float scale) noexcept {return std::max(width,24.f*scale);}
struct Reach {float half{},up{},down{};};
inline Reach BeamReach(const Schema::LightBeam& style,float scale) noexcept {
    const float fan=BeamFan(style.width*scale,scale);
    return {1.9f*fan+8.f,std::max(style.height*scale+.5f*fan,2.8f*fan)+8.f,.5f*fan+8.f};
}

// Overlay frames a refresh may lag before beams stop. The SDK runs UI work during a later root-widget update,
// so a refresh is normally one frame old when drawn; requiring age zero would starve every frame.
constexpr std::uint64_t MaxAgeFrames=1;
// The latest completed refresh as the overlay sees it: its sequence number, which Draw must match, and the widget
// view it was taken with.
struct Snapshot {std::uint64_t seq{}; WidgetView widgets{};};

class Layer {
public:
    static constexpr unsigned MaxBeams=256;
private:
    std::mutex mutex_;
    std::mutex sampleLock_;
    NativeProjection native_{};
    std::unordered_map<std::uint32_t,Anchor> anchors_;
    // A scan collects its items here and publishes them at once, so Draw never sees half a scan. Touched only
    // by the scanning thread.
    struct Placed {std::uint32_t id{}; std::uint64_t generation{},now{}; Schema::LightBeam style{};
                   bool placed{}; float a{},b{},aspect{};};
    std::vector<Placed> pending_;
    // Latest completed refresh: one widget read and the scan taken with it, published together under mutex_.
    // scan_ numbers it, scanFrame_ is the overlay frame it ran in, scanEpoch_ the panel shift state then,
    // scanOk_ whether both the read and the scan succeeded, scanView_ the widget bits.
    std::uint64_t scan_{},scanFrame_{},drawn_{};
    int scanEpoch_{};
    bool scanOk_{};
    std::uint8_t scanView_{};
    struct Cover {std::uint32_t id{}; O::Rect box{}; std::uint64_t tick{};};
    std::array<Cover,256> covers_{};
    // Last tick a label found no free cover slot; beams stay off while that label may be on screen.
    std::uint64_t overflow_{};
    bool overflowed_{};
    // How strongly a beam shows now: its configured alpha, faded over its duration.
    static float Visibility(const Anchor& a,std::uint64_t now) noexcept {
        const auto& style=a.style;
        const auto age=static_cast<float>(Elapsed(now,a.start));
        const float life=style.durationMs ? std::clamp(1.f-age/static_cast<float>(style.durationMs),0.f,1.f) : 1.f;
        return life*std::clamp(style.color[3],0.f,1.f);
    }
    // Clip each primitive to the visible world and stop on the first refused submission.
    static bool Paint(const D2RL::PluginContext* ctx,const D2RL::OverlayService* api,
                      const O::Frame& frame,const Anchor& a,std::uint64_t now,float x,float y,
                      O::Rect view,const O::Rect* covers,unsigned coverCount,float dim=1.f) noexcept {
        const auto& style=a.style;
        const auto& c=style.color;
        const float opacity=Visibility(a,now)*dim;
        if (opacity<=0) return true;
        view={std::ceil(view.left),std::ceil(view.top),std::floor(view.right),std::floor(view.bottom)};
        const float scale=frame.screenHeight/1080.f;
        const float width=style.width*scale,height=style.height*scale;
        const float fan=BeamFan(width,scale);
        auto overlaps=[](const O::Rect& p,const O::Rect& q){
            return p.left<q.right && p.right>q.left && p.top<q.bottom && p.bottom>q.top;
        };
        const auto bounds=BeamReach(style,scale);
        const O::Rect reach{std::max(x-bounds.half,view.left),std::max(y-bounds.up,view.top),
                            std::min(x+bounds.half,view.right),std::min(y+bounds.down,view.bottom)};
        if (reach.right<=reach.left || reach.bottom<=reach.top) return true;
        std::array<O::Rect,MaxCovers> holes{};
        unsigned holeCount=0;
        for (unsigned i=0;i<coverCount;++i)
            if (overlaps(covers[i],reach)) {
                if (holeCount==MaxCovers) return true;
                holes[holeCount++]=covers[i];
            }
        // A slight silver cast for white. Preserve the hue of saturated filter colors.
        const O::Color silver{.92f*c[0]+.045f,.90f*c[1]+.045f,.92f*c[2]+.08f,1};
        const O::Color warm{.76f*c[0]+.24f,.705f*c[1]+.24f,.53f*c[2]+.16f,1};
        bool ok=true;
        // Keep fractional line positions for subpixel motion and clip around every foreground cover.
        auto line=[&](O::Point p,O::Point q,float thick,O::Color color,float alpha){
            if (!ok || !(alpha>0) || !(thick>0)) return;
            color.alpha=std::min(alpha,1.f);
            std::array<Span,MaxCovers+1> spans{};
            const unsigned m=Visible(p,q,view,holes.data(),holeCount,.5f*thick+1.f,spans.data(),
                                     static_cast<unsigned>(spans.size()));
            if (m>spans.size()) return;
            for (unsigned j=0;j<m && ok;++j) {
                auto at=[&](float t){return O::Point{p.x+(q.x-p.x)*t,p.y+(q.y-p.y)*t};};
                O::LineRequest r{sizeof(r),0,frame.canvas,at(spans[j].t0),at(spans[j].t1),color,thick,0};
                ok=api->drawLine(ctx,&r)==O::Result::Success;
            }
        };
        // Sample optical depth. Distribute rounding error over the strokes so a faint
        // strand survives 8-bit alpha without making each layer a separate visible stripe.
        auto layers=[&](float peak,int count,auto emit){
            const float depth=-std::log1p(-std::min(.94f,peak*opacity));
            count=std::clamp(static_cast<int>(depth*127.f),1,count);
            const float step=-255.f*std::expm1(-depth/static_cast<float>(count));
            float carry=.5f;
            for (int j=0;j<count && ok;++j) {
                carry+=step;
                const auto byte=std::floor(carry);
                carry-=byte;
                if (byte>0) emit((static_cast<float>(j)+.5f)/static_cast<float>(count),byte/255.f);
            }
        };
        // Each longitudinal sample is a different chord of the soft transverse profile. Decouple
        // radius from endpoint with a low-discrepancy sequence so the peak never has a hard cap.
        struct Strand {float foot,tip,radius,peak,low,high,crest; int samples;};
        static constexpr Strand strands[]{
            { .02f,.06f,.48f,.235f,.09f,.83f,.48f,20},
            { .09f,.08f,.204f,.325f,.20f,1.0f,.53f,23},
            {-.115f,.032f,.123f,.355f,.105f,.83f,.43f,19},
            {-.435f,-.018f,.139f,.405f,.10f,.74f,.39f,21},
            { .22f,.125f,.101f,.225f,.11f,.79f,.45f,14},
            { .47f,.235f,.18f,.19f,.14f,.70f,.48f,12}};
        float phase=.17f;
        for (const auto& v:strands) {
            layers(v.peak,v.samples,[&](float f,float alpha){
                phase+=.61803399f;
                phase-=std::floor(phase);
                const float radius=v.radius*(1.f-.94f*phase);
                auto point=[&](float h){return O::Point{x+width*(v.foot+(v.tip-v.foot)*h),y-height*h};};
                // The innermost strand extends with a softer shoulder into the very tip.
                const float fade=v.high==1.f ? f*(.48f+.52f*f) : f;
                const float top=v.high-(v.high-v.crest)*fade;
                const float bottom=v.low+(v.crest-v.low)*f;
                line(point(top),point(bottom),std::max(1.f,2.f*width*radius),silver,alpha);
            });
        }
        // Warm light spreads above the source. Sample a rounded volume with staggered ends,
        // leaving the ground itself clear of horizontal strokes.
        layers(.49f,35,[&](float f,float alpha){
            // Stagger axial and lateral samples to soften the silhouette at the foot.
            phase+=.61803399f;
            phase-=std::floor(phase);
            const float r=1.61f*(1.f-.90f*f);
            const float a=(.33f+.67f*phase)*(.85f+.15f*f);
            // The SDK has flat bounds for a fill. Unlike a thick line, it can stop at a label
            // without losing a radius of light above it. Clip the fill itself before rounding.
            if (!api->drawFilledRectangle) return;
            const float left=std::max(view.left,x-r*fan),right=std::min(view.right,x+r*fan);
            if (right-left<1.f) return;
            const float cx=(left+right)*.5f,top=y-fan*(.91f+1.50f*a),bottom=y+fan*(1.40f*a-.99f);
            std::array<Span,MaxCovers+1> ranges{};
            const O::Rect clipped{view.left-1.f,view.top,view.right+1.f,view.bottom};
            const unsigned n=Visible({cx,top},{cx,bottom},clipped,holes.data(),holeCount,.5f*(right-left),
                                     ranges.data(),static_cast<unsigned>(ranges.size()),1.f);
            if (n>ranges.size()) return;
            for (unsigned i=0;i<n && ok;++i) {
                const float lo=top+(bottom-top)*ranges[i].t0,hi=top+(bottom-top)*ranges[i].t1;
                if (hi-lo<1.f) continue;
                const float round=std::min({.48f*(hi-lo),.48f*(right-left),.96f*fan});
                auto tint=warm;
                tint.alpha=alpha;
                O::FilledRectangleRequest fill{sizeof(fill),0,frame.canvas,{left,lo,right,hi},tint,round,0};
                ok=api->drawFilledRectangle(ctx,&fill)==O::Result::Success;
            }
        });
        struct Ray {float slope,rise,peak,spread;};
        static constexpr Ray rays[]{
            {-1.63f,.86f,.10f,.057f},{-1.17f,1.12f,.071f,.085f},{-.68f,1.58f,.18f,.067f},
            {-.39f,1.85f,.084f,.044f},{-.245f,2.12f,.205f,.073f},{.057f,1.76f,.089f,.05f},
            {.39f,2.04f,.17f,.052f},{.76f,1.38f,.195f,.085f},{.94f,1.31f,.068f,.052f},
            {1.57f,.81f,.115f,.052f},{1.91f,.53f,.074f,.066f}};
        for (const auto& ray:rays) {
            layers(ray.peak,ray.peak>.15f ? 8 : 3,[&](float f,float alpha){
                const float d=ray.rise*fan;
                phase+=.61803399f;
                phase-=std::floor(phase);
                const float skew=(phase-.5f)*ray.spread*1.55f;
                auto at=[&](float h){return O::Point{x+d*h*(ray.slope+skew),y-fan*.09f-d*h};};
                line(at(.045f+.38f*phase),at(1.19f-.53f*f),std::max(1.f,fan*ray.spread*(2.45f-1.83f*f)),warm,alpha);
            });
        }
        return ok;
    }
public:
    // The scene the formatter projects in and the active camera's viewport size; false during scene changes or
    // while the renderer has no camera.
    static bool NativeScene(const NativeProjection& p,void*& scene,float& w,float& h) noexcept {
        __try {
            const auto root=reinterpret_cast<std::uintptr_t>(p.sceneRoot());
            if (!root || !Reader::CopyReadable(reinterpret_cast<void*>(root+0x20),&scene,sizeof(scene)) || !scene)
                return false;
            void* renderer=p.renderer();
            if (!renderer) return false;
            const auto camera=reinterpret_cast<std::uintptr_t>(p.camera(renderer));
            float size[2]{};
            if (!camera || !Reader::CopyReadable(reinterpret_cast<void*>(camera+0x150),size,sizeof(size))) return false;
            w=size[0];h=size[1];
            return w>=64.f && h>=64.f && w<=16384.f && h<=16384.f;
        } __except(EXCEPTION_EXECUTE_HANDLER) { return false; }
    }
    // Elevated zero projects the unmodified model translation, the item's ground point.
    static bool NativePoint(const NativeProjection& p,void* scene,SceneKey* key,float& x,float& y) noexcept {
        float out[2]{NAN,NAN};
        __try {
            if (!p.projectUnit(scene,key,out,0)) return false;
        } __except(EXCEPTION_EXECUTE_HANDLER) { return false; }
        x=out[0];y=out[1];
        return true;
    }
    // Set once at load, before any scan.
    void SetProjection(NativeProjection projection) noexcept {native_=projection;}
    bool NativeActive() const noexcept {return native_.Ready();}
    void ResetCamera() noexcept {
        std::lock_guard lock(sampleLock_);
        covers_={};
        overflowed_=false;
        std::lock_guard data(mutex_);
        anchors_.clear();
        scanOk_=false;
    }
    // Called just before the game paints a ground label in HD, whose rect is screen pixels.
    void CoverLabel(std::uint32_t id,const void* rect,std::uint64_t now) noexcept {
        int r[4]{};
        if (!Reader::CopyReadable(rect,r,sizeof(r)) || r[2]<=0 || r[3]<=0) return;
        // Two pixels of margin keep a filter border clear as well.
        const O::Rect box{static_cast<float>(r[0])-2.f,static_cast<float>(r[1])-2.f,
                          static_cast<float>(r[0]+r[2])+2.f,static_cast<float>(r[1]+r[3])+2.f};
        std::lock_guard lock(sampleLock_);
        Cover* slot=nullptr;
        for (auto& c:covers_) {
            if (c.id==id) {slot=&c;break;}
            if (!slot && (!c.id || Elapsed(now,c.tick)>CoverMs)) slot=&c;
        }
        if (slot) *slot={id,box,now};
        else {overflow_=now;overflowed_=true;}
    }
    // Scene and camera are thread-local. Project the copied render keys on their owning thread.
    // Re-run with the same drops at native paint time to sample the camera after its UI update.
    void Project(const GroundItems& items,std::uint64_t frame,int epoch,bool place,std::uint8_t view) noexcept {
        pending_.clear();
        void* scene{};
        float w{},h{};
        const bool ready=place && native_.Ready() && NativeScene(native_,scene,w,h);
        SceneKey input{};
        for (const auto& item:items.rows) {
            input.key=item.key;
            float x{},y{};
            if (ready && input.key && NativePoint(native_,scene,&input,x,y))
                ObserveScreen(item.id,items.generation,x,y,w,h,item.style,items.tick);
            else Keep(item.id,items.generation,item.style,items.tick);
        }
        Publish(frame,epoch,true,view);
    }
    // (x,y) is the native projection in a viewW x viewH camera viewport.
    void ObserveScreen(std::uint32_t id,std::uint64_t generation,float x,float y,float viewW,float viewH,
                       const Schema::LightBeam& style,std::uint64_t now) noexcept {
        if (!UsablePoint(x,y,viewW,viewH)) {Keep(id,generation,style,now);return;}
        Add({id,generation,now,style,true,x/viewW,y/viewH,viewW/viewH});
    }
    // An eligible item without a position this scan: its duration continues, but it is not drawn.
    void Keep(std::uint32_t id,std::uint64_t generation,const Schema::LightBeam& style,std::uint64_t now) noexcept {
        Add({id,generation,now,style,false,0,0,0});
    }
    // Projection thread only. ok false keeps durations of pending items but places nothing.
    void Publish(std::uint64_t frame=0,int epoch=0,bool ok=true,std::uint8_t view=0) noexcept {
        try {
            std::lock_guard lock(mutex_);
            Complete(frame,epoch,ok,view);
            for (const auto& p:pending_) {
                auto& a=anchors_[p.id];
                if (!a.last || a.generation!=p.generation || Elapsed(p.now,a.last)>1500) a.start=p.now;
                a.generation=p.generation;
                a.style=p.style;
                a.last=std::max(a.last,p.now);
                a.scan=p.placed && ok ? scan_ : 0;
                a.u=p.a;a.v=p.b;a.aspect=p.aspect;
            }
            // Anchors unseen for 1.5 s are forgotten here too, so they clear while beams are not drawn.
            std::uint64_t newest{};
            for (const auto& p:pending_) newest=std::max(newest,p.now);
            if (newest)
                for (auto it=anchors_.begin();it!=anchors_.end();)
                    it=Elapsed(newest,it->second.last)>1500 ? anchors_.erase(it) : std::next(it);
        } catch (...) {Invalidate(frame,epoch);}
        pending_.clear();
    }
    // Any thread: a failed widget read, a refused or superseded UI task or a refresh without rules. Nothing of
    // the previous refresh is drawn; durations are kept.
    void Invalidate(std::uint64_t frame,int epoch) noexcept {
        std::lock_guard lock(mutex_);
        Complete(frame,epoch,false,0);
    }
    bool Current(std::uint64_t seq,std::uint64_t frame) noexcept {
        std::lock_guard lock(mutex_);
        return scanOk_ && seq==scan_ && frame==scanFrame_ && seq!=drawn_;
    }
    // The latest refresh as of overlay frame n. It is fresh only while recent and successful; a refresh
    // repeated beyond MaxAgeFrames because no newer one completed is rejected.
    Snapshot Latest(std::uint64_t n) noexcept {
        std::lock_guard lock(mutex_);
        return {scan_,{static_cast<std::uint8_t>(scanView_&3),(scanView_&4)!=0,
                       scan_ && scanOk_ && n>=scanFrame_ && n-scanFrame_<=MaxAgeFrames}};
    }
private:
    void Complete(std::uint64_t frame,int epoch,bool ok,std::uint8_t view) noexcept {
        ++scan_;
        scanFrame_=frame;
        scanEpoch_=epoch;
        scanOk_=ok;
        scanView_=ok ? view : 0;
    }
    void Add(const Placed& p) noexcept {
        try {
            pending_.push_back(p);
        } catch (...) {}
    }
public:
    // view is the screen area the world shows through; fixed are permanent UI holes such as the HUD.
    void Draw(const D2RL::PluginContext* ctx,const D2RL::OverlayService* api,const O::Frame& frame,
              std::uint64_t generation,std::uint64_t now,float shift=0,const O::Rect* area=nullptr,
              const O::Rect* fixed=nullptr,unsigned fixedCount=0,int epoch=0,std::uint64_t seq=0) noexcept {
        if (!api->drawLine) return;
        const O::Rect view=area ? *area : O::Rect{0,0,frame.screenWidth+std::min(2.f*shift,0.f),frame.screenHeight};
        std::array<O::Rect,256+8> covers{};
        unsigned coverCount=0;
        {
            std::lock_guard guard(sampleLock_);
            // A label that found no cover slot may be under any beam: draw none until it is gone.
            if (overflowed_ && Elapsed(now,overflow_)<=CoverMs) return;
            overflowed_=false;
            for (const auto& c:covers_)
                if (c.id && Elapsed(now,c.tick)<=CoverMs) covers[coverCount++]=c.box;
        }
        // Grown to whole pixels so pieces around them stay on whole pixels too.
        for (unsigned i=0;i<fixedCount && coverCount<covers.size();++i)
            covers[coverCount++]={std::floor(fixed[i].left),std::floor(fixed[i].top),
                                  std::ceil(fixed[i].right),std::ceil(fixed[i].bottom)};
        const float scale=frame.screenHeight/1080.f;
        const float aspect=frame.screenWidth/std::max(frame.screenHeight,1.f);
        // Placed, culled and grouped under the lock; overlay commands are submitted after it is released.
        // Drops on the same screen position with the same color and size are one group, drawn once as its most
        // visible member (lowest id on a tie) and slightly stronger for the rest; anything else stays its own
        // beam. Groups are formed before the beam budget, so a large pile never crowds out another drop.
        struct Beam {Anchor a; float x,y,lead,sum; std::uint32_t id;};
        std::array<Beam,MaxBeams> beams{};
        unsigned beamCount=0;
        auto sameLook=[](const Schema::LightBeam& p,const Schema::LightBeam& q){
            return p.color[0]==q.color[0] && p.color[1]==q.color[1] && p.color[2]==q.color[2] &&
                   p.width==q.width && p.height==q.height;
        };
        {
            std::unique_lock lock(mutex_,std::try_to_lock);
            if (!lock) return;
            // Only the refresh the caller checked is drawn, only if it succeeded, under the panel state it was
            // projected in, and while recent. seq zero means the latest.
            if (!scan_ || (seq && (seq!=scan_ || seq==drawn_)) || !scanOk_ || scanEpoch_!=epoch ||
                Elapsed(frame.frameNumber,scanFrame_)>MaxAgeFrames) return;
            drawn_=seq;
            for (auto it=anchors_.begin();it!=anchors_.end();) {
                const auto id=it->first;
                const auto& a=it->second;
                if (a.generation!=generation || Elapsed(now,a.last)>1500) {it=anchors_.erase(it);continue;}
                ++it;
                if (a.scan!=scan_) continue;
                const float vis=Visibility(a,now);
                if (!(vis>0)) continue;
                // The camera viewport must have the canvas aspect ratio.
                if (std::abs(a.aspect-aspect)>.01f*aspect) continue;
                const float x=a.u*frame.screenWidth,y=a.v*frame.screenHeight;
                // Beams that cannot reach the view never take a slot from visible ones.
                const auto r=BeamReach(a.style,scale);
                if (x+r.half<=view.left || x-r.half>=view.right || y+r.down<=view.top || y-r.up>=view.bottom) continue;
                Beam* group=nullptr;
                for (unsigned j=0;j<beamCount && !group;++j)
                    if (beams[j].x==x && beams[j].y==y && sameLook(beams[j].a.style,a.style)) group=&beams[j];
                if (group) {
                    group->sum+=vis;
                    if (vis>group->lead || (vis==group->lead && id<group->id)) {
                        group->a=a;group->x=x;group->y=y;group->lead=vis;group->id=id;
                    }
                    continue;
                }
                if (beamCount<beams.size()) beams[beamCount++]={a,x,y,vis,vis,id};
            }
        }
        // Drawn in id order, so overlap order never depends on hash order.
        std::sort(beams.begin(),beams.begin()+beamCount,[](const Beam& p,const Beam& q){return p.id<q.id;});
        for (unsigned i=0;i<beamCount;++i) {
            const auto& b=beams[i];
            const float extra=(b.sum-b.lead)/b.lead;
            if (!Paint(ctx,api,frame,b.a,now,b.x,b.y,view,covers.data(),coverCount,
                       std::min(1.5f,1.f+.15f*std::log2(1.f+extra)))) return;
        }
    }
};
// Independent scheduling for authoritative scans and UI reads. A lost task can be replaced,
// but its callback can neither publish over nor clear its successor.
class Ticket {
    std::atomic<std::uint64_t> active_{};
public:
    bool Claim(std::uint64_t token) noexcept {
        auto old=active_.load();
        return (!old || Elapsed(token,old)>120) && active_.compare_exchange_strong(old,token);
    }
    bool Owns(std::uint64_t token) const noexcept {return token && active_.load()==token;}
    void Finish(std::uint64_t token) noexcept {active_.compare_exchange_strong(token,0);}
    void Cancel() noexcept {active_=0;}
};
}
