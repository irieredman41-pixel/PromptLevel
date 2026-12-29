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
struct Deco { int id; float x,y,scale; int hue; float sat,value; int angle=0,z=1,order=1; };
inline bool valid(Theme const& t) {
    return (t.style=="neon"||t.style=="industrial"||t.style=="organic"||t.style=="minimal"||t.style=="cosmic") &&
        t.density>=1&&t.density<=5&&t.hue>=-180&&t.hue<=180&&t.accent>=-180&&t.accent<=180&&t.seed>=0&&t.seed<=999999;
}
inline bool parse(std::string const& s,Theme& t) {
    std::istringstream in(s); std::string extra;
    return bool(in>>t.style>>t.density>>t.hue>>t.accent>>t.seed) && !(in>>extra) && valid(t);
}
struct Sample { float x,y,scale; int id,z; };
using Cell=std::pair<int,int>;
inline Cell cell(float x,float y){return {int(std::floor(x/30)),int(std::floor(y/30))};}
inline bool usable(float x,float y){return std::isfinite(x)&&std::isfinite(y)&&std::abs(x)<1e7&&std::abs(y)<1e7;}
struct Grid {
    std::map<Cell,Anchor> blocks;
    float left=1e7f,right=-1e7f;
    explicit Grid(std::vector<Anchor> const& a){
        for(auto p:a) if(usable(p.x,p.y)&&p.x>=0){
            auto key=cell(p.x,p.y);
            if(!blocks.contains(key)||p.hazard) blocks[key]=p;
            left=std::min(left,p.x); right=std::max(right,p.x);
        }
    }
    int section(float x)const{return std::clamp(int(3*(x-left)/std::max(1.f,right-left+1)),0,2);}
};
// Per horizontal third: decorations per cell, outline fraction, detached fraction,
// glow fraction, mean scale, rear-layer share, repeat interval and stacked share.
using Stats=std::array<float,8>;
struct Profile {
    int count=0;
    std::array<Stats,3> parts{};
    std::string encode()const{
        std::ostringstream s;s.imbue(std::locale::classic());s<<count;
        for(auto part:parts)for(float v:part)s<<' '<<v;
        return s.str();
    }
    static Profile read(std::string const& data){
        std::istringstream s(data);s.imbue(std::locale::classic());Profile p;
        if(!(s>>p.count)||p.count<1||p.count>10000)return {};
        for(auto& part:p.parts)for(auto& v:part)if(!(s>>v)||!std::isfinite(v)||v<0||v>100)return {};
        return p;
    }
};
struct Counts {
    int cells=0,n=0,edges=0,air=0,glows=0,back=0,stack=0;
    double scales=0;
    std::map<std::pair<int,int>,std::set<int>> rows;
    std::map<Cell,int> layers;
    Stats stats()const{
        std::array<int,9> hist{};
        for(auto const& [key,xs]:rows){
            int prev=-10000000;
            for(int x:xs){int gap=x-prev;if(gap>=1&&gap<=8)++hist[gap];prev=x;}
        }
        int period=int(std::max_element(hist.begin(),hist.end())-hist.begin());
        float d=float(std::max(1,n));
        return {std::min(12.f,d/std::max(1,cells)),edges/d,air/d,glows/d,float(scales/d),back/d,float(period?period:4),stack/d};
    }
};
inline bool learn(Profile& profile,std::vector<Anchor> const& a,std::vector<Sample> const& deco){
    Grid g(a);if(g.blocks.size()<3||profile.count>=10000)return false;
    std::array<Counts,4> c{};
    for(auto [key,p]:g.blocks){++c[g.section(p.x)].cells;++c[3].cells;}
    for(auto p:deco){
        if(!usable(p.x,p.y)||!std::isfinite(p.scale)||p.x<g.left-60||p.x>g.right+60)continue;
        auto [x,y]=cell(p.x,p.y);
        float dist=1e7f;
        for(int i=-1;i<=1;++i)for(int j=-1;j<=1;++j){
            auto it=g.blocks.find({x+i,y+j});
            if(it!=g.blocks.end())dist=std::min(dist,std::max(std::abs(p.x-it->second.x),std::abs(p.y-it->second.y)));
        }
        for(int k:{g.section(p.x),3}){
            auto& b=c[k];++b.n;b.edges+=dist>=9&&dist<=21;b.air+=dist>21;
            b.glows+=(p.id>=503&&p.id<=505)||(p.id>=1886&&p.id<=1888)||p.id==1292||p.id==1754;
            b.back+=p.z<0;b.scales+=std::clamp(p.scale,.1f,3.f);
            b.rows[{y,p.id}].insert(x);b.stack+=b.layers[{x,y}]++>0;
        }
    }
    if(c[3].n<8)return false;
    for(int k=0;k<3;++k){
        auto values=(c[k].cells&&c[k].n>=3?c[k]:c[3]).stats();
        for(int i=0;i<8;++i)profile.parts[k][i]+=(values[i]-profile.parts[k][i])/(profile.count+1);
    }
    ++profile.count;return true;
}
inline std::vector<Deco> generate(std::vector<Anchor> const& a,Theme t,std::set<int> const& allowed,size_t budget=6000,Profile profile={},std::vector<Theme> sections={}){
    if(!valid(t)||allowed.empty()||!budget)return {};
    Grid g(a);if(g.blocks.empty())return {};
    std::vector<Deco> out;
    auto pick=[&](std::initializer_list<int> ids){for(int id:ids)if(allowed.contains(id))return id;return *allowed.begin();};
    int line=pick({1754,1292,503}),halo=pick({1887,1886}),panel=pick({211,5});
    std::set<Cell> seen;
    std::vector<std::vector<Cell>> components;
    constexpr std::array<Cell,4> dirs{{{0,1},{1,0},{0,-1},{-1,0}}};
    for(auto const& [key,p]:g.blocks){
        if(!seen.insert(key).second)continue;
        std::vector<Cell> q{key};
        for(size_t i=0;i<q.size();++i){
            auto [x,y]=q[i];
            for(auto [dx,dy]:dirs){
                Cell next{x+dx,y+dy};auto it=g.blocks.find(next);
                if(it!=g.blocks.end()&&it->second.hazard==p.hazard&&seen.insert(next).second)q.push_back(next);
            }
        }
        components.push_back(std::move(q));
    }
    // Reserve a proportional budget throughout the level, including its last section.
    size_t processed=0;
    for(auto const& comp:components){
        auto [ox,oy]=comp.front();
        for(auto key:comp){
            auto [x,y]=key;auto p=g.blocks.at(key);int k=g.section(p.x);
            auto theme=sections.size()==3&&valid(sections[k])?sections[k]:t;
            auto s=profile.count?profile.parts[k]:Stats{3,.45f,.18f,.35f,.75f,.45f,4,.4f};
            size_t cap=(++processed*budget)/g.blocks.size();
            if(out.size()>=cap)continue;
            int step=std::clamp(int(std::round(s[6])),1,8);
            int phase=(x-ox+y-oy+theme.seed%step)%step;
            bool accent=phase==0;
            int h=theme.hue,b=theme.accent;
            float scale=std::clamp(s[4],.35f,1.25f);
            int detail=std::clamp(int(theme.density*.8f+s[0]*.45f+s[7]*2),1,9);
            auto add=[&](int id,float dx,float dy,float size,int hue,float brightness,int angle,int z,int order){
                if(out.size()>=cap||p.x+dx<0)return;
                out.push_back({id,p.x+dx,p.y+dy,size,hue,.78f,brightness,angle,z,order});
            };
            if(p.hazard){add(halo,0,-9,.36f,b,.42f,0,-1,1);continue;}
            int motif=theme.style=="industrial"?pick({5,211}):theme.style=="organic"?pick({1893,211}):panel;
            add(motif,0,0,.88f,h,.21f,0,1,1);
            for(int d=0;d<4;++d){
                auto [dx,dy]=dirs[d];auto neighbor=g.blocks.find({x+dx,y+dy});
                if(neighbor!=g.blocks.end()&&!neighbor->second.hazard)continue;
                if(d!=0&&s[1]<.15f&&detail<5)continue;
                add(line,dx*13,dy*13,1.f,d==0?h:b,d==0?.9f:.52f,d*90,1,5);
                if(s[3]>.2f&&detail>=4)add(pick({503,1292}),dx*10,dy*10,.98f,h,.35f,d*90,1,2);
            }
            if(accent&&detail>=2){
                add(theme.style=="cosmic"?halo:panel,0,0,.45f*scale,b,.78f,45,1,4);
                if(s[7]>.2f)add(halo,0,0,.9f*scale,b,.4f,0,1,3);
            }
            if(detail>=4&&s[2]>.05f&&accent&&!g.blocks.contains({x,y-1})&&!g.blocks.contains({x,y-2})){
                int z=s[5]>.35f?-3:-1;
                add(line,0,-29,.65f,h,.34f,90,z,1);
                add(halo,0,-44,.38f*scale,b,.5f,0,z,2);
                if(s[2]>.25f)add(panel,0,-44,.22f,b,.7f,45,z,3);
            }
        }
    }
    return out;
}
inline std::string serialize(std::vector<Deco> const& objects) {
    std::ostringstream s; s.imbue(std::locale::classic());s<<std::fixed<<std::setprecision(3);
    for(auto p:objects) {
        // Built-in static white channel plus per-object HSV; never changes existing channels.
        s<<"1,"<<p.id<<",2,"<<p.x<<",3,"<<p.y<<",32,"<<p.scale
         <<",6,"<<p.angle<<",24,"<<p.z<<",25,"<<p.order<<",21,1011,22,1011,41,1,42,1,43,"<<p.hue<<"a"<<p.sat<<"a"<<(p.value-1.f)<<"a1a1,44,"
         <<p.hue<<"a"<<p.sat<<"a"<<(p.value-1.f)<<"a1a1,20,99;";
    }
    return s.str();
}
}

