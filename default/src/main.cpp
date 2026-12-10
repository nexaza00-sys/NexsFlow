#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/CCEGLView.hpp>
#include <Geode/ui/BasedButton.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/TextInput.hpp>
#include <fstream>
#include <chrono>

using namespace geode::prelude;

// ========== CLASE PARA ESTADÍSTICAS DE CLICKS ==========
class ClickStats {
public:
    int totalClicks = 0;
    int rightClicks = 0;
    int leftClicks = 0;
    float peakCPS = 0.f;
    float averageCPS = 0.f;
    int sessionsPlayed = 0;
    float totalPlayTime = 0.f;
    int attempts = 0;
    int bestClickStreak = 0;
    int currentStreak = 0;
    
    std::vector<float> recentCPS;
    std::vector<std::chrono::steady_clock::time_point> clickTimes;
    
    void recordClick(bool isRight) {
        auto now = std::chrono::steady_clock::now();
        clickTimes.push_back(now);
        
        totalClicks++;
        if (isRight) rightClicks++;
        else leftClicks++;
        
        currentStreak++;
        if (currentStreak > bestClickStreak) {
            bestClickStreak = currentStreak;
        }
        
        cleanOldClicks();
        updateCPS();
    }
    
    void cleanOldClicks() {
        auto now = std::chrono::steady_clock::now();
        auto threshold = now - std::chrono::seconds(1);
        
        clickTimes.erase(
            std::remove_if(clickTimes.begin(), clickTimes.end(),
                [threshold](const std::chrono::steady_clock::time_point& time) {
                    return time < threshold;
                }),
            clickTimes.end()
        );
    }
    
    void updateCPS() {
        float currentCPS = static_cast<float>(clickTimes.size());
        
        if (currentCPS > peakCPS) {
            peakCPS = currentCPS;
        }
        
        recentCPS.push_back(currentCPS);
        if (recentCPS.size() > 100) {
            recentCPS.erase(recentCPS.begin());
        }
        
        if (!recentCPS.empty()) {
            float sum = 0.f;
            for (float cps : recentCPS) {
                sum += cps;
            }
            averageCPS = sum / recentCPS.size();
        }
    }
    
    void resetStreak() {
        currentStreak = 0;
        clickTimes.clear();
    }
    
    float getCurrentCPS() {
        cleanOldClicks();
        return static_cast<float>(clickTimes.size());
    }
    
    void save() {
        auto path = Mod::get()->getSaveDir() / "stats.json";
        json data;
        data["totalClicks"] = totalClicks;
        data["rightClicks"] = rightClicks;
        data["leftClicks"] = leftClicks;
        data["peakCPS"] = peakCPS;
        data["averageCPS"] = averageCPS;
        data["sessionsPlayed"] = sessionsPlayed;
        data["totalPlayTime"] = totalPlayTime;
        data["attempts"] = attempts;
        data["bestClickStreak"] = bestClickStreak;
        
        std::ofstream file(path);
        file << data.dump(4);
    }
    
    void load() {
        auto path = Mod::get()->getSaveDir() / "stats.json";
        if (!std::filesystem::exists(path)) return;
        
        try {
            std::ifstream file(path);
            json data = json::parse(file);
            
            totalClicks = data.value("totalClicks", 0);
            rightClicks = data.value("rightClicks", 0);
            leftClicks = data.value("leftClicks", 0);
            peakCPS = data.value("peakCPS", 0.f);
            averageCPS = data.value("averageCPS", 0.f);
            sessionsPlayed = data.value("sessionsPlayed", 0);
            totalPlayTime = data.value("totalPlayTime", 0.f);
            attempts = data.value("attempts", 0);
            bestClickStreak = data.value("bestClickStreak", 0);
        } catch (...) {
            log::warn("Failed to load stats");
        }
    }
};

static ClickStats g_stats;

// ========== CLASE PARA CONFIGURACIÓN ==========
class NexsFlowSettings {
public:
    bool showCPS = true;
    bool showStats = true;
    bool showStreak = true;
    bool showIndicator = true;
    bool showProgressBar = true;
    bool soundFeedback = false;
    bool visualFeedback = true;
    float indicatorScale = 1.0f;
    ccColor3B indicatorColor = {255, 255, 255};
    int targetCPS = 10;
    bool showTips = true;
    bool detailedMode = false;
    
