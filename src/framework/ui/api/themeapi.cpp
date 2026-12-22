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

#include "themeapi.h"

#include <QAbstractItemView>
#include <QAbstractScrollArea>
#include <QAbstractSpinBox>
#include <QApplication>
#include <QDialog>
#include <QEvent>
#include <QGroupBox>
#include <QHeaderView>
#include <QLineEdit>
#include <QMenu>
#include <QPainterPath>
#include <QPalette>
#include <QPointer>
#include <QStyleFactory>
#include <QStyleOption>
#include <QPushButton>
#include <QTabBar>
#include <QTextEdit>
#include <QToolBar>
#include <QVariant>
#include <QWindow>

#include <math.h>
#include <memory>

#include "log.h"

using namespace muse::ui;
using namespace muse::api;

static const QPen NO_BORDER(Qt::transparent, 0);
static const QBrush NO_FILL(Qt::transparent);
static const int DEFAULT_RADIUS = 3;
static const qreal DEFAULT_CONTROL_HEIGHT = 30.0;
static const qreal DEFAULT_CONTROL_RADIUS = 3.0;

static const int GROUP_BOX_LABEL_SPACING = 2;
static const int ATELIER_TAB_PANE_GAP = 8;
static const int ATELIER_CARD_PADDING = 6;
static const int ATELIER_TAB_TRACK_PADDING = 3;
static const int ATELIER_SCROLL_BAR_WIDTH = 6;

static bool isAtelierTheme(const ThemeApi* theme)
{
    return theme && theme->configuration() && theme->configuration()->currentSkin() == "atelier";
}

static WindowChromeConfig buildWidgetDialogChromeConfig(const IUiConfiguration& config)
{
    WindowChromeConfig chromeConfig;
    chromeConfig.mode = WindowChromeMode::WidgetDialog;
    chromeConfig.resizable = true;
    chromeConfig.closable = true;
    chromeConfig.enableNativeGlass = false;
    chromeConfig.isDark = config.isDarkMode();
    chromeConfig.isTinted = (config.glassAppearance().val == "tinted");
    chromeConfig.reduceTransparency = config.isReduceTransparency();
    chromeConfig.highContrast = config.isHighContrast();
    return chromeConfig;
}

static QColor atelierHomeSurfaceColor(const ThemeApi* theme)
{
    if (theme->isHighContrast()) {
        return theme->isDark() ? QColor(0, 0, 0) : QColor(255, 255, 255);
    }
    return theme->isDark() ? QColor(24, 25, 29) : QColor(245, 246, 249);
}

static QColor atelierCardSurfaceColor(const ThemeApi* theme)
{
    if (theme->isHighContrast()) {
        return theme->isDark() ? QColor(10, 11, 14) : QColor(255, 255, 255);
    }
    return theme->isDark() ? QColor(34, 36, 42) : QColor(255, 255, 255);
}

static QColor atelierCardBorderColor(const ThemeApi* theme)
{
    if (theme->isHighContrast() || theme->increaseContrast()) {
        return theme->isDark() ? QColor(255, 255, 255) : QColor(0, 0, 0);
    }
    return theme->isDark() ? QColor(255, 255, 255, 26) : QColor(15, 23, 42, 20);
}

static QColor atelierControlBorderColor(const ThemeApi* theme, bool hovered = false)
{
    if (theme->isHighContrast() || theme->increaseContrast()) {
        return theme->isDark() ? QColor(255, 255, 255) : QColor(0, 0, 0);
    }
    if (theme->isDark()) {
        return QColor(255, 255, 255, hovered ? 56 : 33);
    }
    return QColor(15, 23, 42, hovered ? 56 : 36);
}

//! NOTE A list or a tree with a frame, which is drawn as a card; the list of an open combo box is not one
static bool isAtelierCardView(const ThemeApi* theme, const QWidget* widget)
{
    const QAbstractItemView* view = qobject_cast<const QAbstractItemView*>(widget);
    return view && isAtelierTheme(theme) && view->frameShape() == QFrame::StyledPanel
           && !(view->parentWidget() && view->parentWidget()->inherits("QComboBoxPrivateContainer"));
}

//! NOTE The text box of several lines, which looks like the field of one line
static bool isAtelierTextBox(const ThemeApi* theme, const QWidget* widget)
{
    const QTextEdit* textEdit = qobject_cast<const QTextEdit*>(widget);
    return textEdit && isAtelierTheme(theme) && textEdit->frameShape() == QFrame::StyledPanel;
}

static void drawTopSpecularHighlight(QPainter* painter, const QRectF& rect, qreal radius, bool dark)
{
    if (!painter || rect.width() < 8.0 || rect.height() < 6.0) {
        return;
    }

    painter->save();
    QPainterPath clipPath;
    const QRectF inner = rect.adjusted(1.0, 1.0, -1.0, -1.0);
    const qreal innerRadius = qMax<qreal>(0.0, radius - 1.0);
    clipPath.addRoundedRect(inner, innerRadius, innerRadius);
    painter->setClipPath(clipPath);
    painter->setPen(QPen(dark ? QColor(255, 255, 255, 38) : QColor(255, 255, 255, 216), 1.0));
    painter->drawLine(QPointF(inner.left() + innerRadius * 0.5, inner.top() + 0.5),
                      QPointF(inner.right() - innerRadius * 0.5, inner.top() + 0.5));
    painter->restore();
}

class AtelierDialogChromeFilter : public QObject
{
public:
    AtelierDialogChromeFilter(QDialog* dialog, std::shared_ptr<IUiConfiguration> config)
        : QObject(dialog), m_dialog(dialog), m_config(std::move(config))
    {
    }

    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if (watched == m_dialog) {
            if (event->type() == QEvent::Show) {
                if (auto cfg = m_config.lock()) {
                    if (cfg->currentSkin() == "atelier" && m_dialog && m_dialog->windowHandle()) {
                        cfg->applyWindowChrome(m_dialog->windowHandle(), buildWidgetDialogChromeConfig(*cfg));
                    }
                }
            } else if (event->type() == QEvent::Destroy) {
                if (auto cfg = m_config.lock()) {
                    if (m_dialog && m_dialog->windowHandle()) {
                        cfg->clearWindowChrome(m_dialog->windowHandle());
                    }
                }
            }
        }
        return QObject::eventFilter(watched, event);
    }

private:
    QPointer<QDialog> m_dialog;
    std::weak_ptr<IUiConfiguration> m_config;
};

//! In QML, a border is drawn _inside_ a rectangle.
//! In C++, a border would normally be drawn half inside the rectangle, half outside.
//! In this function, we exactly replicate the behaviour from QML.
static void drawRoundedRect(QPainter* painter, const QRectF& rect, const qreal radius, const QBrush& brush = NO_FILL,
                            const QPen& pen = NO_BORDER)
{
    IF_ASSERT_FAILED(painter) {
        return;
    }

    const qreal bw = pen.width();

    if (bw <= 0 || pen.color().alpha() == 0) {
        if (brush == NO_FILL) {
            return;
        }

        painter->save();
        painter->setPen(NO_BORDER);
        painter->setBrush(brush);
        painter->drawRoundedRect(rect, radius, radius);
        painter->restore();
        return;
    }

    painter->save();
    painter->setPen(NO_BORDER);
    painter->setBrush(brush);
    painter->drawRoundedRect(rect.adjusted(bw, bw, -bw, -bw), radius - bw, radius - bw);

    const qreal corr = 0.5 * bw;
    painter->setPen(pen);
    painter->setBrush(NO_FILL);
    painter->drawRoundedRect(rect.adjusted(corr, corr, -corr, -corr), radius - corr, radius - corr);
    painter->restore();
}

struct FontConfig
{
    QFont::Weight weight = QFont::Normal;
    FontSizeType sizeType = FontSizeType::BODY;
};

ThemeApi::ThemeApi(IApiEngine* e)
    : api::ApiObject(e)
{
    setObjectName("UiTheme");
}

ThemeApi::~ThemeApi()
{
    delete m_style;
}

void ThemeApi::init()
{
    configuration()->currentThemeChanged().onNotify(this, [this]() {
        update();
    });

    configuration()->accessibilityChanged().onNotify(this, [this]() {
        emit accessibilityChanged();
    });

    configuration()->glassAppearance().notification.onNotify(this, [this]() {
        emit glassAppearanceChanged();
    });

    initThemeValues();

    initUiFonts();
    initIconsFont();
    initMusicalFont();
    initMusicalTextFont();
    calculateDefaultButtonSize();

    setupWidgetTheme();
}

