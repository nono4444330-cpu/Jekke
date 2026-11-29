#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>

using namespace geode::prelude;

// ---------------------------------------------------------------
// Estado de los hacks (se guarda automaticamente entre sesiones)
// ---------------------------------------------------------------
namespace Hacks {
    inline bool noclip = false;
    inline bool speedhack = false;
    inline bool hitbox = false;
    inline bool jumphack = false;
    inline bool copylevel = false;
    inline float speed = 1.0f;

    inline void load() {
        auto mod = Mod::get();
        noclip    = mod->getSavedValue<bool>("noclip", false);
        speedhack = mod->getSavedValue<bool>("speedhack", false);
        hitbox    = mod->getSavedValue<bool>("hitbox", false);
        jumphack  = mod->getSavedValue<bool>("jumphack", false);
        copylevel = mod->getSavedValue<bool>("copylevel", false);
        speed     = static_cast<float>(mod->getSavedValue<double>("speed", 1.0));
    }

    inline void set(char const* key, bool& var, bool value) {
        var = value;
        Mod::get()->setSavedValue<bool>(key, value);
    }

    inline void setSpeed(float value) {
        speed = std::clamp(std::round(value * 100.f) / 100.f, 0.05f, 10.f);
        Mod::get()->setSavedValue<double>("speed", static_cast<double>(speed));
    }
}

$on_mod(Loaded) {
    Hacks::load();
}

// ---------------------------------------------------------------
// Menu
// ---------------------------------------------------------------
class HackMenu : public FLAlertLayer {
protected:
    CCLabelBMFont* m_speedLabel = nullptr;

    enum Id { Noclip = 1, Speedhack, Hitbox, SaltaHack, CopyLevel };

    bool init() {
        if (!FLAlertLayer::init(150)) return false;

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        CCPoint center = { winSize.width / 2, winSize.height / 2 };

        m_mainLayer = CCLayer::create();
        this->addChild(m_mainLayer);

        m_buttonMenu = CCMenu::create();
        m_buttonMenu->setPosition({ 0, 0 });
        m_mainLayer->addChild(m_buttonMenu, 10);

        auto bg = CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({ 280.f, 260.f });
        bg->setPosition(center);
        m_mainLayer->addChild(bg);

        auto title = CCLabelBMFont::create("Hack Menu", "goldFont.fnt");
        title->setScale(0.8f);
        title->setPosition({ center.x, center.y + 108.f });
        m_mainLayer->addChild(title, 5);

        struct Row { char const* name; Id id; bool state; };
        Row rows[] = {
            { "Noclip",    Noclip,    Hacks::noclip },
            { "Speedhack", Speedhack, Hacks::speedhack },
            { "Hitbox",    Hitbox,    Hacks::hitbox },
            { "SaltaHack", SaltaHack, Hacks::jumphack },
            { "CopyLevel", CopyLevel, Hacks::copylevel },
        };

        float y = center.y + 70.f;
        for (auto& row : rows) {
            auto toggler = CCMenuItemToggler::createWithStandardSprites(
                this, menu_selector(HackMenu::onToggle), 0.7f
            );
            toggler->setTag(row.id);
            toggler->toggle(row.state);
            toggler->setPosition({ center.x - 105.f, y });
            m_buttonMenu->addChild(toggler);

            auto label = CCLabelBMFont::create(row.name, "bigFont.fnt");
            label->setScale(0.55f);
            label->setAnchorPoint({ 0.f, 0.5f });
            label->setPosition({ center.x - 80.f, y });
            m_mainLayer->addChild(label, 5);

            y -= 34.f;
        }

        // Control de velocidad
        m_speedLabel = CCLabelBMFont::create("", "bigFont.fnt");
        m_speedLabel->setScale(0.45f);
        m_speedLabel->setPosition({ center.x - 15.f, center.y - 100.f });
        m_mainLayer->addChild(m_speedLabel, 5);
        this->updateSpeedLabel();

        auto minus = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("-"), this, menu_selector(HackMenu::onSpeedDown)
        );
        minus->setPosition({ center.x - 90.f, center.y - 100.f });
        m_buttonMenu->addChild(minus);

