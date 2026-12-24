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
#include <QGuiApplication>
#include <QMimeData>

#include "engraving/dom/masterscore.h"
#include "engraving/dom/mscore.h"
#include "engraving/iengravingfont.h"
#include "engraving/symbols/symboldefinitionrw.h"
#include "engraving/symbols/symboldrawing.h"
#include "engraving/symbols/symbollibrary.h"
#include "engraving/types/symnames.h"
#include "translation.h"

#include "../internal/editor/svgimport.h"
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

void SymbolEditorModel::load(const QString& id, bool isFromScore, int kind)
{
    const notation::INotationPtr notation = globalContext()->currentNotation();
    const Score* score = notation ? notation->elements()->msScore() : nullptr;
    const SymbolDefinitionPtr inScore = score && !id.isEmpty() ? score->masterScore()->symbolLibrary()->definition(id) : nullptr;
    const SymbolDefinitionPtr inLibrary = library()->source(id) == SymbolSource::Own ? library()->definition(id) : nullptr;
    const SymbolDefinitionPtr draft = id.isEmpty() ? library()->takeDraft() : nullptr;
    const SymbolDefinitionPtr opened = draft ? draft : isFromScore && inScore ? inScore : library()->definition(id);

    auto isLikeOpened = [&opened](const SymbolDefinitionPtr& definition) {
        return definition && opened && SymbolDefinitionRW::isSameLook(*definition, *opened);
    };
    m_isDraft = draft != nullptr;
    m_isNew = m_isDraft || !opened;
    m_isInLibrary = m_isNew || !isFromScore || isLikeOpened(inLibrary);
    m_isInScore = isLikeOpened(inScore);
    emit scopeChanged();

    SymbolDefinition definition = opened ? *opened : SymbolDefinition();
    if (!opened) {
        definition.id = SymbolDefinition::newId();
        definition.kind = static_cast<SymbolKind>(std::clamp(kind, 0, static_cast<int>(SymbolKind::Shape)));
        definition.name = newName(definition.kind);
        if (definition.kind == SymbolKind::Notehead) {
            definition.anchor = SymbolDefinition::Anchor::Note;
        }
    }
    m_openedName = definition.name;
    m_shownName = SymbolNames::displayName(definition);
    m_document.open(definition);
    emit linesChanged();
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
    if (!SymbolDefinitionRW::isWithinLimits(definition)) {
        setError(muse::qtrc("symbols", "The symbol is too large."));
        return false;
    }
    const auto saved = std::make_shared<const SymbolDefinition>(definition);
    if (m_isInLibrary) {
        const Ret ret = library()->save(saved);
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
    if (m_isInScore) {
        return m_isInLibrary ? muse::qtrc("symbols", "Changes this score and My symbols") : muse::qtrc("symbols", "Changes this score only");
    }
    return muse::qtrc("symbols", "Changes My symbols only");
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
    return values;
}

void SymbolEditorModel::setValue(const QString& name, const QVariant& value)
{
    SymbolProperties::write(m_document, name, value);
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
    if (definition.kind == SymbolKind::Line) {
        QVariantList parts { part(muse::qtrc("symbols", "Line"), EditedPart::Main) };
        if (definition.startCap.type == SymbolLineCap::Type::Layers) {
            parts << part(muse::qtrc("symbols", "Start"), EditedPart::StartCap);
        }
        if (definition.endCap.type == SymbolLineCap::Type::Layers) {
            parts << part(muse::qtrc("symbols", "End"), EditedPart::EndCap);
        }
        return parts.size() > 1 ? parts : QVariantList();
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
    add(library()->own());
    add(library()->builtIn());
    return list;
}

//---------------------------------------------------------
//   Layers
//---------------------------------------------------------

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
