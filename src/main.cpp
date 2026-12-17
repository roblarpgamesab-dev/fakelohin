#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/binding/LeaderboardsLayer.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/ProfilePage.hpp>
#include <Geode/modify/GJScoreCell.hpp>
#include <Geode/modify/SupportLayer.hpp>

#include <array>
#include <chrono>
#include <ctime>

#include "LocalData.hpp"

using namespace geode::prelude;

namespace {
    const auto SESSION_START = std::chrono::steady_clock::now();
}

class FakeLoginPopup : public geode::Popup {
protected:
    TextInput* m_userInput = nullptr;

    bool init() {
        if (!Popup::init(300.f, 200.f)) return false;

        this->setTitle("Local Profiles");

        m_userInput = TextInput::create(220.f, "New or existing profile name");
        m_userInput->setMaxCharCount(20);
        m_mainLayer->addChildAtPosition(m_userInput, Anchor::Center, {0.f, 35.f});

        auto activeName = fakelogin::activeAccountName();
        auto savedAccounts = fakelogin::accountNames();
        auto profileSummary = CCLabelBMFont::create(
            fmt::format("Active: {}\nSaved local profiles: {}", activeName.empty() ? "None" : activeName,
                savedAccounts.size()).c_str(),
            "chatFont.fnt"
        );
        profileSummary->setScale(0.55f);
        m_mainLayer->addChildAtPosition(profileSummary, Anchor::Center, {0.f, -15.f});

        auto loginSpr = ButtonSprite::create("Create / Switch", 120, true, "goldFont.fnt", "GJ_button_01.png", 30.f, 0.6f);
        auto loginBtn = CCMenuItemSpriteExtra::create(loginSpr, this, menu_selector(FakeLoginPopup::onLogin));
        m_buttonMenu->addChildAtPosition(loginBtn, Anchor::Bottom, {0.f, 25.f});

        return true;
    }