    void save() {
        Mod::get()->setSavedValue("showCPS", showCPS);
        Mod::get()->setSavedValue("showStats", showStats);
        Mod::get()->setSavedValue("showStreak", showStreak);
        Mod::get()->setSavedValue("showIndicator", showIndicator);
        Mod::get()->setSavedValue("showProgressBar", showProgressBar);
        Mod::get()->setSavedValue("soundFeedback", soundFeedback);
        Mod::get()->setSavedValue("visualFeedback", visualFeedback);
        Mod::get()->setSavedValue("indicatorScale", indicatorScale);
        Mod::get()->setSavedValue("indicatorColorR", indicatorColor.r);
        Mod::get()->setSavedValue("indicatorColorG", indicatorColor.g);
        Mod::get()->setSavedValue("indicatorColorB", indicatorColor.b);
        Mod::get()->setSavedValue("targetCPS", targetCPS);
        Mod::get()->setSavedValue("showTips", showTips);
        Mod::get()->setSavedValue("detailedMode", detailedMode);
    }
    
    void load() {
        showCPS = Mod::get()->getSavedValue("showCPS", true);
        showStats = Mod::get()->getSavedValue("showStats", true);
        showStreak = Mod::get()->getSavedValue("showStreak", true);
        showIndicator = Mod::get()->getSavedValue("showIndicator", true);
        showProgressBar = Mod::get()->getSavedValue("showProgressBar", true);
        soundFeedback = Mod::get()->getSavedValue("soundFeedback", false);
        visualFeedback = Mod::get()->getSavedValue("visualFeedback", true);
        indicatorScale = Mod::get()->getSavedValue("indicatorScale", 1.0f);
        indicatorColor.r = Mod::get()->getSavedValue("indicatorColorR", 255);
        indicatorColor.g = Mod::get()->getSavedValue("indicatorColorG", 255);
        indicatorColor.b = Mod::get()->getSavedValue("indicatorColorB", 255);
        targetCPS = Mod::get()->getSavedValue("targetCPS", 10);
        showTips = Mod::get()->getSavedValue("showTips", true);
        detailedMode = Mod::get()->getSavedValue("detailedMode", false);
    }
};

static NexsFlowSettings g_settings;

// ========== INDICADOR DE CLICKS EN GAMEPLAY ==========
class ClickIndicator : public CCNode {
protected:
    CCSprite* m_leftIndicator;
    CCSprite* m_rightIndicator;
    CCLabelBMFont* m_cpsLabel;
    CCLabelBMFont* m_streakLabel;
    CCLabelBMFont* m_statsLabel;
    CCScale9Sprite* m_progressBar;
    CCScale9Sprite* m_progressFill;
    bool m_initialized = false;
    
    bool init() override {
        if (!CCNode::init()) return false;
        
        this->setID("click-indicator"_spr);
        
        // Crear indicadores visuales
        createIndicators();
        createLabels();
        createProgressBar();
        
        this->schedule(schedule_selector(ClickIndicator::updateDisplay), 0.05f);
        
        m_initialized = true;
        return true;
    }
    
    void createIndicators() {
        // Indicador izquierdo (click izquierdo)
        auto leftCircle = CCSprite::create("circle.png");
        if (!leftCircle) {
            leftCircle = CCSprite::createWithSpriteFrameName("GJ_starsIcon_001.png");
        }
        leftCircle->setColor(g_settings.indicatorColor);
        leftCircle->setScale(0.5f * g_settings.indicatorScale);
        leftCircle->setPosition({-50.f, 0.f});
        leftCircle->setOpacity(100);
        this->addChild(leftCircle);
        m_leftIndicator = leftCircle;
        
        // Indicador derecho (click derecho)
        auto rightCircle = CCSprite::create("circle.png");
        if (!rightCircle) {
            rightCircle = CCSprite::createWithSpriteFrameName("GJ_starsIcon_001.png");
        }
        rightCircle->setColor(g_settings.indicatorColor);
        rightCircle->setScale(0.5f * g_settings.indicatorScale);
        rightCircle->setPosition({50.f, 0.f});
        rightCircle->setOpacity(100);
        this->addChild(rightCircle);
        m_rightIndicator = rightCircle;
    }
    
