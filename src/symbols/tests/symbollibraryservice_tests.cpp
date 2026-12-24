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

#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include "engraving/symbols/symboldefinitionrw.h"
#include "modularity/ioc.h"

#include "symbols/internal/symbollibraryservice.h"
#include "symbols/internal/symbolnames.h"

using namespace mu::symbols;
using namespace mu::engraving;
using namespace muse;

class Symbols_LibraryServiceTests : public ::testing::Test
{
protected:
    void SetUp() override
    {
        ASSERT_TRUE(m_dir.isValid());
    }

    io::path_t folder() const { return io::path_t(m_dir.path()) + "/symbols"; }
    QString path(const char* name) const { return m_dir.path() + "/symbols/" + name; }

    std::unique_ptr<SymbolLibraryService> open() const
    {
        auto service = std::make_unique<SymbolLibraryService>(modularity::globalCtx());
        service->init(folder());
        return service;
    }

    void write(const char* name, const QByteArray& data) const
    {
        QDir().mkpath(m_dir.path() + "/symbols");
        QFile file(path(name));
        ASSERT_TRUE(file.open(QIODevice::WriteOnly));
        file.write(data);
    }

    QByteArray read(const char* name) const
    {
        QFile file(path(name));
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }

    static SymbolDefinitionPtr symbol(const String& id, const String& name, const String& glyph = u"stringsDownBow")
    {
        SymbolDefinition definition;
        definition.id = id;
        definition.name = name;
        SymbolLayer layer;
        layer.glyph = glyph;
        definition.layers = { layer };
        return std::make_shared<const SymbolDefinition>(definition);
    }

    QTemporaryDir m_dir;
};

TEST_F(Symbols_LibraryServiceTests, savedSymbolsAreThereTheNextTime)
{
    {
        const auto service = open();
        EXPECT_TRUE(service->own().empty());
        EXPECT_TRUE(service->save(symbol(u"a", u"One")));
        EXPECT_TRUE(service->save(symbol(u"b", u"两个")));
        EXPECT_TRUE(service->save(symbol(u"a", u"One, changed", u"stringsUpBow")));
    }
    const auto service = open();
    ASSERT_EQ(service->own().size(), size_t(2));
    EXPECT_TRUE(SymbolDefinitionRW::isSame(*service->own().at(0), *symbol(u"a", u"One, changed", u"stringsUpBow")));
    EXPECT_EQ(service->own().at(1)->name, String(u"两个"));
    EXPECT_EQ(service->source(u"a"), SymbolSource::Own);

    EXPECT_TRUE(service->remove(u"a"));
    EXPECT_EQ(open()->own().size(), size_t(1));
    EXPECT_EQ(service->source(u"a"), SymbolSource::Unknown);
}

TEST_F(Symbols_LibraryServiceTests, changesAreTold)
{
    const auto service = open();
    int count = 0;
    service->changed().onNotify(service.get(), [&count]() { ++count; });
    service->save(symbol(u"a", u"One"));
    service->markUsed(u"a");
    service->remove(u"a");
    EXPECT_EQ(count, 3);
}

TEST_F(Symbols_LibraryServiceTests, anotherWindowDoesNotLoseItsSymbols)
{
    const auto first = open();
    const auto second = open();
    first->save(symbol(u"a", u"One"));
    second->save(symbol(u"b", u"Two"));
    EXPECT_EQ(open()->own().size(), size_t(2));
    EXPECT_EQ(second->own().size(), size_t(2));
}

TEST_F(Symbols_LibraryServiceTests, damagedFileIsKept)
{
    const QByteArray damaged = "<?xml version=\"1.0\"?><SymbolLibrary version=\"1\"><SymbolDefinitions><Defini";
    write("library.msym", damaged);

    const auto service = open();
    EXPECT_TRUE(service->own().empty());
    EXPECT_TRUE(service->problem().contains("library-damaged.msym"));
    EXPECT_TRUE(service->save(symbol(u"a", u"One")));
    EXPECT_TRUE(service->problem().isEmpty());

    EXPECT_EQ(read("library-damaged.msym"), damaged);
    EXPECT_EQ(open()->own().size(), size_t(1));

    // A second one does not take the place of the first
    write("library.msym", "nonsense");
    open();
    EXPECT_EQ(read("library-damaged.msym"), damaged);
    EXPECT_EQ(read("library-damaged-2.msym"), QByteArray("nonsense"));
}

TEST_F(Symbols_LibraryServiceTests, libraryOfALaterVersionIsKept)
{
    const QByteArray later = "<SymbolLibrary version=\"99\"><SymbolDefinitions/></SymbolLibrary>";
    write("library.msym", later);
    const auto service = open();
    EXPECT_FALSE(service->problem().isEmpty()); // the user is told
    EXPECT_FALSE(service->save(symbol(u"a", u"One")));
    EXPECT_EQ(read("library.msym"), later); // and it stays where the later version finds it
    EXPECT_FALSE(QFile::exists(path("library-damaged.msym")));
}

TEST_F(Symbols_LibraryServiceTests, partlyDamagedFileIsKeptToo)
{
    // The second one has no id: it can not be used, and it is not written again
    const QByteArray data = "<SymbolLibrary version=\"1\"><SymbolDefinitions><Definition id=\"a\"><name>A</name></Definition>"
                            "<Definition ><name>B</name></Definition></SymbolDefinitions></SymbolLibrary>";
    write("library.msym", data);

    const auto service = open();
    EXPECT_EQ(service->own().size(), size_t(1));
    EXPECT_EQ(read("library-damaged.msym"), data);
    open(); // no other copy each time the app starts
    EXPECT_FALSE(QFile::exists(path("library-damaged-2.msym")));

    service->save(symbol(u"c", u"C"));
    EXPECT_EQ(open()->own().size(), size_t(2));
}

