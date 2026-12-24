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

#include <QQmlContext>
#include <QQmlEngine>
#include <QTemporaryDir>

#include "modularity/ioc.h"

#include "symbols/internal/symbollibraryservice.h"
#include "symbols/view/symbollibrarymodel.h"

using namespace mu::symbols;
using namespace mu::engraving;
using namespace muse;

class Symbols_LibraryModelTests : public ::testing::Test
{
protected:
    void SetUp() override
    {
        ASSERT_TRUE(m_dir.isValid());
        m_service = std::make_shared<SymbolLibraryService>(modularity::globalCtx());
        m_service->init(io::path_t(m_dir.path()) + "/symbols");
        modularity::globalIoc()->registerExport<ISymbolLibraryService>("symbols_tests", m_service);

        m_model = std::make_unique<SymbolLibraryModel>();
        QQmlEngine::setContextForObject(m_model.get(), m_engine.rootContext());
        m_model->setActive(true);
    }

    void TearDown() override
    {
        m_model.reset();
        modularity::globalIoc()->unregister<ISymbolLibraryService>("symbols_tests");
    }

    QString groupAt(int row) const { return m_model->data(m_model->index(row), m_model->roleNames().key("group")).toString(); }

    QTemporaryDir m_dir;
    QQmlEngine m_engine;
    std::shared_ptr<SymbolLibraryService> m_service;
    std::unique_ptr<SymbolLibraryModel> m_model;
};

TEST_F(Symbols_LibraryModelTests, rowsAreFoundAgain)
{
    // As the list does it: it asks for the row at its top before the rows change, and looks for it afterwards
    int top = m_model->rowCount() - 1;
    ASSERT_GT(top, 20);
    QString key;
    QObject::connect(m_model.get(), &QAbstractItemModel::modelAboutToBeReset, [&]() { key = m_model->rowKey(top); });

    const QString group = groupAt(top);
    m_model->setSearchText("bow"); // there are no more than two groups now
    EXPECT_TRUE(key.startsWith(group + ":"));
    EXPECT_EQ(m_model->rowOf(key), -1);
    m_model->setSearchText(QString());

    // A new group at the top
    m_service->markUsed(m_service->builtIn().front()->id);
    m_model->setActive(false);
    m_model->setSearchText("x");
    m_model->setSearchText(QString());
    m_model->setActive(true);
    ASSERT_EQ(groupAt(0), QString("recent"));

    // More tiles in a row: what was at the top is still in the row that is found
    top = m_model->rowOf(group + ":6");
    m_model->setColumns(4);
    ASSERT_EQ(key, group + ":6");
    const int first = 6;
    const int row = m_model->rowOf(key);
    EXPECT_EQ(groupAt(row), group);
    const int firstNow = m_model->rowKey(row).section(':', -1).toInt();
    EXPECT_LE(firstNow, first);
    EXPECT_GT(firstNow + 4, first);
}

TEST_F(Symbols_LibraryModelTests, changedBuiltInSymbolStaysInItsPlace)
{
    const String id(u"builtin.shape.box");
    auto tiles = [&]() {
        std::vector<QVariantMap> found;
        for (int row = 0; row < m_model->rowCount(); ++row) {
            for (const QVariant& item : m_model->data(m_model->index(row), m_model->roleNames().key("items")).toList()) {
                if (item.toMap()["definition"].value<SymbolDefinitionPtr>()->id == id) {
                    found.push_back(item.toMap());
                }
            }
        }
        return found;
    };
    auto menuIds = [&](const QVariantMap& item) {
        QStringList ids;
        for (const QVariant& entry : m_model->menuItems(item)) {
            ids << entry.toMap()["id"].toString();
        }
        return ids;
    };
    auto showAll = [&]() { // the model is not told of changes here
        m_model->setSearchText("nothing");
        m_model->setSearchText(QString());
    };
    ASSERT_EQ(tiles().size(), size_t(1));
    const QString group = tiles().front()["group"].toString();
    EXPECT_TRUE(menuIds(tiles().front()).contains("edit"));
    EXPECT_TRUE(menuIds(tiles().front()).contains("editCopy"));
    EXPECT_FALSE(menuIds(tiles().front()).contains("reset"));

    SymbolDefinition changed = *m_service->definition(id);
    changed.shape.strokeWidth = 0.5;
    EXPECT_TRUE(m_service->save(std::make_shared<const SymbolDefinition>(changed)));
    showAll();
    ASSERT_EQ(tiles().size(), size_t(1)); // and not in My symbols too
    EXPECT_EQ(tiles().front()["group"].toString(), group);
    EXPECT_EQ(tiles().front()["definition"].value<SymbolDefinitionPtr>()->shape.strokeWidth, 0.5);
    EXPECT_TRUE(menuIds(tiles().front()).contains("reset"));
    EXPECT_FALSE(menuIds(tiles().front()).contains("delete"));

    m_model->setSearchText("box"); // it is what is found, and once
    ASSERT_EQ(tiles().size(), size_t(1));
    EXPECT_EQ(tiles().front()["definition"].value<SymbolDefinitionPtr>()->shape.strokeWidth, 0.5);
    m_model->setSearchText(QString());

    m_model->handleMenuItem("reset", tiles().front());
    showAll();
    ASSERT_EQ(tiles().size(), size_t(1));
    EXPECT_NE(tiles().front()["definition"].value<SymbolDefinitionPtr>()->shape.strokeWidth, 0.5);
    EXPECT_TRUE(m_service->own().empty());
}
