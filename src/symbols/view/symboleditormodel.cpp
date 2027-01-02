/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited and others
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
#include "symboleditormodel.h"

#include <algorithm>

#include <QClipboard>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QMimeData>

#include "engraving/dom/masterscore.h"
#include "engraving/dom/mscore.h"
#include "engraving/iengravingfont.h"
#include "engraving/symbols/symboldefinitionrw.h"
#include "engraving/symbols/symboldrawing.h"
#include "engraving/symbols/symbolinsertion.h"
#include "engraving/symbols/symbollibrary.h"
#include "engraving/types/symnames.h"
#include "translation.h"

#include "../internal/editor/layergeometry.h"
#include "../internal/editor/svgimport.h"
#include "../internal/editor/symbollooks.h"
#include "../internal/editor/symbolproperties.h"
#include "../internal/symbolnames.h"
#include "scorestyle.h"

using namespace mu::symbols;
using namespace mu::engraving;
using namespace muse;

using EditedPart = SymbolEditorDocument::Part;

static const QString LAYERS_MIME("application/musescore/symbollayers");

SymbolEditorModel::SymbolEditorModel(QObject* parent)
    : QObject(parent), Injectable(iocCtxForQmlObject(this))
{
    m_canvas = std::make_unique<SymbolCanvasController>(&m_document, [this](const SymbolLayer& layer) { return boxOf(layer); });
    m_canvas->setLineParts([this](const SymbolDefinition& definition) {
        SymbolLineGeometry line;
        line.end = PointF(SymbolCanvasController::LINE_LENGTH * SPATIUM20, 0.0);
        SymbolDrawing::LineParts parts = SymbolDrawing::lineParts(definition, line, SymbolDrawing::params(style(), SPATIUM20));
        for (RectF* box : { &parts.start, &parts.body, &parts.middle, &parts.end }) {
            *box = RectF(box->topLeft() / SPATIUM20, box->size() / SPATIUM20);
        }
        for (PointF* offset : { &parts.startOffset, &parts.middleOffset, &parts.endOffset }) {
            *offset /= SPATIUM20;
        }
        return parts;
    });
    m_canvas->textRequested = [this]() { emit textRequested(); };
    m_canvas->changed = [this]() {
        emit toolChanged();
        m_canvasChanged.notify();
    };
    m_document.changed().onNotify(this, [this]() {
        setError(QString());
        emit changed();
        m_canvasChanged.notify();
    });
}

//---------------------------------------------------------
//   Opening and saving
//---------------------------------------------------------

String SymbolEditorModel::newName(SymbolKind kind) const
{
    const QStringList names { muse::qtrc("symbols", "New symbol"), muse::qtrc("symbols", "New line"),
                              muse::qtrc("symbols", "New notehead"), muse::qtrc("symbols", "New shape") };
    const String name = names.at(static_cast<int>(kind));
    auto isUsed = [this](const String& candidate) {
        const SymbolDefinitions& own = library()->own();
        return std::any_of(own.cbegin(), own.cend(), [&candidate](const SymbolDefinitionPtr& definition) {
            return definition->name == candidate;
        });
    };
    String unique = name;
    for (int number = 2; isUsed(unique); ++number) {
        unique = name + u" " + String::number(number);
    }
    return unique;
}

