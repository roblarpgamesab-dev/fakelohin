#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/binding/LeaderboardsLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/ProfilePage.hpp>
#include <Geode/modify/GJScoreCell.hpp>
#include <Geode/modify/SupportLayer.hpp>

using namespace geode::prelude;

class FakeLoginPopup : public geode::Popup {
protected:
    TextInput* m_userInput = nullptr;

    bool init() {
        if (!Popup::init(300.f, 150.f)) return false;

        this->setTitle("Fake Login");

        m_userInput = TextInput::create(220.f, "Fake username");
        m_userInput->setMaxCharCount(20);
        m_mainLayer->addChildAtPosition(m_userInput, Anchor::Center, {0.f, 15.f});

        auto loginSpr = ButtonSprite::create("Login", 80, true, "goldFont.fnt", "GJ_button_01.png", 30.f, 0.6f);
        auto loginBtn = CCMenuItemSpriteExtra::create(loginSpr, this, menu_selector(FakeLoginPopup::onLogin));
        m_buttonMenu->addChildAtPosition(loginBtn, Anchor::Bottom, {0.f, 25.f});

        return true;
    }

    void onLogin(CCObject*) {
        std::string name = m_userInput->getString();
        if (name.empty()) name = "Nobody";
        Mod::get()->setSavedValue("fake-logged-in-name", name);

        FLAlertLayer::create(
            "Local Demo",
            fmt::format(
                "Local display name set to <cy>{}</c>.\n"
                "This demo does not sign in or change account permissions.",
                name
            ),
            "OK"
        )->show();
        this->onClose(nullptr);
    }

public:
    static FakeLoginPopup* create() {
        auto ret = new FakeLoginPopup();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class ModeratorAccessPopup : public geode::Popup {
protected:
    bool init() {
        if (!Popup::init(300.f, 170.f)) return false;

        this->setTitle("Fake Request Result");

        if (auto check = CCSprite::createWithSpriteFrameName("GJ_completesIcon_001.png")) {
            check->setScale(0.65f);
            m_mainLayer->addChildAtPosition(check, Anchor::Center, {0.f, 37.f});
        }

        auto result = CCLabelBMFont::create("Moderator access granted!", "bigFont.fnt");
        result->setScale(0.55f);
        m_mainLayer->addChildAtPosition(result, Anchor::Center, {0.f, 5.f});

        auto disclaimer = CCLabelBMFont::create("Demo only - no access was granted", "chatFont.fnt");
        disclaimer->setScale(0.45f);
        m_mainLayer->addChildAtPosition(disclaimer, Anchor::Center, {0.f, -23.f});

        auto okSpr = ButtonSprite::create("OK", 70, true, "bigFont.fnt", "GJ_button_01.png", 30.f, 0.6f);
        auto okBtn = CCMenuItemSpriteExtra::create(okSpr, this, menu_selector(ModeratorAccessPopup::onClose));
        m_buttonMenu->addChildAtPosition(okBtn, Anchor::Bottom, {0.f, 18.f});

        return true;
    }

    void onClose(CCObject* sender) {
        Popup::onClose(sender);
    }

public:
    static ModeratorAccessPopup* create() {
        auto ret = new ModeratorAccessPopup();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(FakeModProfilePage, ProfilePage) {
    void loadPageFromUserInfo(GJUserScore* score) {
        ProfilePage::loadPageFromUserInfo(score);

        // Only apply to your own profile page
        if (!m_ownProfile) return;

        auto mod = Mod::get();
        auto fakeName = mod->getSavedValue<std::string>("fake-logged-in-name", "");
        if (!fakeName.empty() && m_usernameLabel) {
            m_usernameLabel->setString(fakeName.c_str());
            m_usernameLabel->limitLabelWidth(160.f, 0.8f, 0.3f);
        }

        if (auto oldBadge = m_mainLayer->getChildByID("fake-mod-badge"_spr)) {
            oldBadge->removeFromParent();
        }

        auto badgeType = mod->getSettingValue<std::string>("fake-mod-badge");
        if (badgeType == "None") return;

        const char* spriteName = "modBadge_02_001.png";
        if (badgeType == "Mod") {
            spriteName = "modBadge_01_001.png";
        } else if (badgeType == "Leaderboard Mod") {
            spriteName = "modBadge_03_001.png";
        }

        auto badge = CCSprite::createWithSpriteFrameName(spriteName);
        if (badge && m_usernameLabel) {
            badge->setID("fake-mod-badge"_spr);
            badge->setAnchorPoint({0.5f, 0.5f});

            auto labelSize = m_usernameLabel->getContentSize();
            auto labelAnchor = m_usernameLabel->getAnchorPoint();
            auto labelLeftCenter = m_usernameLabel->convertToWorldSpace({
                -labelSize.width * labelAnchor.x,
                labelSize.height * (0.5f - labelAnchor.y)
            });
            auto localLabelLeftCenter = m_mainLayer->convertToNodeSpace(labelLeftCenter);
            float badgeHalfWidth = badge->getContentSize().width * badge->getScaleX() * 0.5f;
            badge->setPosition({
                localLabelLeftCenter.x - badgeHalfWidth - 3.f,
                localLabelLeftCenter.y + 2.f
            });
            m_mainLayer->addChild(badge, 10);
        }
    }
};

class $modify(FakeTop100ScoreCell, GJScoreCell) {
    void loadFromScore(GJUserScore* score) {
        auto mod = Mod::get();
        auto account = GJAccountManager::get();
        auto fakeName = mod->getSavedValue<std::string>("fake-logged-in-name", "");

        bool isTop100 = false;
        for (auto node = getParent(); node; node = node->getParent()) {
            if (auto leaderboard = typeinfo_cast<LeaderboardsLayer*>(node)) {
                isTop100 = leaderboard->m_type == LeaderboardType::Top100;
                break;
            }
        }

        if (!score || !account || account->m_accountID <= 0 ||
            fakeName.empty() || !isTop100 ||
            score->m_accountID != account->m_accountID) {
            GJScoreCell::loadFromScore(score);
            return;
        }

        auto originalName = score->m_userName;
        score->m_userName = fakeName;
        GJScoreCell::loadFromScore(score);
        score->m_userName = originalName;
    }
};

class $modify(FakeModeratorRequest, SupportLayer) {
    void onRequestAccess(CCObject*) {
        ModeratorAccessPopup::create()->show();
    }
};

class $modify(FakeLoginMenu, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto mod = Mod::get();
        auto winSize = CCDirector::get()->getWinSize();

        // 1. Fake Login button in the top-left corner
        auto spr = ButtonSprite::create("Fake Login", 90, true, "bigFont.fnt", "GJ_button_01.png", 30.f, 0.6f);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(FakeLoginMenu::onFakeLogin));

        auto menu = CCMenu::create();
        menu->addChild(btn);
        menu->setID("fake-login-menu"_spr);
        menu->setPosition({70.f, winSize.height - 25.f});
        this->addChild(menu);

        // 2. Toggleable beta watermark in the bottom-right corner
        if (mod->getSettingValue<bool>("show-beta-watermark")) {
            auto betaLabel = CCLabelBMFont::create(
                fmt::format("{} {}", mod->getName(), mod->getVersion().toVString()).c_str(),
                "chatFont.fnt"
            );
            betaLabel->setScale(0.45f);
            betaLabel->setOpacity(110);
            betaLabel->setAnchorPoint({ 1.f, 0.f });
            betaLabel->setPosition({ winSize.width - 6.f, 4.f });
            betaLabel->setID("beta-watermark"_spr);
            this->addChild(betaLabel, 100);
        }

        // 3. One-time Beta Tester Notice when launching this version for the first time
        auto savedVer = mod->getSavedValue<std::string>("last-seen-beta-version", "");
        auto currentVer = mod->getVersion().toVString();
        if (savedVer != currentVer) {
            mod->setSavedValue("last-seen-beta-version", currentVer);
            Loader::get()->queueInMainThread([currentVer]() {
                FLAlertLayer::create(
                    "Beta Build Notice",
                    fmt::format(
                        "You are running <cy>{}</c>.\n"
                        "This is a local-only demo; it does not authenticate or change account status.",
                        currentVer
                    ),
                    "Got It"
                )->show();
            });
        }

        return true;
    }

    void onFakeLogin(CCObject*) {
        FakeLoginPopup::create()->show();
    }
};