    void onLogin(CCObject*) {
        if (!fakelogin::createOrSwitchAccount(m_userInput->getString())) {
            FLAlertLayer::create(
                "Invalid Profile Name",
                "Enter a name using letters, numbers, spaces, hyphens, or underscores.",
                "OK"
            )->show();
            return;
        }

        FLAlertLayer::create(
            "Local Demo Profile",
            fmt::format("<cy>{}</c> selected. This profile is stored locally and does not sign in to a real account.",
                fakelogin::activeAccountName()),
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

class StatusPopup : public geode::Popup {
protected:
    bool init(const std::string& title, const std::string& message) {
        if (!Popup::init(300.f, 170.f)) return false;

        auto color = fakelogin::themeBackground();
        auto background = CCLayerColor::create(
            {color[0], color[1], color[2], color[3]}, 280.f, 145.f
        );
        m_mainLayer->addChildAtPosition(background, Anchor::Center, {0.f, 0.f}, -1);

        this->setTitle(title.c_str());

        if (auto check = CCSprite::createWithSpriteFrameName("GJ_completesIcon_001.png")) {
            check->setScale(0.65f);
            m_mainLayer->addChildAtPosition(check, Anchor::Center, {0.f, 37.f});
        }

        auto result = CCLabelBMFont::create(message.c_str(), "bigFont.fnt");
        result->setScale(0.55f);
        auto textColor = fakelogin::themeText();
        result->setColor({textColor[0], textColor[1], textColor[2]});
        m_mainLayer->addChildAtPosition(result, Anchor::Center, {0.f, 5.f});

        auto okSpr = ButtonSprite::create("OK", 70, true, "bigFont.fnt", "GJ_button_01.png", 30.f, 0.6f);
        auto okBtn = CCMenuItemSpriteExtra::create(okSpr, this, menu_selector(StatusPopup::onOk));
        m_buttonMenu->addChildAtPosition(okBtn, Anchor::Bottom, {0.f, 18.f});

        return true;
    }

    void onOk(CCObject* sender) {
        this->onClose(sender);
    }

public:
    static StatusPopup* create(const std::string& title, const std::string& message) {
        auto ret = new StatusPopup();
        if (ret->init(title, message)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class DashboardPopup : public geode::Popup {
protected:
    CCLabelBMFont* m_dashboardLabel = nullptr;

    bool init() {
        if (!Popup::init(360.f, 310.f)) return false;

        this->setTitle("Real-Time Dashboard");
        auto color = fakelogin::themeBackground();
        auto background = CCLayerColor::create(
            {color[0], color[1], color[2], color[3]}, 340.f, 285.f
        );
        m_mainLayer->addChildAtPosition(background, Anchor::Center, {0.f, 0.f}, -1);

        m_dashboardLabel = CCLabelBMFont::create("", "chatFont.fnt");
        m_dashboardLabel->setScale(0.62f);
        auto textColor = fakelogin::themeText();
        m_dashboardLabel->setColor({textColor[0], textColor[1], textColor[2]});
        m_mainLayer->addChildAtPosition(m_dashboardLabel, Anchor::Center, {0.f, 0.f});

        this->updateDashboard(0.f);
        this->schedule(schedule_selector(DashboardPopup::updateDashboard), 1.f);
        return true;
    }

    void updateDashboard(float) {
        auto now = std::time(nullptr);
        std::tm localTime{};
#if defined(_WIN32)
        localtime_s(&localTime, &now);
#else
        localtime_r(&now, &localTime);
#endif

        char date[32]{};
        char time[32]{};
        char timeZone[32]{};
        std::strftime(date, sizeof(date), "%Y-%m-%d", &localTime);
        std::strftime(time, sizeof(time), "%H:%M:%S", &localTime);
        std::strftime(timeZone, sizeof(timeZone), "%Z", &localTime);

        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::steady_clock::now() - SESSION_START
        ).count();
        auto hours = elapsed / 3600;
        auto minutes = (elapsed / 60) % 60;
        auto seconds = elapsed % 60;
        auto accounts = fakelogin::accountNames();
        auto activeName = fakelogin::activeAccountName();

        m_dashboardLabel->setString(fmt::format(
            "ACTUAL LOCAL DATA\n"
            "Date: {}\n"
            "Time: {} ({})\n"
            "Session: {:02}:{:02}:{:02}\n"
            "Geometry Dash: {}\n"
            "Geode: {}\n"
            "Mod: {}\n"
            "Local profiles: {}\n"
            "Active profile: {}\n\n"
            "FICTIONAL DEMO DATA ONLY\n"
            "Demo online users: 12,842\n"
            "Demo status: Moderator-style",
            date, time, timeZone[0] ? timeZone : "local timezone",
            hours, minutes, seconds,
            Loader::get()->getGameVersion(),
            Loader::get()->getVersion().toVString(),
            Mod::get()->getVersion().toVString(),
            accounts.size(), activeName.empty() ? "None" : activeName
        ).c_str());
    }

public:
    static DashboardPopup* create() {
        auto ret = new DashboardPopup();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class RatingPopup : public geode::Popup {
protected:
    static constexpr std::array<const char*, 5> DIFFICULTIES = {
        "Easy Demon", "Medium Demon", "Hard Demon", "Insane Demon", "Extreme Demon"
    };

    std::array<CCMenuItemSpriteExtra*, DIFFICULTIES.size()> m_difficultyButtons{};
    size_t m_selectedDifficulty = 0;

    bool init() {
        if (!Popup::init(340.f, 260.f)) return false;

        this->setTitle("Rate Demon");
        auto color = fakelogin::themeBackground();
        auto background = CCLayerColor::create(
            {color[0], color[1], color[2], color[3]}, 320.f, 235.f
        );
        m_mainLayer->addChildAtPosition(background, Anchor::Center, {0.f, 0.f}, -1);

        auto heading = CCLabelBMFont::create("Select a difficulty", "bigFont.fnt");
        heading->setScale(0.55f);
        auto textColor = fakelogin::themeText();
        heading->setColor({textColor[0], textColor[1], textColor[2]});
        m_mainLayer->addChildAtPosition(heading, Anchor::Center, {0.f, 62.f});

        for (size_t i = 0; i < DIFFICULTIES.size(); ++i) {
            auto sprite = ButtonSprite::create(
                DIFFICULTIES[i], 100, true, "bigFont.fnt", "GJ_button_01.png", 30.f, 0.55f
            );
            auto button = CCMenuItemSpriteExtra::create(
                sprite, this, menu_selector(RatingPopup::onSelectDifficulty)
            );
            button->setTag(static_cast<int>(i));
            button->setScale(i == m_selectedDifficulty ? 1.08f : 1.f);
            m_difficultyButtons[i] = button;

            float x = i < 3 ? (static_cast<float>(i) - 1.f) * 105.f
                            : (i == 3 ? -52.5f : 52.5f);
            float y = i < 3 ? 18.f : -34.f;
            m_buttonMenu->addChildAtPosition(button, Anchor::Center, {x, y});
        }

        auto cancelSprite = ButtonSprite::create(
            "Cancel", 85, true, "bigFont.fnt", "GJ_button_04.png", 30.f, 0.6f
        );
        auto cancelButton = CCMenuItemSpriteExtra::create(
            cancelSprite, this, menu_selector(RatingPopup::onCancel)
        );
        m_buttonMenu->addChildAtPosition(cancelButton, Anchor::BottomLeft, {58.f, 16.f});

        auto submitSprite = ButtonSprite::create(
            "Submit", 85, true, "bigFont.fnt", "GJ_button_01.png", 30.f, 0.6f
        );
        auto submitButton = CCMenuItemSpriteExtra::create(
            submitSprite, this, menu_selector(RatingPopup::onSubmit)
        );
        m_buttonMenu->addChildAtPosition(submitButton, Anchor::BottomRight, {-58.f, 16.f});

        return true;
    }

    void onSelectDifficulty(CCObject* sender) {
        auto selected = sender->getTag();
        if (selected < 0 || static_cast<size_t>(selected) >= m_difficultyButtons.size()) return;
        m_selectedDifficulty = static_cast<size_t>(selected);
        for (size_t i = 0; i < m_difficultyButtons.size(); ++i) {
            m_difficultyButtons[i]->setScale(i == m_selectedDifficulty ? 1.08f : 1.f);
        }
    }

    void onCancel(CCObject* sender) {
        this->onClose(sender);
    }

    void onSubmit(CCObject*) {
        StatusPopup::create(
            "Rating Saved (Demo)",
            fmt::format("{} selected locally.\nNothing was sent.", DIFFICULTIES[m_selectedDifficulty])
        )->show();
        this->onClose(nullptr);
    }

public:
    static RatingPopup* create() {
        auto ret = new RatingPopup();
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
        auto fakeName = fakelogin::activeAccountName();
        if (!fakeName.empty() && m_usernameLabel) {
            m_usernameLabel->setString(fakeName.c_str());
            m_usernameLabel->limitLabelWidth(160.f, 0.8f, 0.3f);
        }

        auto labelParent = m_usernameLabel ? m_usernameLabel->getParent() : nullptr;
        if (labelParent) {
            if (auto oldBadge = labelParent->getChildByID("fake-mod-badge"_spr)) {
                oldBadge->removeFromParent();
            }
        }

        auto badgeType = mod->getSettingValue<std::string>("fake-mod-badge");
        if (badgeType == "None" || !m_usernameLabel || !labelParent) return;

        const char* spriteName = "modBadge_02_001.png";
        if (badgeType == "Mod") {
            spriteName = "modBadge_01_001.png";
        } else if (badgeType == "Leaderboard Mod") {
            spriteName = "modBadge_03_001.png";
        }

        auto badge = CCSprite::createWithSpriteFrameName(spriteName);
        if (badge) {
            badge->setID("fake-mod-badge"_spr);
            badge->setAnchorPoint({0.5f, 0.5f});

            auto labelSize = m_usernameLabel->getContentSize();
            auto labelAnchor = m_usernameLabel->getAnchorPoint();
            float labelLeft = m_usernameLabel->getPositionX()
                - labelSize.width * m_usernameLabel->getScaleX() * labelAnchor.x;
            float labelCenterY = m_usernameLabel->getPositionY()
                + labelSize.height * m_usernameLabel->getScaleY() * (0.5f - labelAnchor.y);
            float badgeHalfWidth = badge->getContentSize().width * badge->getScaleX() * 0.5f;
            badge->setPosition({labelLeft - badgeHalfWidth - 3.f, labelCenterY + 2.f});
            labelParent->addChild(badge, 10);
        }
    }
};

class $modify(FakeTop100ScoreCell, GJScoreCell) {
    void loadFromScore(GJUserScore* score) {
        auto mod = Mod::get();
        auto account = GJAccountManager::get();
        auto fakeName = fakelogin::activeAccountName();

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
        StatusPopup::create(
            "Fictional Demo",
            "Moderator-style preview only. No access was granted."
        )->show();
    }
};

class $modify(FakeLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        auto winSize = CCDirector::get()->getWinSize();
        auto buttonSprite = ButtonSprite::create(
            "Demo Mod", 80, true, "bigFont.fnt", "GJ_button_01.png", 30.f, 0.6f
        );
        auto button = CCMenuItemSpriteExtra::create(
            buttonSprite, this, menu_selector(FakeLevelInfoLayer::onOpenRating)
        );
        auto menu = CCMenu::create();
        menu->addChild(button);
        menu->setID("fake-rating-menu"_spr);
        menu->setPosition({winSize.width * 0.08f, winSize.height * 0.36f});
        this->addChild(menu, 100);

        return true;
    }

    void onOpenRating(CCObject*) {
        RatingPopup::create()->show();
    }
};

class $modify(FakeLoginMenu, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto mod = Mod::get();
        auto winSize = CCDirector::get()->getWinSize();

        auto spr = ButtonSprite::create("Fake Login", 90, true, "bigFont.fnt", "GJ_button_01.png", 30.f, 0.6f);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(FakeLoginMenu::onFakeLogin));

        auto menu = CCMenu::create();
        menu->addChild(btn);
        menu->setID("fake-login-menu"_spr);
        menu->setPosition({70.f, winSize.height - 25.f});
        this->addChild(menu);

        auto dashboardSprite = ButtonSprite::create(
            "Dashboard", 90, true, "bigFont.fnt", "GJ_button_02.png", 30.f, 0.6f
        );
        auto dashboardButton = CCMenuItemSpriteExtra::create(
            dashboardSprite, this, menu_selector(FakeLoginMenu::onDashboard)
        );
        auto dashboardMenu = CCMenu::create();
        dashboardMenu->addChild(dashboardButton);
        dashboardMenu->setID("fake-dashboard-menu"_spr);
        dashboardMenu->setPosition({70.f, winSize.height - 65.f});
        this->addChild(dashboardMenu);

        if (mod->getSettingValue<bool>("show-beta-watermark")) {
            auto betaLabel = CCLabelBMFont::create(
                fmt::format("{} {}", mod->getName(), mod->getVersion().toVString()).c_str(),
                "chatFont.fnt"
            );
            betaLabel->setScale(0.45f);
            betaLabel->setOpacity(110);
            betaLabel->setAnchorPoint({1.f, 0.f});
            betaLabel->setPosition({winSize.width - 6.f, 4.f});
            betaLabel->setID("beta-watermark"_spr);
            this->addChild(betaLabel, 100);
        }

        return true;
    }

    void onFakeLogin(CCObject*) {
        FakeLoginPopup::create()->show();
    }

    void onDashboard(CCObject*) {
        DashboardPopup::create()->show();
    }
};
