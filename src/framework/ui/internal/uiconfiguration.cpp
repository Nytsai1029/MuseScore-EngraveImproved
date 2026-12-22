/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore BVBA and others
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
#include "uiconfiguration.h"
#include "global/configreader.h"

#include "async/async.h"
#include "settings.h"
#include "themeconverter.h"

#include <QFile>
#include <QFontDatabase>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QScreen>
#include <QSettings>

#ifdef Q_OS_WIN
#include <QOperatingSystemVersion>
#endif

#include "muse_framework_config.h"

#include "log.h"

using namespace Qt::Literals;
using namespace muse;
using namespace muse::ui;
using namespace muse::async;

static const Settings::Key UI_THEMES_KEY("ui", "ui/application/themes");
static const Settings::Key UI_CURRENT_SKIN_CODE_KEY("ui", "ui/application/currentSkinCode");
//! NOTE See AppShellConfiguration: the first one is all that the versions before "default_skin" wrote
static const Settings::Key OLD_FIRST_LAUNCH_SETUP_KEY("appshell", "application/hasCompletedFirstLaunchSetup");
static const Settings::Key FIRST_LAUNCH_SETUP_KEY("appshell", "application/hasCompletedFirstLaunchSetupEI");
static const Settings::Key UI_CURRENT_THEME_CODE_KEY("ui", "ui/application/currentThemeCode");
static const Settings::Key UI_CUSTOM_COLORS_KEY("ui", "ui/application/customColors");
static const Settings::Key UI_FOLLOW_SYSTEM_THEME_KEY("ui", "ui/application/followSystemTheme");
static const Settings::Key UI_GLASS_APPEARANCE_KEY("ui", "ui/application/glassAppearance");
static const std::string GLASS_APPEARANCE_STANDARD("standard");
static const std::string GLASS_APPEARANCE_TINTED("tinted");
static const Settings::Key UI_FONT_FAMILY_KEY("ui", "ui/theme/fontFamily");
static const Settings::Key UI_FONT_SIZE_KEY("ui", "ui/theme/fontSize");
static const Settings::Key UI_ICONS_FONT_FAMILY_KEY("ui", "ui/theme/iconsFontFamily");
static const Settings::Key UI_MUSICAL_FONT_FAMILY_KEY("ui", "ui/theme/musicalFontFamily");
static const Settings::Key UI_MUSICAL_FONT_SIZE_KEY("ui", "ui/theme/musicalFontSize");
static const Settings::Key UI_MUSICAL_TEXT_FONT_FAMILY_KEY("ui", "ui/theme/musicalTextFontFamily");
static const Settings::Key UI_MUSICAL_TEXT_FONT_SIZE_KEY("ui", "ui/theme/musicalTextFontSize");

static const QString WINDOW_GEOMETRY_KEY("window");

#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
static const int FLICKABLE_MAX_VELOCITY = 4000;
#else
static const int FLICKABLE_MAX_VELOCITY = 1500;
#endif

static const int TOOLTIP_DELAY = 500;

// read custom colors saved by Qt < 6.9
// see: https://github.com/qt/qtbase/blob/v6.2.4/src/gui/kernel/qplatformdialoghelper.cpp#L292-L302
static std::vector<Val> readLegacyCustomColors()
{
    constexpr size_t customColorCount = 16;

    QSettings settings(QSettings::UserScope, u"QtProject"_s);
    std::vector<Val> legacyValues(customColorCount, Val(QColorConstants::White));
    for (size_t i = 0; i < customColorCount; ++i) {
        const QVariant value = settings.value(u"Qt/customColors/"_s + QString::number(i));
        if (value.isValid()) {
            legacyValues[i] = Val(QColor::fromRgb(value.toUInt()));
        }
    }

    return legacyValues;
}

//! NOTE The modified themes are stored as whole snapshots, so each skin needs its own storage
static Settings::Key themesKey(const SkinCode& skinCode)
{
    if (skinCode == DEFAULT_SKIN_CODE) {
        return UI_THEMES_KEY;
    }

    return Settings::Key("ui", "ui/application/themes_" + skinCode);
}

static QString themeConfigPath(const SkinCode& skinCode, const ThemeCode& themeCode)
{
    const QString themeCodeStr = QString::fromStdString(themeCode);

    if (skinCode != DEFAULT_SKIN_CODE) {
        const QString skinPath = QString(":/configs/skins/%1/%2.cfg").arg(QString::fromStdString(skinCode), themeCodeStr);
        if (QFile::exists(skinPath)) {
            return skinPath;
        }
    }

    return QString(":/configs/%1.cfg").arg(themeCodeStr);
}

