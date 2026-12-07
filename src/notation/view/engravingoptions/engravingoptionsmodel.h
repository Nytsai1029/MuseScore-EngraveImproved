/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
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

#include <map>
#include <vector>

#include <QObject>
#include <QStringList>
#include <QVariantMap>

#include "actions/iactionsdispatcher.h"
#include "async/asyncable.h"
#include "global/iinteractive.h"
#include "modularity/ioc.h"

#include "context/iglobalcontext.h"
#include "engraving/iengravingfontsprovider.h"
#include "notation/inotation.h"
#include "notation/inotationconfiguration.h"
#include "notation/notationtypes.h"

#include "../styledialog/styleitem.h"

namespace mu::engraving {
class Score;
class MStyle;
}

namespace mu::notation {
//! NOTE What the Engraving Options dialog needs:
//! - any style value by its name (the tag which the value has in a style file), so that an option of the dialog
//!   is one line of QML and needs nothing here;
//! - the session of the dialog: a change is applied to the score at once, all the changes are one step of the
//!   undo history when the dialog is accepted, and they are taken back when it is rejected
class EngravingOptionsModel : public QObject, public muse::Injectable, public muse::async::Asyncable
{
    Q_OBJECT

    Q_PROPERTY(bool isLoaded READ isLoaded NOTIFY isLoadedChanged)
    Q_PROPERTY(bool canApplyToAllParts READ canApplyToAllParts NOTIFY isLoadedChanged)

    //! NOTE Goes up with every change of the style. What depends on many values at once
    //! (the number of the changed values of a page, a filter) is bound to it
    Q_PROPERTY(int revision READ revision NOTIFY revisionChanged)

    //! NOTE Whether a change of the font of the musical symbols also sets the values which suit the font
    //! (the thicknesses of its lines and the like, which the font recommends)
    Q_PROPERTY(bool loadsFontDefaults READ loadsFontDefaults WRITE setLoadsFontDefaults NOTIFY loadsFontDefaultsChanged)

    //! NOTE Where a file of the user's own (a chord symbol style file) is looked for first
    Q_PROPERTY(QString userStylesPath READ userStylesPath CONSTANT)

    //! NOTE When true (default), edits immediately update the open score canvas.
    //! When false, edits buffer in m_pendingOverrides so large orchestral scores avoid
    //! full re-layout on every keystroke while EngravingPreview still updates live.
    Q_PROPERTY(bool liveScoreSync READ liveScoreSync WRITE setLiveScoreSync NOTIFY liveScoreSyncChanged)
    Q_PROPERTY(int pendingChangesCount READ pendingChangesCount NOTIFY pendingChangesChanged)
    Q_PROPERTY(QVariantMap pendingOverrides READ pendingOverrides NOTIFY pendingChangesChanged)

    muse::Inject<context::IGlobalContext> globalContext = { this };
    muse::Inject<engraving::IEngravingFontsProvider> engravingFonts = { this };
    muse::Inject<INotationConfiguration> configuration = { this };
    muse::Inject<muse::IInteractive> interactive = { this };
    muse::Inject<muse::actions::IActionsDispatcher> dispatcher = { this };

public:
    explicit EngravingOptionsModel(QObject* parent = nullptr);
    ~EngravingOptionsModel() override;

    bool isLoaded() const;
    bool canApplyToAllParts() const;
    int revision() const;

    bool loadsFontDefaults() const;
    void setLoadsFontDefaults(bool loads);

    QString userStylesPath() const;

    bool liveScoreSync() const;
    void setLiveScoreSync(bool live);

    int pendingChangesCount() const;
    QVariantMap pendingOverrides() const;

    //! NOTE Begins the session with the current score; nothing else works before
    Q_INVOKABLE void load();

    //! NOTE The end of the session. A session which is not ended when the model is destroyed is rejected
    Q_INVOKABLE void accept();
    Q_INVOKABLE void reject();

    //! NOTE Commits buffered edits to the score without ending the dialog session
    Q_INVOKABLE void applyPendingChanges();

    //! NOTE Session-safe .mss style file operations (never nest prepareChanges/commitChanges)
    Q_INVOKABLE bool loadStyleFile();
    Q_INVOKABLE bool loadStyleFromPath(const QString& path, bool allowAnyVersion = false);
    Q_INVOKABLE bool saveStyleFile();
    Q_INVOKABLE bool saveStyleToPath(const QString& path) const;
    Q_INVOKABLE bool saveAsDefaultStyle();

