#pragma once

#include <Geode/ui/General.hpp>
#include <alphalaneous.alphas_geode_utils/ObjectModify.hpp>

using namespace geode::prelude;
#include "Tags.hpp"
#include <vector>
#define SET_SWELVY(layer, setting, backgroundID)\
class $nodeModify(my##layer, layer) {\
    void modify() {\
        if (Mod::get()->getSettingValue<std::string>("background-type") != "Disabled") {\
            if (Mod::get()->getSettingValue<bool>(setting)) {\
                if (auto bg = this->getChildByID(backgroundID)) {\
                    bg->setVisible(false);\
                    SwelvyBG* swelvyBG = SwelvyBG::create();\
                    swelvyBG->setZOrder(-999);\
                    this->addChild(swelvyBG);\
                }\
            }\
        }\
    }\
}

#define SET_SWELVY_SPRITE(layer, setting)\
class $nodeModify(my##layer, layer) {\
    void modify() {\
        if (Mod::get()->getSettingValue<std::string>("background-type") != "Disabled") {\
            if (Mod::get()->getSettingValue<bool>(setting)) {\
                if (auto bg = this->template getChildByType<CCSprite>(0)) {\
                    bg->setVisible(false);\
                    SwelvyBG* swelvyBG = SwelvyBG::create();\
                    swelvyBG->setZOrder(-999);\
                    this->addChild(swelvyBG);\
                }\
            }\
        }\
    }\
}

#define SET_SWELVY_WITH_NAMESPACE(namespace, layer, setting, backgroundID) \
class $nodeModify(my##namespace##layer, namespace::layer) { \
    void modify() { \
        if (Mod::get()->getSettingValue<std::string>("background-type") != "Disabled") {\
            if (Mod::get()->getSettingValue<bool>(setting)) { \
                if (auto bg = this->getChildByID(backgroundID)) { \
                    bg->setVisible(false); \
                    SwelvyBG* swelvyBG = SwelvyBG::create(); \
                    swelvyBG->setZOrder(-999); \
                    this->addChild(swelvyBG); \
                } \
            } \
        }\
    } \
}

#define SET_SWELVY_SPRITE_WITH_NAMESPACE(namespace, layer, setting) \
class $nodeModify(my##namespace##layer, namespace::layer) { \
    void modify() { \
        if (Mod::get()->getSettingValue<std::string>("background-type") != "Disabled") {\
            if (Mod::get()->getSettingValue<bool>(setting)) { \
                if (auto bg = this->template getChildByType<CCSprite>(0)) { \
                    bg->setVisible(false); \
                    SwelvyBG* swelvyBG = SwelvyBG::create(); \
                    swelvyBG->setZOrder(-999); \
                    this->addChild(swelvyBG); \
                } \
            } \
        }\
    } \
}

class SwelvyBG : public CCNode {
    struct Wave {
        Ref<CCSprite> sprite;
        float period;
        float speed;
    };
    std::vector<Wave> m_waves;
    bool init(float widthMultiplier, float heightMultiplier);
    void advanceWaves(float dt);

public:
    static SwelvyBG* create(float widthMultiplier = 1, float heightMultiplier = 1);
};