void UiConfiguration::init()
{
    m_config = ConfigReader::read(":/configs/ui.cfg");

    m_skins = { DEFAULT_SKIN_CODE };
    for (const Val& skinCode : m_config.value("skins").toList()) {
        m_skins.push_back(skinCode.toString());
    }

    for (const Val& skinCode : m_config.value("skins_requiring_restart").toList()) {
        m_skinsRequiringRestart.push_back(skinCode.toString());
    }

    const bool isSkinStored = !settings()->value(UI_CURRENT_SKIN_CODE_KEY).isNull();
    settings()->setDefaultValue(UI_CURRENT_SKIN_CODE_KEY, m_config.value("default_skin", Val(DEFAULT_SKIN_CODE)));

    //! NOTE An install from before "default_skin" where no skin was ever chosen keeps the one it had
    if (!isSkinStored && settings()->value(OLD_FIRST_LAUNCH_SETUP_KEY).toBool()
        && !settings()->value(FIRST_LAUNCH_SETUP_KEY).toBool()) {
        settings()->setLocalValue(UI_CURRENT_SKIN_CODE_KEY, Val(DEFAULT_SKIN_CODE));
    }

    //! NOTE The skin in effect is the one which was selected when the app started
    m_currentSkin = selectedSkin();

    settings()->setDefaultValue(UI_CURRENT_THEME_CODE_KEY, Val(LIGHT_THEME_CODE));
    settings()->setDefaultValue(UI_CUSTOM_COLORS_KEY, Val(readLegacyCustomColors()));
    settings()->setDefaultValue(UI_FOLLOW_SYSTEM_THEME_KEY, Val(false));
    settings()->setDefaultValue(UI_GLASS_APPEARANCE_KEY, Val(GLASS_APPEARANCE_STANDARD));
    settings()->setDefaultValue(UI_FONT_FAMILY_KEY, Val(defaultFontFamily()));
    settings()->setDefaultValue(UI_FONT_SIZE_KEY, Val(defaultFontSize()));
    settings()->setDefaultValue(UI_ICONS_FONT_FAMILY_KEY, Val("MusescoreIcon"));
    settings()->setDefaultValue(UI_MUSICAL_FONT_FAMILY_KEY, Val("Leland"));
    settings()->setDefaultValue(UI_MUSICAL_FONT_SIZE_KEY, Val(24));
    settings()->setDefaultValue(UI_MUSICAL_TEXT_FONT_FAMILY_KEY, Val("Leland Text"));
    settings()->setDefaultValue(UI_MUSICAL_TEXT_FONT_SIZE_KEY, Val(defaultFontSize()));

    for (const SkinCode& skinCode : m_skins) {
        const Settings::Key key = themesKey(skinCode);
        settings()->setDefaultValue(key, Val(""));

        settings()->valueChanged(key).onReceive(this, [this, skinCode](const Val&) {
            if (skinCode != currentSkin()) {
                return;
            }

            updateThemes();
            notifyAboutCurrentThemeChanged();
        });
    }

    settings()->valueChanged(UI_CURRENT_SKIN_CODE_KEY).onReceive(this, [this](const Val&) {
        onSelectedSkinChanged();
    });

    settings()->valueChanged(UI_CURRENT_THEME_CODE_KEY).onReceive(this, [this](const Val&) {
        notifyAboutCurrentThemeChanged();
    });

    settings()->valueChanged(UI_FOLLOW_SYSTEM_THEME_KEY).onReceive(this, [this](const Val& val) {
        m_isFollowSystemTheme.set(val.toBool());
        updateSystemThemeListeningStatus();
    });

    settings()->valueChanged(UI_GLASS_APPEARANCE_KEY).onReceive(this, [this](const Val& val) {
        const std::string appearance = val.toString() == GLASS_APPEARANCE_TINTED
                                       ? GLASS_APPEARANCE_TINTED
                                       : GLASS_APPEARANCE_STANDARD;
        m_glassAppearance.set(appearance);
    });

    settings()->valueChanged(UI_FONT_FAMILY_KEY).onReceive(this, [this](const Val&) {
        m_fontChanged.notify();
    });

    settings()->valueChanged(UI_FONT_SIZE_KEY).onReceive(this, [this](const Val&) {
        m_fontChanged.notify();
        m_iconsFontChanged.notify();
    });

    settings()->valueChanged(UI_ICONS_FONT_FAMILY_KEY).onReceive(this, [this](const Val&) {
        m_iconsFontChanged.notify();
    });

    settings()->valueChanged(UI_MUSICAL_FONT_FAMILY_KEY).onReceive(this, [this](const Val&) {
        m_musicalFontChanged.notify();
    });

    settings()->valueChanged(UI_MUSICAL_FONT_SIZE_KEY).onReceive(this, [this](const Val&) {
        m_musicalFontChanged.notify();
    });

    m_uiArrangement.stateChanged(WINDOW_GEOMETRY_KEY).onNotify(this, [this]() {
        m_windowGeometryChanged.notify();
    });

    correctUserFontIfNeeded();

    if (platformTheme()) {
        platformTheme()->platformAccessibilityChanged().onNotify(this, [this]() {
            m_accessibilityChanged.notify();
        });
        platformTheme()->startAccessibilityListening();
    }

    initThemes();
}

void UiConfiguration::load()
{
    m_uiArrangement.load();
}

void UiConfiguration::deinit()
{
    if (platformTheme()) {
        platformTheme()->stopListening();
        platformTheme()->stopAccessibilityListening();
    }
}

std::vector<SkinCode> UiConfiguration::skins() const
{
    return m_skins;
}