        auto plus = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("+"), this, menu_selector(HackMenu::onSpeedUp)
        );
        plus->setPosition({ center.x + 60.f, center.y - 100.f });
        m_buttonMenu->addChild(plus);

        auto closeBtn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Cerrar"), this, menu_selector(HackMenu::onClose)
        );
        closeBtn->setPosition({ center.x, center.y - 140.f });
        m_buttonMenu->addChild(closeBtn);

        this->setTouchEnabled(true);
        this->setKeypadEnabled(true);
        return true;
    }

    void updateSpeedLabel() {
        m_speedLabel->setString(fmt::format("Velocidad: {:.2f}x", Hacks::speed).c_str());
    }

    void onToggle(CCObject* sender) {
        auto toggler = static_cast<CCMenuItemToggler*>(sender);
        // isToggled() devuelve el estado ANTES del click
        bool on = !toggler->isToggled();
        switch (toggler->getTag()) {
            case Noclip:    Hacks::set("noclip", Hacks::noclip, on); break;
            case Speedhack: Hacks::set("speedhack", Hacks::speedhack, on); break;
            case Hitbox:    Hacks::set("hitbox", Hacks::hitbox, on); break;
            case SaltaHack: Hacks::set("jumphack", Hacks::jumphack, on); break;
            case CopyLevel: Hacks::set("copylevel", Hacks::copylevel, on); break;
        }
    }

    void onSpeedDown(CCObject*) {
        Hacks::setSpeed(Hacks::speed - 0.1f);
        this->updateSpeedLabel();
    }

    void onSpeedUp(CCObject*) {
        Hacks::setSpeed(Hacks::speed + 0.1f);
        this->updateSpeedLabel();
    }

    void onClose(CCObject*) {
        this->setKeypadEnabled(false);
        this->removeFromParentAndCleanup(true);
    }

    void keyBackClicked() override {
        this->onClose(nullptr);
    }

public:
    static HackMenu* create() {
        auto ret = new HackMenu();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

// Boton en el menu principal
class $modify(HackMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        if (auto menu = this->getChildByID("bottom-menu")) {
            auto spr = CircleButtonSprite::create(
                CCLabelBMFont::create("H", "bigFont.fnt")
            );
            auto btn = CCMenuItemSpriteExtra::create(
                spr, this, menu_selector(HackMenuLayer::onHacks)
            );
            btn->setID("hack-menu-button"_spr);
            menu->addChild(btn);
            menu->updateLayout();
        }
        return true;
    }

    void onHacks(CCObject*) {
        if (auto layer = HackMenu::create()) layer->show();
    }
};

// Boton en el menu de pausa (para activar hacks dentro del nivel)
class $modify(HackPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        if (auto menu = this->getChildByID("right-button-menu")) {
            auto spr = CircleButtonSprite::create(
                CCLabelBMFont::create("H", "bigFont.fnt")
            );
            auto btn = CCMenuItemSpriteExtra::create(
                spr, this, menu_selector(HackPauseLayer::onHacks)
            );
            btn->setID("hack-menu-button"_spr);
            menu->addChild(btn);
            menu->updateLayout();
        }
    }

    void onHacks(CCObject*) {
        if (auto layer = HackMenu::create()) layer->show();
    }
};

// ---------------------------------------------------------------
// Hacks
// ---------------------------------------------------------------

// Noclip: ignora las muertes (menos el pico anti-cheat)
class $modify(NoclipPlayLayer, PlayLayer) {
    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (Hacks::noclip && object != m_anticheatSpike) return;
        PlayLayer::destroyPlayer(player, object);
    }
};

// Speedhack: escala el delta time del scheduler
class $modify(SpeedScheduler, CCScheduler) {
    void update(float dt) {
        if (Hacks::speedhack) dt *= Hacks::speed;
        CCScheduler::update(dt);
    }
};

// Hitbox: fuerza el dibujo de hitboxes
class $modify(HitboxLayer, GJBaseGameLayer) {
    void updateDebugDraw() {
        auto gm = GameManager::get();
        bool old = gm->getGameVariable("0166");
        if (Hacks::hitbox) gm->setGameVariable("0166", true);
        GJBaseGameLayer::updateDebugDraw();
        gm->setGameVariable("0166", old);
    }
};

// SaltaHack: salto infinito en el aire
class $modify(JumpPlayer, PlayerObject) {
    bool pushButton(PlayerButton button) {
        if (Hacks::jumphack && button == PlayerButton::Jump) {
            m_isOnGround = true;
        }
        return PlayerObject::pushButton(button);
    }
};

// CopyLevel: permite copiar el nivel (password 1 = copia libre)
class $modify(CopyLevelInfo, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (Hacks::copylevel && level) {
            level->m_password = 1;
        }
        return LevelInfoLayer::init(level, challenge);
    }
};