void SymbolEditorModel::load(const QString& id, bool isFromScore, int kind, bool isOnlySelected)
{
    const Score* score = currentScore(globalContext().get());
    const SymbolDefinitionPtr inScore = score && !id.isEmpty() ? score->masterScore()->symbolLibrary()->definition(id) : nullptr;
    const SymbolDefinitionPtr inLibrary = library()->source(id) == SymbolSource::Own ? library()->definition(id) : nullptr;
    const SymbolDefinitionPtr draft = id.isEmpty() ? library()->takeDraft() : nullptr;
    const SymbolDefinitionPtr opened = draft ? draft : isFromScore && inScore ? inScore : library()->definition(id);

    auto isLikeOpened = [&opened](const SymbolDefinitionPtr& definition) {
        return definition && opened && SymbolDefinitionRW::isSameLook(*definition, *opened);
    };
    m_isFromScore = isFromScore && inScore;
    m_isOnlySelected = m_isFromScore && isOnlySelected;
    m_isDraft = draft != nullptr;
    m_isNew = m_isDraft || !opened;
    m_isInLibrary = m_isNew || !isFromScore || isLikeOpened(inLibrary);
    m_isInScore = isLikeOpened(inScore);

    SymbolDefinition definition = opened ? *opened : SymbolDefinition();
    if (!opened) {
        definition.id = SymbolDefinition::newId();
        definition.kind = static_cast<SymbolKind>(std::clamp(kind, 0, static_cast<int>(SymbolKind::Shape)));
        definition.name = newName(definition.kind);
        if (definition.kind == SymbolKind::Notehead) {
            definition.anchor = SymbolDefinition::Anchor::Note;
        }
    }
    if (definition.kind == SymbolKind::Shape && !definition.shape.hasOwnLine) {
        const String& named = definition.shape.continuationLine;
        const SymbolDefinitionPtr inUse = isFromScore && score && !named.empty() ? score->masterScore()->symbolLibrary()->definition(named)
                                          : nullptr;
        const SymbolDefinitionPtr line = inUse || named.empty() ? inUse : library()->definition(named);
        giveOwnLine(definition, line ? *line : *SymbolDrawing::plainContinuation());
    }
    m_openedName = definition.name;
    m_shownName = SymbolNames::displayName(definition);
    m_document.open(definition);
    emit scopeChanged();
    emit linesChanged();

    library()->changed().onNotify(this, [this]() {
        emit linesChanged();
        emit changed(); // a line can have another look now
    }, async::Asyncable::AsyncMode::AsyncSetRepeat);
}

bool SymbolEditorModel::canSave() const
{
    return !m_document.definition().name.trimmed().empty();
}

bool SymbolEditorModel::save()
{
    m_canvas->finish();
    if (!canSave()) {
        return false;
    }

    SymbolDefinition definition = m_document.definition();
    definition.name = definition.name.trimmed();
    if (definition.kind == SymbolKind::Shape && (definition.shape.type == SymbolShapeStyle::Type::Contour || boxLine().isEmpty())) {
        giveOwnLine(definition, SymbolDefinition());
        definition.shape.hasOwnLine = false; // the plain arrow
    }
    if (!SymbolDefinitionRW::isWithinLimits(definition)) {
        setError(muse::qtrc("symbols", "The symbol is too large."));
        return false;
    }
    const auto saved = std::make_shared<const SymbolDefinition>(definition);
    if (m_isOnlySelected) {
        inserter()->changeDefinitionOfSelected(saved);
        return true;
    }
    if (m_isInLibrary) {
        const Ret ret = library()->save(defaultOf(saved));
        if (!ret) {
            setError(QString::fromStdString(ret.text()));
            return false;
        }
    }
    if (m_isInScore) {
        inserter()->changeDefinition(saved);
    }
    return true;
}

SymbolDefinitionPtr SymbolEditorModel::defaultOf(const SymbolDefinitionPtr& saved) const
{
    const SymbolDefinitionPtr original = m_isFromScore && !saved->copyOf.empty() && library()->source(saved->id) == SymbolSource::Score
                                         ? library()->definition(saved->copyOf) : nullptr;
    if (!original) {
        return saved;
    }
    SymbolDefinition changed = *saved;
    changed.id = original->id;
    changed.copyOf = original->copyOf;
    if (changed.name == m_openedName) {
        changed.name = original->name;
    }
    return std::make_shared<const SymbolDefinition>(changed);
}

bool SymbolEditorModel::hasChanges() const
{
    return m_isDraft || m_document.isChanged() || m_canvas->hasUnfinishedPath();
}