SkinCode UiConfiguration::currentSkin() const
{
    return m_currentSkin;
}

void UiConfiguration::setCurrentSkin(const SkinCode& skinCode)
{
    settings()->setSharedValue(UI_CURRENT_SKIN_CODE_KEY, Val(skinCode));
}

muse::async::Notification UiConfiguration::currentSkinChanged() const
{
    return m_currentSkinChanged;
}

SkinCode UiConfiguration::selectedSkin() const
{
    SkinCode skinCode = settings()->value(UI_CURRENT_SKIN_CODE_KEY).toString();
    if (std::find(m_skins.begin(), m_skins.end(), skinCode) == m_skins.end()) {
        return DEFAULT_SKIN_CODE;
    }

    return skinCode;
}

muse::async::Notification UiConfiguration::selectedSkinChanged() const
{
    return m_selectedSkinChanged;
}

bool UiConfiguration::skinRequiresRestart(const SkinCode& skinCode) const
{
    return std::find(m_skinsRequiringRestart.begin(), m_skinsRequiringRestart.end(), skinCode) != m_skinsRequiringRestart.end();
}

void UiConfiguration::onSelectedSkinChanged()
{
    const SkinCode newSkin = selectedSkin();

    //! NOTE Some skins build the window from other pages and toolbars, so they can be applied (or left) only at startup.
    //! Until then the skin in effect stays as it is
    const bool canApplyNow = !skinRequiresRestart(newSkin) && !skinRequiresRestart(m_currentSkin);

    if (newSkin != m_currentSkin && canApplyNow) {
        m_currentSkin = newSkin;
        onCurrentSkinChanged();
    }

    m_selectedSkinChanged.notify();
}

void UiConfiguration::onCurrentSkinChanged()
{
    //! NOTE updateThemes() only overlays the modified themes, so drop the themes of the previous skin first
    m_themes.clear();
    for (const ThemeCode& codeKey : allStandardThemeCodes()) {
        m_themes.push_back(makeStandardTheme(codeKey));
    }

    updateThemes();

    //! NOTE Notify about the skin first, so that the current arrangement of the docks can be saved
    //! before the pages start to apply the default arrangement of the new skin
    m_currentSkinChanged.notify();
    notifyAboutCurrentThemeChanged();
}

void UiConfiguration::initThemes()
{
    m_isFollowSystemTheme.val = settings()->value(UI_FOLLOW_SYSTEM_THEME_KEY).toBool();

    const std::string storedGlassAppearance = settings()->value(UI_GLASS_APPEARANCE_KEY).toString();
    m_glassAppearance.val = storedGlassAppearance == GLASS_APPEARANCE_TINTED
                            ? GLASS_APPEARANCE_TINTED
                            : GLASS_APPEARANCE_STANDARD;

    platformTheme()->platformThemeChanged().onNotify(this, [this]() {
        synchThemeWithSystemIfNecessary();
    });

    updateSystemThemeListeningStatus();

    for (const ThemeCode& codeKey : allStandardThemeCodes()) {
        m_themes.push_back(makeStandardTheme(codeKey));
    }

    updateThemes();
    updateCurrentTheme();
}

void UiConfiguration::correctUserFontIfNeeded()
{
    QString userFontFamily = QString::fromStdString(fontFamily());
    if (!QFontDatabase::hasFamily(userFontFamily)) {
        std::string fallbackFontFamily = defaultFontFamily();
        LOGI() << "The user font " << userFontFamily << " is missing, we will use the fallback font " << fallbackFontFamily;

        setFontFamily(fallbackFontFamily);
    }
}

void UiConfiguration::updateCurrentTheme()
{
    ThemeCode currentCodeKey = currentThemeCodeKey();

    for (size_t i = 0; i < m_themes.size(); ++i) {
        if (m_themes[i].codeKey == currentCodeKey) {
            m_currentThemeIndex = i;
            break;
        }
    }

    platformTheme()->applyPlatformStyleOnAppForTheme(currentCodeKey);
}

void UiConfiguration::updateThemes()
{
    ThemeList modifiedThemes = readThemes();

    if (modifiedThemes.empty()) {
        m_themes.clear();
        for (const ThemeCode& codeKey : allStandardThemeCodes()) {
            m_themes.push_back(makeStandardTheme(codeKey));
        }

        return;
    }

    for (ThemeInfo& theme: m_themes) {
        auto it = std::find_if(modifiedThemes.begin(), modifiedThemes.end(), [theme](const ThemeInfo& modifiedTheme) {
            return modifiedTheme.codeKey == theme.codeKey;
        });

        bool isModified = it != modifiedThemes.end();
        if (!isModified) {
            continue;
        }

        //! NOTE: a modified theme overrides only the values which it contains,
        //! so the values which have been added to the standard themes since it was saved are kept
        theme.title = it->title;

        for (auto valueIt = it->values.constBegin(); valueIt != it->values.constEnd(); ++valueIt) {
            if (valueIt.key() != UNKNOWN) {
                theme.values[valueIt.key()] = valueIt.value();
            }
        }
    }
}