    void createLabels() {
        // Label CPS
        m_cpsLabel = CCLabelBMFont::create("0.0 CPS", "bigFont.fnt");
        m_cpsLabel->setPosition({0.f, 40.f});
        m_cpsLabel->setScale(0.6f);
        this->addChild(m_cpsLabel);
        
        // Label Streak
        m_streakLabel = CCLabelBMFont::create("Streak: 0", "goldFont.fnt");
        m_streakLabel->setPosition({0.f, 25.f});
        m_streakLabel->setScale(0.5f);
        this->addChild(m_streakLabel);
        
        // Label Stats (solo modo detallado)
        m_statsLabel = CCLabelBMFont::create("", "chatFont.fnt");
        m_statsLabel->setPosition({0.f, -30.f});
        m_statsLabel->setScale(0.4f);
        m_statsLabel->setOpacity(180);
        this->addChild(m_statsLabel);
    }
    
    void createProgressBar() {
        // Barra de progreso para CPS objetivo
        float barWidth = 100.f;
        float barHeight = 8.f;
        
        m_progressBar = CCScale9Sprite::create("square02b_001.png");
        m_progressBar->setContentSize({barWidth, barHeight});
        m_progressBar->setColor({50, 50, 50});
        m_progressBar->setPosition({0.f, 10.f});
        m_progressBar->setOpacity(150);
        this->addChild(m_progressBar);
        
        m_progressFill = CCScale9Sprite::create("square02b_001.png");
        m_progressFill->setContentSize({0.f, barHeight - 2.f});
        m_progressFill->setColor({0, 255, 100});
        m_progressFill->setPosition({-barWidth/2 + 1.f, 10.f});
        m_progressFill->setAnchorPoint({0.f, 0.5f});
        this->addChild(m_progressFill);
    }
    
public:
    static ClickIndicator* create() {
        auto ret = new ClickIndicator();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
    
    void onLeftClick() {
        if (!m_leftIndicator) return;
        
        m_leftIndicator->stopAllActions();
        m_leftIndicator->setScale(0.7f * g_settings.indicatorScale);
        m_leftIndicator->setOpacity(255);
        m_leftIndicator->setColor({100, 255, 100});
        
        auto scale = CCScaleTo::create(0.15f, 0.5f * g_settings.indicatorScale);
        auto fade = CCFadeTo::create(0.15f, 100);
        auto color = CCTintTo::create(0.15f, 
            g_settings.indicatorColor.r, 
            g_settings.indicatorColor.g, 
            g_settings.indicatorColor.b);
        
        m_leftIndicator->runAction(scale);
        m_leftIndicator->runAction(fade);
        m_leftIndicator->runAction(color);
    }
    
    void onRightClick() {
        if (!m_rightIndicator) return;
        
        m_rightIndicator->stopAllActions();
        m_rightIndicator->setScale(0.7f * g_settings.indicatorScale);
        m_rightIndicator->setOpacity(255);
        m_rightIndicator->setColor({100, 255, 100});
        
        auto scale = CCScaleTo::create(0.15f, 0.5f * g_settings.indicatorScale);
        auto fade = CCFadeTo::create(0.15f, 100);
        auto color = CCTintTo::create(0.15f,
            g_settings.indicatorColor.r,
            g_settings.indicatorColor.g,
            g_settings.indicatorColor.b);
        
        m_rightIndicator->runAction(scale);
        m_rightIndicator->runAction(fade);
        m_rightIndicator->runAction(color);
    }
    
    void updateDisplay(float dt) {
        if (!g_settings.showCPS && !g_settings.showStats && !g_settings.showStreak) {
            this->setVisible(false);
            return;
        }
        this->setVisible(true);
        
        float cps = g_stats.getCurrentCPS();
        
        // Actualizar label CPS
        if (g_settings.showCPS && m_cpsLabel) {
            std::string cpsText = fmt::format("{:.1f} CPS", cps);
            m_cpsLabel->setString(cpsText.c_str());
            
            // Color según rendimiento
            if (cps >= g_settings.targetCPS) {
                m_cpsLabel->setColor({0, 255, 100});
            } else if (cps >= g_settings.targetCPS * 0.7f) {
                m_cpsLabel->setColor({255, 255, 0});
            } else {
                m_cpsLabel->setColor({255, 100, 100});
            }
        }
        
        // Actualizar streak
        if (g_settings.showStreak && m_streakLabel) {
            std::string streakText = fmt::format("Streak: {}", g_stats.currentStreak);
            m_streakLabel->setString(streakText.c_str());
        }
        
        // Actualizar barra de progreso
        if (g_settings.showProgressBar && m_progressFill) {
            float progress = std::min(cps / g_settings.targetCPS, 1.f);
            float barWidth = 100.f;
            m_progressFill->setContentSize({progress * (barWidth - 2.f), 6.f});
            
            // Color según progreso
            if (progress >= 1.f) {
                m_progressFill->setColor({0, 255, 100});
            } else if (progress >= 0.7f) {
                m_progressFill->setColor({255, 255, 0});
            } else {
                m_progressFill->setColor({255, 100, 100});
            }
        }
        
        // Modo detallado
        if (g_settings.detailedMode && m_statsLabel) {
            std::string statsText = fmt::format(
                "Peak: {:.1f} | Avg: {:.1f} | Total: {}",
                g_stats.peakCPS, g_stats.averageCPS, g_stats.totalClicks
            );
            m_statsLabel->setString(statsText.c_str());
            m_statsLabel->setVisible(true);
        } else if (m_statsLabel) {
            m_statsLabel->setVisible(false);
        }
        
        // Actualizar visibilidad de indicadores
        if (m_leftIndicator) m_leftIndicator->setVisible(g_settings.showIndicator);
        if (m_rightIndicator) m_rightIndicator->setVisible(g_settings.showIndicator);
        if (m_progressBar) m_progressBar->setVisible(g_settings.showProgressBar);
        if (m_progressFill) m_progressFill->setVisible(g_settings.showProgressBar);
    }
    
    void applySettings() {
        if (m_leftIndicator) {
            m_leftIndicator->setScale(0.5f * g_settings.indicatorScale);
            m_leftIndicator->setColor(g_settings.indicatorColor);
        }
        if (m_rightIndicator) {
            m_rightIndicator->setScale(0.5f * g_settings.indicatorScale);
            m_rightIndicator->setColor(g_settings.indicatorColor);
        }
    }
};

static ClickIndicator* g_indicator = nullptr;

// ========== POPUP DE ESTADÍSTICAS ==========
class StatsPopup : public geode::Popup<> {
protected:
    bool setup() override {
        this->setTitle("NexsFlow Statistics");
        
        auto winSize = CCDirector::sharedDirector()->getWinSize();
        
        // Fondo semitransparente
        auto bg = CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({340.f, 220.f});
        bg->setPosition(winSize / 2);
        m_mainLayer->addChild(bg);
        
        float yPos = winSize.height / 2 + 80.f;
        float xOffset = -140.f;
        
        // Total Clicks
        auto totalLabel = CCLabelBMFont::create(
            fmt::format("Total Clicks: {}", g_stats.totalClicks).c_str(),
            "goldFont.fnt"
        );
        totalLabel->setAnchorPoint({0.f, 0.5f});
        totalLabel->setPosition({winSize.width / 2 + xOffset, yPos});
        m_mainLayer->addChild(totalLabel);
        
        // Left/Right clicks
        yPos -= 25.f;
        auto lrLabel = CCLabelBMFont::create(
            fmt::format("Left: {} | Right: {}", g_stats.leftClicks, g_stats.rightClicks).c_str(),
            "chatFont.fnt"
        );
        lrLabel->setAnchorPoint({0.f, 0.5f});
        lrLabel->setPosition({winSize.width / 2 + xOffset, yPos});
        m_mainLayer->addChild(lrLabel);
        
        // Peak CPS
        yPos -= 25.f;
        auto peakLabel = CCLabelBMFont::create(
            fmt::format("Peak CPS: {:.1f}", g_stats.peakCPS).c_str(),
            "bigFont.fnt"
        );
        peakLabel->setAnchorPoint({0.f, 0.5f});
        peakLabel->setColor({255, 255, 0});
        peakLabel->setPosition({winSize.width / 2 + xOffset, yPos});
        m_mainLayer->addChild(peakLabel);
        
        // Average CPS
        yPos -= 25.f;
        auto avgLabel = CCLabelBMFont::create(
            fmt::format("Average CPS: {:.1f}", g_stats.averageCPS).c_str(),
            "bigFont.fnt"
        );
        avgLabel->setAnchorPoint({0.f, 0.5f});
        avgLabel->setPosition({winSize.width / 2 + xOffset, yPos});
        m_mainLayer->addChild(avgLabel);
        
        // Best Streak
        yPos -= 25.f;
        auto streakLabel = CCLabelBMFont::create(
            fmt::format("Best Streak: {}", g_stats.bestClickStreak).c_str(),
            "goldFont.fnt"
        );
        streakLabel->setAnchorPoint({0.f, 0.5f});
        streakLabel->setColor({0, 255, 255});
        streakLabel->setPosition({winSize.width / 2 + xOffset, yPos});
        m_mainLayer->addChild(streakLabel);
        
        // Sessions
        yPos -= 25.f;
        auto sessionsLabel = CCLabelBMFont::create(
            fmt::format("Sessions Played: {}", g_stats.sessionsPlayed).c_str(),
            "chatFont.fnt"
        );
        sessionsLabel->setAnchorPoint({0.f, 0.5f});
        sessionsLabel->setPosition({winSize.width / 2 + xOffset, yPos});
        m_mainLayer->addChild(sessionsLabel);
        
        // Botón reset
        auto resetBtn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Reset Stats", "goldFont.fnt", "GJ_button_04.png", .8f),
            this,
            menu_selector(StatsPopup::onReset)
        );
        resetBtn->setPosition({0.f, -90.f});
        m_buttonMenu->addChild(resetBtn);
        
