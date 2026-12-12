/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore Limited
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

#include "draw/fontmetrics.h"

#include "dom/chordrest.h"
#include "dom/dynamic.h"
#include "dom/masterscore.h"
#include "dom/segment.h"
#include "dom/stafftext.h"
#include "infrastructure/smufl.h"
#include "types/typesconv.h"

#include "engraving/compat/scoreaccess.h"
#include "utils/scorerw.h"

using namespace mu::engraving;

class Engraving_DynamicTests : public ::testing::Test
{
};

//---------------------------------------------------------
//    read write test
//---------------------------------------------------------

TEST_F(Engraving_DynamicTests, test1)
{
    MasterScore* score = compat::ScoreAccess::createMasterScore(nullptr);

    Dynamic* dynamic = new Dynamic(score->dummy()->segment());
    dynamic->setDynamicType(DynamicType(1));

    Dynamic* d;

    dynamic->setDirection(DirectionV::UP);
    dynamic->setPropertyFlags(Pid::DIRECTION, PropertyFlags::UNSTYLED);
    d = toDynamic(ScoreRW::writeReadElement(dynamic));
    EXPECT_EQ(d->direction(), DirectionV::UP);
    delete d;

    dynamic->setDirection(DirectionV::DOWN);
    dynamic->setPropertyFlags(Pid::DIRECTION, PropertyFlags::UNSTYLED);
    d = static_cast<Dynamic*>(ScoreRW::writeReadElement(dynamic));
    EXPECT_EQ(d->direction(), DirectionV::DOWN);
    delete d;

    dynamic->setVelocity(23);
    d = static_cast<Dynamic*>(ScoreRW::writeReadElement(dynamic));
    EXPECT_EQ(d->velocity(), 23);
    delete d;

    dynamic->setVelocity(57);
    d = static_cast<Dynamic*>(ScoreRW::writeReadElement(dynamic));
    EXPECT_EQ(d->velocity(), 57);
    delete d;

    dynamic->setProperty(Pid::VELOCITY, 23);
    d = static_cast<Dynamic*>(ScoreRW::writeReadElement(dynamic));
    EXPECT_EQ(d->velocity(), 23);
    delete d;

    dynamic->setProperty(Pid::VELOCITY, 57);
    d = static_cast<Dynamic*>(ScoreRW::writeReadElement(dynamic));
    EXPECT_EQ(d->velocity(), 57);
    delete d;

    dynamic->setProperty(Pid::AVOID_BARLINES, false);
    dynamic->setPropertyFlags(Pid::AVOID_BARLINES, PropertyFlags::UNSTYLED);
    d = static_cast<Dynamic*>(ScoreRW::writeReadElement(dynamic));
    EXPECT_EQ(d->avoidBarLines(), false);

    dynamic->setProperty(Pid::DYNAMICS_SIZE, 0.5);
    dynamic->setPropertyFlags(Pid::DYNAMICS_SIZE, PropertyFlags::UNSTYLED);
    d = static_cast<Dynamic*>(ScoreRW::writeReadElement(dynamic));
    EXPECT_EQ(d->dynamicsSize(), 0.5);

    dynamic->setProperty(Pid::CENTER_ON_NOTEHEAD, true);
    dynamic->setPropertyFlags(Pid::CENTER_ON_NOTEHEAD, PropertyFlags::UNSTYLED);
    d = static_cast<Dynamic*>(ScoreRW::writeReadElement(dynamic));
    EXPECT_EQ(d->centerOnNotehead(), true);

    delete d;
}

