#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include "planner.hpp"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winhttp.h>
#include <thread>
#include <stdexcept>
using namespace geode::prelude;
namespace {
struct Handle { HINTERNET h=nullptr; ~Handle(){if(h)WinHttpCloseHandle(h);} };
std::string askBridge(std::string body) {
    Handle session{WinHttpOpen(L"PromptDecor/0.1.1", WINHTTP_ACCESS_TYPE_NO_PROXY,WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0)};
    if(!session.h)throw std::runtime_error("HTTP initialization failed");
    WinHttpSetTimeouts(session.h,3000,3000,5000,120000);
    Handle connect{WinHttpConnect(session.h,L"127.0.0.1",8765,0)};
    if(!connect.h)throw std::runtime_error("Cannot connect to local bridge");
    Handle req{WinHttpOpenRequest(connect.h,L"POST",L"/plan",nullptr,WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,0)};
    if(!req.h || !WinHttpSendRequest(req.h,L"Content-Type: text/plain; charset=utf-8\r\n",DWORD(-1),body.data(),DWORD(body.size()),DWORD(body.size()),0)
        || !WinHttpReceiveResponse(req.h,nullptr))throw std::runtime_error("Start bridge.py first; AI request failed.");
    DWORD code=0,size=sizeof(code);
    if(!WinHttpQueryHeaders(req.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&code,&size,nullptr)||code!=200)
        throw std::runtime_error("Bridge rejected request. Check bridge console.");
    std::string result;
    char buffer[512]; DWORD read=0;
    do { if(!WinHttpReadData(req.h,buffer,sizeof(buffer),&read))throw std::runtime_error("Bridge read failed");
         result.append(buffer,read);if(result.size()>4096)throw std::runtime_error("Bridge response too large"); } while(read);
    return result;
}
std::vector<pd::Anchor> layout(EditorUI* editor){
    std::vector<pd::Anchor> result;
    auto layer=editor->m_editorLayer;if(!layer||!layer->m_objects)return result;
    auto objects=layer->m_objects;
    for(unsigned i=0;i<objects->count();++i){
        auto obj=static_cast<GameObject*>(objects->objectAtIndex(i));
        if(!obj)continue;
        auto type=obj->m_objectType;
        bool hazard=type==GameObjectType::Hazard;
        if(!hazard&&type!=GameObjectType::Solid&&type!=GameObjectType::Slope)continue;
        auto pos=obj->getPosition();
        result.push_back({pos.x,pos.y,hazard});
    }
    return result;
}
std::set<int> palette(){
    std::set<int> allowed;
    // These candidates are named decorative sprites in the community object catalogue.
    // GameObject::createWithKey alone does not run the editor's classification setup.
    auto toolbox = ObjectToolbox::sharedState();
    if(!toolbox) return allowed;
    for(int id:pd::candidateIds) {
        auto frame = toolbox->intKeyToFrame(id);
        if(!frame || !*frame) continue;
        auto obj = GameObject::createWithKey(id);
        if(!obj || obj->m_objectID != id) continue;
        // Match LevelEditorLayer::createObject's initialization sequence without
        // inserting the temporary object into the level or touching the undo stack.
        obj->firstSetup();
        obj->customSetup();
        obj->addColorSprite(frame);
        obj->setupCustomSprites(frame);
        bool safe = obj->m_objectType == GameObjectType::Decoration
            && !obj->m_isTrigger && !obj->isTrigger() && !obj->m_isStartPos;
        log::info("PromptDecor candidate {}: type {}, safe {}", id, static_cast<int>(obj->m_objectType), safe);
        if(safe) allowed.insert(id);
    }
    return allowed;
}
class DecorPopup : public Popup {
    EditorUI* m_editor=nullptr;
    TextInput* m_prompt=nullptr;
    CCLabelBMFont* m_status=nullptr;
    bool m_pending=false;
    std::vector<pd::Anchor> m_anchors;
    std::vector<pd::Deco> m_plan;
    void status(std::string const& s){m_status->setString(s.c_str());}
    bool init(EditorUI* editor){
        if(!Popup::init(350.f,200.f))return false;
        m_editor=editor;
        setTitle("PromptDecor AI v0.1.1");
        m_prompt=TextInput::create(310.f,"Describe a decoration style...");
        m_prompt->setPosition({175.f,133.f});
        m_prompt->setString("neon cyan and purple tech, medium density");
        m_mainLayer->addChild(m_prompt);
        auto note=CCLabelBMFont::create("Original layout is never edited.\nBackup your level before applying.","chatFont.fnt");
        note->setScale(0.75f);note->setPosition({175.f,100.f});m_mainLayer->addChild(note);
        m_status=CCLabelBMFont::create("Generate a plan, then apply it.","chatFont.fnt");
        m_status->setScale(.75f);m_status->setPosition({175.f,70.f});m_mainLayer->addChild(m_status);
        auto generate=CCMenuItemSpriteExtra::create(ButtonSprite::create("Generate"),this,menu_selector(DecorPopup::onGenerate));
        auto apply=CCMenuItemSpriteExtra::create(ButtonSprite::create("Apply plan"),this,menu_selector(DecorPopup::onApply));
        auto menu=CCMenu::create();menu->setPosition({0,0});
        generate->setPosition({95.f,30.f}); apply->setPosition({255.f,30.f});
        menu->addChild(generate);menu->addChild(apply);m_mainLayer->addChild(menu);
        return true;
    }
    void onGenerate(CCObject*){
        if(m_pending)return;
        std::string prompt=m_prompt->getString();
        if(prompt.empty()||prompt.size()>1000){status("Enter a prompt (1-1000 characters).");return;}
        m_plan.clear();m_anchors=layout(m_editor);
        if(m_anchors.empty()){status("No solid blocks, slopes or hazards found.");return;}
        auto allowed=palette();if(allowed.empty()){status("No validated decorations; see Geode log.");return;}
        size_t hazards=0;float minX=m_anchors.front().x,maxX=minX;
        for(auto p:m_anchors){hazards+=p.hazard;minX=std::min(minX,p.x);maxX=std::max(maxX,p.x);}
        std::string body="Layout anchors: "+std::to_string(m_anchors.size())+", hazards: "+std::to_string(hazards)+", x span: "+std::to_string(maxX-minX)+"\nPrompt: "+prompt;
        m_pending=true; status("Waiting for AI bridge...");
        // Retain only on main thread; callback releases on main thread.
        retain();
        std::thread([this,body=std::move(body),allowed=std::move(allowed)]{
            pd::Theme theme;std::string error;
            try{if(!pd::parse(askBridge(body),theme))error="AI returned an invalid plan.";}
            catch(std::exception const& e){error=e.what();}
            Loader::get()->queueInMainThread([this,theme,error=std::move(error),allowed=std::move(allowed)]{
                m_pending=false;
                if(getParent()){
                    if(!error.empty())status(error);
                    else{
                        m_plan=pd::generate(m_anchors,theme,allowed);
                        status(m_plan.empty()?"No placements found for this layout.":"Plan: "+std::to_string(m_plan.size())+" decorative objects. Apply?");
                    }
                }
                release();
            });
        }).detach();
    }
    void onApply(CCObject*){
        if(m_pending||m_plan.empty()){status("Generate a plan first.");return;}
        auto now=layout(m_editor);
        bool same=now.size()==m_anchors.size();
        if(same)for(size_t i=0;i<now.size();++i)if(now[i].x!=m_anchors[i].x||now[i].y!=m_anchors[i].y||now[i].hazard!=m_anchors[i].hazard){same=false;break;}
        if(!same){m_plan.clear();status("Layout changed. Generate again.");return;}
        auto allowed=palette();
        for(auto const& p:m_plan)if(!allowed.contains(p.id)){status("Object safety check failed.");return;}
        if(m_editor->m_editorLayer->m_objects->count()+m_plan.size()>40000){status("Prototype object budget exceeded.");return;}
        auto result=m_editor->pasteObjects(pd::serialize(m_plan),false,false);
        m_plan.clear();
        status(result && result->count()>0?"Added "+std::to_string(result->count())+" decorations. Undo if needed.":"No decorations pasted.");
    }
public:
    static DecorPopup* create(EditorUI* editor){auto p=new DecorPopup;if(p->init(editor)){p->autorelease();return p;}delete p;return nullptr;}
};
}
class $modify(PromptDecorEditor, EditorUI) {
    bool init(LevelEditorLayer* layer) {
        if(!EditorUI::init(layer))return false;
        auto size=CCDirector::sharedDirector()->getWinSize();
        auto menu=CCMenu::create();menu->setID("promptdecor-menu"_spr);
        menu->setPosition({size.width*0.5f,size.height-28.f});
        auto button=CCMenuItemSpriteExtra::create(ButtonSprite::create("AI Deco"),this,menu_selector(PromptDecorEditor::onPromptDecor));
        menu->addChild(button);addChild(menu,100);
        return true;
    }
    void onPromptDecor(CCObject*){if(auto popup=DecorPopup::create(this))popup->show();}
};
