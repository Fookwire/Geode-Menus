#include <Geode/Geode.hpp>
#include <Geode/modify/FMODAudioEngine.hpp>

using namespace geode::prelude;

struct FMODEngineSaved {
    std::string name;
    bool shouldLoop = true;
    float fadeInTime = 0.f;
    int channel = 0;
};
static FMODEngineSaved Saved;

class $modify(MyFMODAudioEngine, FMODAudioEngine) {
public:
    void playMusic(std::string name, bool shouldLoop, float fadeInTime, int channel) {
        Saved.name = name;
        Saved.shouldLoop = shouldLoop;
        Saved.fadeInTime = fadeInTime;
        Saved.channel = channel;

        if (name.find("menuLoop.mp3") != std::string::npos &&
            Mod::get()->getSettingValue<bool>("menu-loop"))
        {
            log::debug("Changed music to: ninxout.wav");
            return FMODAudioEngine::playMusic("ninxout.wav"_spr, shouldLoop, fadeInTime, channel);
        }

        FMODAudioEngine::playMusic(std::move(name), shouldLoop, fadeInTime, channel);
    }
};

$on_mod(Loaded) {
    listenForSettingChanges<bool>("menu-loop", [](bool) {
        if (Saved.name.find("menuLoop.mp3") != std::string::npos) {
            FMODAudioEngine::sharedEngine()->playMusic("menuLoop.mp3", Saved.shouldLoop, Saved.fadeInTime, Saved.channel);
        }
    });
}