void SymbolEditorModel::askToSave()
{
    using Button = IInteractive::Button;
    const std::string question = muse::qtrc("symbols", "Save the changes to “%1”?")
                                 .arg(SymbolNames::displayName(m_document.definition())).toStdString();
    auto promise = interactive()->question(question, std::string(), { interactive()->buttonData(Button::Cancel),
                                                                      interactive()->buttonData(Button::DontSave),
                                                                      interactive()->buttonData(Button::Save) },
                                           static_cast<int>(Button::Save));
    promise.onResolve(this, [this](const IInteractive::Result& result) {
        if (result.isButton(Button::DontSave) || (result.isButton(Button::Save) && save())) {
            emit closeRequested();
        }
    });
}

QString SymbolEditorModel::scope() const
{
    if (m_isNew) {
        return QString();
    }
    if (m_isOnlySelected) {
        return muse::qtrc("symbols", "Changes only what is selected");
    }
    if (m_isInScore && !m_isInLibrary) {
        return muse::qtrc("symbols", "Changes this score only");
    }
    if (isBuiltIn()) {
        return m_isInScore ? muse::qtrc("symbols", "Changes this score and what is added from now on")
               : muse::qtrc("symbols", "Changes what is added from now on");
    }
    return m_isInScore ? muse::qtrc("symbols", "Changes this score and My symbols") : muse::qtrc("symbols", "Changes My symbols only");
}

bool SymbolEditorModel::isBuiltIn() const
{
    const SymbolDefinition& definition = m_document.definition();
    const String& id = m_isFromScore && !definition.copyOf.empty() ? definition.copyOf : definition.id;
    return library()->isChangedBuiltIn(id) || library()->source(id) == SymbolSource::BuiltIn;
}

bool SymbolEditorModel::canBeDefault() const
{
    return m_isFromScore && !m_isOnlySelected;
}

bool SymbolEditorModel::isDefault() const
{
    return m_isInLibrary;
}

void SymbolEditorModel::setIsDefault(bool isDefault)
{
    if (m_isInLibrary != isDefault) {
        m_isInLibrary = isDefault;
        emit scopeChanged();
    }
}

void SymbolEditorModel::setError(const QString& error)
{
    if (m_error != error) {
        m_error = error;
        emit errorChanged();
    }
}

QString SymbolEditorModel::error() const
{
    return m_error;
}

//---------------------------------------------------------
//   What the controls show
//---------------------------------------------------------

QVariantMap SymbolEditorModel::values() const
{
    QVariantMap values = SymbolProperties::read(m_document);
    if (m_document.definition().name == m_openedName) {
        values["name"] = m_shownName;
    }
    values["boxLine"] = boxLine();
    return values;
}

void SymbolEditorModel::editLine(const QString& name)
{
    QString id = values().value(name).toString();
    if (id.isEmpty()) {
        id = String(name == "durationLine" ? SymbolInsertion::PLAIN_DURATION : SymbolInsertion::PLAIN_TRANSITION).toQString();
    }
    UriQuery uri("musescore://symbols/editor");
    uri.addParam("symbolId", Val(id.toStdString()));
    uri.addParam("isFromScore", Val(m_isFromScore));
    interactive()->open(uri);
}

void SymbolEditorModel::setValue(const QString& name, const QVariant& value)
{
    if (name == "boxLine") {
        const String id = value.toString();
        const SymbolDefinitionPtr line = id.empty() ? SymbolDrawing::plainContinuation() : library()->definition(id);
        if (line) {
            m_document.change([&line](SymbolDefinition& definition) { giveOwnLine(definition, *line); });
        }
        return;
    }
    SymbolProperties::write(m_document, name, value);
    if (name == "line.text" || name == "startCap.look" || name == "endCap.look") {
        selectOnlyText();
    }
    if (m_document.definition().kind == SymbolKind::Shape && !m_document.definition().shape.hasOwnLine) { // it was something else
        m_document.joinToLastStep([](SymbolDefinition& definition) { giveOwnLine(definition, *SymbolDrawing::plainContinuation()); });
    }
}