TEST_F(Engraving_DynamicTests, composeDynamicLigatures)
{
    auto allAvailable = [](SymId, char32_t) { return true; };
    auto noneAvailable = [](SymId, char32_t) { return false; };

    // All 23 standard SMuFL combined dynamics
    const std::vector<std::pair<String, char16_t> > cases = {
        { u"\uE520\uE520\uE520\uE520\uE520\uE520", 0xE527 }, // pppppp
        { u"\uE520\uE520\uE520\uE520\uE520",       0xE528 }, // ppppp
        { u"\uE520\uE520\uE520\uE520",             0xE529 }, // pppp
        { u"\uE520\uE520\uE520",                   0xE52A }, // ppp
        { u"\uE520\uE520",                         0xE52B }, // pp
        { u"\uE521\uE520",                         0xE52C }, // mp
        { u"\uE521\uE522",                         0xE52D }, // mf
        { u"\uE520\uE522",                         0xE52E }, // pf
        { u"\uE522\uE522",                         0xE52F }, // ff
        { u"\uE522\uE522\uE522",                   0xE530 }, // fff
        { u"\uE522\uE522\uE522\uE522",             0xE531 }, // ffff
        { u"\uE522\uE522\uE522\uE522\uE522",       0xE532 }, // fffff
        { u"\uE522\uE522\uE522\uE522\uE522\uE522", 0xE533 }, // ffffff
        { u"\uE522\uE520",                         0xE534 }, // fp
        { u"\uE522\uE525",                         0xE535 }, // fz
        { u"\uE524\uE522",                         0xE536 }, // sf
        { u"\uE524\uE522\uE520",                   0xE537 }, // sfp
        { u"\uE524\uE522\uE520\uE520",             0xE538 }, // sfpp
        { u"\uE524\uE522\uE525",                   0xE539 }, // sfz
        { u"\uE524\uE522\uE525\uE520",             0xE53A }, // sfzp
        { u"\uE524\uE522\uE522\uE525",             0xE53B }, // sffz
        { u"\uE523\uE522",                         0xE53C }, // rf
        { u"\uE523\uE522\uE525",                   0xE53D }, // rfz
    };

    for (const auto& [src, expectedCode] : cases) {
        std::vector<Smufl::DynamicLigatureRun> runs;
        const String folded = Smufl::composeDynamicLigatures(src, allAvailable, &runs);
        ASSERT_EQ(folded.size(), size_t(1));
        EXPECT_EQ(folded.at(0).unicode(), expectedCode);
        ASSERT_EQ(runs.size(), size_t(1));
        EXPECT_EQ(runs[0].start, size_t(0));
        EXPECT_EQ(runs[0].length, src.size());
        EXPECT_EQ(runs[0].code, static_cast<char32_t>(expectedCode));

        // Unavailable target glyph leaves original sequence intact
        EXPECT_EQ(Smufl::composeDynamicLigatures(src, noneAvailable), src);
    }

    // Combined dynamics separated by SMuFL separator (mf - mp)
    {
        const String mixed(u"\uE521\uE522\uE547\uE521\uE520");
        std::vector<Smufl::DynamicLigatureRun> runs;
        const String folded = Smufl::composeDynamicLigatures(mixed, allAvailable, &runs);
        EXPECT_EQ(folded, String(u"\uE52D\uE547\uE52C"));
        ASSERT_EQ(runs.size(), size_t(2));
        EXPECT_EQ(runs[0].start, size_t(0));
        EXPECT_EQ(runs[0].length, size_t(2));
        EXPECT_EQ(runs[1].start, size_t(3));
        EXPECT_EQ(runs[1].length, size_t(2));
    }

    // Non-SMuFL sequences (sff, sfff, sfffz) stay untouched instead of partial splitting
    EXPECT_EQ(Smufl::composeDynamicLigatures(String(u"\uE524\uE522\uE522"), allAvailable),
              String(u"\uE524\uE522\uE522"));
    EXPECT_EQ(Smufl::composeDynamicLigatures(String(u"\uE524\uE522\uE522\uE522"), allAvailable),
              String(u"\uE524\uE522\uE522\uE522"));
    EXPECT_EQ(Smufl::composeDynamicLigatures(String(u"\uE524\uE522\uE522\uE522\uE525"), allAvailable),
              String(u"\uE524\uE522\uE522\uE522\uE525"));

    // DynamicType::PF maps to SymId::dynamicPF
    EXPECT_EQ(TConv::symId(DynamicType::PF), SymId::dynamicPF);
}

