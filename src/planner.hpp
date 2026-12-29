#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <locale>
#include <map>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <vector>
namespace pd {
// Valid candidate set only; native code confirms each object's actual classification.
inline constexpr std::array<int, 10> candidateIds{5,211,503,504,505,1292,1754,1886,1887,1893};
struct Anchor { float x,y; bool hazard; };
struct Theme { std::string style; int density, hue, accent, seed; };
struct Deco { int id; float x,y,scale; int hue; float sat,value; };
inline bool valid(Theme const& t) {
    return (t.style=="neon"||t.style=="industrial"||t.style=="organic"||t.style=="minimal"||t.style=="cosmic") &&
        t.density>=1&&t.density<=5&&t.hue>=-180&&t.hue<=180&&t.accent>=-180&&t.accent<=180&&t.seed>=0&&t.seed<=999999;
}
inline bool parse(std::string const& s,Theme& t) {
    std::istringstream in(s); std::string extra;
    return bool(in>>t.style>>t.density>>t.hue>>t.accent>>t.seed) && !(in>>extra) && valid(t);
}
inline std::vector<Deco> generate(std::vector<Anchor> a,Theme t,std::set<int> const& allowed,size_t budget=6000) {
    if(!valid(t)||allowed.empty()||budget==0)return {};
    a.erase(std::remove_if(a.begin(),a.end(),[](auto p){return !std::isfinite(p.x)||!std::isfinite(p.y)||std::abs(p.x)>1e7||std::abs(p.y)>1e7;}),a.end());
    std::sort(a.begin(),a.end(),[](auto l,auto r){return l.x==r.x?l.y<r.y:l.x<r.x;});
    std::set<std::pair<int,int>> occupied, emitted;
    for(auto p:a)occupied.insert({int(std::round(p.x/30)),int(std::round(p.y/30))});
    std::mt19937 rng(t.seed);
    std::vector<Deco> out;
    auto add=[&](int id,float x,float y,float scale,int hue,float sat,float value) {
        if(out.size()>=budget||x<0) return;
        if(!allowed.contains(id)) id=*allowed.begin();
        auto key=std::pair{int(std::round(x/8)),int(std::round(y/8))};
        if(!emitted.insert(key).second)return;
        out.push_back({id,x,y,scale,hue,sat,value});
    };
    auto random=[&](int n){return int(rng()%unsigned(n));};
    // Spread work across the full layout even when the input is large.
    size_t step=std::max<size_t>(1,a.size()/std::max<size_t>(1,budget/3));
    for(size_t i=0;i<a.size()&&out.size()<budget;i+=step) {
        auto p=a[i];
        if(random(6)>t.density)continue;
        int gx=int(std::round(p.x/30)),gy=int(std::round(p.y/30));
        bool top=!occupied.contains({gx,gy+1}), bottom=!occupied.contains({gx,gy-1});
        int color=(random(4)==0?t.accent:t.hue);
        float sat=t.style=="minimal"?0.35f:0.9f;
        if(p.hazard) {
            add(1887,p.x,p.y,0.55f,t.accent,sat,0.55f);
            continue;
        }
        // Interior motif on the block, not a new collision surface.
        int motif=t.style=="industrial"?5:t.style=="organic"?1893:t.style=="minimal"?211:t.style=="cosmic"?1886:1887;
        
        add(motif,p.x,p.y, t.style=="industrial"?0.48f:0.7f,color,sat,0.68f);
        if(top && t.density>=2) add(503,p.x,p.y+12,0.7f,color,sat,0.45f);
        if(bottom && t.density>=3) add(1292,p.x,p.y-12,0.55f,color,sat,0.38f);
        if(t.style=="cosmic"||t.style=="organic"||t.style=="neon"){
            if(top && random(9)<t.density) {
                float dy=35.f+float(random(45));
                add(1887,p.x+float(random(21)-10),p.y+dy,0.2f+float(random(4))*0.12f,t.accent,sat,0.45f);
            }
        }
        if(t.style=="industrial" && top && random(5)<t.density)
            add(1887,p.x-10,p.y+10,0.25f,t.accent,0.65f,0.85f);
    }
    // A small layout must not fail merely because the random density filter
    // skipped every anchor. Choose a validated motif for its first usable anchor.
    if(out.empty()) for(auto p:a) {
        if(p.x >= 0) { add(1887,p.x,p.y,0.55f,t.hue,0.9f,0.68f); break; }
    }
    return out;
}
inline std::string serialize(std::vector<Deco> const& objects) {
    std::ostringstream s; s.imbue(std::locale::classic());s<<std::fixed<<std::setprecision(3);
    for(auto p:objects) {
        // Built-in static white channel plus per-object HSV; never changes existing channels.
        s<<"1,"<<p.id<<",2,"<<p.x<<",3,"<<p.y<<",32,"<<p.scale
         <<",21,1011,22,1011,41,1,42,1,43,"<<p.hue<<"a"<<p.sat<<"a"<<p.value<<"a1a1,44,"
         <<p.hue<<"a"<<p.sat<<"a"<<p.value<<"a1a1,20,99;";
    }
    return s.str();
}
}
