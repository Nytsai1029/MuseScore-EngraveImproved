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
#include "symbolnames.h"

#include "engraving/types/symnames.h"
#include "translation.h"

#include "glyphsymbols.h"

using namespace mu::symbols;
using namespace mu::engraving;

//! The names in data/starter.msym, for the translators
static const char* const NAMES[] {
    QT_TRANSLATE_NOOP("symbols/names", "Ordinario"),
    QT_TRANSLATE_NOOP("symbols/names", "Senza vibrato"),
    QT_TRANSLATE_NOOP("symbols/names", "Molto vibrato"),
    QT_TRANSLATE_NOOP("symbols/names", "Simile"),
    QT_TRANSLATE_NOOP("symbols/names", "Ad libitum"),
    QT_TRANSLATE_NOOP("symbols/names", "As fast as possible"),
    QT_TRANSLATE_NOOP("symbols/names", "Niente"),
    QT_TRANSLATE_NOOP("symbols/names", "Sul ponticello"),
    QT_TRANSLATE_NOOP("symbols/names", "Molto sul ponticello"),
    QT_TRANSLATE_NOOP("symbols/names", "Sul tasto"),
    QT_TRANSLATE_NOOP("symbols/names", "Molto sul tasto"),
    QT_TRANSLATE_NOOP("symbols/names", "Col legno battuto"),
    QT_TRANSLATE_NOOP("symbols/names", "Col legno tratto"),
    QT_TRANSLATE_NOOP("symbols/names", "Flautando"),
    QT_TRANSLATE_NOOP("symbols/names", "Pizzicato"),
    QT_TRANSLATE_NOOP("symbols/names", "Arco"),
    QT_TRANSLATE_NOOP("symbols/names", "Bartók pizzicato"),
    QT_TRANSLATE_NOOP("symbols/names", "Left-hand pizzicato"),
    QT_TRANSLATE_NOOP("symbols/names", "Buzz pizzicato"),
    QT_TRANSLATE_NOOP("symbols/names", "Fingernail pizzicato"),
    QT_TRANSLATE_NOOP("symbols/names", "Down bow"),
    QT_TRANSLATE_NOOP("symbols/names", "Up bow"),
    QT_TRANSLATE_NOOP("symbols/names", "Overpressure, down bow"),
    QT_TRANSLATE_NOOP("symbols/names", "Overpressure, up bow"),
    QT_TRANSLATE_NOOP("symbols/names", "Bow on the bridge"),
    QT_TRANSLATE_NOOP("symbols/names", "Bow behind the bridge"),
    QT_TRANSLATE_NOOP("symbols/names", "Bow on the tailpiece"),
    QT_TRANSLATE_NOOP("symbols/names", "Circular bowing"),
    QT_TRANSLATE_NOOP("symbols/names", "Jeté"),
    QT_TRANSLATE_NOOP("symbols/names", "Harmonic"),
    QT_TRANSLATE_NOOP("symbols/names", "Half harmonic"),
    QT_TRANSLATE_NOOP("symbols/names", "Mute on"),
    QT_TRANSLATE_NOOP("symbols/names", "Mute off"),
    QT_TRANSLATE_NOOP("symbols/names", "Flutter-tongue"),
    QT_TRANSLATE_NOOP("symbols/names", "Air sound"),
    QT_TRANSLATE_NOOP("symbols/names", "Half air, half tone"),
    QT_TRANSLATE_NOOP("symbols/names", "Key click"),
    QT_TRANSLATE_NOOP("symbols/names", "Slap tongue"),
    QT_TRANSLATE_NOOP("symbols/names", "Tongue ram"),
    QT_TRANSLATE_NOOP("symbols/names", "Jet whistle"),
    QT_TRANSLATE_NOOP("symbols/names", "Whistle tones"),
    QT_TRANSLATE_NOOP("symbols/names", "Bisbigliando"),
    QT_TRANSLATE_NOOP("symbols/names", "Multiphonic"),
    QT_TRANSLATE_NOOP("symbols/names", "Teeth on reed"),
    QT_TRANSLATE_NOOP("symbols/names", "Circular breathing"),
    QT_TRANSLATE_NOOP("symbols/names", "Open hole"),
    QT_TRANSLATE_NOOP("symbols/names", "Half-closed hole"),
    QT_TRANSLATE_NOOP("symbols/names", "Closed hole"),
    QT_TRANSLATE_NOOP("symbols/names", "Tight embouchure"),
    QT_TRANSLATE_NOOP("symbols/names", "Relaxed embouchure"),
    QT_TRANSLATE_NOOP("symbols/names", "Stopped"),
    QT_TRANSLATE_NOOP("symbols/names", "Half-stopped"),
    QT_TRANSLATE_NOOP("symbols/names", "Open"),
    QT_TRANSLATE_NOOP("symbols/names", "Harmon mute"),
    QT_TRANSLATE_NOOP("symbols/names", "Half-valve"),
    QT_TRANSLATE_NOOP("symbols/names", "Sing and play"),
    QT_TRANSLATE_NOOP("symbols/names", "Growl"),
    QT_TRANSLATE_NOOP("symbols/names", "Mouthpiece pop"),
    QT_TRANSLATE_NOOP("symbols/names", "Fall"),
    QT_TRANSLATE_NOOP("symbols/names", "Doit"),
    QT_TRANSLATE_NOOP("symbols/names", "Scoop"),
    QT_TRANSLATE_NOOP("symbols/names", "Spoken"),
    QT_TRANSLATE_NOOP("symbols/names", "Whispered"),
    QT_TRANSLATE_NOOP("symbols/names", "Shouted"),
    QT_TRANSLATE_NOOP("symbols/names", "Bocca chiusa"),
    QT_TRANSLATE_NOOP("symbols/names", "Inhale"),
    QT_TRANSLATE_NOOP("symbols/names", "Exhale"),
    QT_TRANSLATE_NOOP("symbols/names", "Falsetto"),
    QT_TRANSLATE_NOOP("symbols/names", "Vocal fry"),
    QT_TRANSLATE_NOOP("symbols/names", "Whistling"),
    QT_TRANSLATE_NOOP("symbols/names", "Sprechgesang"),
    QT_TRANSLATE_NOOP("symbols/names", "Half sung"),
    QT_TRANSLATE_NOOP("symbols/names", "Tongue click"),
    QT_TRANSLATE_NOOP("symbols/names", "Finger click"),
    QT_TRANSLATE_NOOP("symbols/names", "Nasal voice"),
    QT_TRANSLATE_NOOP("symbols/names", "Mouth closed"),
    QT_TRANSLATE_NOOP("symbols/names", "Mouth slightly open"),
    QT_TRANSLATE_NOOP("symbols/names", "Mouth open"),
    QT_TRANSLATE_NOOP("symbols/names", "Mouth wide open"),
    QT_TRANSLATE_NOOP("symbols/names", "Inside the piano"),
    QT_TRANSLATE_NOOP("symbols/names", "Pluck inside the piano"),
    QT_TRANSLATE_NOOP("symbols/names", "Près de la table"),
    QT_TRANSLATE_NOOP("symbols/names", "Thunder effect"),
    QT_TRANSLATE_NOOP("symbols/names", "Damp all"),
    QT_TRANSLATE_NOOP("symbols/names", "Damp"),
    QT_TRANSLATE_NOOP("symbols/names", "Let ring"),
    QT_TRANSLATE_NOOP("symbols/names", "Dead stroke"),
    QT_TRANSLATE_NOOP("symbols/names", "Rim shot"),
    QT_TRANSLATE_NOOP("symbols/names", "Stick shot"),
    QT_TRANSLATE_NOOP("symbols/names", "On the rim"),
    QT_TRANSLATE_NOOP("symbols/names", "Center"),
    QT_TRANSLATE_NOOP("symbols/names", "Near the edge"),
    QT_TRANSLATE_NOOP("symbols/names", "Bell of the cymbal"),
    QT_TRANSLATE_NOOP("symbols/names", "Choke the cymbal"),
    QT_TRANSLATE_NOOP("symbols/names", "Half-open"),
    QT_TRANSLATE_NOOP("symbols/names", "Scrape from center to edge"),
    QT_TRANSLATE_NOOP("symbols/names", "Scrape around the rim"),
    QT_TRANSLATE_NOOP("symbols/names", "Vibraphone, motor off"),
    QT_TRANSLATE_NOOP("symbols/names", "Soft yarn mallet"),
    QT_TRANSLATE_NOOP("symbols/names", "Medium yarn mallet"),
    QT_TRANSLATE_NOOP("symbols/names", "Hard yarn mallet"),
    QT_TRANSLATE_NOOP("symbols/names", "Soft xylophone mallet"),
    QT_TRANSLATE_NOOP("symbols/names", "Hard xylophone mallet"),
    QT_TRANSLATE_NOOP("symbols/names", "Glockenspiel mallet"),
    QT_TRANSLATE_NOOP("symbols/names", "Soft timpani mallet"),
    QT_TRANSLATE_NOOP("symbols/names", "Hard timpani mallet"),
    QT_TRANSLATE_NOOP("symbols/names", "Bass drum mallet"),
    QT_TRANSLATE_NOOP("symbols/names", "Drumsticks"),
    QT_TRANSLATE_NOOP("symbols/names", "Wire brushes"),
    QT_TRANSLATE_NOOP("symbols/names", "Triangle beater"),
    QT_TRANSLATE_NOOP("symbols/names", "Hammer"),
    QT_TRANSLATE_NOOP("symbols/names", "Superball mallet"),
    QT_TRANSLATE_NOOP("symbols/names", "Knitting needle"),
    QT_TRANSLATE_NOOP("symbols/names", "Coin"),
    QT_TRANSLATE_NOOP("symbols/names", "Bow"),
    QT_TRANSLATE_NOOP("symbols/names", "With the hand"),
    QT_TRANSLATE_NOOP("symbols/names", "With the finger"),
    QT_TRANSLATE_NOOP("symbols/names", "With the fingernails"),
    QT_TRANSLATE_NOOP("symbols/names", "With the fist"),
    QT_TRANSLATE_NOOP("symbols/names", "Snare drum"),
    QT_TRANSLATE_NOOP("symbols/names", "Bass drum"),
    QT_TRANSLATE_NOOP("symbols/names", "Timpani"),
    QT_TRANSLATE_NOOP("symbols/names", "Tom-tom"),
    QT_TRANSLATE_NOOP("symbols/names", "Bongos"),
    QT_TRANSLATE_NOOP("symbols/names", "Triangle"),
    QT_TRANSLATE_NOOP("symbols/names", "Suspended cymbal"),
    QT_TRANSLATE_NOOP("symbols/names", "Hi-hat"),
    QT_TRANSLATE_NOOP("symbols/names", "Tam-tam"),
    QT_TRANSLATE_NOOP("symbols/names", "Wood block"),
    QT_TRANSLATE_NOOP("symbols/names", "Temple blocks"),
    QT_TRANSLATE_NOOP("symbols/names", "Vibraphone"),
    QT_TRANSLATE_NOOP("symbols/names", "Marimba"),
    QT_TRANSLATE_NOOP("symbols/names", "Crotales"),
    QT_TRANSLATE_NOOP("symbols/names", "Glass wind chimes"),
    QT_TRANSLATE_NOOP("symbols/names", "Microphone"),
    QT_TRANSLATE_NOOP("symbols/names", "Loudspeaker"),
    QT_TRANSLATE_NOOP("symbols/names", "Play"),
    QT_TRANSLATE_NOOP("symbols/names", "Stop"),
    QT_TRANSLATE_NOOP("symbols/names", "Pause"),
    QT_TRANSLATE_NOOP("symbols/names", "Loop"),
    QT_TRANSLATE_NOOP("symbols/names", "Tape"),
    QT_TRANSLATE_NOOP("symbols/names", "Cross notehead"),
    QT_TRANSLATE_NOOP("symbols/names", "Diamond notehead"),
    QT_TRANSLATE_NOOP("symbols/names", "Triangle notehead, up"),
    QT_TRANSLATE_NOOP("symbols/names", "Triangle notehead, down"),
    QT_TRANSLATE_NOOP("symbols/names", "Circled cross notehead"),
    QT_TRANSLATE_NOOP("symbols/names", "Plus notehead"),
    QT_TRANSLATE_NOOP("symbols/names", "Square notehead"),
    QT_TRANSLATE_NOOP("symbols/names", "Slash notehead"),
    QT_TRANSLATE_NOOP("symbols/names", "Cluster"),
    QT_TRANSLATE_NOOP("symbols/names", "Duration line"),
    QT_TRANSLATE_NOOP("symbols/names", "Arrow line"),
    QT_TRANSLATE_NOOP("symbols/names", "Swept arrow line"),
    QT_TRANSLATE_NOOP("symbols/names", "Accelerando arrow"),
    QT_TRANSLATE_NOOP("symbols/names", "Dashed line"),
    QT_TRANSLATE_NOOP("symbols/names", "Dashed arrow line"),
    QT_TRANSLATE_NOOP("symbols/names", "Dotted line"),
    QT_TRANSLATE_NOOP("symbols/names", "Double line"),
    QT_TRANSLATE_NOOP("symbols/names", "Thick line"),
    QT_TRANSLATE_NOOP("symbols/names", "Wavy line"),
    QT_TRANSLATE_NOOP("symbols/names", "Zigzag line"),
    QT_TRANSLATE_NOOP("symbols/names", "Wide vibrato line"),
    QT_TRANSLATE_NOOP("symbols/names", "Time bracket"),
    QT_TRANSLATE_NOOP("symbols/names", "Widening vibrato line"),
    QT_TRANSLATE_NOOP("symbols/names", "Bow pressure, increasing"),
    QT_TRANSLATE_NOOP("symbols/names", "Bow pressure, decreasing"),
    QT_TRANSLATE_NOOP("symbols/names", "Bow pressure, increasing and decreasing"),
    QT_TRANSLATE_NOOP("symbols/names", "Box"),
    QT_TRANSLATE_NOOP("symbols/names", "Rounded box"),
    QT_TRANSLATE_NOOP("symbols/names", "Dashed box"),
    QT_TRANSLATE_NOOP("symbols/names", "Open box"),
    QT_TRANSLATE_NOOP("symbols/names", "Shaded box"),
    QT_TRANSLATE_NOOP("symbols/names", "Contour"),
    QT_TRANSLATE_NOOP("symbols/names", "Angular contour"),
    QT_TRANSLATE_NOOP("symbols/names", "Cloud"),
};

