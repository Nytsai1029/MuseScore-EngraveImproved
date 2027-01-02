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
#pragma once

#include <memory>

#include <QObject>
#include <QVariant>

#include "async/asyncable.h"
#include "context/iglobalcontext.h"
#include "engraving/iengravingfontsprovider.h"
#include "engraving/types/symid.h"
#include "iinteractive.h"
#include "io/ifilesystem.h"
#include "modularity/ioc.h"

#include "../internal/editor/symbolcanvascontroller.h"
#include "../internal/editor/symboleditordocument.h"
#include "../isymbolinserter.h"
#include "../isymbollibraryservice.h"

namespace mu::symbols {
//! The symbol editor: opens a definition, and saves it to the library of the user and into the current score
class SymbolEditorModel : public QObject, public muse::Injectable, public muse::async::Asyncable
{
    Q_OBJECT

    //! See SymbolProperties
    Q_PROPERTY(QVariantMap values READ values NOTIFY changed)
    Q_PROPERTY(QVariant definition READ definition NOTIFY changed)
    //! The upper ones first: { "index", "title", "definition", "isSelected" }
    Q_PROPERTY(QVariantList layers READ layers NOTIFY changed)

    //! The drawings of the definition: { "title", "value" }, empty if there is only one
    Q_PROPERTY(QVariantList parts READ parts NOTIFY changed)
    Q_PROPERTY(int part READ part WRITE setPart NOTIFY changed)
    Q_PROPERTY(int tool READ tool WRITE setTool NOTIFY toolChanged)

    Q_PROPERTY(bool hasLayers READ hasLayers NOTIFY changed)
    Q_PROPERTY(bool hasPoints READ hasPoints NOTIFY changed)
    Q_PROPERTY(int selectedCount READ selectedCount NOTIFY changed)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY changed)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY changed)
    Q_PROPERTY(bool canSave READ canSave NOTIFY changed)

    //! The lines a symbol can refer to: { "text", "value" }
    Q_PROPERTY(QVariantList lines READ lines NOTIFY linesChanged)
    //! The same ones for the line behind a box, which takes the look of one of them (the value "boxLine")
    Q_PROPERTY(QVariantList boxLines READ boxLines NOTIFY changed)
    //! Pictures to choose from: { "title", "value", "definition" }. See SymbolLooks
    Q_PROPERTY(QVariantList lineLooks READ lineLooks CONSTANT)
    Q_PROPERTY(QVariantList startLooks READ startLooks CONSTANT)
    Q_PROPERTY(QVariantList endLooks READ endLooks CONSTANT)
    //! What there is of the same kind already, to start from: { "name", "id", "definition" }
    Q_PROPERTY(QVariantList readyLooks READ readyLooks NOTIFY linesChanged)
    //! Those that can be read, without the ones of music
    Q_PROPERTY(QStringList textFonts READ textFonts CONSTANT)
    //! { "text", "value" }
    Q_PROPERTY(QVariantList musicFonts READ musicFonts CONSTANT)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    //! Where a change arrives. Empty for a new one
    Q_PROPERTY(QString scope READ scope NOTIFY scopeChanged)
    //! One of the score can also become what is added from now on
    Q_PROPERTY(bool canBeDefault READ canBeDefault NOTIFY scopeChanged)
    Q_PROPERTY(bool isDefault READ isDefault WRITE setIsDefault NOTIFY scopeChanged)

    muse::Inject<ISymbolLibraryService> library = { this };
    muse::Inject<ISymbolInserter> inserter = { this };
    muse::Inject<context::IGlobalContext> globalContext = { this };
    muse::Inject<mu::engraving::IEngravingFontsProvider> engravingFonts = { this };
    muse::Inject<muse::IInteractive> interactive = { this };
    muse::Inject<muse::io::IFileSystem> fileSystem = { this };

