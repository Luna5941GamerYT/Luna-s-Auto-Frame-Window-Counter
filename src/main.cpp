#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/utils/file.hpp>
#include "FrameWindowEngine.hpp"
#include "MacroImporter.hpp"

using namespace geode::prelude;

class $modify(LunaFWCPlayLayer, PlayLayer) {
    struct Fields {
        CCLabelBMFont* m_hudLabel = nullptr;
        int64_t m_frameCounter = 0;
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) {
            return false;
        }

        auto& engine = FrameWindowEngine::get();
        engine.reset();
        engine.setTargetTPS(Mod::get()->getSettingValue<int64_t>("target-tps"));

        if (Mod::get()->getSettingValue<bool>("show-live-hud")) {
            auto winSize = CCDirector::sharedDirector()->getWinSize();
            auto scale = static_cast<float>(Mod::get()->getSettingValue<double>("hud-scale"));
            auto countReleases = Mod::get()->getSettingValue<bool>("count-releases");
            auto showDecimals = Mod::get()->getSettingValue<bool>("show-cbf-decimals");
            auto preset = Mod::get()->getSettingValue<std::string>("hud-preset");

            auto label = CCLabelBMFont::create(
                engine.formatBucketText(countReleases, showDecimals, preset).c_str(),
                "chatFont.fnt"
            );
            label->setScale(scale);
            label->setAnchorPoint({0.f, 1.f});
            label->setPosition({10.f, winSize.height - 10.f});
            label->setID("luna-fwc-hud"_spr);
            this->addChild(label, 1000);
            m_fields->m_hudLabel = label;
        }

        return true;
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        FrameWindowEngine::get().reset();
        m_fields->m_frameCounter = 0;
        this->updateHUD();
    }

    void updateHUD() {
        if (!m_fields->m_hudLabel) return;
        auto countReleases = Mod::get()->getSettingValue<bool>("count-releases");
        auto showDecimals = Mod::get()->getSettingValue<bool>("show-cbf-decimals");
        auto preset = Mod::get()->getSettingValue<std::string>("hud-preset");
        m_fields->m_hudLabel->setString(
            FrameWindowEngine::get().formatBucketText(countReleases, showDecimals, preset).c_str()
        );
    }
};

class $modify(LunaFWCBaseGameLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        GJBaseGameLayer::handleButton(down, button, isPlayer1);

        if (auto playLayerBase = typeinfo_cast<PlayLayer*>(this)) {
            auto playLayer = static_cast<LunaFWCPlayLayer*>(playLayerBase);
            int64_t frame = playLayer->m_fields->m_frameCounter++;
            auto& engine = FrameWindowEngine::get();
            engine.recordInput(frame, this->m_gameState.m_levelTime, button, down, !isPlayer1);

            auto countReleases = Mod::get()->getSettingValue<bool>("count-releases");
            if (down || countReleases) {
                playLayer->updateHUD();
            }
        }
    }
};

class $modify(LunaFWCPauseLayer, PauseLayer) {
    struct Fields {
        EventListener<file::PickTask> m_pickListener;
    };

    void customSetup() {
        PauseLayer::customSetup();

        auto menu = this->getChildByID("right-button-menu");
        if (!menu) return;

        auto sprite = CCSprite::createWithSpriteFrameName("GJ_folderBtn_001.png");
        if (!sprite) {
            sprite = CCSprite::create();
        }
        auto btn = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(LunaFWCPauseLayer::onImportMacro)
        );
        btn->setID("luna-import-macro-btn"_spr);
        menu->addChild(btn);
        menu->updateLayout();
    }

    void onImportMacro(CCObject*) {
        file::FilePickOptions options;
        options.filters.push_back({
            "Macro Files",
            {"*.gdr", "*.gdr2", "*.json"}
        });

        m_fields->m_pickListener.bind([](file::PickResult::Value* result) {
            if (!result || !result->isOk()) return;
            auto picked = result->unwrap();
            if (picked.empty()) return;

            auto path = std::get<std::filesystem::path>(picked);
            ImportedMacro macro;
            std::string error;
            if (!MacroImporter::loadFromFile(path, macro, error)) {
                FLAlertLayer::create("Macro Import Failed", error, "OK")->show();
                return;
            }

            auto& engine = FrameWindowEngine::get();
            engine.setTargetTPS(static_cast<int>(macro.framerate));
            engine.loadMacro(macro.inputs);

            if (auto playLayerBase = typeinfo_cast<PlayLayer*>(GJBaseGameLayer::get())) {
                static_cast<LunaFWCPlayLayer*>(playLayerBase)->updateHUD();
            }

            FLAlertLayer::create(
                "Macro Imported",
                fmt::format("Loaded {} inputs from {}.", macro.inputs.size(), macro.name),
                "OK"
            )->show();
        });

        m_fields->m_pickListener.setFilter(file::pick(file::PickMode::OpenFile, options));
    }
};