TEST_F(Symbols_LibraryServiceTests, draftIsInNoLibrary)
{
    const auto service = open();
    service->save(symbol(u"a", u"One"));
    EXPECT_FALSE(service->takeDraft());
    service->setDraft(*service->own().front());
    EXPECT_EQ(service->own().size(), size_t(1));
    const SymbolDefinitionPtr draft = service->takeDraft();
    ASSERT_TRUE(draft);
    EXPECT_NE(draft->id, String(u"a"));
    EXPECT_EQ(draft->name, String(u"One 2"));
    EXPECT_FALSE(service->takeDraft()); // only once
}

TEST_F(Symbols_LibraryServiceTests, copyHasItsOwnIdAndName)
{
    const auto service = open();
    const SymbolDefinitionPtr original = service->definition(u"builtin.sulPonticello");
    ASSERT_TRUE(original);

    const RetVal<SymbolDefinitionPtr> first = service->duplicate(original);
    const RetVal<SymbolDefinitionPtr> second = service->duplicate(original);
    ASSERT_TRUE(first.ret && second.ret);
    EXPECT_NE(first.val->id, original->id);
    EXPECT_NE(first.val->id, second.val->id);
    EXPECT_NE(first.val->name, second.val->name);
    EXPECT_TRUE(first.val->words.empty());
    EXPECT_TRUE(SymbolDefinitionRW::isSameLook(*first.val, *original));
    EXPECT_EQ(service->own().size(), size_t(2));
}

TEST_F(Symbols_LibraryServiceTests, exportedSymbolsCanBeImported)
{
    const auto service = open();
    SymbolDefinition line;
    line.id = u"line";
    line.name = u"Line";
    line.kind = SymbolKind::Line;
    service->save(std::make_shared<const SymbolDefinition>(line));
    SymbolDefinition lasting = *symbol(u"a", u"One");
    lasting.durationLine = u"line";
    lasting.transitionLine = u"builtin.line.arrow";
    service->save(std::make_shared<const SymbolDefinition>(lasting));

    const io::path_t file = io::path_t(m_dir.path()) + "/shared.msym";
    ASSERT_TRUE(service->exportFile(file, { service->own().at(1) }));

    // Into the same library: nothing new
    RetVal<SymbolDefinitions> imported = service->importFile(file);
    ASSERT_TRUE(imported.ret);
    EXPECT_EQ(service->own().size(), size_t(2));

    // Into an empty one: the line comes along, the one of the app does not have to
    service->remove(u"a");
    service->remove(u"line");
    imported = service->importFile(file);
    ASSERT_TRUE(imported.ret);
    EXPECT_EQ(service->own().size(), size_t(2));
    EXPECT_TRUE(service->definition(u"line"));

    // Another symbol has the id meanwhile
    service->save(symbol(u"a", u"One", u"stringsUpBow"));
    imported = service->importFile(file);
    ASSERT_TRUE(imported.ret);
    EXPECT_EQ(service->own().size(), size_t(3));
    EXPECT_EQ(service->definition(u"a")->layers.front().glyph, String(u"stringsUpBow"));
    EXPECT_NE(service->own().back()->id, String(u"a"));
    EXPECT_EQ(service->own().back()->name, String(u"One 2"));
}

TEST_F(Symbols_LibraryServiceTests, otherFilesAreRefused)
{
    const auto service = open();
    write("other.msym", "<museScore/>");
    EXPECT_FALSE(service->importFile(path("other.msym")).ret);
    EXPECT_FALSE(service->importFile(path("missing.msym")).ret);
    EXPECT_TRUE(service->own().empty());
}

TEST_F(Symbols_LibraryServiceTests, lastOnesUsedComeFirst)
{
    {
        const auto service = open();
        service->markUsed(u"builtin.sulPonticello");
        service->markUsed(u"glyph.noteheadBlack");
        service->markUsed(u"gone");
        service->markUsed(u"builtin.sulPonticello");
    }
    const auto service = open();
    ASSERT_EQ(service->recent().size(), size_t(2)); // the one that is gone is left out
    EXPECT_EQ(service->recent().at(0)->id, String(u"builtin.sulPonticello"));
    EXPECT_EQ(service->recent().at(1)->id, String(u"glyph.noteheadBlack"));

    for (int i = 0; i < 100; ++i) {
        service->markUsed(u"builtin.sulTasto");
        service->markUsed(service->builtIn().at(i)->id);
    }
    EXPECT_LE(service->recent().size(), SymbolLibraryService::MAX_RECENT);

    write("recent.json", "[1, {");
    EXPECT_TRUE(open()->recent().empty());
}

TEST_F(Symbols_LibraryServiceTests, folderThatCanNotBeWrittenIsReported)
{
    QFile file(m_dir.path() + "/symbols");
    ASSERT_TRUE(file.open(QIODevice::WriteOnly)); // a file where the folder should be
    file.close();
    const auto service = open();
    EXPECT_FALSE(service->save(symbol(u"a", u"One")));
    EXPECT_TRUE(service->own().empty());
}
