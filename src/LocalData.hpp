#pragma once

#include <Geode/Geode.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <string>
#include <vector>

namespace fakelogin {
    inline std::string cleanAccountName(std::string const& input) {
        std::string result;
        result.reserve(20);

        for (unsigned char ch : input) {
            if (result.size() == 20) break;
            if (std::isalnum(ch) || ch == ' ' || ch == '_' || ch == '-') {
                result.push_back(static_cast<char>(ch));
            }
        }

        while (!result.empty() && result.front() == ' ') result.erase(result.begin());
        while (!result.empty() && result.back() == ' ') result.pop_back();
        return result;
    }

    inline std::vector<std::string> accountNames() {
        auto mod = geode::Mod::get();
        auto accounts = mod->getSavedValue<std::vector<std::string>>("fake-accounts", {});

        if (accounts.empty()) {
            auto legacyName = mod->getSavedValue<std::string>("fake-logged-in-name", "");
            if (!legacyName.empty()) {
                accounts.push_back(legacyName);
                mod->setSavedValue("fake-accounts", accounts);
            }
        }

        return accounts;
    }

    inline std::string activeAccountName() {
        auto mod = geode::Mod::get();
        auto activeName = mod->getSavedValue<std::string>("fake-active-account", "");
        if (!activeName.empty()) return activeName;

        auto legacyName = mod->getSavedValue<std::string>("fake-logged-in-name", "");
        if (!legacyName.empty()) return legacyName;

        auto accounts = accountNames();
        return accounts.empty() ? "" : accounts.front();
    }

    inline bool createOrSwitchAccount(std::string const& input) {
        auto name = cleanAccountName(input);
        if (name.empty()) return false;

        auto mod = geode::Mod::get();
        auto accounts = accountNames();
        if (std::find(accounts.begin(), accounts.end(), name) == accounts.end()) {
            accounts.push_back(name);
            mod->setSavedValue("fake-accounts", accounts);
        }

        mod->setSavedValue("fake-active-account", name);
        mod->setSavedValue("fake-logged-in-name", name);
        return true;
    }

    inline std::array<unsigned char, 4> themeBackground() {
        auto theme = geode::Mod::get()->getSettingValue<std::string>("theme-preset");
        if (theme == "Light") return {137, 160, 190, 255};
        if (theme == "Neon") return {40, 22, 78, 255};
        if (theme == "Minimal") return {61, 67, 76, 255};
        if (theme == "Dark") return {28, 37, 54, 255};
        return {35, 91, 150, 255};
    }

    inline std::array<unsigned char, 3> themeText() {
        auto theme = geode::Mod::get()->getSettingValue<std::string>("theme-preset");
        if (theme == "Light") return {15, 25, 40};
        return {255, 255, 255};
    }
}