bool UiConfiguration::isFollowSystemThemeAvailable() const
{
    return platformTheme()->isFollowSystemThemeAvailable();
}

ValNt<bool> UiConfiguration::isFollowSystemTheme() const
{
    return m_isFollowSystemTheme;
}

void UiConfiguration::setFollowSystemTheme(bool follow)
{
    settings()->setSharedValue(UI_FOLLOW_SYSTEM_THEME_KEY, Val(follow));
}

bool UiConfiguration::isReduceTransparency() const
{
    return platformTheme() ? platformTheme()->isReduceTransparencyEnabled() : false;
}

bool UiConfiguration::isIncreaseContrast() const
{
    return platformTheme() ? platformTheme()->isIncreaseContrastEnabled() : false;
}

bool UiConfiguration::isReduceMotion() const
{
    return platformTheme() ? platformTheme()->isReduceMotionEnabled() : false;
}

async::Notification UiConfiguration::accessibilityChanged() const
{
    return m_accessibilityChanged;
}

ValNt<std::string> UiConfiguration::glassAppearance() const
{
    return m_glassAppearance;
}

void UiConfiguration::setGlassAppearance(const std::string& appearance)
{
    const std::string normalized = appearance == GLASS_APPEARANCE_TINTED
                                   ? GLASS_APPEARANCE_TINTED
                                   : GLASS_APPEARANCE_STANDARD;
    settings()->setSharedValue(UI_GLASS_APPEARANCE_KEY, Val(normalized));
}

void UiConfiguration::updateSystemThemeListeningStatus()
{
    if (isFollowSystemTheme().val) {
        platformTheme()->startListening();
        synchThemeWithSystemIfNecessary();
    } else {
        platformTheme()->stopListening();
    }
}

void UiConfiguration::synchThemeWithSystemIfNecessary()
{
    if (!m_isFollowSystemTheme.val) {
        return;
    }

    doSetIsDarkMode(platformTheme()->isSystemThemeDark());
}

void UiConfiguration::notifyAboutCurrentThemeChanged()
{
    updateCurrentTheme();
    m_currentThemeChanged.notify();
}

ThemeInfo UiConfiguration::makeStandardTheme(const ThemeCode& codeKey) const
{
    ThemeInfo theme;
    theme.codeKey = codeKey;

    Config config = ConfigReader::read(themeConfigPath(currentSkin(), codeKey));

    theme.values = {
        { BACKGROUND_PRIMARY_COLOR, config.value("background_primary_color").toQString() },
        { BACKGROUND_SECONDARY_COLOR, config.value("background_secondary_color").toQString() },
        { BACKGROUND_TERTIARY_COLOR, config.value("background_tertiary_color").toQString() },
        { BACKGROUND_QUARTERNARY_COLOR, config.value("background_quarternary_color").toQString() },
        { POPUP_BACKGROUND_COLOR, config.value("popup_background_color").toQString() },
        { PROJECT_TAB_COLOR, config.value("project_tab_color").toQString() },
        { TEXT_FIELD_COLOR, config.value("text_field_color").toQString() },
        { ACCENT_COLOR, config.value("accent_color").toQString() },
        { STROKE_COLOR, config.value("stroke_color").toQString() },
        { STROKE_SECONDARY_COLOR, config.value("stroke_secondary_color").toQString() },
        { BUTTON_COLOR, config.value("button_color").toQString() },
        { FONT_PRIMARY_COLOR, config.value("font_primary_color").toQString() },
        { FONT_SECONDARY_COLOR, config.value("font_secondary_color").toQString() },
        { LINK_COLOR, config.value("link_color").toQString() },
        { FOCUS_COLOR, config.value("focus_color").toQString() },
        { WHITE_COLOR, config.value("white_color").toQString() },
        { BLACK_COLOR, config.value("black_color").toQString() },
        { PLAY_COLOR, config.value("play_color").toQString() },
        { RECORD_COLOR, config.value("record_color").toQString() },
        { CANVAS_BACKGROUND_COLOR, config.value("canvas_background_color").toQString() },
        { CANVAS_BACKGROUND_GRADIENT_COLOR, config.value("canvas_background_gradient_color").toQString() },
        { CONTROL_BORDER_COLOR, config.value("control_border_color").toQString() },

        { BORDER_WIDTH, config.value("border_width").toDouble() },
        { NAVIGATION_CONTROL_BORDER_WIDTH, config.value("navigation_control_border_width").toDouble() },
        { CONTROL_HEIGHT, config.value("control_height").toDouble() },
        { CONTROL_RADIUS, config.value("control_radius").toDouble() },

        { ACCENT_OPACITY_NORMAL, config.value("accent_opacity_normal").toDouble() },
        { ACCENT_OPACITY_HOVER, config.value("accent_opacity_hover").toDouble() },
        { ACCENT_OPACITY_HIT, config.value("accent_opacity_hit").toDouble() },

        { BUTTON_OPACITY_NORMAL, config.value("button_opacity_normal").toDouble() },
        { BUTTON_OPACITY_HOVER, config.value("button_opacity_hover").toDouble() },
        { BUTTON_OPACITY_HIT, config.value("button_opacity_hit").toDouble() },

        { ITEM_OPACITY_DISABLED, config.value("item_opacity_disabled").toDouble() },

        { JOINED_BUTTON_GROUPS, config.value("joined_button_groups").toBool() },
        { FILLED_CHECK_BOXES, config.value("filled_check_boxes").toBool() },
        { SOLID_ACCENT_BUTTONS, config.value("solid_accent_buttons").toBool() },
        { RAISED_CHECKED_SEGMENTS, config.value("raised_checked_segments").toBool() }
    };

    return theme;
}