void ThemeApi::initThemeValues()
{
    QMap<ThemeStyleKey, QVariant> themeValues = configuration()->currentTheme().values;

    m_backgroundPrimaryColor = themeValues[BACKGROUND_PRIMARY_COLOR].toString();
    m_backgroundSecondaryColor = themeValues[BACKGROUND_SECONDARY_COLOR].toString();
    m_backgroundTertiaryColor = themeValues[BACKGROUND_TERTIARY_COLOR].toString();
    m_backgroundQuarternaryColor = themeValues[BACKGROUND_QUARTERNARY_COLOR].toString();
    m_popupBackgroundColor = themeValues[POPUP_BACKGROUND_COLOR].toString();
    m_projectTabColor = themeValues[PROJECT_TAB_COLOR].toString();
    m_textFieldColor = themeValues[TEXT_FIELD_COLOR].toString();
    m_accentColor = themeValues[ACCENT_COLOR].toString();
    m_strokeColor = themeValues[STROKE_COLOR].toString();
    m_buttonColor = themeValues[BUTTON_COLOR].toString();
    m_fontPrimaryColor = themeValues[FONT_PRIMARY_COLOR].toString();
    m_fontSecondaryColor = themeValues[FONT_SECONDARY_COLOR].toString();
    m_linkColor = themeValues[LINK_COLOR].toString();
    m_focusColor = themeValues[FOCUS_COLOR].toString();

    m_borderWidth = themeValues[BORDER_WIDTH].toReal();
    m_navCtrlBorderWidth = themeValues[NAVIGATION_CONTROL_BORDER_WIDTH].toReal();
    m_accentOpacityNormal = themeValues[ACCENT_OPACITY_NORMAL].toReal();
    m_accentOpacityHover = themeValues[ACCENT_OPACITY_HOVER].toReal();
    m_accentOpacityHit = themeValues[ACCENT_OPACITY_HIT].toReal();
    m_buttonOpacityNormal = themeValues[BUTTON_OPACITY_NORMAL].toReal();
    m_buttonOpacityHover = themeValues[BUTTON_OPACITY_HOVER].toReal();
    m_buttonOpacityHit = themeValues[BUTTON_OPACITY_HIT].toReal();
    m_itemOpacityDisabled = themeValues[ITEM_OPACITY_DISABLED].toReal();

    m_controlBorderColor = themeValues[CONTROL_BORDER_COLOR].toString();
    m_controlHeight = themeValues[CONTROL_HEIGHT].toReal();
    m_controlRadius = themeValues[CONTROL_RADIUS].toReal();
    m_joinedButtonGroups = themeValues[JOINED_BUTTON_GROUPS].toBool();
    m_filledCheckBoxes = themeValues[FILLED_CHECK_BOXES].toBool();
    m_solidAccentButtons = themeValues[SOLID_ACCENT_BUTTONS].toBool();
    m_raisedCheckedSegments = themeValues[RAISED_CHECKED_SEGMENTS].toBool();
}

void ThemeApi::update()
{
    initThemeValues();
    calculateDefaultButtonSize();
    setupWidgetTheme();
    notifyAboutThemeChanged();
}

QString ThemeApi::skin() const
{
    return QString::fromStdString(configuration()->currentSkin());
}

bool ThemeApi::isDark() const
{
    return configuration()->isDarkMode();
}

bool ThemeApi::isHighContrast() const
{
    return configuration()->isHighContrast();
}

bool ThemeApi::reduceTransparency() const
{
    return configuration()->isReduceTransparency();
}

bool ThemeApi::increaseContrast() const
{
    return configuration()->isIncreaseContrast();
}

bool ThemeApi::reduceMotion() const
{
    return configuration()->isReduceMotion();
}

QString ThemeApi::glassAppearance() const
{
    const std::string appearance = configuration()->glassAppearance().val;
    return appearance.empty() ? QStringLiteral("standard") : QString::fromStdString(appearance);
}

QColor ThemeApi::backgroundPrimaryColor() const
{
    return m_backgroundPrimaryColor;
}

QColor ThemeApi::backgroundSecondaryColor() const
{
    return m_backgroundSecondaryColor;
}

QColor ThemeApi::backgroundTertiaryColor() const
{
    return m_backgroundTertiaryColor;
}

QColor ThemeApi::backgroundQuarternaryColor() const
{
    return m_backgroundQuarternaryColor;
}

QColor ThemeApi::popupBackgroundColor() const
{
    return m_popupBackgroundColor;
}

QColor ThemeApi::projectTabColor() const
{
    return m_projectTabColor;
}

QColor ThemeApi::textFieldColor() const
{
    return m_textFieldColor;
}

QColor ThemeApi::accentColor() const
{
    return m_accentColor;
}

QColor ThemeApi::strokeColor() const
{
    return m_strokeColor;
}

QColor ThemeApi::buttonColor() const
{
    return m_buttonColor;
}

QColor ThemeApi::fontPrimaryColor() const
{
    return m_fontPrimaryColor;
}

QColor ThemeApi::fontSecondaryColor() const
{
    return m_fontSecondaryColor;
}

QColor ThemeApi::linkColor() const
{
    return m_linkColor;
}

QColor ThemeApi::focusColor() const
{
    return m_focusColor;
}

QFont ThemeApi::bodyFont() const
{
    return m_bodyFont;
}

QFont ThemeApi::bodyBoldFont() const
{
    return m_bodyBoldFont;
}

QFont ThemeApi::largeBodyFont() const
{
    return m_largeBodyFont;
}

QFont ThemeApi::largeBodyBoldFont() const
{
    return m_largeBodyBoldFont;
}

QFont ThemeApi::tabFont() const
{
    return m_tabFont;
}

QFont ThemeApi::tabBoldFont() const
{
    return m_tabBoldFont;
}

QFont ThemeApi::headerFont() const
{
    return m_headerFont;
}

QFont ThemeApi::headerBoldFont() const
{
    return m_headerBoldFont;
}

QFont ThemeApi::titleBoldFont() const
{
    return m_titleBoldFont;
}

QFont ThemeApi::iconsFont() const
{
    return m_iconsFont;
}

QFont ThemeApi::toolbarIconsFont() const
{
    return m_toolbarIconsFont;
}

QFont ThemeApi::musicalFont() const
{
    return m_musicalFont;
}

QFont ThemeApi::musicalTextFont() const
{
    return m_musicalTextFont;
}

QFont ThemeApi::defaultFont() const
{
    return m_defaultFont;
}

qreal ThemeApi::defaultButtonSize() const
{
    return m_defaultButtonSize;
}

QColor ThemeApi::controlBorderColor() const
{
    return m_controlBorderColor;
}

qreal ThemeApi::controlHeight() const
{
    return m_controlHeight > 0.0 ? m_controlHeight : DEFAULT_CONTROL_HEIGHT;
}

qreal ThemeApi::controlRadius() const
{
    return m_controlRadius > 0.0 ? m_controlRadius : DEFAULT_CONTROL_RADIUS;
}

bool ThemeApi::joinedButtonGroups() const
{
    return m_joinedButtonGroups;
}

bool ThemeApi::filledCheckBoxes() const
{
    return m_filledCheckBoxes;
}

bool ThemeApi::solidAccentButtons() const
{
    return m_solidAccentButtons;
}

bool ThemeApi::raisedCheckedSegments() const
{
    return m_raisedCheckedSegments;
}

qreal ThemeApi::borderWidth() const
{
    return m_borderWidth;
}

qreal ThemeApi::navCtrlBorderWidth() const
{
    return m_navCtrlBorderWidth;
}

qreal ThemeApi::accentOpacityNormal() const
{
    return m_accentOpacityNormal;
}

qreal ThemeApi::accentOpacityHover() const
{
    return m_accentOpacityHover;
}

qreal ThemeApi::accentOpacityHit() const
{
    return m_accentOpacityHit;
}

qreal ThemeApi::buttonOpacityNormal() const
{
    return m_buttonOpacityNormal;
}

qreal ThemeApi::buttonOpacityHover() const
{
    return m_buttonOpacityHover;
}

qreal ThemeApi::buttonOpacityHit() const
{
    return m_buttonOpacityHit;
}

qreal ThemeApi::itemOpacityDisabled() const
{
    return m_itemOpacityDisabled;
}

int ThemeApi::flickableMaxVelocity() const
{
    return configuration()->flickableMaxVelocity();
}

int ThemeApi::tooltipDelay() const
{
    return configuration()->tooltipDelay();
}

void ThemeApi::initUiFonts()
{
    setupUiFonts();

    configuration()->fontChanged().onNotify(this, [this]() {
        setupUiFonts();
        update();
    });
}

void ThemeApi::initIconsFont()
{
    setupIconsFont();

    configuration()->iconsFontChanged().onNotify(this, [this]() {
        setupIconsFont();
        update();
    });
}

void ThemeApi::initMusicalFont()
{
    setupMusicFont();

    configuration()->musicalFontChanged().onNotify(this, [this]() {
        setupMusicFont();
        update();
    });
}

void ThemeApi::initMusicalTextFont()
{
    setupMusicTextFont();

    configuration()->musicalTextFontChanged().onNotify(this, [this]() {
        setupMusicTextFont();
        update();
    });
}

void ThemeApi::setupUiFonts()
{
    const std::vector<std::pair<QFont*, FontConfig> > fonts {
        { &m_bodyFont, { QFont::Normal, FontSizeType::BODY } },
        { &m_bodyBoldFont, { QFont::DemiBold, FontSizeType::BODY } },
        { &m_largeBodyFont, { QFont::Normal, FontSizeType::BODY_LARGE } },
        { &m_largeBodyBoldFont, { QFont::DemiBold, FontSizeType::BODY_LARGE } },
        { &m_tabFont, { QFont::Normal, FontSizeType::TAB } },
        { &m_tabBoldFont, { QFont::DemiBold, FontSizeType::TAB } },
        { &m_headerFont, { QFont::Normal, FontSizeType::HEADER } },
        { &m_headerBoldFont, { QFont::DemiBold, FontSizeType::HEADER } },
        { &m_titleBoldFont, { QFont::DemiBold, FontSizeType::TITLE } },
    };

    for (const auto& [font, fontConfig] : fonts) {
        std::string family = configuration()->fontFamily();
        int size = configuration()->fontSize(fontConfig.sizeType);

        font->setPixelSize(size);
        font->setFamily(QString::fromStdString(family));
        font->setWeight(fontConfig.weight);
    }

    m_defaultFont.setFamily(QString::fromStdString(configuration()->defaultFontFamily()));
    m_defaultFont.setPixelSize(configuration()->defaultFontSize());
}

void ThemeApi::setupIconsFont()
{
    QString family = QString::fromStdString(configuration()->iconsFontFamily());

    m_iconsFont.setFamily(family);
    m_iconsFont.setPixelSize(configuration()->iconsFontSize(IconSizeType::Regular));

    m_toolbarIconsFont.setFamily(family);
    m_toolbarIconsFont.setPixelSize(configuration()->iconsFontSize(IconSizeType::Toolbar));
}

void ThemeApi::setupMusicFont()
{
    m_musicalFont.setFamily(QString::fromStdString(configuration()->musicalFontFamily()));
    m_musicalFont.setPixelSize(configuration()->musicalFontSize());
}

