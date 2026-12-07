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

#include "page.h"

#ifndef ENGRAVING_NO_ACCESSIBILITY
#include "accessibility/accessibleitem.h"
#endif

#include "factory.h"
#include "masterscore.h"
#include "measurebase.h"
#include "mscore.h"
#include "score.h"
#include "system.h"
#include "text.h"
#include "../style/textstyle.h"

#include "log.h"

using namespace mu;
using namespace mu::engraving;

namespace mu::engraving {
//! FIXME
//extern String revision;
static String revision;

//---------------------------------------------------------
//   Page
//---------------------------------------------------------

Page::Page(RootItem* parent)
    : EngravingItem(ElementType::PAGE, parent, ElementFlag::NOT_SELECTABLE), m_no(0)
{
    m_bspTreeValid = false;
}

void Page::styleChanged()
{
    ldata()->resetHeaderFooters();
    EngravingItem::styleChanged();
}

//---------------------------------------------------------
//   items
//---------------------------------------------------------

std::vector<EngravingItem*> Page::items(const RectF& rect)
{
    if (!m_bspTreeValid) {
        doRebuildBspTree();
    }
    return bspTree.items(rect);
}

std::vector<EngravingItem*> Page::items(const PointF& point)
{
    if (!m_bspTreeValid) {
        doRebuildBspTree();
    }
    return bspTree.items(point);
}

//---------------------------------------------------------
//   appendSystem
//---------------------------------------------------------

void Page::appendSystem(System* s)
{
    s->moveToPage(this);
    m_systems.push_back(s);
}

//---------------------------------------------------------
//   layoutHeaderFooter
//---------------------------------------------------------

namespace {
struct HeaderFooterMacroFlags {
    bool hasLiveDateTime = false;
    bool usesPartName = false;
    bool usesCopyright = false;
    bool usesFileOrMeta = false;
};

HeaderFooterMacroFlags analyzeHeaderFooterMacros(const String& s)
{
    HeaderFooterMacroFlags flags;
    const size_t n = s.size();
    for (size_t i = 0; i + 1 < n; ++i) {
        if (s.at(i) != u'$') {
            continue;
        }
        switch (s.at(i + 1).toAscii()) {
        case 'd':
        case 'm':
        case 'M':
            flags.hasLiveDateTime = true;
            break;
        case 'i':
        case 'I':
            flags.usesPartName = true;
            break;
        case 'c':
        case 'C':
            flags.usesCopyright = true;
            break;
        case 'f':
        case 'F':
        case 'D':
        case 'v':
        case 'r':
        case ':':
            flags.usesFileOrMeta = true;
            break;
        default:
            break;
        }
        ++i;
    }
    return flags;
}

const std::vector<Sid>& headerFooterStyleSids(bool isHeader)
{
    static const auto build = [](bool header) {
        std::vector<Sid> sids;
        const TextStyle* ts = textStyle(header ? TextStyleType::HEADER : TextStyleType::FOOTER);
        sids.reserve(ts->size() + 7);
        for (const TextStyleProperty& sp : *ts) {
            sids.push_back(sp.sid);
        }
        sids.push_back(Sid::spatium);
        sids.push_back(Sid::copyrightFontStyle);
        sids.push_back(Sid::copyrightFontSize);
        sids.push_back(Sid::copyrightFontFace);
        sids.push_back(Sid::pageNumberFontStyle);
        sids.push_back(Sid::pageNumberFontSize);
        sids.push_back(Sid::pageNumberFontFace);
        return sids;
    };
    static const std::vector<Sid> headerSids = build(true);
    static const std::vector<Sid> footerSids = build(false);
    return isHeader ? headerSids : footerSids;
}

bool headerFooterStyleMatches(const MStyle& style, bool isHeader, const std::vector<PropertyValue>& cached)
{
    const std::vector<Sid>& sids = headerFooterStyleSids(isHeader);
    if (cached.size() != sids.size()) {
        return false;
    }
    for (size_t i = 0; i < sids.size(); ++i) {
        if (style.value(sids[i]) != cached[i]) {
            return false;
        }
    }
    return true;
}

void captureHeaderFooterStyle(const MStyle& style, bool isHeader, std::vector<PropertyValue>& out)
{
    const std::vector<Sid>& sids = headerFooterStyleSids(isHeader);
    out.resize(sids.size());
    for (size_t i = 0; i < sids.size(); ++i) {
        out[i] = style.value(sids[i]);
    }
}
}

Text* Page::layoutHeaderFooter(int area, const String& s) const
{
    static_assert(Page::LayoutData::HEADER_FOOTER_COUNT == MAX_HEADERS + MAX_FOOTERS);

    if (s.empty()) {
        return nullptr;
    }

    if (area < 0 || area >= Page::LayoutData::HEADER_FOOTER_COUNT) {
        return nullptr;
    }

    const bool isHeader = area < MAX_HEADERS;
    const TextStyleType styleType = isHeader ? TextStyleType::HEADER : TextStyleType::FOOTER;

    // Keep Score's shared header/footer Text alive for hit-testing & selection (NotationInteraction::hitElements).
    Text* scoreText = isHeader ? score()->headerText(area) : score()->footerText(area - MAX_HEADERS);
    if (!scoreText) {
        scoreText = Factory::createText(score()->dummy(), styleType);
        scoreText->setFlag(ElementFlag::MOVABLE, false);
        scoreText->setFlag(ElementFlag::GENERATED, true); // set to disable editing
        scoreText->setLayoutToParentWidth(true);
        if (isHeader) {
            score()->setHeaderText(scoreText, area);
        } else {
            score()->setFooterText(scoreText, area - MAX_HEADERS);
        }
    }

    const HeaderFooterMacroFlags macroFlags = analyzeHeaderFooterMacros(s);
    const double curWidth = width();
    const double curHeight = height();
    const double curLm = lm();
    const double curRm = rm();
    const double curTm = tm();
    const double curBm = bm();
    const size_t curNpages = score()->npages();
    const int curPageNumOffset = score()->pageNumberOffset();
    const bool curDirty = score()->dirty();
    const bool curSaved = masterScore()->saved();

    LayoutData::HeaderFooterCacheEntry& entry = ldata()->headerFooters[area];

    bool cacheHit = entry.valid
                    && !macroFlags.hasLiveDateTime
                    && entry.rawTemplate == s
                    && entry.pageNo == m_no
                    && entry.npages == curNpages
                    && entry.pageNumberOffset == curPageNumOffset
                    && muse::RealIsEqual(entry.pixelRatio, MScore::pixelRatio)
                    && muse::RealIsEqual(entry.pageWidth, curWidth)
                    && muse::RealIsEqual(entry.pageHeight, curHeight)
                    && muse::RealIsEqual(entry.lm, curLm)
                    && muse::RealIsEqual(entry.rm, curRm)
                    && muse::RealIsEqual(entry.tm, curTm)
                    && muse::RealIsEqual(entry.bm, curBm)
                    && entry.scoreDirty == curDirty
                    && entry.scoreSaved == curSaved
                    && headerFooterStyleMatches(style(), isHeader, entry.styleValues);

    if (cacheHit && macroFlags.usesPartName) {
        cacheHit = (entry.partName == score()->metaTag(u"partName"));
    }
    if (cacheHit && macroFlags.usesCopyright) {
        cacheHit = (entry.copyright == score()->metaTag(u"copyright"));
    }
    if (cacheHit && macroFlags.usesFileOrMeta) {
        cacheHit = (entry.filePath == masterScore()->fileInfo()->path().toString())
                   && (entry.metaTags == score()->metaTags())
                   && (entry.masterMetaTags == masterScore()->metaTags());
    }

    if (cacheHit) {
        if (entry.text) {
            scoreText->mutldata()->setPos(entry.text->pos());
            scoreText->mutldata()->setBbox(entry.text->ldata()->bbox());
            scoreText->mutldata()->setShape(entry.text->ldata()->shape());
            entry.text->setSelected(scoreText->selected());
        }
        return entry.text.get();
    }

    Align align = { AlignH::LEFT, AlignV::TOP };
    switch (area) {
    case 0: align = { AlignH::LEFT, AlignV::TOP };
        break;
    case 1: align = { AlignH::HCENTER, AlignV::TOP };
        break;
    case 2: align = { AlignH::RIGHT, AlignV::TOP };
        break;
    case 3: align = { AlignH::LEFT, AlignV::BOTTOM };
        break;
    case 4: align = { AlignH::HCENTER, AlignV::BOTTOM };
        break;
    case 5: align = { AlignH::RIGHT, AlignV::BOTTOM };
        break;
    }

    std::unique_ptr<Text> text(Factory::createText(const_cast<Page*>(this), styleType, false));
    text->setParent(const_cast<Page*>(this));
    text->setFlag(ElementFlag::MOVABLE, false);
    text->setFlag(ElementFlag::GENERATED, true); // set to disable editing
    text->setLayoutToParentWidth(true);
    text->setAlign(align);

    // Hack: we can't use toXmlEscaped on the entire string because this would erase any manual XML
    // formatting, but we do want to be able to use a plain '&' in favour of XML character entities ...
    // ... also, opening less-than characters are escaped if they are followed by a space or a digit,
    // to avoid confusion with XML tags, but not if they are followed by a letter
    String escaped;
    for (size_t i = 0, n = s.size(); i < n; ++i) {
        const Char c = s.at(i);
        if (c == '&') {
            escaped += u"&amp;";
            continue;
        } else if (c == '<' && (i + 1 < n) && (s.at(i + 1).isSpace() || s.at(i + 1).isDigit())) {
            escaped += u"&lt;";
            continue;
        }
        escaped += c;
    }

    // first formatting pass - apply TextStyleType formatting and any manual XML formatting
    text->setXmlText(escaped);
    text->createBlocks();

    // second formatting pass - replace macros and apply their unique formatting (if any)
    int emptyBlocks = 0;
    std::vector<TextBlock> newBlocks;
    for (const TextBlock& oldBlock : text->ldata()->blocks) {
        Text* dummyText = Factory::createText(score()->dummy(), styleType, false);
        dummyText->mutldata()->blocks = { replaceTextMacros(oldBlock) };
        dummyText->genText();
        dummyText->createBlocks();
        if (dummyText->xmlText().isEmpty()) {
            emptyBlocks++; // count empty blocks to remove them later if there is only 1 empty block
        }
        newBlocks.insert(newBlocks.end(), dummyText->ldata()->blocks.cbegin(), dummyText->ldata()->blocks.cend());
        delete dummyText;
    }

    entry.rawTemplate = s;
    entry.pageNo = m_no;
    entry.npages = curNpages;
    entry.pageNumberOffset = curPageNumOffset;
    entry.pixelRatio = MScore::pixelRatio;
    entry.pageWidth = curWidth;
    entry.pageHeight = curHeight;
    entry.lm = curLm;
    entry.rm = curRm;
    entry.tm = curTm;
    entry.bm = curBm;
    entry.scoreDirty = curDirty;
    entry.scoreSaved = curSaved;
    entry.partName = macroFlags.usesPartName ? score()->metaTag(u"partName") : String();
    entry.copyright = macroFlags.usesCopyright ? score()->metaTag(u"copyright") : String();
    if (macroFlags.usesFileOrMeta) {
        entry.filePath = masterScore()->fileInfo()->path().toString();
        entry.metaTags = score()->metaTags();
        entry.masterMetaTags = masterScore()->metaTags();
    } else {
        entry.filePath.clear();
        entry.metaTags.clear();
        entry.masterMetaTags.clear();
    }
    captureHeaderFooterStyle(style(), isHeader, entry.styleValues);

    if (newBlocks.empty() || (newBlocks.size() == 1 && emptyBlocks == 1)) {
        // If there is no block, or the only block is empty.
        // This preserves empty lines if and only if there also is some text anywhere in the header/footer.
        entry.text.reset();
        entry.valid = !macroFlags.hasLiveDateTime;
        return nullptr;
    }

    text->mutldata()->blocks = std::move(newBlocks);
    renderer()->layoutItem(text.get());

    // Keep shared scoreText geometry in sync so clicking headers/footers hits accurately.
    scoreText->setAlign(align);
    scoreText->mutldata()->setPos(text->pos());
    scoreText->mutldata()->setBbox(text->ldata()->bbox());
    scoreText->mutldata()->setShape(text->ldata()->shape());
    text->setSelected(scoreText->selected());

    entry.text = std::move(text);
    entry.valid = !macroFlags.hasLiveDateTime;
    return entry.text.get();
}

#ifndef ENGRAVING_NO_ACCESSIBILITY
AccessibleItemPtr Page::createAccessible()
{
    return std::make_shared<AccessibleItem>(this, AccessibleItem::Group);
}

#endif

//---------------------------------------------------------
//   headerExtension
//   - how much the header extends into the page (i.e., not in the margins)
//---------------------------------------------------------

double Page::headerExtension() const
{
    bool shouldLayoutHeader = score()->isLayoutMode(LayoutMode::PAGE) || score()->isLayoutMode(LayoutMode::FLOAT);
    if (!shouldLayoutHeader) {
        return 0.0;
    }

    page_idx_t n = no() + 1 + score()->pageNumberOffset();

    String s1, s2, s3;

    if (style().styleB(Sid::showHeader) && (no() || style().styleB(Sid::headerFirstPage))) {
        bool odd = (n & 1) || !style().styleB(Sid::headerOddEven);
        if (odd) {
            s1 = style().styleSt(Sid::oddHeaderL);
            s2 = style().styleSt(Sid::oddHeaderC);
            s3 = style().styleSt(Sid::oddHeaderR);
        } else {
            s1 = style().styleSt(Sid::evenHeaderL);
            s2 = style().styleSt(Sid::evenHeaderC);
            s3 = style().styleSt(Sid::evenHeaderR);
        }

        Text* headerLeft = layoutHeaderFooter(0, s1);
        Text* headerCenter = layoutHeaderFooter(1, s2);
        Text* headerRight = layoutHeaderFooter(2, s3);

        double headerLeftHeight = headerLeft ? headerLeft->height() : 0.0;
        double headerCenterHeight = headerCenter ? headerCenter->height() : 0.0;
        double headerRightHeight = headerRight ? headerRight->height() : 0.0;

        double headerHeight = std::max(headerLeftHeight, std::max(headerCenterHeight, headerRightHeight));
        double headerOffset = style().styleV(Sid::headerOffset).value<PointF>().y() * DPMM;
        return std::max(0.0, headerHeight - headerOffset);
    }

    return 0.0;
}

//---------------------------------------------------------
//   footerExtension
//   - how much the footer extends into the page (i.e., not in the margins)
//---------------------------------------------------------

double Page::footerExtension() const
{
    bool shouldLayoutFooter = score()->isLayoutMode(LayoutMode::PAGE) || score()->isLayoutMode(LayoutMode::FLOAT);
    if (!shouldLayoutFooter) {
        return 0.0;
    }

    page_idx_t n = no() + 1 + score()->pageNumberOffset();

    String s1, s2, s3;

    if (style().styleB(Sid::showFooter) && (no() || style().styleB(Sid::footerFirstPage))) {
        bool odd = (n & 1) || !style().styleB(Sid::footerOddEven);
        if (odd) {
            s1 = style().styleSt(Sid::oddFooterL);
            s2 = style().styleSt(Sid::oddFooterC);
            s3 = style().styleSt(Sid::oddFooterR);
        } else {
            s1 = style().styleSt(Sid::evenFooterL);
            s2 = style().styleSt(Sid::evenFooterC);
            s3 = style().styleSt(Sid::evenFooterR);
        }

        Text* footerLeft = layoutHeaderFooter(3, s1);
        Text* footerCenter = layoutHeaderFooter(4, s2);
        Text* footerRight = layoutHeaderFooter(5, s3);

        double footerLeftHeight = footerLeft ? footerLeft->height() : 0.0;
        double footerCenterHeight = footerCenter ? footerCenter->height() : 0.0;
        double footerRightHeight = footerRight ? footerRight->height() : 0.0;

        double footerHeight = std::max(footerLeftHeight, std::max(footerCenterHeight, footerRightHeight));

        double footerOffset = style().styleV(Sid::footerOffset).value<PointF>().y() * DPMM;
        return std::max(0.0, footerHeight - footerOffset);
    }

    return 0.0;
}

//---------------------------------------------------------
//   scanElements
//---------------------------------------------------------

void Page::scanElements(void* data, void (* func)(void*, EngravingItem*), bool all)
{
    for (System* s :m_systems) {
        for (MeasureBase* m : s->measures()) {
            m->scanElements(data, func, all);
        }
        s->scanElements(data, func, all);
    }
    func(data, this);
}

//---------------------------------------------------------
//   bspInsert
//---------------------------------------------------------

static void bspInsert(void* bspTree, EngravingItem* e)
{
    ((BspTree*)bspTree)->insert(e);
}

static void countElements(void* data, EngravingItem* /*e*/)
{
    ++(*(int*)data);
}

//---------------------------------------------------------
//   doRebuildBspTree
//---------------------------------------------------------

void Page::doRebuildBspTree()
{
    int n = 0;
    scanElements(&n, countElements, false);

    RectF r;
    if (score()->linearMode()) {
        double w = 0.0;
        double h = 0.0;
        if (!m_systems.empty()) {
            h = m_systems.front()->height();
            if (!m_systems.front()->measures().empty()) {
                MeasureBase* mb = m_systems.front()->measures().back();
                w = mb->x() + mb->width();
            }
        }
        r = RectF(0.0, 0.0, w, h);
    } else {
        r = pageBoundingRect();
    }

    bspTree.initialize(r, n);
    scanElements(&bspTree, &bspInsert, false);
    m_bspTreeValid = true;
}

//---------------------------------------------------------
//   replaceTextMacros
//   (keep in sync with toolTipHeaderFooter in EditStyle::EditStyle())
//    $p          - page number, except on first page
//    $P          - page number, on all pages
//    $N          - page number, if there is more than one
//    $n          - number of pages
//    $i          - part name, except on first page
//    $I          - part name, on all pages
//    $f          - file name
//    $F          - file path+name
//    $d          - current date
//    $D          - creation date
//    $m          - last modification time
//    $M          - last modification date
//    $C          - copyright, on first page only
//    $c          - copyright, on all pages
//    $v          - MuseScore version the score was last saved with
//    $r          - MuseScore revision the score was last saved with
//    $$          - the $ sign itself
//    $:tag:      - any metadata tag
//
//       tags always defined (see Score::init())):
//       copyright
//       creationDate
//       movementNumber
//       movementTitle
//       platform
//       source
//       workNumber
//       workTitle
//---------------------------------------------------------

TextBlock Page::replaceTextMacros(const TextBlock& tb) const
{
    std::list<TextFragment> newFragments;
    for (const TextFragment& tf: tb.fragments()) {
        const CharFormat defaultFormat = tf.format;
        const String& s = tf.text;

        // if this is the first fragment, or the current fragment has a different format, we need to start a new fragment
        if (newFragments.size() == 0 || newFragments.back().format != defaultFormat) {
            newFragments.emplace_back(TextFragment());
            newFragments.back().format = defaultFormat;
        }

        for (size_t i = 0, n = s.size(); i < n; ++i) {
            Char c = s.at(i);
            if (c == '$' && (i < (n - 1))) {
                Char nc = s.at(i + 1);
                switch (nc.toAscii()) {
                case 'p': // not on first page 1
                    if (!m_no) {
                        break;
                    }
                    [[fallthrough]];
                case 'N': // on page 1 only if there are multiple pages
                    if ((score()->npages() + score()->pageNumberOffset()) <= 1) {
                        break;
                    }
                    [[fallthrough]];
                case 'P': // on all pages
                {
                    int no = static_cast<int>(m_no) + 1 + score()->pageNumberOffset();
                    if (no > 0) {
                        const String pageNumberString = String::number(no);
                        const CharFormat pageNumberFormat = formatForMacro(String('$' + nc));
                        // If the default format equals the format for this macro, we don't need to create a new fragment...
                        if (defaultFormat == pageNumberFormat) {
                            newFragments.back().text += pageNumberString;
                            break;
                        }
                        TextFragment pageNumberFragment(pageNumberString);
                        pageNumberFragment.format = pageNumberFormat;
                        newFragments.emplace_back(pageNumberFragment);
                        newFragments.emplace_back(TextFragment());    // Start next fragment
                        newFragments.back().format = defaultFormat;   // reset to default for next fragment
                    }
                }
                break;
                case 'n':
                    newFragments.back().text += String::number(score()->npages() + score()->pageNumberOffset());
                    break;
                case 'i': // not on first page
                    if (!m_no) {
                        break;
                    }
                    [[fallthrough]];
                case 'I':
                    newFragments.back().text += score()->metaTag(u"partName");
                    break;
                case 'f':
                    newFragments.back().text += masterScore()->fileInfo()->fileName(false).toString();
                    break;
                case 'F':
                    newFragments.back().text += masterScore()->fileInfo()->path().toString();
                    break;
                case 'd':
                    newFragments.back().text += muse::Date::currentDate().toString(muse::DateFormat::ISODate);
                    break;
                case 'D':
                {
                    String creationDate = score()->metaTag(u"creationDate");
                    if (creationDate.isEmpty()) {
                        newFragments.back().text += masterScore()->fileInfo()->birthTime().date().toString(
                            muse::DateFormat::ISODate);
                    } else {
                        newFragments.back().text += muse::Date::fromStringISOFormat(creationDate).toString(
                            muse::DateFormat::ISODate);
                    }
                }
                break;
                case 'm':
                    if (score()->dirty() || !masterScore()->saved()) {
                        newFragments.back().text += muse::Time::currentTime().toString(muse::DateFormat::ISODate);
                    } else {
                        newFragments.back().text += masterScore()->fileInfo()->lastModified().time().toString(
                            muse::DateFormat::ISODate);
                    }
                    break;
                case 'M':
                    if (score()->dirty() || !masterScore()->saved()) {
                        newFragments.back().text += muse::Date::currentDate().toString(muse::DateFormat::ISODate);
                    } else {
                        newFragments.back().text += masterScore()->fileInfo()->lastModified().date().toString(
                            muse::DateFormat::ISODate);
                    }
                    break;
                case 'C': // only on first page
                    if (m_no) {
                        break;
                    }
                    [[fallthrough]];
                case 'c':
                {
                    const String copyrightString = score()->metaTag(u"copyright");
                    const CharFormat copyrightFormat = formatForMacro(String('$' + nc));
                    // If the default format equals the format for this macro, we don't need to create a new fragment...
                    if (defaultFormat == copyrightFormat) {
                        newFragments.back().text += copyrightString;
                        break;
                    }
                    TextFragment copyrightFragment(copyrightString);
                    copyrightFragment.format = copyrightFormat;
                    newFragments.emplace_back(copyrightFragment);
                    newFragments.emplace_back(TextFragment());    // Start next fragment
                    newFragments.back().format = defaultFormat;   // reset to default for next fragment
                }
                break;
                case 'v':
                    if (score()->dirty()) {
                        newFragments.back().text += score()->appVersion();
                    } else {
                        newFragments.back().text += score()->mscoreVersion();
                    }
                    break;
                case 'r':
                    if (score()->dirty()) {
                        newFragments.back().text += revision;
                    } else {
                        int rev = score()->mscoreRevision();
                        if (rev > 99999) { // MuseScore 1.3 is decimal 5702, 2.0 and later uses a 7-digit hex SHA
                            newFragments.back().text += String::number(rev, 16);
                        } else {
                            newFragments.back().text += String::number(rev, 10);
                        }
                    }
                    break;
                case '$':
                    newFragments.back().text += '$';
                    break;
                case ':':
                {
                    String tag;
                    size_t k = i + 2;
                    for (; k < n; ++k) {
                        if (s.at(k) == u':') {
                            break;
                        }
                        tag += s.at(k);
                    }
                    if (k != n) {      // found ':' ?
                        newFragments.back().text += score()->metaTag(tag);
                        i = k - 1;
                    }
                }
                break;
                default:
                    newFragments.back().text += '$';
                    newFragments.back().text += nc;
                    break;
                }
                ++i;
            } else {
                newFragments.back().text += c;
            }
        }
    }

    TextBlock newBlock;
    newBlock.fragments() = newFragments;
    return newBlock;
}

//---------------------------------------------------------
//   formatForMacro
//---------------------------------------------------------

const CharFormat Page::formatForMacro(const String& s) const
{
    CharFormat format;
    if (s == "$c" || s == "$C") {
        format.setStyle(style().styleV(Sid::copyrightFontStyle).value<FontStyle>());
        format.setFontSize(style().styleD(Sid::copyrightFontSize));
        format.setFontFamily(style().styleSt(Sid::copyrightFontFace));
    } else if (s == "$p" || s == "$P" || s == "$n" || s == "$N") {
        format.setStyle(style().styleV(Sid::pageNumberFontStyle).value<FontStyle>());
        format.setFontSize(style().styleD(Sid::pageNumberFontSize));
        format.setFontFamily(style().styleSt(Sid::pageNumberFontFace));
    }
    return format;
}

//---------------------------------------------------------
//   isOdd
//---------------------------------------------------------

bool Page::isOdd() const
{
    return (m_no + 1 + score()->pageNumberOffset()) & 1;
}

//---------------------------------------------------------
//   elements
//---------------------------------------------------------

std::vector<EngravingItem*> Page::elements() const
{
    std::vector<EngravingItem*> el;
    const_cast<Page*>(this)->scanElements(&el, collectElements, false);
    return el;
}

//---------------------------------------------------------
//   tm
//---------------------------------------------------------

double Page::tm() const
{
    return ((!style().styleB(Sid::pageTwosided) || isOdd())
            ? style().styleD(Sid::pageOddTopMargin) : style().styleD(Sid::pageEvenTopMargin)) * DPI;
}

//---------------------------------------------------------
//   bm
//---------------------------------------------------------

double Page::bm() const
{
    return ((!style().styleB(Sid::pageTwosided) || isOdd())
            ? style().styleD(Sid::pageOddBottomMargin) : style().styleD(Sid::pageEvenBottomMargin)) * DPI;
}

//---------------------------------------------------------
//   lm
//---------------------------------------------------------

double Page::lm() const
{
    return ((!style().styleB(Sid::pageTwosided) || isOdd())
            ? style().styleD(Sid::pageOddLeftMargin) : style().styleD(Sid::pageEvenLeftMargin)) * DPI;
}

//---------------------------------------------------------
//   rm
//---------------------------------------------------------

double Page::rm() const
{
    return (style().styleD(Sid::pageWidth) - style().styleD(Sid::pagePrintableWidth)) * DPI - lm();
}

//---------------------------------------------------------
//   tbbox
//    calculates and returns smallest rectangle containing all (visible) page elements
//---------------------------------------------------------

RectF Page::tbbox() const
{
    double x1 = width();
    double x2 = 0.0;
    double y1 = height();
    double y2 = 0.0;
    const std::vector<EngravingItem*> el = elements();
    for (EngravingItem* e : el) {
        if (e == this || !e->isPrintable()) {
            continue;
        }
        RectF ebbox = e->pageBoundingRect();
        if (ebbox.left() < x1) {
            x1 = ebbox.left();
        }
        if (ebbox.right() > x2) {
            x2 = ebbox.right();
        }
        if (ebbox.top() < y1) {
            y1 = ebbox.top();
        }
        if (ebbox.bottom() > y2) {
            y2 = ebbox.bottom();
        }
    }
    if (x1 < x2 && y1 < y2) {
        return RectF(x1, y1, x2 - x1, y2 - y1);
    } else {
        return pageBoundingRect();
    }
}

//---------------------------------------------------------
//   endTick
//---------------------------------------------------------

Fraction Page::endTick() const
{
    return m_systems.empty() ? Fraction(-1, 1) : m_systems.back()->measures().back()->endTick();
}
}
