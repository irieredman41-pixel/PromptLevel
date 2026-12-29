#include "../src/planner.hpp"
#include <cassert>
#include <iostream>
int main(){
    pd::Theme t;
    assert(pd::parse("neon 4 175 -95 123",t));
    assert(!pd::parse("neon 99 175 -95 123",t));
    assert(!pd::parse("neon 4 175 -95 123 extra",t));
    assert(pd::parse("industrial 5 0 90 123",t));
    std::vector<pd::Anchor> a;
    for(int i=0;i<10000;i++) a.push_back({float(i*30),30.f,false});
    auto x=pd::generate(a,t,{1886,1887},300);
    assert(!x.empty()&&x.size()<=300);
    assert(pd::serialize(x)==pd::serialize(pd::generate(a,t,{1886,1887},300)));
    for(auto d:x) assert(d.id==1886||d.id==1887);
    assert(pd::generate(a,t,{},300).empty());
    // Regression: each individually validated candidate must work on its own,
    // even if the preferred motif was rejected by the game.
    for(auto id:pd::candidateIds){
        for(auto style:{"neon","industrial","organic","minimal","cosmic"}){
            pd::Theme sparse{style,1,175,-95,123};
            auto one=pd::generate({{30.f,30.f,false}},sparse,{id},10);
            assert(!one.empty());
            for(auto d:one) assert(d.id==id);
            auto hazard=pd::generate({{30.f,30.f,true}},sparse,{id},10);
            assert(!hazard.empty() && hazard.front().id==id);
        }
    }
    assert(pd::serialize(x).find("21,1011")!=std::string::npos);
    std::cout<<"Planner passed: "<<x.size()<<" reproducible decorations\n";
}
struct StudyTests {
    StudyTests(){
        std::vector<pd::Anchor> a;
        std::vector<pd::Sample> edge,air;
        for(int i=0;i<60;i++){
            float x=15+i*30;
            a.push_back({x,105,false});
            edge.push_back({x,118,.6f,503,1});
            if(i%4==0)air.push_back({x,205,1.1f,1887,-3});
        }
        pd::Profile e,f;
        assert(!pd::learn(e,a,{}));
        assert(pd::learn(e,a,edge)&&pd::learn(f,a,air));
        assert(e.parts[0][1]==1 && f.parts[0][2]==1 && f.parts[0][6]==4);
        auto theme=pd::Theme{"industrial",5,100,-70,4};
        std::set<int> ids{5,211,503,1292,1754,1887};
        auto run=[&](pd::Profile p){return pd::serialize(pd::generate(a,theme,ids,6000,p));};
        assert(run(e)!=run(f));
        assert(run(e)==run(pd::Profile::read(e.encode())));
        assert(pd::learn(e,a,air)&&e.count==2&&e.parts[0][1]==.5f);
        assert(pd::Profile::read("1 nan").count==0);
        auto end=theme;end.hue=159;
        auto plan=pd::generate(a,theme,ids,6000,e,{theme,theme,end});
        assert(plan.front().hue==100);
        assert(std::any_of(plan.begin(),plan.end(),[](auto p){return p.x>1300&&p.hue==159;}));
    }
} studyTests;