void ThemeApi::setupMusicTextFont()
{
    m_musicalTextFont.setFamily(QString::fromStdString(configuration()->musicalTextFontFamily()));
    m_musicalTextFont.setPixelSize(configuration()->musicalTextFontSize());
}

void ThemeApi::calculateDefaultButtonSize()
{
    const qreal MINIMUM_BUTTON_SIZE = controlHeight();
    constexpr qreal BUTTON_PADDING = 8.0;

    QFontMetricsF bodyFontMetrics(m_bodyFont);
    QFontMetricsF iconFontMetrics(m_iconsFont);

    qreal requiredSize = std::max(bodyFontMetrics.height(), iconFontMetrics.height()) + BUTTON_PADDING;
    m_defaultButtonSize = std::max(requiredSize, MINIMUM_BUTTON_SIZE);
}

void ThemeApi::setupWidgetTheme()
{
    const bool isAtelier = isAtelierTheme(this);

    QColor fontPrimaryColorDisabled = fontPrimaryColor();
    fontPrimaryColorDisabled.setAlphaF(itemOpacityDisabled());

    QColor linkColorDisabled = linkColor();
    linkColorDisabled.setAlphaF(itemOpacityDisabled());

    QColor windowColor = isAtelier ? atelierHomeSurfaceColor(this) : backgroundPrimaryColor();
    QColor windowColorDisabled = windowColor;
    windowColorDisabled.setAlphaF(itemOpacityDisabled());

    QColor baseColor = isAtelier ? atelierCardSurfaceColor(this) : backgroundSecondaryColor();
    QColor baseColorDisabled = baseColor;
    baseColorDisabled.setAlphaF(itemOpacityDisabled());

    QColor alternateBaseColor = isAtelier
                                ? (isHighContrast() ? baseColor : (isDark() ? QColor(28, 30, 36) : QColor(240, 242, 247)))
                                : backgroundSecondaryColor();
    QColor alternateBaseColorDisabled = alternateBaseColor;
    alternateBaseColorDisabled.setAlphaF(itemOpacityDisabled());

    QColor buttonColorDisabled = buttonColor();
    buttonColorDisabled.setAlphaF(itemOpacityDisabled());

    QColor placeholderColor = isAtelier ? fontSecondaryColor() : fontPrimaryColor();
    if (isAtelier) {
        placeholderColor.setAlphaF(0.65);
    }
    QColor placeholderColorDisabled = placeholderColor;
    placeholderColorDisabled.setAlphaF(itemOpacityDisabled());

    QPalette palette(QApplication::palette());
    palette.setColor(QPalette::Window, windowColor);
    palette.setColor(QPalette::Disabled, QPalette::Window, windowColorDisabled);
    palette.setColor(QPalette::WindowText, fontPrimaryColor());
    palette.setColor(QPalette::Disabled, QPalette::WindowText, fontPrimaryColorDisabled);

    palette.setColor(QPalette::Base, baseColor);
    palette.setColor(QPalette::Disabled, QPalette::Base, baseColorDisabled);
    palette.setColor(QPalette::AlternateBase, alternateBaseColor);
    palette.setColor(QPalette::Disabled, QPalette::AlternateBase, alternateBaseColorDisabled);

    palette.setColor(QPalette::Text, fontPrimaryColor());
    palette.setColor(QPalette::Disabled, QPalette::Text, fontPrimaryColorDisabled);

    palette.setColor(QPalette::Link, linkColor());
    palette.setColor(QPalette::Disabled, QPalette::Link, linkColorDisabled);

    palette.setColor(QPalette::Button, buttonColor());
    palette.setColor(QPalette::Disabled, QPalette::Button, buttonColorDisabled);
    palette.setColor(QPalette::ButtonText, fontPrimaryColor());
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, fontPrimaryColorDisabled);

    palette.setColor(QPalette::ToolTipBase, popupBackgroundColor());
    palette.setColor(QPalette::ToolTipText, fontPrimaryColor());

    palette.setColor(QPalette::Highlight, accentColor());
    palette.setColor(QPalette::HighlightedText, isAtelier ? QColor(255, 255, 255) : fontPrimaryColor());

    palette.setColor(QPalette::PlaceholderText, placeholderColor);
    palette.setColor(QPalette::Disabled, QPalette::PlaceholderText, placeholderColorDisabled);

    m_style = new ProxyStyle(this);
    QApplication::setStyle(m_style);
    QApplication::setPalette(palette);

    QString styleSheet = QString("* { font: %1px \"%2\" } ")
                         .arg(QString::number(bodyFont().pixelSize()), bodyFont().family());
    qApp->setStyleSheet(styleSheet);

    if (isAtelier && configuration()) {
        const WindowChromeConfig chromeConfig = buildWidgetDialogChromeConfig(*configuration());
        for (QWidget* topLevel : QApplication::topLevelWidgets()) {
            if (QDialog* dialog = qobject_cast<QDialog*>(topLevel)) {
                if (dialog->isVisible() && dialog->windowHandle()) {
                    configuration()->applyWindowChrome(dialog->windowHandle(), chromeConfig);
                }
            }
        }
    }
}

void ThemeApi::notifyAboutThemeChanged()
{
    emit themeChanged();
}

// ====================================================
// QStyle
// ====================================================

ProxyStyle::ProxyStyle(ThemeApi* t)
    : QProxyStyle(QStyleFactory::create("Fusion")), m_theme(t)
{
}

void ProxyStyle::polish(QWidget* widget)
{
    QProxyStyle::polish(widget);

    if (qobject_cast<QAbstractItemView*>(widget)
        || qobject_cast<QGroupBox*>(widget)
        || qobject_cast<QLineEdit*>(widget)) {
        // Make hovering work
        widget->setMouseTracking(true);
        widget->setAttribute(Qt::WA_Hover, true);
    }

    if (isAtelierCardView(m_theme, widget) || isAtelierTextBox(m_theme, widget)) {
        // The round background is drawn with the frame, see `PE_Frame`
        qobject_cast<QAbstractScrollArea*>(widget)->viewport()->setAutoFillBackground(false);
    }

    if (isAtelierTheme(m_theme)) {
        if (QHeaderView* header = qobject_cast<QHeaderView*>(widget)) {
            header->viewport()->setAutoFillBackground(false);
        }

        if (QDialog* dialog = qobject_cast<QDialog*>(widget)) {
            static const char* CHROME_FILTER_PROP = "_atelierDialogChromeInstalled";
            if (!dialog->property(CHROME_FILTER_PROP).toBool()) {
                dialog->setProperty(CHROME_FILTER_PROP, true);
                dialog->installEventFilter(new AtelierDialogChromeFilter(dialog, m_theme->configuration()));
            }
            if (dialog->isVisible() && dialog->windowHandle()) {
                m_theme->configuration()->applyWindowChrome(dialog->windowHandle(),
                                                            buildWidgetDialogChromeConfig(*m_theme->configuration()));
            }
        }
    }
}

void ProxyStyle::unpolish(QWidget* widget)
{
    QProxyStyle::unpolish(widget);

    if (qobject_cast<QAbstractItemView*>(widget)
        || qobject_cast<QGroupBox*>(widget)
        || qobject_cast<QLineEdit*>(widget)) {
        widget->setMouseTracking(false);
        widget->setAttribute(Qt::WA_Hover, false);
    }
}