    //! NOTE Queued navigation to sibling score setup dialogs (call after closing this modal dialog)
    Q_INVOKABLE void openPageSettings();
    Q_INVOKABLE void openClassicStyleDialog();

    Q_INVOKABLE bool contains(const QString& name) const;

    //! NOTE Whether the value is a distance in staff spaces, which is shown with that unit
    Q_INVOKABLE bool isInStaffSpaces(const QString& name) const;

    //! NOTE What kind of value it is, for a control which is chosen by the value and not by a description:
    //! "spatium" (a distance in staff spaces), "real", "int", "bool", "string", "point", "size" (a width and a
    //! height), "color", or "other" (a value which only a control made for it can edit); empty if there is no such
    //! value
    Q_INVOKABLE QString valueKind(const QString& name) const;

    //! NOTE The value with this name; null (and an error in the log) if there is no such value
    Q_INVOKABLE mu::notation::StyleItem* item(const QString& name);

    //! NOTE The choices of an option which the program knows and a page cannot write down, as a list of
    //! { title, value }: "musicFonts" (the fonts of musical symbols), "musicTextFonts" (their text fonts),
    //! "dividerSymbols" (the symbols which divide the systems of a page)
    Q_INVOKABLE QVariantList choices(const QString& list) const;

    //! NOTE The text styles which can be edited, in the order of the style dialog's list, as
    //! { type (TextStyleType), code (the code by which it is asked for from outside, see textStyleSubPageCodes),
    //! name (a user style: the name it has in this score), nameSid (a user style: the value of its name),
    //! modifiedCount (how many values of this style differ from their defaults) }
    Q_INVOKABLE QVariantList textStyles() const;

    //! NOTE The values of a text style, as { property (fontFace, fontSize, … see TextStylePropertyType), sid }
    Q_INVOKABLE QVariantList textStyleProperties(int textStyleType) const;

    //! NOTE All style value names edited on the Text styles page (for page-level modified count and reset)
    Q_INVOKABLE QStringList textStyleSids() const;

    //! NOTE The names of all the style values, in the order of the style
    Q_INVOKABLE QStringList names() const;

    //! NOTE The metadata tags of the score with their values ("-" when empty), as a list of
    //! { tag, value }: for a part the tags of the master score first — the variables a header
    //! or footer can use
    Q_INVOKABLE QVariantList metaTags() const;

    //! NOTE How many of these values differ from their defaults
    Q_INVOKABLE int modifiedCount(const QStringList& names) const;

    //! NOTE Batched modified counts per page code in a single C++ pass ({ pageCode: count })
    Q_INVOKABLE QVariantMap modifiedCountsByPage(const QVariantMap& sidsByPage) const;

    //! NOTE All currently modified style value names as a fast lookup map ({ sidName: true })
    Q_INVOKABLE QVariantMap modifiedSidsMap() const;

    //! NOTE How many style values that resetAllValues() resets currently differ from their defaults
    Q_INVOKABLE int resettableModifiedCount() const;

    Q_INVOKABLE void resetValues(const QStringList& names);

    //! NOTE All the values but the ones of the page, the staff size and the ones which change the notes
    //! (concert pitch, multimeasure rests)
    Q_INVOKABLE void resetAllValues();

    Q_INVOKABLE void applyToAllParts();

signals:
    void isLoadedChanged();
    void revisionChanged();
    void loadsFontDefaultsChanged();
    void liveScoreSyncChanged();
    void pendingChangesChanged();
    void statusNotice(const QString& message);

private:
    INotationStylePtr style() const;
    engraving::Score* currentScore() const;
    engraving::MStyle effectiveStyle() const;
    PropertyValue effectiveStyleValue(StyleId id) const;

    void onStyleChanged();
    void stageValue(StyleId id, const PropertyValue& value);
    void setValue(StyleId id, const PropertyValue& value);
    void setMusicFont(const PropertyValue& fontName);
    void flushPendingChanges();
    void clearPendingChanges();
    void refreshItemsAndBumpRevision();
    void endSession(bool accepted);

    INotationPtr m_notation;
    std::map<StyleId, StyleItem*> m_items;
    std::map<StyleId, PropertyValue> m_pendingOverrides;
    std::vector<StyleId> m_pendingOrder;
    QVariantMap m_pendingUiOverrides;
    int m_revision = 0;
    bool m_loadsFontDefaults = true;
    bool m_liveScoreSync = true;
};
}