ThemeList UiConfiguration::readThemes() const
{
    TRACEFUNC;

    ThemeList result;

    QByteArray json = QByteArray::fromStdString(settings()->value(themesKey(currentSkin())).toString());
    if (json.isEmpty()) {
        return result;
    }

    QJsonParseError err;
    QJsonDocument jsodDoc = QJsonDocument::fromJson(json, &err);
    if (err.error != QJsonParseError::NoError) {
        LOGE() << "Couldn't read themes: " << err.errorString();
        return result;
    }

    if (!jsodDoc.isArray()) {
        return result;
    }

    QVariantList objList = jsodDoc.array().toVariantList();

    for (const QVariant& themeObj: objList) {
        result.push_back(ThemeConverter::fromMap(themeObj.toMap()));
    }

    return result;
}

void UiConfiguration::writeThemes(const ThemeList& themes)
{
    TRACEFUNC;

    QJsonArray jsonArray;
    for (const ThemeInfo& theme : themes) {
        QVariantMap map = ThemeConverter::toMap(theme);
        jsonArray << QJsonObject::fromVariantMap(map);
    }

    QJsonDocument jsonDoc(jsonArray);

    Val value(jsonDoc.toJson(QJsonDocument::Compact).constData());
    settings()->setSharedValue(themesKey(currentSkin()), value);
}

ThemeList UiConfiguration::themes() const
{
    return m_themes;
}

QStringList UiConfiguration::possibleAccentColors() const
{
    static const QStringList lightAccentColors {
        "#F28585",
        "#EDB17A",
        "#E0CC87",
        "#8BC9C5",
        "#70AFEA",
        "#A09EEF",
        "#DBA0C7"
    };

    static const QStringList darkAccentColors {
        "#F25555",
        "#E1720B",
        "#AC8C1A",
        "#27A341",
        "#2093FE",
        "#926BFF",
        "#E454C4"
    };

    //! NOTE A skin may offer its own accent colors
    const QStringList skinAccentColors = accentColorsOfCurrentSkin(isDarkMode() ? DARK_THEME_CODE : LIGHT_THEME_CODE);
    if (!skinAccentColors.isEmpty()) {
        return skinAccentColors;
    }

    if (isDarkMode()) {
        return darkAccentColors;
    }

    return lightAccentColors;
}

QStringList UiConfiguration::accentColorsOfCurrentSkin(const ThemeCode& themeCode) const
{
    const SkinCode skinCode = currentSkin();
    if (skinCode == DEFAULT_SKIN_CODE) {
        return {};
    }

    const QString cacheKey = QString::fromStdString(skinCode + "/" + themeCode);

    auto it = m_skinAccentColors.constFind(cacheKey);
    if (it != m_skinAccentColors.constEnd()) {
        return it.value();
    }

    QStringList colors;
    const Config config = ConfigReader::read(themeConfigPath(skinCode, themeCode));
    for (const Val& color : config.value("accent_colors").toList()) {
        colors << color.toQString();
    }

    m_skinAccentColors.insert(cacheKey, colors);

    return colors;
}

QStringList UiConfiguration::possibleFontFamilies() const
{
    QStringList allFonts = QFontDatabase::families();
    for (const QString& fontFamily : m_nonTextFonts) {
        allFonts.removeAll(fontFamily);
    }
    return allFonts;
}

void UiConfiguration::setNonTextFonts(const QStringList& fontFamilies)
{
    m_nonTextFonts = fontFamilies;
}

void UiConfiguration::resetThemes()
{
    m_themes.clear();
    for (const ThemeCode& codeKey : allStandardThemeCodes()) {
        m_themes.push_back(makeStandardTheme(codeKey));
    }

    writeThemes(m_themes);

    notifyAboutCurrentThemeChanged();
}

const ThemeInfo& UiConfiguration::currentTheme() const
{
    return m_themes[m_currentThemeIndex];
}

ThemeCode UiConfiguration::currentThemeCodeKey() const
{
    ThemeCode preferredThemeCode = settings()->value(UI_CURRENT_THEME_CODE_KEY).toString();
    return preferredThemeCode.empty() ? LIGHT_THEME_CODE : preferredThemeCode;
}

bool UiConfiguration::isDarkMode() const
{
    return isDarkTheme(currentThemeCodeKey());
}

void UiConfiguration::setIsDarkMode(bool dark)
{
    setFollowSystemTheme(false);

    doSetIsDarkMode(dark);
}