void ProxyStyle::drawPrimitive(QStyle::PrimitiveElement element, const QStyleOption* option, QPainter* painter,
                               const QWidget* widget) const
{
    StyleState styleState;
    styleState.enabled = option->state & State_Enabled;
    styleState.hovered = option->state & State_MouseOver;
    styleState.pressed = option->state & State_Sunken;
    styleState.focused = (option->state & State_KeyboardFocusChange) && (option->state & State_HasFocus);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    //! NOTE This drawing code is based on the implementation in QML.
    switch (element) {
    // Buttons (and ComboBoxes)
    case QStyle::PE_PanelButtonCommand: {
        auto buttonOption = qstyleoption_cast<const QStyleOptionButton*>(option);
        const bool accentButton = (buttonOption && buttonOption->features & QStyleOptionButton::DefaultButton)
                                  || option->state & State_On;
        const bool flat = (buttonOption && buttonOption->features & QStyleOptionButton::Flat)
                          && !(option->state & State_On);

        QColor paletteColor = widget ? widget->palette().color(QPalette::Button) : QColor();
        const QColor background = paletteColor.isValid() ? paletteColor : m_theme->buttonColor();

        const QPushButton* pushButton = qobject_cast<const QPushButton*>(widget);
        const bool isCapsule = pushButton && !pushButton->text().isEmpty();

        drawButtonBackground(painter, option->rect, styleState, accentButton, flat, background, isCapsule);
    } break;
    case QStyle::PE_FrameDefaultButton: {
        auto buttonOption = qstyleoption_cast<const QStyleOptionButton*>(option);
        const bool flat = (buttonOption && buttonOption->features & QStyleOptionButton::Flat)
                          && !(option->state & State_On);
        if (flat && styleState.focused) {
            const bool isAtelier = isAtelierTheme(m_theme);
            const qreal radius = isAtelier ? m_theme->controlRadius() : DEFAULT_RADIUS;
            const QColor focusCol = isAtelier ? m_theme->focusColor() : m_theme->fontPrimaryColor();
            // For other buttons, this is done in `drawButtonBackground`, but that is not called for flat buttons
            drawRoundedRect(painter, option->rect, radius, NO_FILL,
                            QPen(focusCol, m_theme->navCtrlBorderWidth()));
        }
    } break;

    // Checkboxes
    case QStyle::PE_IndicatorCheckBox: {
        const bool indeterminate = option->state & State_NoChange;
        const bool checked = option->state & State_On;
        const bool inMenu = qobject_cast<const QMenu*>(widget);

        drawCheckboxIndicator(painter, option->rect, styleState, checked, indeterminate, inMenu);
    } break;

    // Radio buttons
    case QStyle::PE_IndicatorRadioButton: {
        const bool selected = option->state & State_On;

        drawRadioButtonIndicator(painter, option->rect, styleState, selected);
    } break;

    case QStyle::PE_PanelLineEdit: {
        // The text of a spin box lies on the field which is drawn with the box, see `CC_SpinBox`
        const bool isInSpinBox = widget && qobject_cast<const QAbstractSpinBox*>(widget->parentWidget());
        if (!isInSpinBox || !isAtelierTheme(m_theme)) {
            QProxyStyle::drawPrimitive(element, option, painter, widget);
        }
    } break;

    case QStyle::PE_FrameLineEdit: {
        const bool editing = option->state & State_HasFocus;

        drawLineEditBackground(painter, option->rect, styleState, editing);
    } break;

    case QStyle::PE_FrameFocusRect: {
        bool isTreeWidget = option->styleObject && option->styleObject->inherits("QTreeWidget");
        if (isTreeWidget && isAtelierTheme(m_theme)) {
            drawRoundedRect(painter, QRectF(option->rect).adjusted(2, 1, -2, -1), 6, NO_FILL,
                            QPen(m_theme->focusColor(), m_theme->navCtrlBorderWidth()));
        } else if (isTreeWidget) {
            drawRoundedRect(painter, option->rect, 1, NO_FILL, QPen(m_theme->fontPrimaryColor(), m_theme->navCtrlBorderWidth()));
        }

        //! NOTE: need for removing frame focus rectangle
    } break;

    // Indicator icons
    case QStyle::PE_IndicatorSpinUp:
    case QStyle::PE_IndicatorSpinDown:
    case QStyle::PE_IndicatorSpinPlus:
    case QStyle::PE_IndicatorSpinMinus: {
        drawIndicatorIcon(painter, option->rect, styleState, element);
    } break;

    // ViewItem
    case QStyle::PE_PanelItemViewItem: {
        bool selected = option->state & State_Selected;

        drawViewItemBackground(painter, option->rect, styleState, selected);
    } break;

    // Toolbar
    case QStyle::PE_PanelToolBar: {
        painter->fillRect(option->rect, m_theme->backgroundPrimaryColor());
    } break;
    case QStyle::PE_IndicatorToolBarHandle: {
        drawToolbarGrip(painter, option->rect, option->state & State_Horizontal);
    } break;

    // GroupBox
    case QStyle::PE_FrameGroupBox: {
        if (isAtelierTheme(m_theme)) {
            drawRoundedRect(painter, option->rect, 12.0, QBrush(atelierCardSurfaceColor(m_theme)),
                            QPen(atelierCardBorderColor(m_theme), 1.0));
        } else {
            drawRoundedRect(painter, option->rect, DEFAULT_RADIUS, QBrush(QColor::fromRgba(0x03000000)),
                            QPen(m_theme->strokeColor(), fmax(m_theme->borderWidth(), 1.0)));
        }
    } break;

    // Menu
    case QStyle::PE_PanelMenu: {
        if (isAtelierTheme(m_theme)) {
            drawRoundedRect(painter, option->rect, 10.0, m_theme->popupBackgroundColor(),
                            QPen(atelierCardBorderColor(m_theme), 1.0));
        } else {
            drawRoundedRect(painter, option->rect, 1, m_theme->backgroundPrimaryColor(),
                            QPen(m_theme->strokeColor(), m_theme->borderWidth()));
        }
    } break;
    case QStyle::PE_FrameMenu: {
        if (isAtelierTheme(m_theme)) {
            drawRoundedRect(painter, option->rect, 10.0, NO_FILL, QPen(atelierCardBorderColor(m_theme), 1.0));
        } else {
            drawRoundedRect(painter, option->rect, 1, NO_FILL, QPen(m_theme->strokeColor(), m_theme->borderWidth()));
        }
    } break;

    case QStyle::PE_FrameTabWidget: {
        if (isAtelierTheme(m_theme)) {
            drawRoundedRect(painter, option->rect, 12.0, QBrush(atelierCardSurfaceColor(m_theme)),
                            QPen(atelierCardBorderColor(m_theme), 1.0));
        } else {
            QProxyStyle::drawPrimitive(element, option, painter, widget);
        }
    } break;
    case QStyle::PE_FrameTabBarBase: {
        if (!isAtelierTheme(m_theme)) {
            QProxyStyle::drawPrimitive(element, option, painter, widget);
        }
    } break;

    case QStyle::PE_Frame: {
        if (isAtelierCardView(m_theme, widget)) {
            drawRoundedRect(painter, option->rect, 12.0, QBrush(atelierCardSurfaceColor(m_theme)),
                            QPen(atelierCardBorderColor(m_theme), 1.0));
        } else if (isAtelierTextBox(m_theme, widget)) {
            drawLineEditBackground(painter, option->rect, styleState, option->state & State_HasFocus);
        } else if (qobject_cast<const QTextEdit*>(widget) != nullptr) {
            if (isAtelierTheme(m_theme)) {
                QColor penBorderColor = atelierControlBorderColor(m_theme, styleState.hovered);
                if (!styleState.enabled) {
                    penBorderColor.setAlphaF(penBorderColor.alphaF() * m_theme->itemOpacityDisabled());
                }
                drawRoundedRect(painter, option->rect, m_theme->controlRadius(), NO_FILL, QPen(penBorderColor, 1.0));
            } else if (styleState.enabled) {
                drawRoundedRect(painter, option->rect, DEFAULT_RADIUS, NO_FILL, QPen(m_theme->strokeColor(), m_theme->borderWidth()));
            } else {
                QColor penBorderColor = m_theme->strokeColor();
                penBorderColor.setAlphaF(m_theme->itemOpacityDisabled());
                drawRoundedRect(painter, option->rect, DEFAULT_RADIUS, NO_FILL, QPen(penBorderColor, m_theme->borderWidth()));
            }
        }
    } break;

    default:
        QProxyStyle::drawPrimitive(element, option, painter, widget);
        break;
    }

    painter->restore();
}

void ProxyStyle::drawControl(QStyle::ControlElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (isAtelierTheme(m_theme)) {
        switch (element) {
        case CE_TabBarTabShape:
            if (const QStyleOptionTab* tab = qstyleoption_cast<const QStyleOptionTab*>(option)) {
                drawAtelierTab(painter, tab);
                return;
            }
            break;
        case CE_TabBarTabLabel:
            if (const QStyleOptionTab* tab = qstyleoption_cast<const QStyleOptionTab*>(option)) {
                QStyleOptionTab label(*tab);
                label.state &= ~State_HasFocus;
                if (!(tab->state & State_Selected)) {
                    label.palette.setColor(QPalette::WindowText, m_theme->fontSecondaryColor());
                }
                QProxyStyle::drawControl(element, &label, painter, widget);
                return;
            }
            break;
        case CE_Splitter:
        case CE_HeaderEmptyArea:
            return;
        case CE_HeaderSection: {
            // The titles of the columns lie on the card of the table, with a line under them
            painter->save();
            painter->setPen(QPen(atelierCardBorderColor(m_theme), 1.0));
            painter->drawLine(option->rect.bottomLeft(), option->rect.bottomRight());
            painter->restore();
            return;
        }
        case CE_ShapedFrame:
            if (const QStyleOptionFrame* frame = qstyleoption_cast<const QStyleOptionFrame*>(option)) {
                if (frame->frameShape == QFrame::HLine || frame->frameShape == QFrame::VLine) {
                    const QPoint center = option->rect.center();
                    painter->save();
                    painter->setPen(QPen(atelierCardBorderColor(m_theme), 1.0));
                    if (frame->frameShape == QFrame::HLine) {
                        painter->drawLine(option->rect.left(), center.y(), option->rect.right(), center.y());
                    } else {
                        painter->drawLine(center.x(), option->rect.top(), center.x(), option->rect.bottom());
                    }
                    painter->restore();
                    return;
                }
            }
            break;
        default:
            break;
        }
    }

    QProxyStyle::drawControl(element, option, painter, widget);
}

QRect ProxyStyle::subElementRect(QStyle::SubElement element, const QStyleOption* option, const QWidget* widget) const
{
    const QRect rect = QProxyStyle::subElementRect(element, option, widget);

    if (isAtelierTheme(m_theme)) {
        switch (element) {
        case SE_TabWidgetTabPane:
            return rect.adjusted(0, ATELIER_TAB_PANE_GAP, 0, 0);
        case SE_TabWidgetTabContents: {
            const QRect pane = subElementRect(SE_TabWidgetTabPane, option, widget);
            return pane.adjusted(ATELIER_CARD_PADDING, ATELIER_CARD_PADDING, -ATELIER_CARD_PADDING, -ATELIER_CARD_PADDING);
        }
        case SE_ShapedFrameContents:
            if (isAtelierCardView(m_theme, widget) || isAtelierTextBox(m_theme, widget)) {
                return option->rect.adjusted(ATELIER_CARD_PADDING, ATELIER_CARD_PADDING, -ATELIER_CARD_PADDING, -ATELIER_CARD_PADDING);
            }
            break;
        default:
            break;
        }
    }

    return rect;
}

