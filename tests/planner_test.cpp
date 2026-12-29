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