void SymbolEditorModel::selectOnlyText()
{
    const SymbolLayers& layers = m_document.layers();
    if (m_document.selection().empty() && layers.size() == 1 && layers.front().type == SymbolLayer::Type::Text) {
        m_document.select({ 0 });
    }
}

bool SymbolEditorModel::isAnyAdjusted(const QStringList& names) const
{
    return std::any_of(names.cbegin(), names.cend(), [this](const QString& name) { return !SymbolProperties::isUsual(m_document, name); });
}

QVariant SymbolEditorModel::definition() const
{
    return QVariant::fromValue(std::make_shared<const SymbolDefinition>(m_document.definition()));
}

QString SymbolEditorModel::layerTitle(const SymbolLayer& layer)
{
    switch (layer.type) {
    case SymbolLayer::Type::Glyph:
        return SymNames::translatedUserNameForSymId(SymNames::symIdByName(layer.glyph)).toQString();
    case SymbolLayer::Type::Text:
        return layer.text.toQString();
    case SymbolLayer::Type::Path:
        return layer.path.elementCount() == 2 ? muse::qtrc("symbols", "Straight line") : muse::qtrc("symbols", "Outline");
    }
    return QString();
}

QVariantList SymbolEditorModel::layers() const
{
    QVariantList list;
    const SymbolLayers& layers = m_document.layers();
    for (size_t i = layers.size(); i-- > 0;) {
        auto alone = std::make_shared<SymbolDefinition>();
        alone->layers = { layers.at(i) };
        list << QVariantMap {
            { "index", static_cast<int>(i) },
            { "title", layerTitle(layers.at(i)) },
            { "definition", QVariant::fromValue(SymbolDefinitionPtr(alone)) },
            { "isSelected", m_document.selection().count(i) > 0 },
        };
    }
    return list;
}

QVariantList SymbolEditorModel::parts() const
{
    auto part = [](const QString& title, EditedPart value) {
        return QVariantMap { { "title", title }, { "value", static_cast<int>(value) } };
    };

    const SymbolDefinition& definition = m_document.definition();
    if (definition.kind == SymbolKind::Notehead) {
        return { part(muse::qtrc("symbols", "Quarter"), EditedPart::HeadQuarter), part(muse::qtrc("symbols", "Half"), EditedPart::HeadHalf),
                 part(muse::qtrc("symbols", "Whole"), EditedPart::HeadWhole), part(muse::qtrc("symbols", "Breve"), EditedPart::HeadBreve) };
    }
    const bool isBox = definition.kind == SymbolKind::Shape && definition.shape.type == SymbolShapeStyle::Type::Box;
    if (definition.kind == SymbolKind::Line || isBox) {
        QVariantList parts;
        if (isBox) {
            parts << part(muse::qtrc("symbols", "Box"), EditedPart::Main);
        }
        return parts << part(muse::qtrc("symbols", "Start"), EditedPart::StartCap)
                     << part(muse::qtrc("symbols", "Line"), isBox ? EditedPart::BoxLine : EditedPart::Main)
                     << part(muse::qtrc("symbols", "Middle"), EditedPart::Middle)
                     << part(muse::qtrc("symbols", "End"), EditedPart::EndCap);
    }
    return {};
}

int SymbolEditorModel::part() const
{
    return static_cast<int>(m_document.part());
}

void SymbolEditorModel::setPart(int part)
{
    m_canvas->finish();
    m_document.setPart(static_cast<EditedPart>(part));
    selectOnlyText();
    if (!hasLayers() && !hasPoints()) {
        m_canvas->setTool(SymbolCanvasController::Tool::Select);
    }
}

int SymbolEditorModel::tool() const
{
    return static_cast<int>(m_canvas->tool());
}