void ProxyStyle::drawComplexControl(QStyle::ComplexControl control, const QStyleOptionComplex* option, QPainter* painter,
                                    const QWidget* widget) const
{
    StyleState styleState;
    styleState.enabled = option->state & State_Enabled;
    styleState.hovered = option->state & State_MouseOver;
    styleState.pressed = option->state & State_Sunken;
    styleState.focused = (option->state & State_KeyboardFocusChange) && (option->state & State_HasFocus);

    switch (control) {
    case CC_ScrollBar: {
        const QStyleOptionSlider* slider = qstyleoption_cast<const QStyleOptionSlider*>(option);
        if (slider && isAtelierTheme(m_theme)) {
            drawAtelierScrollBar(painter, slider, widget);
            break;
        }

        QProxyStyle::drawComplexControl(control, option, painter, widget);

        if (m_theme->configuration()->isHighContrast()) {
            QRect scrollBarHandle = QProxyStyle::subControlRect(CC_ScrollBar, option, SC_ScrollBarSlider, widget);

            QColor handleColor = m_theme->fontPrimaryColor();
            handleColor.setAlphaF(
                !styleState.enabled ? m_theme->buttonOpacityNormal()
                * m_theme->itemOpacityDisabled() : styleState.pressed ? m_theme->buttonOpacityHit() : styleState.hovered ? m_theme->buttonOpacityHover() : m_theme->buttonOpacityNormal());

            drawRoundedRect(painter, option->rect, 1, NO_FILL, QPen(m_theme->strokeColor(), m_theme->borderWidth()));
            drawRoundedRect(painter, scrollBarHandle, 1, handleColor, NO_BORDER);
        }
    } break;

    case CC_SpinBox: {
        const QStyleOptionSpinBox* spinBox = qstyleoption_cast<const QStyleOptionSpinBox*>(option);
        if (spinBox && isAtelierTheme(m_theme)) {
            drawAtelierSpinBox(painter, spinBox, styleState, widget);
            break;
        }

        QProxyStyle::drawComplexControl(control, option, painter, widget);

        QRect spinBoxFrame = QProxyStyle::subControlRect(CC_SpinBox, option, SC_SpinBoxFrame, widget);
        if (styleState.focused) {
            const bool isAtelier = isAtelierTheme(m_theme);
            const qreal radius = isAtelier ? m_theme->controlRadius() : DEFAULT_RADIUS;
            const QColor focusCol = isAtelier ? m_theme->focusColor() : m_theme->fontPrimaryColor();
            drawRoundedRect(painter, spinBoxFrame, radius, NO_FILL,
                            QPen(focusCol, m_theme->navCtrlBorderWidth()));
        }
    } break;

    default: QProxyStyle::drawComplexControl(control, option, painter, widget);
    }
}

QRect ProxyStyle::subControlRect(QStyle::ComplexControl control, const QStyleOptionComplex* option, QStyle::SubControl subControl,
                                 const QWidget* widget) const
{
    //QRect commonStyleRect = QCommonStyle::subControlRect(control, option, subControl, widget);
    QRect proxyStyleRect = QProxyStyle::subControlRect(control, option, subControl, widget);

    switch (control) {
    case QStyle::CC_GroupBox:
        if (const QStyleOptionGroupBox* optionGroupBox = qstyleoption_cast<const QStyleOptionGroupBox*>(option)) {
            int indicatorWidth = 0;
            int indicatorHeight = 0;
            int indicatorSpacing = 0;
            const QSize textSize = option->fontMetrics.boundingRect(optionGroupBox->text).size() + QSize(2, 2);

            const bool checkable = option->subControls & QStyle::SC_GroupBoxCheckBox;

            if (checkable) {
                const bool isRadioButtonGroupBox
                    =widget && strcmp(widget->metaObject()->className(), "muse::uicomponents::RadioButtonGroupBox") == 0;

                indicatorWidth = pixelMetric(isRadioButtonGroupBox ? PM_ExclusiveIndicatorWidth : PM_IndicatorWidth, option, widget);
                indicatorHeight = pixelMetric(isRadioButtonGroupBox ? PM_ExclusiveIndicatorHeight : PM_IndicatorHeight, option, widget);
                indicatorSpacing
                    = pixelMetric(isRadioButtonGroupBox ? PM_RadioButtonLabelSpacing : PM_CheckBoxLabelSpacing, option, widget);
            }

            if (subControl == SC_GroupBoxFrame) {
                int topMargin = std::max(indicatorHeight, textSize.height()) + GROUP_BOX_LABEL_SPACING;
                return option->rect.adjusted(0, topMargin, 0, 0);
            }

            if (subControl == SC_GroupBoxContents) {
                int margin = 3;
                int topMargin = margin + std::max(indicatorHeight, textSize.height()) + GROUP_BOX_LABEL_SPACING;
                return option->rect.adjusted(margin, topMargin, -margin, -margin);
            }

            const int width = textSize.width() + (checkable ? indicatorWidth + indicatorSpacing : 0);
            QRect rect;

            if (option->rect.width() > width) {
                switch (optionGroupBox->textAlignment & Qt::AlignHorizontal_Mask) {
                case Qt::AlignHCenter:
                    rect.moveLeft((option->rect.width() - width) / 2);
                    break;
                case Qt::AlignRight:
                    rect.moveLeft(option->rect.width() - width);
                    break;
                }
            }

            if (subControl == SC_GroupBoxCheckBox) {
                rect.setWidth(indicatorWidth);
                rect.setHeight(indicatorHeight);
                rect.moveTop(textSize.height() > indicatorHeight ? (textSize.height() - indicatorHeight) / 2 : 0);
            } else if (subControl == SC_GroupBoxLabel) {
                rect.setSize(textSize);
                if (checkable) {
                    rect.moveTop(textSize.height() < indicatorHeight ? (indicatorHeight - textSize.height()) / 2 : 0);
                    rect.translate(indicatorWidth + indicatorSpacing, 0);
                }
            }

            return visualRect(option->direction, option->rect, rect);
        }
        break;
    case QStyle::CC_ScrollBar: {
        // A scroll bar without arrows
        const QStyleOptionSlider* slider = qstyleoption_cast<const QStyleOptionSlider*>(option);
        if (!slider || !isAtelierTheme(m_theme)) {
            break;
        }

        const bool horizontal = slider->orientation == Qt::Horizontal;
        const int length = horizontal ? option->rect.width() : option->rect.height();
        const int range = slider->maximum - slider->minimum;
        int handleLength = length;
        if (range > 0) {
            handleLength = static_cast<int>(static_cast<qint64>(slider->pageStep) * length / (range + slider->pageStep));
            handleLength = std::min(length, std::max(handleLength, 28));
        }
        const int handleStart = sliderPositionFromValue(slider->minimum, slider->maximum, slider->sliderPosition,
                                                        length - handleLength, slider->upsideDown);

        const auto part = [&](int start, int size) {
            const QRect rect = horizontal ? QRect(start, 0, size, option->rect.height()) : QRect(0, start, option->rect.width(), size);
            return visualRect(option->direction, option->rect, rect.translated(option->rect.topLeft()));
        };

        switch (subControl) {
        case SC_ScrollBarSlider: return part(handleStart, handleLength);
        case SC_ScrollBarSubPage: return part(0, handleStart);
        case SC_ScrollBarAddPage: return part(handleStart + handleLength, length - handleStart - handleLength);
        case SC_ScrollBarGroove: return option->rect;
        case SC_ScrollBarSubLine:
        case SC_ScrollBarAddLine: return QRect();
        default: break;
        }
    } break;
    default:
        break;
    }

    return proxyStyleRect;
}

int ProxyStyle::pixelMetric(QStyle::PixelMetric metric, const QStyleOption* option, const QWidget* widget) const
{
    //! NOTE These metrics are based on the implementation in QML.
    switch (metric) {
    case PM_IndicatorWidth: // Checkbox
    case PM_IndicatorHeight:
    case PM_ExclusiveIndicatorWidth: // Radio button
    case PM_ExclusiveIndicatorHeight:
        return 20;
    case PM_CheckBoxLabelSpacing: // Checkbox
    case PM_RadioButtonLabelSpacing: // Radio button
        return 6;
    case PM_ToolBarHandleExtent: // Toolbars
        return 32;
    default:
        break;
    }

    if (isAtelierTheme(m_theme)) {
        switch (metric) {
        case PM_ScrollBarExtent:
            return ATELIER_SCROLL_BAR_WIDTH + 6;
        case PM_ScrollView_ScrollBarSpacing:
        case PM_TabBarTabOverlap:
        case PM_TabBarBaseOverlap:
        case PM_TabBarTabShiftHorizontal:
        case PM_TabBarTabShiftVertical:
            return 0;
        case PM_TabBarTabHSpace:
            return 32;
        case PM_TabBarTabVSpace:
            return 14;
        case PM_SplitterWidth:
            return 10;
        case PM_FocusFrameHMargin: // the text of the items of a view
            return qobject_cast<const QAbstractItemView*>(widget) ? 8 : QProxyStyle::pixelMetric(metric, option, widget);
        default:
            break;
        }
    }

    return QProxyStyle::pixelMetric(metric, option, widget);
}

QSize ProxyStyle::sizeFromContents(QStyle::ContentsType type, const QStyleOption* option, const QSize& contentsSize,
                                   const QWidget* widget) const
{
    QSize commonStyleSize = QCommonStyle::sizeFromContents(type, option, contentsSize, widget);
    QSize proxyStyleSize = QProxyStyle::sizeFromContents(type, option, contentsSize, widget);

    //! NOTE These calculations are based on the implementation in QML.
    switch (type) {
    case CT_PushButton:
        if (isAtelierTheme(m_theme)) {
            return QSize(std::max(contentsSize.width() + 28, 92),
                         std::max(contentsSize.height() + 12, 28));
        }
        return QSize(std::max(contentsSize.width() + 32, 132),
                     contentsSize.height() + 14);
    case CT_ToolButton:
        return contentsSize.expandedTo(QSize(30, 30));
    case CT_ComboBox:
    case CT_LineEdit:
        return proxyStyleSize.expandedTo(QSize(30, 30));
    case CT_SpinBox:
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
        return QSize(proxyStyleSize.width(), 26); // results in a height of 30
#else
        return QSize(proxyStyleSize.width(), 32); // results in a height of 30
#endif
    case CT_GroupBox: {
        const QGroupBox* groupBox = qobject_cast<const QGroupBox*>(widget);
        const bool checkable = groupBox && groupBox->isCheckable();

        if (checkable) {
            const bool isRadioButtonGroupBox
                =widget && strcmp(widget->metaObject()->className(), "muse::uicomponents::RadioButtonGroupBox") == 0;

            int pm = pixelMetric(isRadioButtonGroupBox ? PM_ExclusiveIndicatorHeight : PM_IndicatorHeight, option, widget);
            return commonStyleSize + QSize(0, std::max(pm, option->fontMetrics.height()));
        }

        return commonStyleSize + QSize(0, option->fontMetrics.height());
    } break;
    case CT_TabWidget:
        if (isAtelierTheme(m_theme)) {
            return proxyStyleSize + QSize(2 * ATELIER_CARD_PADDING, ATELIER_TAB_PANE_GAP + 2 * ATELIER_CARD_PADDING);
        }
        break;
    case CT_ItemViewItem:
        if (isAtelierTheme(m_theme)) {
            return commonStyleSize.expandedTo(QSize(26, 26));
        }
        return commonStyleSize.expandedTo(QSize(20, 20));
    case CT_MenuItem:
        if (const QStyleOptionMenuItem* optionMenuItem = qstyleoption_cast<const QStyleOptionMenuItem*>(option)) {
            if (optionMenuItem->menuItemType == QStyleOptionMenuItem::Separator) {
                return proxyStyleSize;
            }
        }
        return proxyStyleSize.expandedTo(QSize(30, 30));
    default:
        break;
    }

    return proxyStyleSize;
}

