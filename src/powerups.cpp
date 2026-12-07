/* Power-up models for both characters.
 *
 * A MarioActor makes its Bee, Boo, Spring, Ice and Rainbow models only if
 * that character's archive is loaded (MarioActor::initBeeMario & co check
 * MR::isLoadedObjectOrLayoutArchive("BeeLuigi") ...), and a stage loads only
 * the save file character's: MorphItemObjNeo::makeArchiveList asks
 * MR::isPlayerLuigi. Player 2 is the other character, so player 2 has none
 * of these models, and taking the item (lives.cpp gives power-ups to the
 * player touching them) changes player 2's form with a null model
 * (MarioActor::setPlayerMode: _9E4->appear() for the Bee, _9A4 for Boo...):
 * a DSI exception on a Wii (the game freezes; Dolphin only logs "Invalid
 * read from 0x00000000" and jumps to 0).
 *
 * Every power-up item in a stage asks for both characters' archive. They
 * load like the item's own (into the file cache heap, MEM2): at most about
 * 210 KB per kind of power-up in the stage.
 */
#include "kamek.h"
#include "mp.hpp"
#include "Game/NameObj/NameObjArchiveListCollector.hpp"

#define NAME_MAX 32

// The other character's archive name: "...Mario" <-> "...Luigi". False
// for any other name.
static bool otherCharacter(char* out, const char* name) {
    const char* cMario = "Mario";
    const char* cLuigi = "Luigi";
    const char* replacement;
    u32 length = 0;
    u32 i;

    while (name[length] != '\0') {
        length++;
    }
    if (length < 5 || length >= NAME_MAX) {
        return false;
    }
    replacement = nullptr;
    for (i = 0; i < 5 && name[length - 5 + i] == cMario[i]; i++) {
    }
    if (i == 5) {
        replacement = cLuigi;
    }
    for (i = 0; i < 5 && name[length - 5 + i] == cLuigi[i]; i++) {
    }
    if (i == 5) {
        replacement = cMario;
    }
    if (replacement == nullptr) {
        return false;
    }
    for (i = 0; i < length - 5; i++) {
        out[i] = name[i];
    }
    for (i = 0; i < 5; i++) {
        out[length - 5 + i] = replacement[i];
    }
    out[length] = '\0';
    return true;
}

// Replaces MorphItemObjNeo::makeArchiveList's calls of
// NameObjArchiveListCollector::addArchive for the player's own archives.
static void addBothCharacters(NameObjArchiveListCollector* collector, const char* name) {
    char other[NAME_MAX];

    collector->addArchive(name);
#ifdef MP_DEBUG_NO_PLAYER2
    return;  // debug (memory comparisons): the game's own archives only
#endif
    if (otherCharacter(other, name)) {
        collector->addArchive(other);  // copied (NameObjArchiveListCollector::addArchive)
    }
}

kmCall(0x802009AC, addBothCharacters);  // HopperLuigi
kmCall(0x802009BC, addBothCharacters);  // HopperMario
kmCall(0x802009F4, addBothCharacters);  // BeeLuigi
kmCall(0x80200A04, addBothCharacters);  // BeeMario
kmCall(0x80200A30, addBothCharacters);  // TeresaLuigi
kmCall(0x80200A40, addBothCharacters);  // TeresaMario
kmCall(0x80200A84, addBothCharacters);  // IceLuigi
kmCall(0x80200A94, addBothCharacters);  // IceMario
kmCall(0x80200AD8, addBothCharacters);  // InvincibleLuigi
kmCall(0x80200AE8, addBothCharacters);  // InvincibleMario