void SymbolEditorModel::setTool(int tool)
{
    m_canvas->setTool(static_cast<SymbolCanvasController::Tool>(tool));
}

bool SymbolEditorModel::hasLayers() const
{
    return m_document.hasLayers();
}

bool SymbolEditorModel::hasPoints() const
{
    return !m_canvas->points().empty();
}

int SymbolEditorModel::selectedCount() const
{
    return static_cast<int>(m_document.selection().size());
}

bool SymbolEditorModel::canUndo() const
{
    return m_document.canUndo();
}

bool SymbolEditorModel::canRedo() const
{
    return m_document.canRedo();
}

QVariantList SymbolEditorModel::lines() const
{
    QVariantList list { QVariantMap { { "text", muse::qtrc("symbols", "Plain") }, { "value", QString() } } };
    auto add = [&list, this](const SymbolDefinitions& definitions) {
        for (const SymbolDefinitionPtr& definition : definitions) {
            if (definition->kind == SymbolKind::Line && definition->id != m_document.definition().id) {
                list << QVariantMap { { "text", SymbolNames::displayName(*definition) }, { "value", definition->id.toQString() } };
            }
        }
    };
    SymbolDefinitions own = library()->own();
    own.erase(std::remove_if(own.begin(), own.end(), [this](const SymbolDefinitionPtr& definition) {
        return library()->isChangedBuiltIn(definition->id);
    }), own.end());
    add(own);
    add(library()->builtInAsChanged());
    return list;
}

void SymbolEditorModel::giveOwnLine(SymbolDefinition& box, const SymbolDefinition& like)
{
    box.body = like.body;
    box.startCap = like.startCap;
    box.endCap = like.endCap;
    box.shape.hasOwnLine = true;
    box.shape.continuationLine = String();
}

static const QString OWN_LINE("own");

//! The one it looks like. Empty: the plain arrow
QString SymbolEditorModel::boxLine() const
{
    auto lookOf = [](const SymbolDefinition& definition) {
        SymbolDefinition look;
        look.kind = SymbolKind::Line;
        look.body = definition.body;
        look.startCap = definition.startCap;
        look.endCap = definition.endCap;
        return look;
    };
    const SymbolDefinition own = lookOf(m_document.definition());
    if (SymbolDefinitionRW::isSame(own, lookOf(*SymbolDrawing::plainContinuation()))) {
        return QString();
    }
    for (const QVariant& line : lines()) {
        const QString id = line.toMap()["value"].toString();
        const SymbolDefinitionPtr definition = id.isEmpty() ? nullptr : library()->definition(id);
        if (definition && SymbolDefinitionRW::isSame(own, lookOf(*definition))) {
            return id;
        }
    }
    return OWN_LINE;
}

QVariantList SymbolEditorModel::boxLines() const
{
    QVariantList list = lines();
    if (boxLine() == OWN_LINE) {
        list.prepend(QVariantMap { { "text", muse::qtrc("symbols", "Own style") }, { "value", OWN_LINE } });
    }
    return list;
}

//---------------------------------------------------------
//   Looks
//---------------------------------------------------------

static QVariantMap lookItem(const QString& title, int value, const SymbolDefinition& picture)
{
    return { { "title", title }, { "value", value },
             { "definition", QVariant::fromValue(std::make_shared<const SymbolDefinition>(picture)) } };
}