QIcon ProxyStyle::standardIcon(QStyle::StandardPixmap standardIcon, const QStyleOption* option, const QWidget* widget) const
{
    switch (standardIcon) {
    case SP_DialogOkButton:
    case SP_DialogCancelButton:
    case SP_DialogHelpButton:
    case SP_DialogOpenButton:
    case SP_DialogSaveButton:
    case SP_DialogCloseButton:
    case SP_DialogApplyButton:
    case SP_DialogResetButton:
    case SP_DialogDiscardButton:
    case SP_DialogYesButton:
    case SP_DialogNoButton:
    case SP_DialogYesToAllButton:
    case SP_DialogNoToAllButton:
    case SP_DialogSaveAllButton:
    case SP_DialogAbortButton:
    case SP_DialogRetryButton:
    case SP_DialogIgnoreButton:
        return {};
    default:
        return QProxyStyle::standardIcon(standardIcon, option, widget);
    }
}

int ProxyStyle::styleHint(QStyle::StyleHint hint, const QStyleOption* option, const QWidget* widget, QStyleHintReturn* returnData) const
{
    switch (hint) {
    case SH_DitherDisabledText:
    case SH_EtchDisabledText:
        return false;
    case SH_ItemView_ScrollMode:
        return QAbstractItemView::ScrollPerPixel;
    case SH_TabBar_Alignment:
        if (isAtelierTheme(m_theme)) {
            return Qt::AlignCenter;
        }
        break;
    default:
        break;
    }

    return QProxyStyle::styleHint(hint, option, widget, returnData);
}

// ====================================================
// QStyle elements drawing
// ====================================================

void ProxyStyle::drawButtonBackground(QPainter* painter, const QRect& rect, const StyleState& styleState, bool accentButton, bool flat,
                                      const QColor& defaultBackground, bool isCapsule) const
{
    if (isAtelierTheme(m_theme)) {
        const qreal radius = isCapsule ? rect.height() / 2.0 : m_theme->controlRadius();
        const bool dark = m_theme->isDark();
        const bool highContrast = m_theme->isHighContrast() || m_theme->increaseContrast();

        QColor fillColor(Qt::transparent);
        QColor borderColor(Qt::transparent);
        qreal borderWidth = 0.0;
        bool drawSpecular = false;

        if (accentButton) {
            if (dark) {
                fillColor = styleState.pressed ? m_theme->accentColor().darker(124)
                            : styleState.hovered ? m_theme->accentColor()
                            : m_theme->accentColor().darker(112);
                borderColor = QColor(255, 255, 255, 42);
                borderWidth = 1.0;
                drawSpecular = styleState.enabled && !highContrast;
            } else {
                fillColor = m_theme->accentColor();
                fillColor.setAlphaF(styleState.pressed ? 0.30 : styleState.hovered ? 0.22 : 0.14);
                borderColor = m_theme->accentColor();
                borderColor.setAlphaF(styleState.pressed ? 0.65 : styleState.hovered ? 0.55 : 0.45);
                borderWidth = 1.0;
                drawSpecular = styleState.enabled && !highContrast;
            }

            if (!styleState.enabled) {
                fillColor.setAlphaF(fillColor.alphaF() * m_theme->itemOpacityDisabled());
                borderColor.setAlphaF(borderColor.alphaF() * m_theme->itemOpacityDisabled());
            }
        } else if (flat) {
            if (styleState.enabled && (styleState.hovered || styleState.pressed)) {
                fillColor = dark
                            ? QColor(255, 255, 255, styleState.pressed ? 44 : 28)
                            : QColor(15, 23, 42, styleState.pressed ? 30 : 18);
            }
        } else {
            if (dark) {
                fillColor = styleState.pressed ? QColor(255, 255, 255, 52)
                            : styleState.hovered ? QColor(255, 255, 255, 36)
                            : QColor(255, 255, 255, 21);
            } else {
                fillColor = styleState.pressed ? QColor(230, 234, 242)
                            : styleState.hovered ? QColor(242, 244, 249)
                            : QColor(255, 255, 255);
            }
            borderColor = atelierControlBorderColor(m_theme, styleState.hovered || styleState.pressed);
            borderWidth = highContrast ? 1.5 : 1.0;
            drawSpecular = styleState.enabled && !highContrast;

            if (!styleState.enabled) {
                fillColor.setAlphaF(fillColor.alphaF() * m_theme->itemOpacityDisabled());
                borderColor.setAlphaF(borderColor.alphaF() * m_theme->itemOpacityDisabled());
            }
        }

        drawRoundedRect(painter, rect, radius, fillColor,
                        borderWidth > 0.0 ? QPen(borderColor, borderWidth) : NO_BORDER);

        if (drawSpecular) {
            drawTopSpecularHighlight(painter, rect, radius, dark);
        }

        if (styleState.focused) {
            drawRoundedRect(painter, rect, radius, NO_FILL,
                            QPen(m_theme->focusColor(), m_theme->navCtrlBorderWidth()));
        }
        return;
    }

    QColor backgroundColor(accentButton ? m_theme->accentColor() : defaultBackground);

    if (styleState.enabled) {
        backgroundColor.setAlphaF(styleState.pressed ? m_theme->buttonOpacityHit()
                                  : styleState.hovered ? m_theme->buttonOpacityHover()
                                  : !flat ? m_theme->buttonOpacityNormal()
                                  : 0.0);

        if (m_theme->configuration()->isHighContrast()) {
            QColor penBorderColor(m_theme->strokeColor());
            penBorderColor.setAlphaF(styleState.pressed ? m_theme->buttonOpacityHit()
                                     : styleState.hovered ? m_theme->buttonOpacityHover()
                                     : m_theme->buttonOpacityNormal());

            drawRoundedRect(painter, rect, DEFAULT_RADIUS, backgroundColor, QPen(penBorderColor, m_theme->borderWidth()));
        } else {
            drawRoundedRect(painter, rect, DEFAULT_RADIUS, backgroundColor, NO_BORDER);
        }
    } else {
        backgroundColor.setAlphaF(flat ? 0.0 : m_theme->buttonOpacityNormal() * m_theme->itemOpacityDisabled());

        drawRoundedRect(painter, rect, DEFAULT_RADIUS, backgroundColor, NO_BORDER);
    }

    if (styleState.focused) {
        drawRoundedRect(painter, rect, DEFAULT_RADIUS, NO_FILL, QPen(m_theme->fontPrimaryColor(), m_theme->navCtrlBorderWidth()));
    }
}

void ProxyStyle::drawCheckboxIndicator(QPainter* painter, const QRect& rect, const StyleState& styleState, bool checked, bool indeterminate,
                                       bool inMenu) const
{
    if (isAtelierTheme(m_theme)) {
        const QRect boxRect = rect.adjusted(1, 1, -1, -1);
        const qreal borderRadius = 5.0;
        const bool active = checked || indeterminate;

        if (!inMenu) {
            QColor fillColor;
            QColor borderColor(Qt::transparent);
            qreal borderWidth = 0.0;

            if (active) {
                fillColor = styleState.pressed ? m_theme->accentColor().darker(118)
                            : styleState.hovered ? m_theme->accentColor().lighter(108)
                            : m_theme->accentColor();
                if (!styleState.enabled) {
                    fillColor.setAlphaF(m_theme->itemOpacityDisabled());
                }
            } else {
                fillColor = m_theme->isDark()
                            ? QColor(255, 255, 255, styleState.pressed ? 34 : styleState.hovered ? 24 : 15)
                            : (styleState.pressed ? QColor(232, 236, 244)
                               : styleState.hovered ? QColor(244, 246, 251)
                               : QColor(255, 255, 255));
                borderColor = atelierControlBorderColor(m_theme, styleState.hovered || styleState.pressed);
                borderWidth = (m_theme->isHighContrast() || m_theme->increaseContrast()) ? 1.5 : 1.0;

                if (!styleState.enabled) {
                    fillColor.setAlphaF(fillColor.alphaF() * m_theme->itemOpacityDisabled());
                    borderColor.setAlphaF(borderColor.alphaF() * m_theme->itemOpacityDisabled());
                }
            }

            drawRoundedRect(painter, boxRect, borderRadius, fillColor,
                            borderWidth > 0.0 ? QPen(borderColor, borderWidth) : NO_BORDER);
        }

        if (styleState.focused) {
            drawRoundedRect(painter, rect, borderRadius + 1.0, NO_FILL,
                            QPen(m_theme->focusColor(), m_theme->navCtrlBorderWidth()));
        }

        if (active) {
            QColor tickColor = inMenu ? m_theme->fontPrimaryColor() : QColor(255, 255, 255);
            if (!styleState.enabled) {
                tickColor.setAlphaF(m_theme->itemOpacityDisabled());
            }
            painter->setPen(tickColor);
            painter->setFont(m_theme->iconsFont());
            painter->drawText(boxRect, Qt::AlignCenter,
                              iconCodeToChar(indeterminate ? IconCode::Code::MINUS : IconCode::Code::TICK_RIGHT_ANGLE));
        }
        return;
    }

    QColor backgroundColor = m_theme->buttonColor();
    const qreal borderRadius = 2;

    if (!inMenu) {
        backgroundColor.setAlphaF(!styleState.enabled ? m_theme->buttonOpacityNormal() * m_theme->itemOpacityDisabled()
                                  : styleState.pressed ? m_theme->buttonOpacityHit()
                                  : styleState.hovered ? m_theme->buttonOpacityHover()
                                  : m_theme->buttonOpacityNormal());

        QColor penBorderColor(Qt::transparent);
        int penBorderWidth = 0;
        if (m_theme->configuration()->isHighContrast()) {
            penBorderColor = m_theme->strokeColor();
            penBorderWidth = styleState.enabled ? m_theme->borderWidth() : 0;
        } else {
            penBorderWidth = styleState.enabled && (styleState.hovered || styleState.pressed) ? m_theme->borderWidth() : 0;
        }

        penBorderColor.setAlphaF(
            styleState.pressed ? m_theme->buttonOpacityHit() : styleState.hovered ? m_theme->buttonOpacityHover() : m_theme->buttonOpacityNormal());
        drawRoundedRect(painter, rect, borderRadius, backgroundColor, QPen(penBorderColor, penBorderWidth));
    }

    if (styleState.focused) {
        drawRoundedRect(painter, rect, borderRadius, NO_FILL, QPen(m_theme->fontPrimaryColor(), m_theme->navCtrlBorderWidth()));
    }

    if (checked || indeterminate) {
        QColor tickColor = m_theme->fontPrimaryColor();
        if (!styleState.enabled) {
            tickColor.setAlphaF(m_theme->itemOpacityDisabled());
        }
        painter->setPen(tickColor);
        painter->setFont(m_theme->iconsFont());
        painter->drawText(rect, Qt::AlignCenter,
                          iconCodeToChar(indeterminate ? IconCode::Code::MINUS : IconCode::Code::TICK_RIGHT_ANGLE));
    }
}

