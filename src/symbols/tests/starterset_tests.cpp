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
#include <gtest/gtest.h>

#include <map>

#include <QFile>
#include <QXmlStreamReader>

#include "engraving/symbols/symboldefinitionrw.h"
#include "engraving/symbols/symboldrawing.h"
#include "engraving/dom/masterscore.h"
#include "engraving/dom/mscore.h"
#include "engraving/types/symnames.h"

#include "symbols/internal/symbolentryparser.h"
#include "symbols/internal/symbollibraryservice.h"
#include "symbols/internal/symbolnames.h"

using namespace mu::symbols;
using namespace mu::engraving;

class Symbols_StarterSetTests : public ::testing::Test
{
protected:
    static void forEachLayer(const SymbolDefinition& definition, const std::function<void(const SymbolLayer&)>& func)
    {
        std::vector<const SymbolLayers*> all { &definition.layers, &definition.startCap.layers, &definition.endCap.layers };
        for (const SymbolHead& head : definition.heads) {
            all.push_back(&head.layers);
        }
        for (const SymbolLayers* layers : all) {
            for (const SymbolLayer& layer : *layers) {
                func(layer);
            }
        }
    }

    const SymbolDefinitions m_all = SymbolLibraryService::loadBuiltIn();
};

TEST_F(Symbols_StarterSetTests, everyDefinitionIsRead)
{
    QFile file(":/symbols/starter.msym");
    ASSERT_TRUE(file.open(QIODevice::ReadOnly));
    EXPECT_EQ(m_all.size(), size_t(file.readAll().count("<Definition ")));
    EXPECT_GE(m_all.size(), size_t(120));
}

TEST_F(Symbols_StarterSetTests, idsAndWordsAreUnique)
{
    std::set<String> ids;
    std::map<QString, String> words;
    for (const SymbolDefinitionPtr& definition : m_all) {
        EXPECT_TRUE(SymbolNames::isBuiltIn(definition->id)) << definition->id.toStdString();
        EXPECT_TRUE(ids.insert(definition->id).second) << definition->id.toStdString();
        EXPECT_FALSE(definition->words.empty()) << definition->id.toStdString();
        for (const String& word : definition->words) {
            const QString normalized = SymbolEntryParser::normalized(word);
            const auto [it, isNew] = words.insert({ normalized, definition->id });
            EXPECT_TRUE(isNew || it->second == definition->id)
                << word.toStdString() << ": " << definition->id.toStdString() << ", " << it->second.toStdString();
        }
    }
}

TEST_F(Symbols_StarterSetTests, everythingItUsesIsThere)
{
    for (const SymbolDefinitionPtr& definition : m_all) {
        const std::string id = definition->id.toStdString();
        forEachLayer(*definition, [&id](const SymbolLayer& layer) {
            if (layer.type == SymbolLayer::Type::Glyph) {
                EXPECT_NE(SymNames::symIdByName(layer.glyph), SymId::noSym) << id << ": " << layer.glyph.toStdString();
            }
        });
        if (definition->body.type == SymbolLineBody::Type::Glyphs) {
            EXPECT_NE(SymNames::symIdByName(definition->body.glyph), SymId::noSym) << id;
        }
        for (const String& line : { definition->durationLine, definition->transitionLine, definition->shape.continuationLine }) {
            const SymbolDefinitionPtr found = line.empty() ? nullptr : SymbolLibraryService::find(m_all, line);
            EXPECT_TRUE(line.empty() || (found && found->kind == SymbolKind::Line)) << id << ": " << line.toStdString();
        }
        if (definition->kind == SymbolKind::Notehead) {
            for (const SymbolHead& head : definition->heads) {
                EXPECT_FALSE(head.layers.empty()) << id;
            }
        }
    }
}

TEST_F(Symbols_StarterSetTests, everySymbolHasASize)
{
    const SymbolDrawing::Params params = SymbolDrawing::params(gpaletteScore->style(), SPATIUM20);
    for (const SymbolDefinitionPtr& definition : m_all) {
        forEachLayer(*definition, [&](const SymbolLayer& layer) {
            const muse::RectF box = SymbolDrawing::layerBBox(layer, params);
            EXPECT_TRUE(box.width() > 0.0 && box.height() > 0.0) << definition->id.toStdString();
            EXPECT_LT(box.height(), 8.0 * SPATIUM20) << definition->id.toStdString();
        });
    }
}

TEST_F(Symbols_StarterSetTests, savingChangesNothing)
{
    const auto again = SymbolDefinitionRW::fromData(SymbolDefinitionRW::toData(m_all));
    ASSERT_TRUE(again);
    ASSERT_EQ(again->size(), m_all.size());
    for (size_t i = 0; i < m_all.size(); ++i) {
        EXPECT_TRUE(SymbolDefinitionRW::isSame(*m_all.at(i), *again->at(i))) << m_all.at(i)->id.toStdString();
    }
}

TEST_F(Symbols_StarterSetTests, translatorsKnowEveryName)
{
    const QStringList names = SymbolNames::translatableNames();
    const QStringList categories = SymbolNames::categories();
    EXPECT_EQ(size_t(names.size()), m_all.size());
    for (const SymbolDefinitionPtr& definition : m_all) {
        EXPECT_TRUE(names.contains(definition->name.toQString())) << definition->name.toStdString();
        EXPECT_TRUE(categories.contains(definition->category.toQString())) << definition->category.toStdString();
    }
}

TEST_F(Symbols_StarterSetTests, chineseNamesAreThereAndCanBeTyped)
{
    // As the app has them, from the file of the translations
    QFile file(QString::fromUtf8(SYMBOLS_TRANSLATIONS_FILE));
    ASSERT_TRUE(file.open(QIODevice::ReadOnly));
    std::map<QString, QString> chinese;
    QXmlStreamReader xml(&file);
    QString context;
    QString source;
    while (!xml.atEnd()) {
        if (xml.readNext() != QXmlStreamReader::StartElement) {
            continue;
        }
        if (xml.name() == QStringLiteral("name")) {
            context = xml.readElementText();
        } else if (xml.name() == QStringLiteral("source")) {
            source = xml.readElementText();
        } else if (xml.name() == QStringLiteral("translation") && context.startsWith("symbols/")) {
            if (xml.attributes().value("type").isEmpty()) {
                chinese[context + ":" + source] = xml.readElementText(QXmlStreamReader::IncludeChildElements);
            }
        }
    }

    for (const QString& category : SymbolNames::categories()) {
        EXPECT_FALSE(chinese["symbols/categories:" + category].isEmpty()) << category.toStdString();
    }
    for (const SymbolDefinitionPtr& definition : m_all) {
        QString name = chinese["symbols/names:" + definition->name.toQString()];
        EXPECT_FALSE(name.isEmpty()) << definition->name.toStdString();
        name = name.section(QString::fromUtf8("（"), 0, 0);
        const bool isWord = std::any_of(definition->words.cbegin(), definition->words.cend(), [&name](const String& word) {
            return word.toQString() == name;
        });
        EXPECT_TRUE(isWord) << definition->id.toStdString() << ": " << name.toStdString();
    }
}