public:
    explicit SymbolEditorModel(QObject* parent = nullptr);

    //! \p id: what to edit, empty for the draft of the library, or a new definition of this \p kind. \p isFromScore: the one the current score has,
    //! which can be another one than that in the library. \p isOnlySelected: what is saved is for the selected items alone
    Q_INVOKABLE void load(const QString& id, bool isFromScore, int kind, bool isOnlySelected = false);
    //! Whether it is saved
    Q_INVOKABLE bool save();
    Q_INVOKABLE bool hasChanges() const;
    //! Asks whether to save. closeRequested tells that the editor can be closed
    Q_INVOKABLE void askToSave();

    Q_INVOKABLE void setValue(const QString& name, const QVariant& value);
    //! Whether one of the settings is not as in something new
    Q_INVOKABLE bool isAnyAdjusted(const QStringList& names) const;
    Q_INVOKABLE void takeLook(const QString& id);
    //! The end of a line that is edited
    Q_INVOKABLE void turnEndIntoDrawing();
    //! Opens the line that the value refers to, or the plain one: "durationLine", "transitionLine"
    Q_INVOKABLE void editLine(const QString& name);

    Q_INVOKABLE void selectLayer(int index, bool isAdded);
    //! \p from, \p to: rows of the list
    Q_INVOKABLE void moveLayerRow(int from, int to);
    Q_INVOKABLE void addGlyph(const QString& glyph);
    //! On the point of attachment, to be typed at once
    Q_INVOKABLE void addText();
    Q_INVOKABLE void importSvg();
    Q_INVOKABLE void flipSelected(bool isHorizontal);
    //! \p edge: "left", "center", "right", "top", "middle", "bottom" of what is selected
    Q_INVOKABLE void alignSelected(const QString& edge);

    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();
    Q_INVOKABLE void removeSelected();
    Q_INVOKABLE void duplicateSelected();
    void moveSelectedLayer(int by);
    Q_INVOKABLE void copy();
    Q_INVOKABLE void cut();
    Q_INVOKABLE void paste();
    Q_INVOKABLE void selectAll();

    QVariantMap values() const;
    QVariant definition() const;
    QVariantList layers() const;
    QVariantList parts() const;
    int part() const;
    void setPart(int part);
    int tool() const;
    void setTool(int tool);
    bool hasLayers() const;
    bool hasPoints() const;
    int selectedCount() const;
    bool canUndo() const;
    bool canRedo() const;
    bool canSave() const;
    QVariantList lines() const;
    QVariantList boxLines() const;
    QVariantList lineLooks() const;
    QVariantList startLooks() const;
    QVariantList endLooks() const;
    QVariantList readyLooks() const;
    QStringList textFonts() const;
    QVariantList musicFonts() const;
    QString error() const;
    QString scope() const;
    bool canBeDefault() const;
    bool isDefault() const;
    void setIsDefault(bool isDefault);

    // For the canvas
    SymbolEditorDocument* document();
    SymbolCanvasController* canvas();
    const mu::engraving::MStyle& style() const;
    muse::async::Notification canvasChanged() const;

signals:
    void changed();
    void toolChanged();
    void linesChanged();
    void errorChanged();
    void scopeChanged();
    void closeRequested();
    void textRequested();

private:
    void setError(const QString& error);
    //! A text alone is what is meant when its part is opened
    void selectOnlyText();
    //! While it is edited, a box always has a line of its own
    static void giveOwnLine(SymbolDefinition& box, const SymbolDefinition& like);
    QString boxLine() const;
    muse::RectF boxOf(const SymbolLayer& layer) const;
    mu::engraving::String newName(SymbolKind kind) const;
    bool isBuiltIn() const;
    //! A copy in a score that got an id of its own takes the place of what it is a copy of
    SymbolDefinitionPtr defaultOf(const SymbolDefinitionPtr& saved) const;
    void attachStems(mu::engraving::SymId id);
    static QString layerTitle(const SymbolLayer& layer);

    SymbolEditorDocument m_document;
    std::unique_ptr<SymbolCanvasController> m_canvas;
    //! The name it was opened with, and how it is shown in the language of the interface until it is edited
    mu::engraving::String m_openedName;
    QString m_shownName;
    // The score and the library can have different versions of one symbol. Only those that looked the same are changed
    bool m_isFromScore = false;
    bool m_isOnlySelected = false;
    bool m_isInLibrary = true;
    bool m_isInScore = false;
    bool m_isNew = false;
    bool m_isDraft = false;
    QString m_error;
    muse::async::Notification m_canvasChanged;
};
}