void ProxyStyle::drawRadioButtonIndicator(QPainter* painter, const QRect& rect, const StyleState& styleState, bool selected) const
{
    if (isAtelierTheme(m_theme)) {
        const QPointF center = QRectF(rect).center();
        qreal outerRadius = 9.0;

        if (styleState.focused) {
            const QRectF focusRect(center.x() - outerRadius - 1.0, center.y() - outerRadius - 1.0,
                                   (outerRadius + 1.0) * 2.0, (outerRadius + 1.0) * 2.0);
            drawRoundedRect(painter, focusRect, outerRadius + 1.0, NO_FILL,
                            QPen(m_theme->focusColor(), m_theme->navCtrlBorderWidth()));
            outerRadius -= 1.0;
        }

        const QRectF outerRect(center.x() - outerRadius, center.y() - outerRadius, outerRadius * 2.0, outerRadius * 2.0);
        if (selected || styleState.pressed) {
            QColor fill = styleState.pressed ? m_theme->accentColor().darker(118)
                          : styleState.hovered ? m_theme->accentColor().lighter(108)
                          : m_theme->accentColor();
            if (!styleState.enabled) {
                fill.setAlphaF(m_theme->itemOpacityDisabled());
            }
            drawRoundedRect(painter, outerRect, outerRadius, fill, NO_BORDER);

            const qreal innerRadius = 3.5;
            const QRectF innerRect(center.x() - innerRadius, center.y() - innerRadius, innerRadius * 2.0, innerRadius * 2.0);
            QColor dotColor(255, 255, 255);
            if (!styleState.enabled) {
                dotColor.setAlphaF(m_theme->itemOpacityDisabled());
            }
            drawRoundedRect(painter, innerRect, innerRadius, dotColor, NO_BORDER);
        } else {
            QColor fill = m_theme->isDark()
                          ? QColor(255, 255, 255, styleState.hovered ? 24 : 15)
                          : (styleState.hovered ? QColor(244, 246, 251) : QColor(255, 255, 255));
            QColor border = atelierControlBorderColor(m_theme, styleState.hovered);
            if (!styleState.enabled) {
                fill.setAlphaF(fill.alphaF() * m_theme->itemOpacityDisabled());
                border.setAlphaF(border.alphaF() * m_theme->itemOpacityDisabled());
            }
            drawRoundedRect(painter, outerRect, outerRadius, fill, QPen(border, 1.0));
        }
        return;
    }

    QColor borderColor = m_theme->fontPrimaryColor();
    QColor backgroundColor = m_theme->textFieldColor();

    if (!styleState.enabled) {
        borderColor.setAlphaF(m_theme->itemOpacityDisabled());
    } else if (styleState.pressed) {
        borderColor.setAlphaF(m_theme->buttonOpacityHit());
    } else if (styleState.hovered) {
        borderColor.setAlphaF(m_theme->buttonOpacityHover());
    } else {
        borderColor.setAlphaF(m_theme->buttonOpacityNormal());
    }

    const int borderWidth = 1;
    qreal outerCircleRadius = 10; // diameter = 20

    if (styleState.focused) {
        const qreal focusCircleRadius = outerCircleRadius;
        const QRect focusCircleRect(rect.center() + QPoint(1, 1) - QPoint(focusCircleRadius, focusCircleRadius),
                                    QSize(focusCircleRadius, focusCircleRadius) * 2);
        drawRoundedRect(painter, focusCircleRect, focusCircleRadius, NO_FILL,
                        QPen(m_theme->fontPrimaryColor(), m_theme->navCtrlBorderWidth()));

        outerCircleRadius -= m_theme->navCtrlBorderWidth();
    }

    const QRect outerCircleRect(rect.center() + QPoint(1, 1) - QPoint(outerCircleRadius, outerCircleRadius),
                                QSize(outerCircleRadius, outerCircleRadius) * 2);
    drawRoundedRect(painter, outerCircleRect, outerCircleRadius, backgroundColor, QPen(borderColor, borderWidth));

    if (selected || styleState.pressed) {
        QColor centerColor = m_theme->accentColor();
        const int innerCircleRadius = 5; // diameter = 10
        const QRect innerCircleRect(rect.center() + QPoint(1, 1) - QPoint(innerCircleRadius, innerCircleRadius),
                                    QSize(innerCircleRadius, innerCircleRadius) * 2);
        drawRoundedRect(painter, innerCircleRect, innerCircleRadius, centerColor);
    }
}

void ProxyStyle::drawLineEditBackground(QPainter* painter, const QRect& rect, const StyleState& styleState, bool editing) const
{
    if (isAtelierTheme(m_theme)) {
        const qreal radius = m_theme->controlRadius();
        QColor backgroundColor = m_theme->textFieldColor();
        if (!styleState.enabled) {
            backgroundColor.setAlphaF(m_theme->itemOpacityDisabled());
        }

        if (editing || styleState.focused) {
            QColor glowColor = m_theme->focusColor();
            glowColor.setAlphaF(0.20);
            drawRoundedRect(painter, rect, radius, NO_FILL, QPen(glowColor, 2.0));
        }

        const QRectF editRect = QRectF(rect).adjusted(1.0, 1.0, -1.0, -1.0);
        QColor borderColor = (editing || styleState.focused)
                             ? m_theme->focusColor()
                             : atelierControlBorderColor(m_theme, styleState.hovered);
        if (!styleState.enabled) {
            borderColor.setAlphaF(borderColor.alphaF() * m_theme->itemOpacityDisabled());
        }

        const qreal borderWidth = (editing || styleState.focused)
                                  ? 1.5
                                  : ((m_theme->isHighContrast() || m_theme->increaseContrast()) ? 1.5 : 1.0);
        drawRoundedRect(painter, editRect, qMax<qreal>(0.0, radius - 1.0), backgroundColor, QPen(borderColor, borderWidth));
        return;
    }

    QColor backgroundColor = m_theme->textFieldColor();
    backgroundColor.setAlphaF(!styleState.enabled ? m_theme->itemOpacityDisabled() : (editing ? 1 : (styleState.hovered ? 0.6 : 1)));

    if (styleState.focused) {
        drawRoundedRect(painter, rect, DEFAULT_RADIUS, NO_FILL, QPen(m_theme->fontPrimaryColor(), m_theme->navCtrlBorderWidth()));
    }

    QRect editRect = rect.adjusted(m_theme->navCtrlBorderWidth(), m_theme->navCtrlBorderWidth(),
                                   -m_theme->navCtrlBorderWidth(), -m_theme->navCtrlBorderWidth());
    QColor penBorderColor = editing ? m_theme->accentColor() : m_theme->strokeColor();
    penBorderColor.setAlphaF(editing ? 1 : (styleState.hovered ? 0.6 : 1));
    int borderWidth = m_theme->configuration()->isHighContrast() ? m_theme->borderWidth() : 1;

    if (styleState.enabled) {
        drawRoundedRect(painter, editRect, DEFAULT_RADIUS, backgroundColor, QPen(penBorderColor, borderWidth));
    } else {
        drawRoundedRect(painter, editRect, DEFAULT_RADIUS, backgroundColor, QPen(penBorderColor, 1));
    }
}

void ProxyStyle::drawIndicatorIcon(QPainter* painter, const QRect& rect, const StyleState& styleState,
                                   QStyle::PrimitiveElement element) const
{
    QColor color = m_theme->fontPrimaryColor();
    if (!styleState.enabled) {
        color.setAlphaF(m_theme->itemOpacityDisabled());
    }
    painter->setPen(color);
    painter->setFont(m_theme->iconsFont());

    IconCode::Code code;
    switch (element) {
    case QStyle::PE_IndicatorSpinPlus:
        code = IconCode::Code::PLUS;
        break;
    case QStyle::PE_IndicatorSpinMinus:
        code = IconCode::Code::MINUS;
        break;
    case QStyle::PE_IndicatorSpinUp:
        code = IconCode::Code::SMALL_ARROW_UP;
        break;
    case QStyle::PE_IndicatorSpinDown:
        code = IconCode::Code::SMALL_ARROW_DOWN;
        break;
    default:
        return;
    }

    painter->drawText(rect, Qt::AlignCenter, iconCodeToChar(code));
    if (!isAtelierTheme(m_theme)) {
        drawRoundedRect(painter, rect, 1, NO_FILL, QPen(m_theme->strokeColor(), m_theme->borderWidth())); //does nothing apparently
    }
}