QVariantList SymbolEditorModel::lineLooks() const
{
    using Look = SymbolLooks::Line;
    QVariantList list;
    auto add = [&list](const QString& title, Look look) { list << lookItem(title, static_cast<int>(look), SymbolLooks::pictureOf(look)); };
    add(muse::qtrc("symbols", "Solid"), Look::Solid);
    add(muse::qtrc("symbols", "Dashed"), Look::Dashed);
    add(muse::qtrc("symbols", "Dotted"), Look::Dotted);
    add(muse::qtrc("symbols", "Parallel lines"), Look::Parallel);
    add(muse::qtrc("symbols", "Changing thickness"), Look::Thickness);
    add(muse::qtrc("symbols", "Wavy"), Look::Wavy);
    add(muse::qtrc("symbols", "Zigzag"), Look::Zigzag);
    add(muse::qtrc("symbols", "Square wave"), Look::SquareWave);
    add(muse::qtrc("symbols", "Repeated glyph"), Look::Glyphs);
    add(muse::qtrc("symbols", "None"), Look::None);
    return list;
}

static QVariantList looksOfEnd(bool isStart)
{
    using Look = SymbolLooks::End;
    QVariantList list;
    auto add = [&](const QString& title, Look look) {
        list << lookItem(title, static_cast<int>(look), SymbolLooks::pictureOf(look, isStart));
    };
    add(muse::qtrc("symbols", "None"), Look::None);
    add(muse::qtrc("symbols", "Arrow"), Look::Arrow);
    add(muse::qtrc("symbols", "Open arrow"), Look::OpenArrow);
    add(muse::qtrc("symbols", "Half arrow"), Look::HalfArrow);
    add(muse::qtrc("symbols", "Hook"), Look::Hook);
    add(muse::qtrc("symbols", "Bar"), Look::Bar);
    add(muse::qtrc("symbols", "Circle"), Look::Circle);
    add(muse::qtrc("symbols", "Square"), Look::Square);
    add(muse::qtrc("symbols", "Diamond"), Look::Diamond);
    add(muse::qtrc("symbols", "Text"), Look::Text);
    add(muse::qtrc("symbols", "Drawing"), Look::Drawing);
    return list;
}

QVariantList SymbolEditorModel::startLooks() const
{
    return looksOfEnd(true);
}

QVariantList SymbolEditorModel::endLooks() const
{
    return looksOfEnd(false);
}

QVariantList SymbolEditorModel::readyLooks() const
{
    QVariantList list;
    auto add = [&list, this](const SymbolDefinitions& definitions) {
        for (const SymbolDefinitionPtr& definition : definitions) {
            if (definition->kind == m_document.definition().kind && definition->id != m_document.definition().id) {
                list << QVariantMap { { "name", SymbolNames::displayName(*definition) }, { "id", definition->id.toQString() },
                                      { "definition", QVariant::fromValue(definition) } };
            }
        }
    };
    SymbolDefinitions own = library()->own();
    own.erase(std::remove_if(own.begin(), own.end(), [this](const SymbolDefinitionPtr& definition) {
        return library()->isChangedBuiltIn(definition->id);
    }), own.end());
    add(own);
    add(library()->builtInAsChanged());
    return list;
}

void SymbolEditorModel::takeLook(const QString& id)
{
    const SymbolDefinitionPtr like = library()->definition(id);
    if (!like) {
        return;
    }
    m_canvas->finish();
    const SymbolDefinitionPtr named = like->kind == SymbolKind::Shape && !like->shape.hasOwnLine && !like->shape.continuationLine.empty()
                                      ? library()->definition(like->shape.continuationLine) : nullptr;
    m_document.change([&](SymbolDefinition& definition) {
        SymbolLooks::takeLook(definition, *like);
        if (definition.kind == SymbolKind::Shape && !like->shape.hasOwnLine) {
            giveOwnLine(definition, named ? *named : *SymbolDrawing::plainContinuation());
        }
    });
}

void SymbolEditorModel::turnEndIntoDrawing()
{
    const bool isStart = m_document.part() == EditedPart::StartCap;
    if (!isStart && m_document.part() != EditedPart::EndCap) {
        return;
    }
    m_document.change([isStart](SymbolDefinition& definition) {
        SymbolLooks::turnIntoDrawing(isStart ? definition.startCap : definition.endCap, definition.body, isStart);
    });
    m_document.selectAll();
}