TEST_F(Engraving_DynamicTests, smuflPrecomposedRenderingAndLayout)
{
    MasterScore* score = ScoreRW::readScore(u"test.mscx");
    ASSERT_NE(score, nullptr);

    // Switch to Petaluma (has U+E52C dynamicMP & U+E52B dynamicPP in cmap, but empty GSUB table)
    score->style().set(Sid::musicalSymbolFont, String(u"Petaluma"));
    score->style().set(Sid::musicalTextFont, String(u"Petaluma Text"));
    score->setEngravingFont(score->engravingFonts()->fontByName("Petaluma"));

    ChordRest* cr = score->firstSegment(SegmentType::ChordRest)->nextChordRest(0);
    ASSERT_NE(cr, nullptr);

    // 1. Pure mp dynamic: logical xmlText stays m+p, renderedText folds to U+E52C
    Dynamic* dynMp = new Dynamic(score->dummy()->segment());
    dynMp->setDynamicType(String(u"mp"));
    {
        EditData ed;
        ed.dropElement = dynMp;
        cr->drop(ed);
    }
    score->doLayout();

    EXPECT_EQ(dynMp->dynamicType(), DynamicType::MP);
    EXPECT_EQ(dynMp->xmlText(), String(u"<sym>dynamicMezzo</sym><sym>dynamicPiano</sym>"));
    EXPECT_FALSE(dynMp->hasCustomText());

    ASSERT_EQ(dynMp->ldata()->blocks.size(), size_t(1));
    const TextBlock& mpBlock = dynMp->ldata()->blocks.front();
    ASSERT_EQ(mpBlock.fragments().size(), size_t(1));
    const TextFragment& mpFrag = mpBlock.fragments().front();
    const muse::draw::Font mpFont = mpFrag.font(dynMp);
    EXPECT_EQ(mpFont.family().id(), String(u"Petaluma"));
    EXPECT_EQ(mpFrag.text, String(u"\uE521\uE520"));
    EXPECT_EQ(mpFrag.renderedText(dynMp, mpFont), String(u"\uE52C"));

    // Cursor xpos & click column stay consistent across folded ligature
    const muse::draw::FontMetrics mpFm(mpFont);
    const double x0 = mpBlock.xpos(0, dynMp);
    const double x1 = mpBlock.xpos(1, dynMp);
    const double x2 = mpBlock.xpos(2, dynMp);
    EXPECT_NEAR(x0, mpFrag.pos.x(), 1e-3);
    EXPECT_NEAR(x2, mpFrag.pos.x() + mpFm.width(String(u"\uE52C")), 1e-3);
    EXPECT_GT(x1, x0);
    EXPECT_LT(x1, x2);
    EXPECT_EQ(mpBlock.column(x0 - 1.0, dynMp), 0);
    EXPECT_EQ(mpBlock.column(x1, dynMp), 1);
    EXPECT_EQ(mpBlock.column(x2 + 1.0, dynMp), 2);

    // 2. Trailing text ("mp espressivo"): next fragment x uses folded dynamicMP width
    dynMp->setXmlText(String(u"<sym>dynamicMezzo</sym><sym>dynamicPiano</sym> espressivo"));
    score->doLayout();
    ASSERT_EQ(dynMp->ldata()->blocks.front().fragments().size(), size_t(2));
    {
        auto it = dynMp->ldata()->blocks.front().fragments().begin();
        const TextFragment& f0 = *it++;
        const TextFragment& f1 = *it;
        const muse::draw::Font f0Font = f0.font(dynMp);
        const muse::draw::FontMetrics f0Fm(f0Font);
        EXPECT_EQ(f0.renderedText(dynMp, f0Font), String(u"\uE52C"));
        EXPECT_NEAR(f1.pos.x() - f0.pos.x(), f0Fm.width(String(u"\uE52C")), 1e-3);
    }

    // 3. Non-zero letterSpacing disables folding so spacing still takes effect
    dynMp->setDynamicType(String(u"mp"));
    dynMp->setProperty(Pid::TEXT_LETTER_SPACING, 15.0);
    score->doLayout();
    {
        const TextFragment& f = dynMp->ldata()->blocks.front().fragments().front();
        const muse::draw::Font fFont = f.font(dynMp);
        EXPECT_EQ(f.renderedText(dynMp, fFont), String(u"\uE521\uE520"));
    }
    dynMp->setProperty(Pid::TEXT_LETTER_SPACING, 0.0);

    // 4. Non-Dynamic text (StaffText with MusicSymbolText) folds embedded mp sequence
    StaffText* staffText = new StaffText(score->dummy()->segment());
    staffText->setXmlText(String(u"sempre <sym>dynamicMezzo</sym><sym>dynamicPiano</sym>"));
    {
        EditData ed;
        ed.dropElement = staffText;
        cr->drop(ed);
    }
    score->doLayout();
    ASSERT_GE(staffText->ldata()->blocks.front().fragments().size(), size_t(2));
    {
        const TextFragment& symFrag = staffText->ldata()->blocks.front().fragments().back();
        const muse::draw::Font symFont = symFrag.font(staffText);
        EXPECT_EQ(symFont.type(), muse::draw::Font::Type::MusicSymbolText);
        EXPECT_EQ(symFrag.renderedText(staffText, symFont), String(u"\uE52C"));
    }

    // 5. Emmentaler (MScore, lacks U+E52C): stays m+p without falling back to Bravura
    score->style().set(Sid::musicalSymbolFont, String(u"Emmentaler"));
    score->style().set(Sid::musicalTextFont, String(u"MScore Text"));
    score->setEngravingFont(score->engravingFonts()->fontByName("Emmentaler"));
    score->doLayout();
    {
        const TextFragment& f = dynMp->ldata()->blocks.front().fragments().front();
        const muse::draw::Font fFont = f.font(dynMp);
        EXPECT_EQ(fFont.family().id(), String(u"MScore"));
        EXPECT_EQ(f.renderedText(dynMp, fFont), String(u"\uE521\uE520"));
    }

    // 6. dynamicsOverrideFont: uses override font for dynamicEngravingFont and folding
    score->style().set(Sid::dynamicsOverrideFont, true);
    score->style().set(Sid::dynamicsFont, String(u"Petaluma"));
    score->doLayout();
    EXPECT_EQ(dynMp->dynamicEngravingFont()->name(), std::string("Petaluma"));
    {
        const TextFragment& f = dynMp->ldata()->blocks.front().fragments().front();
        const muse::draw::Font fFont = f.font(dynMp);
        EXPECT_EQ(fFont.family().id(), String(u"Petaluma"));
        EXPECT_EQ(f.renderedText(dynMp, fFont), String(u"\uE52C"));
    }

    delete score;
}