static const char* const CATEGORIES[] {
    QT_TRANSLATE_NOOP("symbols/categories", "General"),
    QT_TRANSLATE_NOOP("symbols/categories", "Strings"),
    QT_TRANSLATE_NOOP("symbols/categories", "Woodwinds"),
    QT_TRANSLATE_NOOP("symbols/categories", "Brass"),
    QT_TRANSLATE_NOOP("symbols/categories", "Voice"),
    QT_TRANSLATE_NOOP("symbols/categories", "Keyboard and harp"),
    QT_TRANSLATE_NOOP("symbols/categories", "Percussion techniques"),
    QT_TRANSLATE_NOOP("symbols/categories", "Beaters"),
    QT_TRANSLATE_NOOP("symbols/categories", "Percussion instruments"),
    QT_TRANSLATE_NOOP("symbols/categories", "Electronics"),
    QT_TRANSLATE_NOOP("symbols/categories", "Noteheads"),
    QT_TRANSLATE_NOOP("symbols/categories", "Lines"),
    QT_TRANSLATE_NOOP("symbols/categories", "Boxes and shapes"),
};

QString SymbolNames::displayName(const SymbolDefinition& definition)
{
    const SymId glyph = GlyphSymbols::glyphOf(definition.id);
    if (glyph != SymId::noSym) {
        return SymNames::translatedUserNameForSymId(glyph).toQString();
    }
    return definition.displayName().qTranslated();
}

QString SymbolNames::displayCategory(const String& category)
{
    return muse::qtrc("symbols/categories", category.toQString().toUtf8().constData());
}

bool SymbolNames::isBuiltIn(const String& id)
{
    return id.startsWith(SymbolDefinition::BUILT_IN_PREFIX);
}

QStringList SymbolNames::translatableNames()
{
    QStringList names;
    for (const char* name : NAMES) {
        names << QString::fromUtf8(name);
    }
    return names;
}

QStringList SymbolNames::categories()
{
    QStringList categories;
    for (const char* category : CATEGORIES) {
        categories << QString::fromUtf8(category);
    }
    return categories;
}
