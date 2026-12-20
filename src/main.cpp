// The Void - Geometry Dash hack menu for Geode
// Author: KATXZURO

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>

using namespace geode::prelude;

// ---------------------------------------------------------------
// Hack registry: to add a hack, add one line to all() and read it
// anywhere with Void::on("your-id"). The menu builds itself.
// ---------------------------------------------------------------
namespace Void {
    struct Hack { char const* id; char const* name; };

    inline std::vector<Hack> const& all() {
        static std::vector<Hack> const hacks = {
            {"noclip",    "Noclip"},
            {"speedhack", "Speedhack"},
            {"safe-mode", "Safe Mode (blocks level submission when cheating)"},
            {"indicator", "Show \"The Void\" label in levels"},
            // add more here...
        };
        return hacks;
    }

    inline std::unordered_map<std::string, bool>& cache() {
        static std::unordered_map<std::string, bool> c;
        return c;
    }
    inline bool on(char const* id) {
        auto& c = cache();
        auto it = c.find(id);
        return it != c.end() && it->second;
    }
    inline void set(char const* id, bool v) {
        cache()[id] = v;
        Mod::get()->setSavedValue<bool>(id, v);
    }
    inline float speed() { return Mod::get()->getSavedValue<float>("speed", 1.f); }
    inline bool cheating() { return on("noclip") || (on("speedhack") && speed() != 1.f); }
}

$on_mod(Loaded) {
    for (auto& h : Void::all()) {
        Void::cache()[h.id] = Mod::get()->getSavedValue<bool>(h.id, false);
    }
}

// ---------------------------------------------------------------
// Menu
// ---------------------------------------------------------------
class VoidMenu : public Popup<> {
protected:
    CCLabelBMFont* m_speedLabel = nullptr;

    bool setup() override {
        this->setTitle("The Void");
        auto size = m_mainLayer->getContentSize();

        auto scroll = ScrollLayer::create({size.width - 40.f, size.height - 90.f});
        scroll->setPosition({20.f, 20.f});

        float const rowH = 32.f;
        auto const& hacks = Void::all();
        float w = scroll->getContentWidth();
        float total = std::max(rowH * hacks.size(), scroll->getContentHeight());
        scroll->m_contentLayer->setContentSize({w, total});

        for (size_t i = 0; i < hacks.size(); i++) {
            auto label = CCLabelBMFont::create(hacks[i].name, "bigFont.fnt");
            label->setScale(0.4f);
            label->setAnchorPoint({0.f, 0.5f});
            label->setPosition({8.f, total - rowH * (i + 0.5f)});
            scroll->m_contentLayer->addChild(label);

            auto toggler = CCMenuItemToggler::createWithStandardSprites(
                this, menu_selector(VoidMenu::onToggle), 0.6f);
            toggler->toggle(Void::on(hacks[i].id));
            toggler->setTag(static_cast<int>(i));
            auto menu = CCMenu::create();
            menu->setPosition({0.f, 0.f});
            toggler->setPosition({w - 25.f, total - rowH * (i + 0.5f)});
            menu->addChild(toggler);
            scroll->m_contentLayer->addChild(menu);
        }
        scroll->m_contentLayer->setPositionY(scroll->getContentHeight() - total);
        m_mainLayer->addChild(scroll);

        // speed selector button
        auto speedBtn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Speed"), this, menu_selector(VoidMenu::onSpeed));
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        speedBtn->setPosition({size.width - 60.f, size.height - 22.f});
        speedBtn->setScale(0.6f);
        menu->addChild(speedBtn);
        m_mainLayer->addChild(menu);

        m_speedLabel = CCLabelBMFont::create("", "goldFont.fnt");
        m_speedLabel->setScale(0.5f);
        m_speedLabel->setPosition({size.width - 60.f, size.height - 42.f});
        m_mainLayer->addChild(m_speedLabel);
        updateSpeedLabel();
        return true;
    }

    void updateSpeedLabel() {
        m_speedLabel->setString(fmt::format("{:.2f}x", Void::speed()).c_str());
    }

    void onToggle(CCObject* sender) {
        auto t = static_cast<CCMenuItemToggler*>(sender);
        // callback fires before the state flips
        Void::set(Void::all()[t->getTag()].id, !t->isToggled());
    }

    void onSpeed(CCObject*) {
        static constexpr float steps[] = {0.25f, 0.5f, 0.75f, 1.f, 1.5f, 2.f, 3.f};
        float cur = Void::speed();
        float next = steps[0];
        for (float s : steps) { if (s > cur + 0.001f) { next = s; break; } }
        Mod::get()->setSavedValue<float>("speed", next);
        updateSpeedLabel();
    }

public:
    static VoidMenu* create() {
        auto ret = new VoidMenu();
        if (ret->initAnchored(340.f, 240.f)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

// ---------------------------------------------------------------
// Hooks (work on every platform: no keyboard needed)
// ---------------------------------------------------------------
class $modify(VoidMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        auto btn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Void"), this, menu_selector(VoidMenuLayer::onVoid));
        if (auto menu = this->getChildByID("bottom-menu")) {
            menu->addChild(btn);
            menu->updateLayout();
        }
        return true;
    }
    void onVoid(CCObject*) { VoidMenu::create()->show(); }
};

class $modify(VoidPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        auto btn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Void"), this, menu_selector(VoidPauseLayer::onVoid));
        if (auto menu = this->getChildByID("left-button-menu")) {
            menu->addChild(btn);
            menu->updateLayout();
        }
    }
    void onVoid(CCObject*) { VoidMenu::create()->show(); }
};

class $modify(VoidPlayLayer, PlayLayer) {
    void destroyPlayer(PlayerObject* player, GameObject* obj) {
        if (Void::on("noclip") && obj != m_anticheatSpike) return;
        PlayLayer::destroyPlayer(player, obj);
    }

    void levelComplete() {
        if (Void::on("safe-mode") && Void::cheating()) {
            m_isTestMode = true; // prevents stats/leaderboard submission
        }
        PlayLayer::levelComplete();
    }

    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();
        if (Void::on("indicator")) {
            auto l = CCLabelBMFont::create("The Void", "bigFont.fnt");
            l->setScale(0.35f);
            l->setOpacity(120);
            l->setAnchorPoint({0.f, 1.f});
            auto win = CCDirector::get()->getWinSize();
            l->setPosition({5.f, win.height - 5.f});
            this->addChild(l, 1000);
        }
    }
};

class $modify(VoidScheduler, CCScheduler) {
    void update(float dt) {
        if (Void::on("speedhack")) dt *= Void::speed();
        CCScheduler::update(dt);
    }
};