void ProxyStyle::drawViewItemBackground(QPainter* painter, const QRect& rect, const StyleState& styleState, bool selected) const
{
    if (isAtelierTheme(m_theme)) {
        const QRectF itemRect = QRectF(rect).adjusted(2.0, 1.0, -2.0, -1.0);
        const qreal radius = 6.0;
        QColor backgroundColor(Qt::transparent);

        if (selected) {
            backgroundColor = m_theme->isDark() ? m_theme->accentColor().darker(115) : m_theme->accentColor();
            backgroundColor.setAlphaF(styleState.enabled ? 0.90 : 0.90 * m_theme->itemOpacityDisabled());
        } else if (styleState.enabled && styleState.pressed) {
            backgroundColor = m_theme->isDark() ? QColor(255, 255, 255, 36) : QColor(15, 23, 42, 26);
        } else if (styleState.enabled && styleState.hovered) {
            backgroundColor = m_theme->isDark() ? QColor(255, 255, 255, 20) : QColor(15, 23, 42, 14);
        }

        if (backgroundColor.alpha() > 0) {
            drawRoundedRect(painter, itemRect, radius, backgroundColor, NO_BORDER);
        }

        if (m_theme->isHighContrast()) {
            drawRoundedRect(painter, itemRect, radius, NO_FILL, QPen(atelierCardBorderColor(m_theme), 1.0));
        }

        if (styleState.focused) {
            drawRoundedRect(painter, itemRect, radius, NO_FILL,
                            QPen(m_theme->focusColor(), m_theme->navCtrlBorderWidth()));
        }
        return;
    }

    QColor backgroundColor(Qt::transparent);
    if (selected) {
        backgroundColor = m_theme->accentColor();
        backgroundColor.setAlphaF(
            styleState.enabled ? m_theme->accentOpacityHit() : m_theme->accentOpacityHit() * m_theme->itemOpacityDisabled());
    } else if (styleState.enabled && styleState.pressed) {
        backgroundColor = m_theme->buttonColor();
        backgroundColor.setAlphaF(m_theme->buttonOpacityHit());
    } else if (styleState.enabled && styleState.hovered) {
        backgroundColor = m_theme->buttonColor();
        backgroundColor.setAlphaF(m_theme->buttonOpacityHover());
    }

    painter->fillRect(rect, backgroundColor);

    if (m_theme->configuration()->isHighContrast()) {
        drawRoundedRect(painter, rect, 1, NO_FILL, QPen(m_theme->strokeColor(), m_theme->borderWidth()));
    }

    if (styleState.focused) {
        drawRoundedRect(painter, rect, 1, NO_FILL, QPen(m_theme->fontPrimaryColor(), m_theme->navCtrlBorderWidth()));
    }
}

//! NOTE The tabs share one track, on which the current one is a thumb, as in the segmented controls in QML
void ProxyStyle::drawAtelierTab(QPainter* painter, const QStyleOptionTab* option) const
{
    const bool dark = m_theme->isDark();
    const bool highContrast = m_theme->isHighContrast() || m_theme->increaseContrast();
    const bool enabled = option->state & State_Enabled;
    const bool isLeftToRight = option->direction == Qt::LeftToRight;
    const bool isFirst = option->position == QStyleOptionTab::OnlyOneTab || option->position == QStyleOptionTab::Beginning;
    const bool isLast = option->position == QStyleOptionTab::OnlyOneTab || option->position == QStyleOptionTab::End;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    // The part of the track under this tab: its ends which are not the ends of the track are cut off
    const QRectF rect(option->rect);
    const qreal radius = rect.height() / 2.0;
    QRectF track = rect;
    if (!(isLeftToRight ? isFirst : isLast)) {
        track.setLeft(track.left() - rect.height());
    }
    if (!(isLeftToRight ? isLast : isFirst)) {
        track.setRight(track.right() + rect.height());
    }

    painter->setClipRect(option->rect);
    drawRoundedRect(painter, track, radius, dark ? QColor(255, 255, 255, highContrast ? 36 : 19) : QColor(15, 23, 42, highContrast ? 23 : 14));

    const QRectF thumb = rect.adjusted(ATELIER_TAB_TRACK_PADDING, ATELIER_TAB_TRACK_PADDING,
                                       -ATELIER_TAB_TRACK_PADDING, -ATELIER_TAB_TRACK_PADDING);
    const qreal thumbRadius = thumb.height() / 2.0;

    if (option->state & State_Selected) {
        drawRoundedRect(painter, thumb, thumbRadius, dark ? QColor(255, 255, 255, 46) : QColor(255, 255, 255, 240),
                        highContrast ? QPen(atelierCardBorderColor(m_theme), 1.0) : NO_BORDER);
    } else if (enabled && (option->state & State_MouseOver)) {
        drawRoundedRect(painter, thumb, thumbRadius, dark ? QColor(255, 255, 255, 22) : QColor(15, 23, 42, 14));
    }

    if ((option->state & State_KeyboardFocusChange) && (option->state & State_HasFocus)) {
        drawRoundedRect(painter, thumb, thumbRadius, NO_FILL, QPen(m_theme->focusColor(), m_theme->navCtrlBorderWidth()));
    }

    painter->restore();
}

void ProxyStyle::drawAtelierScrollBar(QPainter* painter, const QStyleOptionSlider* option, const QWidget* widget) const
{
    if (option->maximum <= option->minimum) {
        return;
    }

    const bool isHandleActive = option->activeSubControls & SC_ScrollBarSlider;
    const bool hovered = option->state & State_MouseOver;
    const bool pressed = isHandleActive && (option->state & State_Sunken);

    QColor color = m_theme->fontPrimaryColor();
    color.setAlphaF((m_theme->isHighContrast() || m_theme->increaseContrast()) ? 0.90 : pressed ? 0.55 : hovered ? 0.42 : 0.26);

    const QRectF handle = subControlRect(CC_ScrollBar, option, SC_ScrollBarSlider, widget);
    const qreal half = ATELIER_SCROLL_BAR_WIDTH / 2.0;
    const QRectF bar = option->orientation == Qt::Horizontal
                       ? QRectF(handle.left() + 2, handle.center().y() - half, handle.width() - 4, ATELIER_SCROLL_BAR_WIDTH)
                       : QRectF(handle.center().x() - half, handle.top() + 2, ATELIER_SCROLL_BAR_WIDTH, handle.height() - 4);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    drawRoundedRect(painter, bar, half, color);
    painter->restore();
}

void ProxyStyle::drawAtelierSpinBox(QPainter* painter, const QStyleOptionSpinBox* option, const StyleState& styleState,
                                    const QWidget* widget) const
{
    const bool dark = m_theme->isDark();
    const qreal radius = m_theme->controlRadius();
    const QRect frame = option->rect;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    drawLineEditBackground(painter, frame, styleState, option->state & State_HasFocus);

    const auto drawStep = [&](SubControl step, QAbstractSpinBox::StepEnabledFlag flag, PrimitiveElement arrow) {
        const QRect rect = subControlRect(CC_SpinBox, option, step, widget);
        const bool isActive = option->activeSubControls == step;

        StyleState stepState;
        stepState.enabled = styleState.enabled && (option->stepEnabled & flag);
        stepState.hovered = isActive && styleState.hovered;
        stepState.pressed = isActive && styleState.pressed;

        if (stepState.enabled && (stepState.hovered || stepState.pressed)) {
            QPainterPath clip;
            clip.addRoundedRect(QRectF(frame).adjusted(1, 1, -1, -1), radius - 1, radius - 1);
            painter->save();
            painter->setClipPath(clip);
            painter->fillRect(rect, dark ? QColor(255, 255, 255, stepState.pressed ? 44 : 24)
                              : QColor(15, 23, 42, stepState.pressed ? 30 : 16));
            painter->restore();
        }

        painter->save();
        drawIndicatorIcon(painter, rect, stepState, arrow);
        painter->restore();
    };

    if (option->buttonSymbols != QAbstractSpinBox::NoButtons) {
        const QRect up = subControlRect(CC_SpinBox, option, SC_SpinBoxUp, widget);
        painter->setPen(QPen(atelierCardBorderColor(m_theme), 1.0));
        const qreal x = option->direction == Qt::LeftToRight ? up.left() - 0.5 : up.right() + 1.5;
        painter->drawLine(QPointF(x, frame.top() + 2), QPointF(x, frame.bottom() - 1));

        drawStep(SC_SpinBoxUp, QAbstractSpinBox::StepUpEnabled, PE_IndicatorSpinUp);
        drawStep(SC_SpinBoxDown, QAbstractSpinBox::StepDownEnabled, PE_IndicatorSpinDown);
    }

    painter->restore();
}

void ProxyStyle::drawToolbarGrip(QPainter* painter, const QRect& rect, bool horizontal) const
{
    QColor gripColor(m_theme->fontPrimaryColor());
    gripColor.setAlphaF(0.5);
    painter->setPen(gripColor);
    painter->setFont(m_theme->iconsFont());

    int rotation = horizontal ? 0 : 90;
    QRect r = horizontal ? rect : QRect(rect.topLeft() + QPoint(0, -rect.width()),
                                        rect.size().transposed());
    painter->rotate(rotation);
    painter->drawText(r, Qt::AlignCenter, iconCodeToChar(IconCode::Code::TOOLBAR_GRIP));
    painter->rotate(-rotation);
}