void UiConfiguration::doSetIsDarkMode(bool dark)
{
    if (isHighContrast()) {
        doSetCurrentTheme(dark ? HIGH_CONTRAST_BLACK_THEME_CODE : HIGH_CONTRAST_WHITE_THEME_CODE);
    } else {
        doSetCurrentTheme(dark ? DARK_THEME_CODE : LIGHT_THEME_CODE);
    }
}

bool UiConfiguration::isHighContrast() const
{
    return isHighContrastTheme(currentThemeCodeKey());
}

void UiConfiguration::setIsHighContrast(bool highContrast)
{
    if (isDarkMode()) {
        doSetCurrentTheme(highContrast ? HIGH_CONTRAST_BLACK_THEME_CODE : DARK_THEME_CODE);
    } else {
        doSetCurrentTheme(highContrast ? HIGH_CONTRAST_WHITE_THEME_CODE : LIGHT_THEME_CODE);
    }
}

void UiConfiguration::setCurrentTheme(const ThemeCode& themeCode)
{
    setFollowSystemTheme(false);

    doSetCurrentTheme(themeCode);
}

void UiConfiguration::doSetCurrentTheme(const ThemeCode& themeCode)
{
    settings()->setSharedValue(UI_CURRENT_THEME_CODE_KEY, Val(themeCode));
}

void UiConfiguration::setCurrentThemeStyleValue(ThemeStyleKey key, const Val& val)
{
    ThemeInfo& currentTheme = m_themes[m_currentThemeIndex];
    currentTheme.values[key] = val.toQVariant();

    ThemeList modifiedThemes = readThemes();

    auto it = std::find_if(modifiedThemes.begin(), modifiedThemes.end(), [currentTheme](const ThemeInfo& theme) {
        return theme.codeKey == currentTheme.codeKey;
    });

    if (it != modifiedThemes.end()) {
        modifiedThemes.erase(it);
    }

    modifiedThemes.push_back(currentTheme);
    writeThemes(modifiedThemes);
}

muse::async::Notification UiConfiguration::currentThemeChanged() const
{
    return m_currentThemeChanged;
}

std::string UiConfiguration::fontFamily() const
{
    return settings()->value(UI_FONT_FAMILY_KEY).toString();
}

void UiConfiguration::setFontFamily(const std::string& family)
{
    settings()->setSharedValue(UI_FONT_FAMILY_KEY, Val(family));
}

int UiConfiguration::fontSize(FontSizeType type) const
{
    int bodyFontSize = settings()->value(UI_FONT_SIZE_KEY).toInt();

    /*
     * DEFAULT SIZE:
     * body: 12
     * body large: 14
     * tab: 16
     * header: 22
     * title: 32
     */
    switch (type) {
    case FontSizeType::BODY: return bodyFontSize;
    case FontSizeType::BODY_LARGE: return bodyFontSize + bodyFontSize / 6;
    case FontSizeType::TAB: return bodyFontSize + bodyFontSize / 3;
    case FontSizeType::HEADER: return bodyFontSize + bodyFontSize / 1.2;
    case FontSizeType::TITLE: return bodyFontSize + bodyFontSize / 0.6;
    }

    return bodyFontSize;
}

void UiConfiguration::setBodyFontSize(int size)
{
    settings()->setSharedValue(UI_FONT_SIZE_KEY, Val(size));
}

muse::async::Notification UiConfiguration::fontChanged() const
{
    return m_fontChanged;
}

std::string UiConfiguration::iconsFontFamily() const
{
    return settings()->value(UI_ICONS_FONT_FAMILY_KEY).toString();
}

int UiConfiguration::iconsFontSize(IconSizeType type) const
{
    int bodyFontSize = fontSize(FontSizeType::BODY) + 4;

    switch (type) {
    case IconSizeType::Regular: return bodyFontSize;
    case IconSizeType::Toolbar: return bodyFontSize + 2;
    }

    return bodyFontSize;
}

muse::async::Notification UiConfiguration::iconsFontChanged() const
{
    return m_iconsFontChanged;
}

io::path_t UiConfiguration::appIconPath() const
{
    return m_config.value("appIconPath").toPath();
}

std::string UiConfiguration::musicalFontFamily() const
{
    return settings()->value(UI_MUSICAL_FONT_FAMILY_KEY).toString();
}

int UiConfiguration::musicalFontSize() const
{
    return settings()->value(UI_MUSICAL_FONT_SIZE_KEY).toInt();
}

muse::async::Notification UiConfiguration::musicalFontChanged() const
{
    return m_musicalFontChanged;
}

std::string UiConfiguration::musicalTextFontFamily() const
{
    return settings()->value(UI_MUSICAL_TEXT_FONT_FAMILY_KEY).toString();
}

int UiConfiguration::musicalTextFontSize() const
{
    return settings()->value(UI_MUSICAL_TEXT_FONT_SIZE_KEY).toInt();
}

Notification UiConfiguration::musicalTextFontChanged() const
{
    return m_musicalTextFontChanged;
}

