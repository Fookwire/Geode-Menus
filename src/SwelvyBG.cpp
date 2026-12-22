#include "SwelvyBG.hpp"
#include "ccTypes.h"
#include <Geode/loader/Mod.hpp>
#include <cmath>
#include <string>
#include <random>

bool SwelvyBG::init(float widthMultiplier, float heightMultiplier) {
    if (!CCNode::init())
        return false;

    this->setID("SwelvyBG");

    auto winSize = CCDirector::get()->getWinSize();
    auto bgType = Mod::get()->getSettingValue<std::string>("background-type");

    if (bgType != "Disabled") {
        bool useSapphireBackground = bgType == "Sapphire" || bgType == "1";

        this->setContentSize(winSize);
        this->setAnchorPoint({ 0.f, 0.f });
        this->setID("swelvy-background"_spr);

        CCSprite* sapphireBg = nullptr;

        if (useSapphireBackground) {
            auto texture = CCTextureCache::sharedTextureCache()->addImage("geode.loader/sapphire-bg.png", false);
            if (texture) {
                sapphireBg = CCSprite::createWithTexture(texture);
            }
        }

        if (useSapphireBackground && sapphireBg) {
            sapphireBg->setScaleX((winSize.width) / sapphireBg->getContentSize().width);
            sapphireBg->setScaleY((winSize.height) / sapphireBg->getContentSize().height);
            sapphireBg->setPosition({winSize.width / 2, winSize.height / 2});
            this->addChild(sapphireBg);
        } else {
            static thread_local std::mt19937 gen(std::random_device{}());
            m_waves.reserve(6);
            std::uniform_int_distribution<> sign(0, 1);
            std::uniform_real_distribution<float> dis(3.f, 9.f);

            float y = m_obContentSize.height + 5;
            int idx = 0;

            auto createLayer = [&](ccColor3B color, const char* texturePath) {

                float speed = dis(gen);
                if (sign(gen) == 0) {
                    speed = -speed;
                }
                ccTexParams params = {GL_LINEAR, GL_LINEAR, GL_REPEAT, GL_CLAMP_TO_EDGE};

                auto sprite = CCSprite::create(texturePath);
                if (!sprite) {
                    log::warn("Failed to load texture: {}", texturePath);
                    return;
                }

                auto rect = sprite->getTextureRect();
                float period = rect.size.width;
                if (period <= 0.f) return;
                rect.size = CCSize{winSize.width * widthMultiplier, rect.size.height * heightMultiplier};

                std::string layerID = fmt::format("layer-{}", idx);
                sprite->setID(layerID);
                sprite->getTexture()->setTexParameters(&params);
                sprite->setTextureRect(rect);
                sprite->setAnchorPoint({ 0, 1 });
                sprite->setColor(color);
                sprite->setPosition({ 0, y });
                this->addChild(sprite);
                m_waves.push_back({sprite, period, speed});

                y -= m_obContentSize.height / 6;
                idx += 1;
            };

            for (auto layer : std::initializer_list<std::pair<ccColor3B, const char*>> {
                { Mod::get()->getSettingValue<cocos2d::ccColor3B>("color-0"), "geode.loader/swelve-layer3.png" },
                { Mod::get()->getSettingValue<cocos2d::ccColor3B>("color-1"), "geode.loader/swelve-layer0.png" },
                { Mod::get()->getSettingValue<cocos2d::ccColor3B>("color-2"), "geode.loader/swelve-layer1.png" },
                { Mod::get()->getSettingValue<cocos2d::ccColor3B>("color-3"), "geode.loader/swelve-layer2.png" },
                { Mod::get()->getSettingValue<cocos2d::ccColor3B>("color-4"), "geode.loader/swelve-layer1.png" },
                { Mod::get()->getSettingValue<cocos2d::ccColor3B>("color-5"), "geode.loader/swelve-layer0.png" },
            }) {
                createLayer(layer.first, layer.second);
            }
            if (!m_waves.empty()) schedule(schedule_selector(SwelvyBG::advanceWaves));
        }
    }

    return true;
}

void SwelvyBG::advanceWaves(float dt) {
    for (auto const& wave : m_waves) {
        auto rect = wave.sprite->getTextureRect();
        // GL_REPEAT wraps in both directions at the original texture width.
        rect.origin.x = std::fmod(rect.origin.x - wave.speed * dt, wave.period);
        wave.sprite->setTextureRect(rect);
    }
}

SwelvyBG* SwelvyBG::create(float widthMultiplier, float heightMultiplier) {
    auto ret = new SwelvyBG();
    if (ret->init(widthMultiplier, heightMultiplier)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}