QStringList SymbolEditorModel::textFonts() const
{
    QStringList fonts;
    for (const QString& family : QFontDatabase::families(QFontDatabase::Latin)) {
        if (!QFontDatabase::isPrivateFamily(family)) {
            fonts << family;
        }
    }
    return fonts;
}

QVariantList SymbolEditorModel::musicFonts() const
{
    QVariantList list { QVariantMap { { "text", muse::qtrc("symbols", "As in the score") }, { "value", QString() } } };
    for (const IEngravingFontPtr& font : engravingFonts()->fonts()) {
        const QString name = QString::fromStdString(font->name());
        list << QVariantMap { { "text", name }, { "value", name } };
    }
    return list;
}

//---------------------------------------------------------
//   Layers
//---------------------------------------------------------

void SymbolEditorModel::flipSelected(bool isHorizontal)
{
    const PointF center = m_canvas->selectionBox().center();
    m_document.changeSelected([&](SymbolLayer& layer) { LayerGeometry::flip(layer, isHorizontal, center); });
}

void SymbolEditorModel::alignSelected(const QString& edge)
{
    const RectF all = m_canvas->selectionBox();
    m_document.changeSelected([&](SymbolLayer& layer) {
        const RectF box = boxOf(layer);
        PointF delta;
        if (edge == "left") {
            delta.setX(all.left() - box.left());
        } else if (edge == "center") {
            delta.setX(all.center().x() - box.center().x());
        } else if (edge == "right") {
            delta.setX(all.right() - box.right());
        } else if (edge == "top") {
            delta.setY(all.top() - box.top());
        } else if (edge == "middle") {
            delta.setY(all.center().y() - box.center().y());
        } else if (edge == "bottom") {
            delta.setY(all.bottom() - box.bottom());
        }
        LayerGeometry::translate(layer, delta);
    });
}

void SymbolEditorModel::selectLayer(int index, bool isAdded)
{
    SymbolEditorDocument::Selection selection = isAdded ? m_document.selection() : SymbolEditorDocument::Selection();
    if (selection.erase(static_cast<size_t>(index)) == 0) {
        selection.insert(static_cast<size_t>(index));
    }
    m_document.select(selection);
}

void SymbolEditorModel::moveLayerRow(int from, int to)
{
    // The first row is the uppermost layer, which is the last one in the definition
    const int last = static_cast<int>(m_document.layers().size()) - 1;
    if (from >= 0 && to >= 0 && from <= last && to <= last) {
        m_document.moveLayer(static_cast<size_t>(last - from), static_cast<size_t>(last - to));
    }
}

void SymbolEditorModel::addGlyph(const QString& glyph)
{
    SymbolLayer layer;
    layer.type = SymbolLayer::Type::Glyph;
    layer.glyph = glyph;

    const SymbolDefinition& definition = m_document.definition();
    if (definition.kind != SymbolKind::Notehead) {
        // In the middle, and as the music needs it: on the point of attachment, or around it on a note
        const RectF box = boxOf(layer);
        const bool isOnNote = definition.kind == SymbolKind::Symbol && definition.anchor == SymbolDefinition::Anchor::Note;
        const bool isAbove = definition.placement == PlacementV::ABOVE;
        const bool isCap = definition.kind == SymbolKind::Line;
        layer.pos = PointF(-box.center().x(), isOnNote || isCap ? -box.center().y() : isAbove ? -box.bottom() : -box.top());
    }
    m_canvas->setTool(SymbolCanvasController::Tool::Select);

    const bool isFirstOfHead = definition.kind == SymbolKind::Notehead && m_document.layers().empty();
    m_document.addLayers({ layer });
    if (isFirstOfHead) {
        attachStems(SymNames::symIdByName(glyph));
    }
}

void SymbolEditorModel::addText()
{
    SymbolLayer layer = SymbolCanvasController::newText();
    layer.pos = PointF(-boxOf(layer).center().x(), 0.0);
    m_canvas->setTool(SymbolCanvasController::Tool::Select);
    m_document.addLayers({ layer });
    emit textRequested();
}