std::string UiConfiguration::defaultFontFamily() const
{
#ifdef Q_OS_WIN
    static const QString defaultWinFamily = "Segoe UI";

    if (QFontDatabase::hasFamily(defaultWinFamily)) {
        return defaultWinFamily.toStdString();
    }
#endif

    return QFontDatabase::systemFont(QFontDatabase::GeneralFont).family().toStdString();
}

int UiConfiguration::defaultFontSize() const
{
    return 12;
}

void UiConfiguration::resetFonts()
{
    settings()->setSharedValue(UI_FONT_FAMILY_KEY, settings()->defaultValue(UI_FONT_FAMILY_KEY));
    settings()->setSharedValue(UI_FONT_SIZE_KEY, settings()->defaultValue(UI_FONT_SIZE_KEY));
    settings()->setSharedValue(UI_ICONS_FONT_FAMILY_KEY, settings()->defaultValue(UI_ICONS_FONT_FAMILY_KEY));
    settings()->setSharedValue(UI_MUSICAL_FONT_FAMILY_KEY, settings()->defaultValue(UI_MUSICAL_FONT_FAMILY_KEY));
    settings()->setSharedValue(UI_MUSICAL_FONT_SIZE_KEY, settings()->defaultValue(UI_MUSICAL_FONT_SIZE_KEY));
}

double UiConfiguration::guiScaling() const
{
    const QScreen* screen = mainWindow() ? mainWindow()->screen() : nullptr;
    return screen ? screen->devicePixelRatio() : 1;
}

void UiConfiguration::setPhysicalDotsPerInch(std::optional<double> dpi)
{
    m_customDPI = dpi;
}

double UiConfiguration::physicalDpi() const
{
    if (m_customDPI) {
        return m_customDPI.value();
    }

    constexpr double DEFAULT_DPI = 96;
    const QScreen* screen = mainWindow() ? mainWindow()->screen() : nullptr;
    if (!screen) {
        return DEFAULT_DPI;
    }

    auto physicalSize = screen->physicalSize();
    // Work around xrandr reporting a 1x1mm size if
    // the screen doesn't have a valid physical size
    if (physicalSize.height() <= 1 && physicalSize.width() <= 1) {
        return DEFAULT_DPI;
    }

#ifdef Q_OS_WIN
    //! NOTE: copied from MU3, `MuseScore::MuseScore()`
    if (QOperatingSystemVersion::current() <= QOperatingSystemVersion(QOperatingSystemVersion::Windows, 7)) {
        return screen->logicalDotsPerInch() * screen->devicePixelRatio();
    }
#endif
    return screen->physicalDotsPerInch();
}

double UiConfiguration::logicalDpi() const
{
    const QScreen* screen = mainWindow() ? mainWindow()->screen() : nullptr;
    if (!screen) {
        constexpr double DEFAULT_DPI = 96;
        return DEFAULT_DPI;
    }

    return screen->logicalDotsPerInch();
}

ValNt<QByteArray> UiConfiguration::pageState(const QString& pageName) const
{
    ValNt<QByteArray> result;
    result.val = m_uiArrangement.state(pageName);
    result.notification = m_uiArrangement.stateChanged(pageName);

    return result;
}

void UiConfiguration::setPageState(const QString& pageName, const QByteArray& state)
{
    m_uiArrangement.setState(pageName, state);
}

QByteArray UiConfiguration::windowGeometry() const
{
    return m_uiArrangement.state(WINDOW_GEOMETRY_KEY);
}

void UiConfiguration::setWindowGeometry(const QByteArray& geometry)
{
    m_uiArrangement.setState(WINDOW_GEOMETRY_KEY, geometry);
}

muse::async::Notification UiConfiguration::windowGeometryChanged() const
{
    return m_windowGeometryChanged;
}

bool UiConfiguration::isGlobalMenuAvailable() const
{
    return platformTheme()->isGlobalMenuAvailable();
}

bool UiConfiguration::isSystemDragSupported() const
{
#ifdef MUSE_MODULE_UI_SYSTEMDRAG_SUPPORTED
    return true;
#else
    return false;
#endif
}

void UiConfiguration::applyPlatformStyle(QWindow* window)
{
    platformTheme()->applyPlatformStyleOnWindowForTheme(window, currentThemeCodeKey());
}

WindowChromeMetrics UiConfiguration::applyWindowChrome(QWindow* window, const WindowChromeConfig& config)
{
    return platformTheme()->applyWindowChrome(window, config);
}

void UiConfiguration::updateNativeGlassRegion(QWindow* window, const QRectF& rectInWindow, qreal cornerRadius, qreal opacity)
{
    platformTheme()->updateNativeGlassRegion(window, rectInWindow, cornerRadius, opacity);
}

void UiConfiguration::clearWindowChrome(QWindow* window)
{
    platformTheme()->clearWindowChrome(window);
}

bool UiConfiguration::isVisible(const QString& key, bool def) const
{
    QString val = m_uiArrangement.value(key);
    bool ok = false;
    int valInt = val.toInt(&ok);
    return ok ? bool(valInt) : def;
}

void UiConfiguration::setIsVisible(const QString& key, bool val)
{
    m_uiArrangement.setValue(key, QString::number(val ? 1 : 0));
}