        return true;
    }
    
    void onReset(CCObject*) {
        g_stats = ClickStats();
        g_stats.save();
        this->onClose(nullptr);
        StatsPopup::create()->show();
    }
    
public:
    static StatsPopup* create() {
        auto ret = new StatsPopup();
        if (ret->init(400.f, 280.f)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

// ========== POPUP PRINCIPAL DE CONFIGURACIÓN ==========
class NexsFlowPopup : public geode::Popup<> {
protected:
    ScrollLayer* m_scroll;
    
    bool setup() override {
        this->setTitle("NexsFlow Settings");
        
        auto winSize = CCDirector::sharedDirector()->getWinSize();
        
        // Crear scroll layer
        m_scroll = ScrollLayer::create({340.f, 180.f});
        m_scroll->setPosition({winSize.width / 2 - 170.f, winSize.height / 2 - 110.f});
        m_mainLayer->addChild(m_scroll);
        
        auto content = m_scroll->m_contentLayer;
        float yPos = 160.f;
        float xOffset = 10.f;
        
        // Sección: Display
        auto displayTitle = CCLabelBMFont::create("Display Settings", "goldFont.fnt");
        displayTitle->setAnchorPoint({0.f, 0.5f});
        displayTitle->setPosition({xOffset, yPos});
        content->addChild(displayTitle);
        
        yPos -= 30.f;
        addToggle("Show CPS", g_settings.showCPS, menu_selector(NexsFlowPopup::onToggleCPS), yPos, xOffset);
        
        yPos -= 30.f;
        addToggle("Show Streak", g_settings.showStreak, menu_selector(NexsFlowPopup::onToggleStreak), yPos, xOffset);
        
        yPos -= 30.f;
        addToggle("Show Indicator", g_settings.showIndicator, menu_selector(NexsFlowPopup::onToggleIndicator), yPos, xOffset);
        
        yPos -= 30.f;
        addToggle("Show Progress Bar", g_settings.showProgressBar, menu_selector(NexsFlowPopup::onToggleProgress), yPos, xOffset);
        
        yPos -= 30.f;
        addToggle("Detailed Mode", g_settings.detailedMode, menu_selector(NexsFlowPopup::onToggleDetailed), yPos, xOffset);
        
        // Sección: Behavior
        yPos -= 40.f;
        auto behaviorTitle = CCLabelBMFont::create("Behavior", "goldFont.fnt");
        behaviorTitle->setAnchorPoint({0.f, 0.5f});
        behaviorTitle->setPosition({xOffset, yPos});
        content->addChild(behaviorTitle);
        
        yPos -= 30.f;
        addToggle("Visual Feedback", g_settings.visualFeedback, menu_selector(NexsFlowPopup::onToggleVisualFeedback), yPos, xOffset);
        
        yPos -= 30.f;
        addToggle("Sound Feedback", g_settings.soundFeedback, menu_selector(NexsFlowPopup::onToggleSoundFeedback), yPos, xOffset);
        
        yPos -= 30.f;
        addToggle("Show Tips", g_settings.showTips, menu_selector(NexsFlowPopup::onToggleTips), yPos, xOffset);
        
        // Target CPS Input
        yPos -= 40.f;
        auto targetLabel = CCLabelBMFont::create("Target CPS:", "bigFont.fnt");
        targetLabel->setAnchorPoint({0.f, 0.5f});
        targetLabel->setPosition({xOffset, yPos});
        content->addChild(targetLabel);
        
        auto targetInput = TextInput::create(80.f, "10");
        targetInput->setPosition({xOffset + 160.f, yPos});
        targetInput->setString(std::to_string(g_settings.targetCPS));
        targetInput->setCallback([](const std::string& text) {
            try {
                int value = std::stoi(text);
                if (value > 0 && value <= 30) {
                    g_settings.targetCPS = value;
                    g_settings.save();
                }
            } catch (...) {}
        });
        content->addChild(targetInput);
        
        // Indicator Scale
        yPos -= 35.f;
        auto scaleLabel = CCLabelBMFont::create("Indicator Scale:", "bigFont.fnt");
        scaleLabel->setAnchorPoint({0.f, 0.5f});
        scaleLabel->setPosition({xOffset, yPos});
        content->addChild(scaleLabel);
        
        auto scaleInput = TextInput::create(80.f, "1.0");
        scaleInput->setPosition({xOffset + 160.f, yPos});
        scaleInput->setString(fmt::format("{:.1f}", g_settings.indicatorScale));
        scaleInput->setCallback([](const std::string& text) {
            try {
                float value = std::stof(text);
                if (value >= 0.5f && value <= 2.0f) {
                    g_settings.indicatorScale = value;
                    g_settings.save();
                    if (g_indicator) g_indicator->applySettings();
                }
            } catch (...) {}
        });
        content->addChild(scaleInput);
        
        // Botón de estadísticas
        auto statsBtn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("View Statistics", "goldFont.fnt", "GJ_button_01.png", .8f),
            this,
            menu_selector(NexsFlowPopup::onStats)
        );
        statsBtn->setPosition({-80.f, -115.f});
        m_buttonMenu->addChild(statsBtn);
        
        // Botón de ayuda
        auto helpBtn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Tips", "goldFont.fnt", "GJ_button_05.png", .8f),
            this,
            menu_selector(NexsFlowPopup::onHelp)
        );
        helpBtn->setPosition({80.f, -115.f});
        m_buttonMenu->addChild(helpBtn);
        
        content->setContentSize({340.f, 500.f});
        m_scroll->moveToTop();
        
        return true;
    }
    
    void addToggle(const std::string& text, bool value, SEL_MenuHandler callback, float y, float x) {
        auto label = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
        label->setAnchorPoint({0.f, 0.5f});
        label->setScale(0.5f);
        label->setPosition({x + 35.f, y});
        m_scroll->m_contentLayer->addChild(label);
        
        auto toggle = CCMenuItemToggler::createWithStandardSprites(
            this, callback, 0.7f
        );
        toggle->setPosition({x + 15.f, y});
        toggle->toggle(value);
        m_scroll->m_contentLayer->addChild(toggle);
    }
    
    void onToggleCPS(CCObject* sender) {
        g_settings.showCPS = !static_cast<CCMenuItemToggler*>(sender)->isToggled();
        g_settings.save();
    }
    
    void onToggleStreak(CCObject* sender) {
        g_settings.showStreak = !static_cast<CCMenuItemToggler*>(sender)->isToggled();
        g_settings.save();
    }
    
    void onToggleIndicator(CCObject* sender) {
        g_settings.showIndicator = !static_cast<CCMenuItemToggler*>(sender)->isToggled();
        g_settings.save();
    }
    
    void onToggleProgress(CCObject* sender) {
        g_settings.showProgressBar = !static_cast<CCMenuItemToggler*>(sender)->isToggled();
        g_settings.save();
    }
    
    void onToggleDetailed(CCObject* sender) {
        g_settings.detailedMode = !static_cast<CCMenuItemToggler*>(sender)->isToggled();
        g_settings.save();
    }
    
    void onToggleVisualFeedback(CCObject* sender) {
        g_settings.visualFeedback = !static_cast<CCMenuItemToggler*>(sender)->isToggled();
        g_settings.save();
    }
    
    void onToggleSoundFeedback(CCObject* sender) {
        g_settings.soundFeedback = !static_cast<CCMenuItemToggler*>(sender)->isToggled();
        g_settings.save();
    }
    
    void onToggleTips(CCObject* sender) {
        g_settings.showTips = !static_cast<CCMenuItemToggler*>(sender)->isToggled();
        g_settings.save();
    }
    
    void onStats(CCObject*) {
        StatsPopup::create()->show();
    }
    
    void onHelp(CCObject*) {
        FLAlertLayer::create(
            "Click Tips",
            "<cy>1.</c> Practice consistent clicking rhythm\n"
            "<cy>2.</c> Start slow and gradually increase speed\n"
            "<cy>3.</c> Use the progress bar to track your target\n"
            "<cy>4.</c> Try to maintain streaks for better consistency\n"
            "<cy>5.</c> Enable detailed mode for advanced stats",
            "OK"
        )->show();
    }
    
public:
    static NexsFlowPopup* create() {
        auto ret = new NexsFlowPopup();
        if (ret->init(400.f, 280.f)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

// ========== HOOK: Captura de clicks ==========
class $modify(MyGJBaseGameLayer, GJBaseGameLayer) {
    void pushButton(int i, bool b) {
        GJBaseGameLayer::pushButton(i, b);
        
        bool isRight = (i == 1);
        g_stats.recordClick(isRight);
        
        if (g_indicator) {
            if (isRight) {
                g_indicator->onRightClick();
            } else {
                g_indicator->onLeftClick();
            }
        }
    }
    
    void releaseButton(int i, bool b) {
        GJBaseGameLayer::releaseButton(i, b);
    }
};

// ========== HOOK: Setup del gameplay ==========
class $modify(MyPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
        
        g_stats.sessionsPlayed++;
        g_stats.resetStreak();
        
        // Crear indicador de clicks
        if (!g_indicator) {
            g_indicator = ClickIndicator::create();
        }
        
        g_indicator->setPosition({this->getContentSize().width / 2, 50.f});
        g_indicator->removeFromParent();
        this->addChild(g_indicator, 1000);
        
        return true;
    }
    
    void onExit() {
        PlayLayer::onExit();
        g_stats.save();
    }
    
    void destroyPlayer(PlayerObject* player) {
        PlayLayer::destroyPlayer(player);
        g_stats.attempts++;
        g_stats.resetStreak();
        g_stats.save();
    }
    
    void levelComplete() {
        PlayLayer::levelComplete();
        g_stats.save();
    }
};

// ========== HOOK: Tecla F9 ==========
class $modify(MyCCEGLView, CCEGLView) {
    void onGLKey(KEY key, bool down) {
        CCEGLView::onGLKey(key, down);
        
        if (key == KEY_F9 && down) {
            NexsFlowPopup::create()->show();
        }
    }
};

// ========== HOOK: Menú principal ==========
class $modify(MyMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        
        log::info("NexsFlow loaded successfully!");
        
        // Cargar configuración y estadísticas
        g_settings.load();
        g_stats.load();
        
        // Botón para abrir el menú
        auto nexsflowBtn = CCMenuItemSpriteExtra::create(
            CCSprite::createWithSpriteFrameName("GJ_editModeBtn_001.png"),
            this,
            menu_selector(MyMenuLayer::onNexsFlow)
        );
        nexsflowBtn->setID("nexsflow-button"_spr);
        
        auto menu = this->getChildByID("bottom-menu");
        if (menu) {
            menu->addChild(nexsflowBtn);
            menu->updateLayout();
        }
        
        return true;
    }
    
    void onNexsFlow(CCObject*) {
        NexsFlowPopup::create()->show();
    }
};

// ========== Inicialización del mod ==========
$on_mod(Loaded) {
    log::info("NexsFlow v1.0.0 initialized!");
    log::info("Press F9 to open settings");
    
    g_settings.load();
    g_stats.load();
}