//! A notehead of the font knows where its stems belong
void SymbolEditorModel::attachStems(SymId id)
{
    const std::shared_ptr<IEngravingFont> font = SymbolDrawing::params(style(), SPATIUM20).font;
    if (!font) {
        return;
    }
    PointF up = font->smuflAnchor(id, SmuflAnchorId::stemUpSE, 1.0) / SPATIUM20;
    PointF down = font->smuflAnchor(id, SmuflAnchorId::stemDownNW, 1.0) / SPATIUM20;
    if (up.isNull()) {
        const RectF box = font->bbox(id, 1.0);
        up = PointF(box.right(), 0.0) / SPATIUM20;
        down = PointF(box.left(), 0.0) / SPATIUM20;
    }
    const size_t index = static_cast<size_t>(m_document.part()) - static_cast<size_t>(EditedPart::HeadWhole);
    m_document.joinToLastStep([&](SymbolDefinition& definition) {
        definition.heads.at(index).stemUp = up;
        definition.heads.at(index).stemDown = down;
    });
}

void SymbolEditorModel::importSvg()
{
    const std::vector<std::string> filter { muse::trc("symbols", "SVG files") + " (*.svg)" };
    const io::path_t path = interactive()->selectOpeningFileSync(muse::trc("symbols", "Import SVG"), "", filter);
    if (path.empty()) {
        return;
    }

    ByteArray data;
    fileSystem()->readFile(path, data);
    const SymbolLayers layers = SvgImport::layers(data);
    if (layers.empty()) {
        setError(muse::qtrc("symbols", "There is nothing in this file that can be drawn."));
        return;
    }
    m_canvas->setTool(SymbolCanvasController::Tool::Select);
    m_document.addLayers(layers);
}

void SymbolEditorModel::undo()
{
    m_canvas->undo();
}

void SymbolEditorModel::redo()
{
    m_document.redo();
}

void SymbolEditorModel::removeSelected()
{
    m_canvas->removeSelected();
}

void SymbolEditorModel::moveSelectedLayer(int by)
{
    m_document.moveSelectedLayer(by);
}

void SymbolEditorModel::duplicateSelected()
{
    m_document.duplicateSelected();
}

void SymbolEditorModel::selectAll()
{
    m_document.selectAll();
}

void SymbolEditorModel::copy()
{
    const ByteArray data = m_document.copySelected();
    if (data.empty()) {
        return;
    }
    auto* mimeData = new QMimeData();
    mimeData->setData(LAYERS_MIME, data.toQByteArray());
    QGuiApplication::clipboard()->setMimeData(mimeData);
}

void SymbolEditorModel::cut()
{
    copy();
    m_document.removeSelected();
}

void SymbolEditorModel::paste()
{
    const QMimeData* mimeData = QGuiApplication::clipboard()->mimeData();
    if (mimeData && mimeData->hasFormat(LAYERS_MIME)) {
        m_document.paste(ByteArray::fromQByteArray(mimeData->data(LAYERS_MIME)));
    }
}

//---------------------------------------------------------
//   For the canvas
//---------------------------------------------------------

SymbolEditorDocument* SymbolEditorModel::document()
{
    return &m_document;
}

SymbolCanvasController* SymbolEditorModel::canvas()
{
    return m_canvas.get();
}

const MStyle& SymbolEditorModel::style() const
{
    return currentScoreStyle(globalContext().get());
}

async::Notification SymbolEditorModel::canvasChanged() const
{
    return m_canvasChanged;
}

RectF SymbolEditorModel::boxOf(const SymbolLayer& layer) const
{
    const RectF box = SymbolDrawing::layerBBox(layer, SymbolDrawing::params(style(), SPATIUM20));
    return RectF(box.topLeft() / SPATIUM20, box.size() / SPATIUM20);
}