async::Notification UiConfiguration::isVisibleChanged(const QString& key) const
{
    return m_uiArrangement.valueChanged(key);
}

QString UiConfiguration::uiItemState(const QString& itemName) const
{
    return m_uiArrangement.value(itemName);
}

void UiConfiguration::setUiItemState(const QString& itemName, const QString& value)
{
    m_uiArrangement.setValue(itemName, value);
}

Notification UiConfiguration::uiItemStateChanged(const QString& itemName) const
{
    return m_uiArrangement.valueChanged(itemName);
}

ToolConfig UiConfiguration::toolConfig(const QString& toolName, const ToolConfig& defaultConfig) const
{
    ToolConfig config = m_uiArrangement.toolConfig(toolName);
    if (!config.isValid()) {
        return defaultConfig;
    }

    updateToolConfig(toolName, config, defaultConfig);
    return config;
}

void UiConfiguration::setToolConfig(const QString& toolName, const ToolConfig& config)
{
    m_uiArrangement.setToolConfig(toolName, config);
}

async::Notification UiConfiguration::toolConfigChanged(const QString& toolName) const
{
    return m_uiArrangement.toolConfigChanged(toolName);
}

void UiConfiguration::updateToolConfig(const QString& toolName, ToolConfig& userConfig, const ToolConfig& defaultConfig) const
{
    bool hasChanged = false;

    // Remove items that are not in the default config
    {
        QList<ToolConfig::Item> itemsToRemove;
        for (const auto& item : userConfig.items) {
            if (item.isSeparator()) {
                continue;
            }

            if (std::find_if(defaultConfig.items.cbegin(), defaultConfig.items.cend(), [item](const auto& defaultItem) {
                return item.action == defaultItem.action;
            }) == defaultConfig.items.cend()) {
                itemsToRemove << item;
            }
        }

        for (const auto& itemToRemove : itemsToRemove) {
            hasChanged = true;
            userConfig.items.removeAll(itemToRemove);
        }
    }

    // Insert items that are missing in the user config
    {
        for (const auto& defaultItem : defaultConfig.items) {
            if (defaultItem.isSeparator()) {
                continue;
            }

            if (std::find_if(userConfig.items.cbegin(), userConfig.items.cend(), [defaultItem](const auto& item) {
                return defaultItem.action == item.action;
            }) == userConfig.items.cend()) {
                hasChanged = true;

                // Try to find a good place to insert the item
                int indexOfDefaultItem = defaultConfig.items.indexOf(defaultItem);

                // If it was at the start of the default items...
                if (indexOfDefaultItem == 0) {
                    // insert it at the start of the user items
                    userConfig.items.prepend(defaultItem);
                    continue;
                }

                // If it was at the end of the default items...
                if (indexOfDefaultItem == defaultConfig.items.size() - 1) {
                    // insert it at the end of the user items
                    userConfig.items.append(defaultItem);
                    continue;
                }

                // Look at the item before it...
                {
                    const auto& itemBefore = defaultConfig.items[indexOfDefaultItem - 1];
                    if (!itemBefore.isSeparator()) {
                        auto it = std::find_if(userConfig.items.begin(), userConfig.items.end(), [itemBefore](const auto& item) {
                            return item.action == itemBefore.action;
                        });

                        if (it != userConfig.items.end()) {
                            userConfig.items.insert(++it, defaultItem);
                            continue;
                        }
                    }
                }

                // Look at the item after it...
                {
                    const auto& itemAfter  = defaultConfig.items[indexOfDefaultItem + 1];
                    if (!itemAfter.isSeparator()) {
                        auto it = std::find_if(userConfig.items.begin(), userConfig.items.end(), [itemAfter](const auto& item) {
                            return item.action == itemAfter.action;
                        });

                        userConfig.items.insert(it, defaultItem);
                        continue;
                    }
                }

                // Last resort: just insert at the end
                userConfig.items.append(defaultItem);
            }
        }
    }

    if (hasChanged) {
        // Save for later
        auto self = const_cast<UiConfiguration*>(this);

        Async::call(self, [self, toolName, userConfig]() {
            self->setToolConfig(toolName, userConfig);
        });
    }
}

int UiConfiguration::flickableMaxVelocity() const
{
    return FLICKABLE_MAX_VELOCITY;
}

int UiConfiguration::tooltipDelay() const
{
    return TOOLTIP_DELAY;
}

std::vector<QColor> UiConfiguration::colorDialogCustomColors() const
{
    const ValList colorVals = settings()->value(UI_CUSTOM_COLORS_KEY).toList();

    std::vector<QColor> customColors;
    customColors.reserve(colorVals.size());
    for (const auto& colorVal : colorVals) {
        customColors.push_back(colorVal.toQColor());
    }

    return customColors;
}

void UiConfiguration::setColorDialogCustomColors(const std::vector<QColor>& customColors)
{
    ValList colorVals;
    colorVals.reserve(customColors.size());
    for (const auto& color: customColors) {
        colorVals.emplace_back(color);
    }

    settings()->setLocalValue(UI_CUSTOM_COLORS_KEY, Val(colorVals));
}
