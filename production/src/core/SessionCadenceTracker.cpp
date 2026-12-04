#include "SessionCadenceTracker.h"
#include <QGuiApplication>
#include <algorithm>
#include <cmath>

namespace ClinicalCore {

SessionCadenceTracker::SessionCadenceTracker(QObject* parent)
    : QObject(parent)
{
    initSuites();

    m_sessionClock.start();
    m_idleClock.start();
    m_frameClock.start();
    m_chromeStrikeTimer.start();

    if (auto* app = qobject_cast<QGuiApplication*>(QGuiApplication::instance())) {
        m_windowActive = (app->applicationState() == Qt::ApplicationActive);
        connect(app, &QGuiApplication::applicationStateChanged,
                this, &SessionCadenceTracker::onAppStateChanged);
    }

    // 30 Hz tick for cadence, sun motion, and rainbow chrome checks
    m_cadenceTimer.setInterval(33);
    connect(&m_cadenceTimer, &QTimer::timeout, this, &SessionCadenceTracker::onTick);
    m_cadenceTimer.start();
}

void SessionCadenceTracker::initSuites() {
    m_suites.clear();
    m_suites.reserve(10);

    // 1: Birch Wood -> Botanical Sage -> Spiced Persimmon
    m_suites.push_back({
        "Birch Wood -> Botanical Sage -> Spiced Persimmon",
        { QColor("#EADCC9"), QColor("#F4EAE0"), QColor(215, 182, 142, 140), QColor(240, 218, 185, 190), QColor(255, 246, 230, 115), QColor(248, 230, 205, 65), QColor(65, 46, 28, 20), QColor("#32271C"), QColor("#635242"), QColor("#8A6440") },
        { QColor("#D4D9C8"), QColor("#E2E7D8"), QColor(160, 185, 135, 140), QColor(245, 225, 180, 175), QColor(255, 238, 195, 80), QColor(240, 232, 205, 55), QColor(52, 54, 38, 30), QColor("#243024"), QColor("#526352"), QColor("#4E7854") },
        { QColor("#E2DCD5"), QColor("#EFEAE3"), QColor(200, 175, 152, 130), QColor(244, 224, 204, 175), QColor(255, 248, 240, 105), QColor(246, 232, 218, 55), QColor(48, 42, 36, 26), QColor("#1B1F24"), QColor("#4A515B"), QColor("#C4662D") }
    });

    // 2: Golden Oak -> Forest Moss & Olive -> Sunset Amber
    m_suites.push_back({
        "Golden Oak -> Forest Moss & Olive -> Sunset Amber",
        { QColor("#EAD8BE"), QColor("#F5E7D2"), QColor(218, 178, 120, 140), QColor(246, 220, 170, 190), QColor(255, 248, 230, 115), QColor(250, 232, 198, 65), QColor(68, 48, 22, 20), QColor("#352714"), QColor("#6A5537"), QColor("#946A33") },
        { QColor("#D6DABC"), QColor("#E4E7CE"), QColor(170, 185, 120, 140), QColor(248, 226, 175, 175), QColor(255, 240, 198, 80), QColor(245, 235, 200, 55), QColor(56, 52, 32, 30), QColor("#27301E"), QColor("#566448"), QColor("#5C7338") },
        { QColor("#E3DDD4"), QColor("#F0EBE3"), QColor(204, 180, 148, 130), QColor(246, 226, 200, 175), QColor(255, 248, 238, 105), QColor(248, 234, 214, 55), QColor(48, 42, 36, 26), QColor("#1B1F24"), QColor("#4A515B"), QColor("#C67526") }
    });

    // 3: Bleached Cedar -> Dusty Rose -> Terracotta Ember
    m_suites.push_back({
        "Bleached Cedar -> Dusty Rose -> Terracotta Ember",
        { QColor("#E8DCD2"), QColor("#F3E9E0"), QColor(215, 185, 162, 140), QColor(244, 222, 204, 190), QColor(255, 248, 236, 115), QColor(250, 234, 220, 65), QColor(64, 44, 32, 20), QColor("#342820"), QColor("#685447"), QColor("#8E5F46") },
        { QColor("#E0CFCA"), QColor("#EBDED9"), QColor(210, 160, 165, 140), QColor(250, 220, 200, 175), QColor(255, 235, 210, 80), QColor(248, 228, 222, 55), QColor(62, 40, 42, 30), QColor("#382228"), QColor("#6F5056"), QColor("#9E5562") },
        { QColor("#E1DAD4"), QColor("#EEE9E4"), QColor(198, 174, 158, 130), QColor(244, 222, 208, 175), QColor(255, 248, 242, 105), QColor(246, 232, 224, 55), QColor(48, 42, 36, 26), QColor("#1B1F24"), QColor("#4A515B"), QColor("#C05B32") }
    });

    // 4: Honey Pine -> Wild Peony Blush -> Golden Campfire
    m_suites.push_back({
        "Honey Pine -> Wild Peony Blush -> Golden Campfire",
        { QColor("#EBDAC4"), QColor("#F5E9D8"), QColor(220, 184, 134, 140), QColor(248, 224, 184, 190), QColor(255, 250, 238, 115), QColor(252, 236, 206, 65), QColor(65, 46, 24, 20), QColor("#362615"), QColor("#6A5338"), QColor("#946733") },
        { QColor("#E2D0C2"), QColor("#EDE0D4"), QColor(220, 170, 150, 140), QColor(252, 224, 185, 175), QColor(255, 238, 202, 80), QColor(250, 232, 215, 55), QColor(64, 42, 34, 30), QColor("#3A2520"), QColor("#74534B"), QColor("#A85D4E") },
        { QColor("#E3DDD5"), QColor("#F0EBE4"), QColor(205, 182, 150, 130), QColor(246, 228, 202, 175), QColor(255, 249, 240, 105), QColor(248, 236, 218, 55), QColor(48, 42, 36, 26), QColor("#1B1F24"), QColor("#4A515B"), QColor("#C87D28") }
    });

    // 5: Sandalwood -> Earthy Mauve Pink -> Spiced Paprika
    m_suites.push_back({
        "Sandalwood -> Earthy Mauve Pink -> Spiced Paprika",
        { QColor("#E7D9CB"), QColor("#F2E7DC"), QColor(212, 180, 150, 140), QColor(242, 218, 194, 190), QColor(255, 248, 238, 115), QColor(248, 230, 212, 65), QColor(62, 44, 28, 20), QColor("#33261A"), QColor("#665240"), QColor("#8A623F") },
        { QColor("#DECDC6"), QColor("#E9DCD6"), QColor(210, 162, 168, 140), QColor(248, 218, 195, 175), QColor(255, 234, 208, 80), QColor(246, 228, 220, 55), QColor(60, 40, 44, 30), QColor("#352228"), QColor("#6C4E56"), QColor("#8F5462") },
        { QColor("#E0DAD5"), QColor("#EDE8E3"), QColor(196, 172, 160, 130), QColor(242, 222, 210, 175), QColor(255, 248, 242, 105), QColor(246, 232, 224, 55), QColor(48, 42, 36, 26), QColor("#1B1F24"), QColor("#4A515B"), QColor("#BC5936") }
    });

    // 6: Pale Ash Wood -> Heather Lavender -> Apricot Twilight
    m_suites.push_back({
        "Pale Ash Wood -> Heather Lavender -> Apricot Twilight",
        { QColor("#E7DFD4"), QColor("#F2EBE1"), QColor(210, 190, 165, 140), QColor(240, 225, 204, 190), QColor(255, 250, 240, 115), QColor(246, 234, 218, 65), QColor(60, 48, 35, 20), QColor("#322A20"), QColor("#635645"), QColor("#846B4F") },
        { QColor("#DDD1D6"), QColor("#E9E0E3"), QColor(200, 172, 205, 140), QColor(248, 222, 198, 175), QColor(255, 236, 210, 80), QColor(242, 230, 238, 55), QColor(54, 42, 58, 30), QColor("#2E2336"), QColor("#60506B"), QColor("#785686") },
        { QColor("#E1DCD6"), QColor("#EEEAE5"), QColor(198, 178, 160, 130), QColor(244, 226, 210, 175), QColor(255, 248, 242, 105), QColor(246, 234, 224, 55), QColor(48, 42, 36, 26), QColor("#1B1F24"), QColor("#4A515B"), QColor("#C26E38") }
    });

    // 7: Raw Teak Wood -> Calming Wisteria -> Citrus Ember
    m_suites.push_back({
        "Raw Teak Wood -> Calming Wisteria -> Citrus Ember",
        { QColor("#E6D7C2"), QColor("#F2E6D4"), QColor(215, 180, 135, 140), QColor(244, 218, 180, 190), QColor(255, 248, 235, 115), QColor(248, 230, 202, 65), QColor(64, 46, 26, 20), QColor("#342616"), QColor("#675238"), QColor("#8E6535") },
        { QColor("#DDD8CB"), QColor("#E9E5D9"), QColor(195, 175, 205, 140), QColor(250, 225, 185, 175), QColor(255, 238, 200, 80), QColor(244, 232, 225, 55), QColor(52, 42, 54, 30), QColor("#2C2334"), QColor("#5C4F69"), QColor("#6A537E") },
        { QColor("#E3DDD4"), QColor("#F0EBE2"), QColor(206, 182, 148, 130), QColor(246, 228, 198, 175), QColor(255, 249, 238, 105), QColor(248, 236, 214, 55), QColor(48, 42, 36, 26), QColor("#1B1F24"), QColor("#4A515B"), QColor("#C97E20") }
    });

    // 8: Washed Birch -> Deep Plum Fig -> Desert Canyon
    m_suites.push_back({
        "Washed Birch -> Deep Plum Fig -> Desert Canyon",
        { QColor("#E9DDCF"), QColor("#F4E9DC"), QColor(215, 184, 148, 140), QColor(244, 222, 192, 190), QColor(255, 248, 238, 115), QColor(248, 232, 210, 65), QColor(64, 46, 30, 20), QColor("#33261A"), QColor("#665240"), QColor("#88623E") },
        { QColor("#DCCEC8"), QColor("#E9DDD8"), QColor(205, 168, 188, 140), QColor(248, 220, 195, 175), QColor(255, 234, 205, 80), QColor(246, 228, 230, 55), QColor(58, 38, 50, 30), QColor("#34212E"), QColor("#6A4D5F"), QColor("#7E4D6E") },
        { QColor("#E1DBD5"), QColor("#EEE9E3"), QColor(200, 174, 154, 130), QColor(244, 224, 206, 175), QColor(255, 248, 240, 105), QColor(246, 232, 220, 55), QColor(48, 42, 36, 26), QColor("#1B1F24"), QColor("#4A515B"), QColor("#C4602B") }
    });

    // 9: Coastal Driftwood -> Sea Slate Blue -> Smoked Marigold
    m_suites.push_back({
        "Coastal Driftwood -> Sea Slate Blue -> Smoked Marigold",
        { QColor("#E5DCD3"), QColor("#F0E8E1"), QColor(208, 185, 164, 140), QColor(238, 222, 205, 190), QColor(255, 248, 240, 115), QColor(244, 232, 220, 65), QColor(60, 46, 36, 20), QColor("#312822"), QColor("#63554B"), QColor("#826653") },
        { QColor("#D5D8CA"), QColor("#E2E6DA"), QColor(155, 185, 180, 140), QColor(248, 228, 185, 175), QColor(255, 238, 205, 80), QColor(235, 238, 225, 55), QColor(42, 52, 54, 30), QColor("#202F34"), QColor("#4C626C"), QColor("#487482") },
        { QColor("#E2DDD5"), QColor("#EFEAE2"), QColor(202, 180, 150, 130), QColor(246, 226, 200, 175), QColor(255, 248, 238, 105), QColor(248, 234, 216, 55), QColor(48, 42, 36, 26), QColor("#1B1F24"), QColor("#4A515B"), QColor("#C67922") }
    });

    // 10: Nordic Birch -> River Mist & Cornflower -> Baltic Amber
    m_suites.push_back({
        "Nordic Birch -> River Mist & Cornflower -> Baltic Amber",
        { QColor("#E7DDD0"), QColor("#F2E9DE"), QColor(214, 185, 152, 140), QColor(244, 222, 196, 190), QColor(255, 248, 238, 115), QColor(248, 232, 214, 65), QColor(62, 45, 30, 20), QColor("#32261B"), QColor("#655341"), QColor("#866341") },
        { QColor("#D7D9CB"), QColor("#E4E7DC"), QColor(160, 178, 200, 140), QColor(248, 226, 185, 175), QColor(255, 238, 202, 80), QColor(238, 236, 226, 55), QColor(44, 48, 58, 30), QColor("#222B38"), QColor("#4E5E74"), QColor("#4B6584") },
        { QColor("#E1DCD6"), QColor("#EEEAE4"), QColor(200, 176, 156, 130), QColor(244, 224, 208, 175), QColor(255, 248, 240, 105), QColor(246, 232, 220, 55), QColor(48, 42, 36, 26), QColor("#1B1F24"), QColor("#4A515B"), QColor("#C26A30") }
    });
}

QString SessionCadenceTracker::activeSuiteName() const {
    if (m_activeSuiteIndex >= 0 && m_activeSuiteIndex < static_cast<int>(m_suites.size())) {
        return m_suites[m_activeSuiteIndex].name;
    }
    return QStringLiteral("Natural Suite");
}

void SessionCadenceTracker::setActiveSuiteIndex(int idx) {
    const int clamped = std::clamp(idx, 0, static_cast<int>(m_suites.size() - 1));
    if (m_activeSuiteIndex == clamped) return;
    m_activeSuiteIndex = clamped;
    m_manualSuiteOverride = true;
    emit suiteChanged();
    emit paletteChanged();
}

void SessionCadenceTracker::advanceToNextCycleSuite() {
    m_activeSuiteIndex = (m_activeSuiteIndex + 1) % static_cast<int>(m_suites.size());
    emit suiteChanged();
    emit paletteChanged();
}

void SessionCadenceTracker::setSessionHorizon(double val) {
    const double clamped = std::clamp(val, 0.0, 1.0);
    if (std::abs(m_sessionHorizon - clamped) < 1e-4) return;
    m_sessionHorizon = clamped;
    m_manualHorizonOverride = true;
    emit horizonChanged();
    emit paletteChanged();
}

void SessionCadenceTracker::cycleHorizonPhase() {
    m_manualHorizonOverride = true;
    if (m_sessionHorizon < 0.35) {
        m_sessionHorizon = 0.50; // Noon (Day)
    } else if (m_sessionHorizon < 0.68) {
        m_sessionHorizon = 0.88; // Evening Orange
    } else {
        m_sessionHorizon = 0.12; // Morning Wood
        advanceToNextCycleSuite();
    }
    emit horizonChanged();
    emit paletteChanged();
}

void SessionCadenceTracker::resetSessionClock() {
    m_sessionClock.restart();
    m_manualHorizonOverride = false;
    m_sessionHorizon = 0.50;
    emit horizonChanged();
    emit paletteChanged();
}

void SessionCadenceTracker::recordUserActivity() {
    m_idleClock.restart();
    if (m_rainbowChromeActive || m_peripheralCueActive || m_peripheralOffsetY != 0.0 || m_peripheralLuminance != 0.0) {
        m_idleSeconds = 0.0;
        m_peripheralCueActive = false;
        m_peripheralOffsetY = 0.0;
        m_peripheralLuminance = 0.0;
        m_rainbowChromeActive = false;
        m_chromeStrikeRate = 0.0;
        emit cadenceUpdated();
        emit chromeStateChanged();
    }
}

void SessionCadenceTracker::onAppStateChanged(Qt::ApplicationState state) {
    const bool nowActive = (state == Qt::ApplicationActive);
    if (m_windowActive == nowActive) return;
    m_windowActive = nowActive;
    emit windowActiveChanged();
    emit paletteChanged();

    if (nowActive) {
        recordUserActivity();
        emit windowReEntered();
    }
}

void SessionCadenceTracker::onTick() {
    // 1. Five-minute continuous Day Cycle (300 seconds)
    constexpr double kDayCycleSec = 300.0;
    const double elapsedSec = static_cast<double>(m_sessionClock.elapsed()) / 1000.0;

    if (!m_manualHorizonOverride) {
        const double cycleProgress = std::fmod(elapsedSec, kDayCycleSec) / kDayCycleSec;
        const int calculatedSuiteIdx = static_cast<int>(elapsedSec / kDayCycleSec) % static_cast<int>(m_suites.size());

        if (!m_manualSuiteOverride && calculatedSuiteIdx != m_activeSuiteIndex) {
            m_activeSuiteIndex = calculatedSuiteIdx;
            emit suiteChanged();
        }

        if (std::abs(cycleProgress - m_sessionHorizon) >= 0.003) {
            m_sessionHorizon = cycleProgress;
            emit horizonChanged();
            emit paletteChanged();
        }
    }

    // 2. Celestial Sun Physics (Left Morning -> Overhead Zenith Noon -> Right Evening Sunset)
    // Ray angle sweeps from 180 (left) -> 90 (overhead) -> 0 (right)
    m_sunAngleDeg = 180.0 - m_sessionHorizon * 180.0;
    m_sunIntensity = 0.40 + std::sin(m_sessionHorizon * M_PI) * 0.38;

    const double rad = m_sunAngleDeg * (M_PI / 180.0);
    m_shadowOffsetX = -std::cos(rad) * 12.0;
    m_shadowOffsetY = std::max(3.0, std::sin(rad) * 12.0);
    emit lightingUpdated();

    // 3. Rainbow Chrome Idle Sky-Strike System
    // Triggers after 2s idle, ramps to 5.0 strikes/sec at 180s (3 minutes)
    m_idleSeconds = static_cast<double>(m_idleClock.elapsed()) / 1000.0;
    if (m_idleSeconds >= 2.0) {
        if (!m_rainbowChromeActive) {
            m_rainbowChromeActive = true;
            m_chromeStrikeTimer.restart();
        }

        if (m_idleSeconds < 180.0) {
            const double ramp = std::pow((m_idleSeconds - 2.0) / 178.0, 1.35);
            m_chromeStrikeRate = 0.2 + ramp * 4.8;
        } else {
            m_chromeStrikeRate = 5.0; // Maximum ceiling at 3 minutes!
        }
        emit chromeStateChanged();

        const double intervalMs = (1.0 / m_chromeStrikeRate) * 1000.0;
        if (m_chromeStrikeTimer.elapsed() >= intervalMs) {
            m_chromeStrikeTimer.restart();
            m_lastTargetCardIndex = (m_lastTargetCardIndex + 1) % 4;
            emit chromeStrikeFired(m_lastTargetCardIndex);
        }
    } else if (m_rainbowChromeActive) {
        m_rainbowChromeActive = false;
        m_chromeStrikeRate = 0.0;
        emit chromeStateChanged();
    }
}

void SessionCadenceTracker::notifyFrameSwapped() {
    ++m_frameCount;
    const qint64 elapsedMs = m_frameClock.elapsed();
    if (elapsedMs >= 500) {
        m_currentFps = std::clamp((static_cast<double>(m_frameCount) * 1000.0) / static_cast<double>(elapsedMs), 1.0, 240.0);
        m_frameTimeMs = 1000.0 / m_currentFps;
        m_frameCount = 0;
        m_frameClock.restart();
        emit telemetryUpdated();
    }
}

QColor SessionCadenceTracker::lerpColor(const QColor& a, const QColor& b, double t) {
    const double clamped = std::clamp(t, 0.0, 1.0);
    return QColor::fromRgbF(
        static_cast<float>(a.redF() + (b.redF() - a.redF()) * clamped),
        static_cast<float>(a.greenF() + (b.greenF() - a.greenF()) * clamped),
        static_cast<float>(a.blueF() + (b.blueF() - a.blueF()) * clamped),
        static_cast<float>(a.alphaF() + (b.alphaF() - a.alphaF()) * clamped)
    );
}

QColor SessionCadenceTracker::desaturateColor(const QColor& c, double factor) {
    float h = 0.0f, s = 0.0f, l = 0.0f, a = 1.0f;
    c.getHslF(&h, &s, &l, &a);
    s = static_cast<float>(s * std::clamp(1.0 - factor, 0.0, 1.0));
    return QColor::fromHslF(h < 0.0f ? 0.0f : h, s, l, a);
}

// Active suite phase interpolation
QColor SessionCadenceTracker::surfaceColor() const {
    const auto& s = m_suites[m_activeSuiteIndex];
    QColor c = (m_sessionHorizon < 0.5)
        ? lerpColor(s.morning.surface, s.day.surface, m_sessionHorizon * 2.0)
        : lerpColor(s.day.surface, s.evening.surface, (m_sessionHorizon - 0.5) * 2.0);
    return m_windowActive ? c : desaturateColor(c, 0.25);
}

QColor SessionCadenceTracker::elevatedCardColor() const {
    const auto& s = m_suites[m_activeSuiteIndex];
    QColor c = (m_sessionHorizon < 0.5)
        ? lerpColor(s.morning.elevatedCard, s.day.elevatedCard, m_sessionHorizon * 2.0)
        : lerpColor(s.day.elevatedCard, s.evening.elevatedCard, (m_sessionHorizon - 0.5) * 2.0);
    return m_windowActive ? c : desaturateColor(c, 0.25);
}

QColor SessionCadenceTracker::specularRimColor() const {
    const auto& s = m_suites[m_activeSuiteIndex];
    QColor c = (m_sessionHorizon < 0.5)
        ? lerpColor(s.morning.specularRim, s.day.specularRim, m_sessionHorizon * 2.0)
        : lerpColor(s.day.specularRim, s.evening.specularRim, (m_sessionHorizon - 0.5) * 2.0);
    return m_windowActive ? c : desaturateColor(c, 0.35);
}

QColor SessionCadenceTracker::keyLightTint() const {
    const auto& s = m_suites[m_activeSuiteIndex];
    return (m_sessionHorizon < 0.5)
        ? lerpColor(s.morning.keyLightTint, s.day.keyLightTint, m_sessionHorizon * 2.0)
        : lerpColor(s.day.keyLightTint, s.evening.keyLightTint, (m_sessionHorizon - 0.5) * 2.0);
}

QColor SessionCadenceTracker::topRightHighlightColor() const {
    const auto& s = m_suites[m_activeSuiteIndex];
    QColor c = (m_sessionHorizon < 0.5)
        ? lerpColor(s.morning.topRightHighlight, s.day.topRightHighlight, m_sessionHorizon * 2.0)
        : lerpColor(s.day.topRightHighlight, s.evening.topRightHighlight, (m_sessionHorizon - 0.5) * 2.0);
    return m_windowActive ? c : desaturateColor(c, 0.35);
}

QColor SessionCadenceTracker::cardSheenColor() const {
    const auto& s = m_suites[m_activeSuiteIndex];
    return (m_sessionHorizon < 0.5)
        ? lerpColor(s.morning.cardSheen, s.day.cardSheen, m_sessionHorizon * 2.0)
        : lerpColor(s.day.cardSheen, s.evening.cardSheen, (m_sessionHorizon - 0.5) * 2.0);
}

QColor SessionCadenceTracker::occludedRimColor() const {
    const auto& s = m_suites[m_activeSuiteIndex];
    return (m_sessionHorizon < 0.5)
        ? lerpColor(s.morning.occludedRim, s.day.occludedRim, m_sessionHorizon * 2.0)
        : lerpColor(s.day.occludedRim, s.evening.occludedRim, (m_sessionHorizon - 0.5) * 2.0);
}

QColor SessionCadenceTracker::accentColor() const {
    const auto& s = m_suites[m_activeSuiteIndex];
    return (m_sessionHorizon < 0.5)
        ? lerpColor(s.morning.accent, s.day.accent, m_sessionHorizon * 2.0)
        : lerpColor(s.day.accent, s.evening.accent, (m_sessionHorizon - 0.5) * 2.0);
}

QColor SessionCadenceTracker::textPrimaryColor() const {
    const auto& s = m_suites[m_activeSuiteIndex];
    return (m_sessionHorizon < 0.5)
        ? lerpColor(s.morning.textPrimary, s.day.textPrimary, m_sessionHorizon * 2.0)
        : lerpColor(s.day.textPrimary, s.evening.textPrimary, (m_sessionHorizon - 0.5) * 2.0);
}

QColor SessionCadenceTracker::textSecondaryColor() const {
    const auto& s = m_suites[m_activeSuiteIndex];
    return (m_sessionHorizon < 0.5)
        ? lerpColor(s.morning.textSecondary, s.day.textSecondary, m_sessionHorizon * 2.0)
        : lerpColor(s.day.textSecondary, s.evening.textSecondary, (m_sessionHorizon - 0.5) * 2.0);
}

bool SessionCadenceTracker::isDarkPhase() const {
    return surfaceColor().lightnessF() < 0.48;
}

} // namespace ClinicalCore
