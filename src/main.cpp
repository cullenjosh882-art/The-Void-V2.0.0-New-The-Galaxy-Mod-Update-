// The Void - Geometry Dash hack menu for Geode
// Author: KATXZURO

#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>

using namespace geode::prelude;

namespace Void {
    inline bool on(char const* id) {
        return Mod::get()->getSettingValue<bool>(id);
    }
    inline float speed() {
        return static_cast<float>(Mod::get()->getSettingValue<double>("speed"));
    }
    inline bool cheating() {
        return on("noclip") || (on("speedhack") && speed() != 1.f);
    }
}

class $modify(VoidPlayLayer, PlayLayer) {
    void destroyPlayer(PlayerObject* player, GameObject* obj) {
        if (Void::on("noclip") && obj != m_anticheatSpike) return;
        PlayLayer::destroyPlayer(player, obj);
    }

    void levelComplete() {
        if (Void::on("safe-mode") && Void::cheating()) {
            m_isTestMode = true; // prevents submission
        }
        PlayLayer::levelComplete();
    }

    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();
        if (Void::on("indicator")) {
            auto label = CCLabelBMFont::create("The Void", "bigFont.fnt");
            label->setScale(0.35f);
            label->setOpacity(120);
            label->setAnchorPoint({0.f, 1.f});
            auto win = CCDirector::get()->getWinSize();
            label->setPosition({5.f, win.height - 5.f});
            this->addChild(label, 1000);
        }
    }
};

class $modify(VoidScheduler, CCScheduler) {
    void update(float dt) {
        if (Void::on("speedhack")) dt *= Void::speed();
        CCScheduler::update(dt);
    }
};
