#include "game_text_localization.hpp"
#include "data/sha256.hpp"

#include <array>
#include <algorithm>
#include <stdexcept>

namespace eon {
namespace {

constexpr std::array definitions{
    GameTextDefinition{Game::millennium, Platform::atari_st,
        "millennium.atari.prompt.insert-disk-2", "MILL22B.INF", "e315b0ec01f2fe429fdce101765577b893d031389c540de1fbe43eca121d53e9", 0xc0d6, 18,
        "Insert Disk 2 Then", "Insert Disk 2 Then"},
    GameTextDefinition{Game::millennium, Platform::atari_st,
        "millennium.atari.prompt.press-any-key", "MILL22B.INF", "e315b0ec01f2fe429fdce101765577b893d031389c540de1fbe43eca121d53e9", 0xc0eb, 15,
        "Press Any Key..", "Press Any Key.."},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.command-map.systems", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x7bc, 15,
        "All systems are", "All systems are"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.command-map.functional", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x7d4, 11,
        "functional.", "functional."},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.command-queue.file", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x5c9, 5,
        " File", "File"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.command-queue.in-orbit", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x12f5, 11,
        "In orbit - ", "In orbit"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.solar-generator.name", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x65c, 7,
        "SolaGen", "Solar generator"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.solar-generator.mark", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x687, 3,
        "Mk4", "Mk4"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.command-queue.all-done", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xec2, 8,
        "All Done", "All Done"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.base-status.followup.equipment", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x2999, 9,
        "EQUIPMENT", "Equipment"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.resources.material", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xee6, 8,
        "Material", "Material"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.base-status.followup.materials", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x2985, 9,
        "MATERIALS", "Materials"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.base-status.followup.casualties", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x2970, 10,
        "CASUALTIES", "Casualties"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.base-status.followup.attack", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x628, 6,
        "ATTACK", "Attack"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.base-status.followup.repulsed", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x631, 8,
        "REPULSED", "Repulsed"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.base-status.damage-report", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x2a04, 14,
        "DAMAGE  REPORT", "Damage report"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.base-status.tracking", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x0c9f, 9,
        "TRACKING:", "Tracking:"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.resource-warning.present-output", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x1167, 17,
        "Present output of", "Present output of"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.resource-warning.base", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x117c, 4,
        "Base", "Base"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.resource-warning.generator", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x1183, 16,
        "generator is too", "generator is too"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.resource-warning.too-low", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x1196, 18,
        "low. We cannot run", "low. We cannot run"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.resource-warning.refinery", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x11ab, 13,
        "the refinery.", "the refinery."},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.resource-warning.mining", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x2a9d, 17,
        "Mining process on", "Mining process on"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.resource-warning.requires", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x2ab2, 8,
        "requires", "requires"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.resource-warning.at-least", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x2abd, 11,
        "at least 50", "at least 50"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.resource-warning.personnel", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x2acb, 13,
        "personnel....", "personnel...."},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.resource-warning.prompt", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x12ac, 19,
        "left button / space", "left button / space"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.special-report.heading-english", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 496111, 17,
        "Special Bulletin.", "Special bulletin.", "en"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.special-report.heading-french", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 86778, 17,
        "Bulletin Sp}cial.", "Special bulletin.", "fr"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.special-report.heading-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 97341, 13,
        "Sondermeldung", "Special bulletin.", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.special-report.end-english", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 496145, 13,
        "Message Ends.", "Message Ends.", "en"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.special-report.end-french", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 86812, 12,
        "Fin Message.", "Message Ends.", "fr"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.special-report.end-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 97371, 12,
        "Meldung Ende", "Message Ends.", "de"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.target-order.transit", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x12d6, 14,
        "In transit to ", "In transit to"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.home-order.date-year", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x794, 1, "y", "y"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.home-order.date-day", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x798, 1, "d", "d"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.home-order.date-hour", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x79b, 1, "h", "h"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.home-order.date-minute", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x79e, 1, "m", "m"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.home-order.eta", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x7ac, 4, "ETA:", "ETA:"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.home-order.landing", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x131c, 11,
        "Landing on ", "Landing on"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.home-order.base", "2200AD.EXE", "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57", 0x8b5a, 5,
        "Base ", "Base"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.assignment.colony-ship-for", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x2819, 15,
        "Colony ship for", "Colony ship for"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.assignment.has", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x282c, 3,
        "has", "has"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.assignment.already-been", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x2832, 12,
        "already been", "already been"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.assignment.constructed", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x2841, 14,
        "constructed...", "constructed..."},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.control-log.craft", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x14de, 17,
        "Craft in Service:", "Craft in service"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.control-log.colonies", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x14f7, 9,
        "Colonies:", "Colonies"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.control-log.population", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x1508, 11,
        "Population ", "Population"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.control-log.ctr", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x151b, 7,
        "C.T.R. ", "C.T.R."},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.control-log.heading", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x14cb, 11,
        "C.T.R. LOG:", "C.T.R. log"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.control-log.quit", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x2ff3, 6,
        "QUIT ?", "Quit?"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.control-log.sure", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x3001, 11,
        " SURE THING", "Sure thing"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.control-log.no", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x3014, 6,
        " NO...", "No..."},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.file-panel.jan", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x301b, 3,
        "JAN", "Jan"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.file-panel.feb", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x301f, 3,
        "FEB", "Feb"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.file-panel.mar", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x3023, 3,
        "MAR", "Mar"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.file-panel.apr", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x3027, 3,
        "APR", "Apr"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.file-panel.jun", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x302f, 3,
        "JUN", "Jun"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.file-panel.jul", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x3033, 3,
        "JUL", "Jul"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.file-panel.aug", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x3037, 3,
        "AUG", "Aug"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.file-panel.sep", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x303b, 3,
        "SEP", "Sep"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.file-panel.oct", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x303f, 3,
        "OCT", "Oct"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.file-panel.nov", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x3043, 3,
        "NOV", "Nov"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.file-panel.dec", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x3047, 3,
        "DEC", "Dec"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.file-panel.invalid-file", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x2b41, 12,
        "invalid file", "Invalid file"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.file-panel.save-failed", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x2b1c, 13,
        "SAVE FAILED..", "Save failed."},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.file-panel.load-failed", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x2b31, 13,
        "LOAD FAILED..", "Load failed."},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.file-panel.not-found", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x2b55, 13,
        "  not found  ", "Not found"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.file-panel.may", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x302b, 3,
        "MAY", "May"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.file-panel.access", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x159b, 12,
        "FILE  ACCESS", "FILE ACCESS"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.file-panel.on", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x2ae0, 3,
        "ON ", "ON"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.file-panel.off", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x2aeb, 3,
        "OFF", "OFF"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.file-panel.directory", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x15b2, 9,
        "directory", "Directory"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.file-panel.sound", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x1617, 8,
        "SOUND IS", "Sound is"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.file-panel.new-game", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x1624, 8,
        "NEW GAME", "New game"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.file-panel.quit-game", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x1630, 9,
        "QUIT GAME", "Quit game"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.base-slot.vacant", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xb74, 6,
        "Vacant", "Vacant"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research-project.probe", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x5cf, 6,
        "Probe ", "Probe"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research-project.grazer", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x5d6, 7,
        "Grazer ", "Grazer"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research-project.waverider", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x5e7, 10,
        "Waverider ", "Waverider"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research-project.fighter", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x5de, 8,
        "Fighter ", "Fighter"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research-project.carrack", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x5f2, 8,
        "Carrack ", "Carrack"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research-project.sios", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x5fb, 9,
        "S.I.O.S. ", "S.I.O.S."},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research.tonnes", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x5b4, 6,
        "Tonnes", "Tonnes"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research.requirements", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x1645, 12,
        "Requirements", "Requirements"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research-panel.requirements", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x104c, 12,
        "Requirements", "Requirements"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research-panel.complete", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x1589, 10,
        "Complete !", "Complete!"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research-panel.stock", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x155b, 5,
        "Stock", "Stock"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research-panel.transfer", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x156d, 8,
        "Transfer", "Transfer"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research-panel.running", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x134a, 8,
        "Running.", "Running"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research-panel.idle", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x14be, 5,
        "Idle.", "Idle"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research-panel.suspended", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x1360, 12,
        "Suspended ! ", "Suspended"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research-panel.material", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x139b, 16,
        "  Material      ", "Material"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research-panel.shortage", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x13ae, 16,
        "  Shortage      ", "Shortage"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research.power", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x1656, 6,
        "Power:", "Power:"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research.lifeform", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x166d, 9,
        "Lifeform:", "Lifeform:"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research.atmosphere-mostly", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x167b, 20,
        "Atmosphere is mostly", "Atmosphere is mostly"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research.vacuous", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x1690, 7,
        "vacuous", "vacuous"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research.mutation-so", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x169c, 11,
        "so mutation", "so mutation"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research.mutation-impossible", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x16a8, 16,
        "is not possible.", "is not possible."},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research.mutation-inevitable", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x16b9, 19,
        "will be inevitable.", "will be inevitable."},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research.resource-analysis", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x16cf, 18,
        "RESOURCE ANALYSIS:", "Resource analysis:"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research.deposits", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x16e4, 11,
        "Deposits of", "Deposits of"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research.unknown-quantities", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x16f5, 21,
        "in unknown quantities", "in unknown quantities"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research.colony-established", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x177d, 19,
        "COLONY ESTABLISHED.", "Colony established."},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research.production", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xa93, 10,
        "Production", "Production"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research.life-human", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x81e, 5,
        "Human", "Human"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research.life-hydrogoid", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x825, 9,
        "Hydrogoid", "Hydrogoid"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research.life-martian", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x830, 7,
        "Martian", "Martian"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research.life-nitroid", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x839, 7,
        "Nitroid", "Nitroid"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research.life-methanoid", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x842, 9,
        "Methanoid", "Methanoid"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research.life-sulphuroid", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x84d, 10,
        "Sulphuroid", "Sulphuroid"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.resources.on", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xc6f, 2,
        "ON", "ON"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.resources.off", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xc79, 3,
        "OFF", "OFF"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.resources.hydrogen", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xeef, 8,
        "Hydrogen", "Hydrogen"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.resources.oxygen", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xef8, 6,
        "Oxygen", "Oxygen"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.resources.water", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xeff, 5,
        "Water", "Water"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.resources.nitrogen", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xf05, 8,
        "Nitrogen", "Nitrogen"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.resources.methane", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xf0e, 7,
        "Methane", "Methane"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.resources.sulphur", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xf16, 7,
        "Sulphur", "Sulphur"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.resources.titanium", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xf1e, 8,
        "Titanium", "Titanium"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.resources.aluminium", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xf27, 9,
        "Aluminium", "Aluminium"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.resources.copper", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xf31, 6,
        "Copper", "Copper"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.resources.silica", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xf38, 6,
        "Silica", "Silica"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.resources.silver", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xf44, 6,
        "Silver", "Silver"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.resources.chromium", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xf4b, 8,
        "Chromium", "Chromium"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.resources.platinum", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xf54, 8,
        "Platinum", "Platinum"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.resources.uranium", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xf5d, 7,
        "Uranium", "Uranium"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.planet.failsafe", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xf75, 9,
        "FAIL SAFE", "Fail safe"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.planet.lockout", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xf81, 9,
        "LOCK  OUT", "Lock out"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.planet.material-iron", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xf3f, 4,
        "Iron", "Iron"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.planet.life-human-70", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x817, 6,
        "Human ", "Human"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.planet.nodules", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xd55, 11,
        "Nodules   :", "Nodules:"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.planet.atmosphere", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xd63, 11,
        "Atmosphere:", "Atmosphere:"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.planet.life-type", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xd71, 11,
        "Life Type :", "Life type:"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.planet.capacity", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xd7f, 11,
        "Capacity  :", "Capacity:"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.planet.population", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xd8d, 11,
        "Population:", "Population:"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.sound.welcome", "MILL.COM", "4edc491db60d18ba74cda380c7ce99705b262801298829b63b09932f23f8667e", 775, 21, "Welcome To MILLENIUM.",
        "Welcome to Millennium."},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.sound.choose", "MILL.COM", "4edc491db60d18ba74cda380c7ce99705b262801298829b63b09932f23f8667e", 799, 31, "Please Select Sound Effect Type",
        "Please select a sound system"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.sound.instruction", "MILL.COM", "4edc491db60d18ba74cda380c7ce99705b262801298829b63b09932f23f8667e", 832, 33, "By Typing The Appropriate Number.",
        "Type the corresponding number."},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.sound.ibm", "MILL.COM", "4edc491db60d18ba74cda380c7ce99705b262801298829b63b09932f23f8667e", 868, 15, "0 = IBM Speaker", "0 = IBM PC speaker"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.sound.blaster", "MILL.COM", "4edc491db60d18ba74cda380c7ce99705b262801298829b63b09932f23f8667e", 885, 17, "1 = Sound Blaster", "1 = Sound Blaster"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.sound.covox", "MILL.COM", "4edc491db60d18ba74cda380c7ce99705b262801298829b63b09932f23f8667e", 904, 22, "2 = Covox Sound Master",
        "2 = Covox Sound Master"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.sound.wait", "MILL.COM", "4edc491db60d18ba74cda380c7ce99705b262801298829b63b09932f23f8667e", 933, 25, "Thank You. Please Wait...",
        "Thank you. Please wait…"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.sound.ibm-name", "MILL.COM", "4edc491db60d18ba74cda380c7ce99705b262801298829b63b09932f23f8667e", 1322, 8, "sibm.drv", "IBM PC speaker"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.sound.blaster-name", "MILL.COM", "4edc491db60d18ba74cda380c7ce99705b262801298829b63b09932f23f8667e", 1349, 8, "ssbl.drv", "Sound Blaster"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.sound.covox-name", "MILL.COM", "4edc491db60d18ba74cda380c7ce99705b262801298829b63b09932f23f8667e", 1358, 8, "scvx.drv", "Covox Sound Master"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.f4.analysis", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 5727, 9,
        "ANALYSIS:", "Analysis:"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.f4.terra-incognita", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 5964, 16,
        "TERRA INCOGNITA-", "Terra incognita"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.f4.probe-required", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 5981, 15,
        "PROBE REQUIRED.", "Probe required."},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.f4.collating-data", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 5997, 15,
        "COLLATING DATA.", "Collating data."},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.f5.bulletin-board", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 7600, 15,
        "BULLETIN BOARD.", "Bulletin board."},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.f5.research-complete", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 7183, 18,
        "-research complete", "Research complete"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research-panel.insufficient", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x148d, 16,
        "  INSUFFICIENT  ", "Insufficient"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research-panel.staff", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x14a0, 16,
        "    STAFF ! !   ", "Staff!"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research-panel.project", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xe6d, 9,
        "PROJECT :", "Project"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research-panel.progress", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xe79, 13,
        "Progress:   %", "Progress"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.research-panel.demand", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xe89, 16,
        "Demand  :     Kw", "Demand"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.f5.production-complete", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 7202, 20,
        "-production complete", "Production complete"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.f5.colony-established", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x1c4f, 19,
        "Colony Established.", "Colony established."},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.f5.orbit-achieved", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 7323, 14,
        "orbit achieved", "Orbit achieved"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.f5.left-continue", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 10996, 32,
        "press left button to continue...", "Press left button to continue…"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.f5.special-bulletin", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 7625, 17,
        "SPECIAL BULLETIN.", "Special bulletin."},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.f5.colony-commander-reports", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 7645, 24,
        "Colony Commander reports", "Colony Commander reports"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.f5.space-continue", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 7562, 30,
        "press space bar to continue...", "Press space bar to continue…"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.energy.kilowatts", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x5be, 2,
        "Kw", "kW"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.energy.batteries", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x6c3, 9,
        "Batteries", "Batteries"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.energy.power-source", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xda0, 13,
        "POWER SOURCE:", "Power source:"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.energy.output", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xdb0, 7,
        "OUTPUT:", "Output:"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.energy.demand", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xdba, 7,
        "DEMAND:", "Demand:"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.energy.stores", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xdce, 6,
        "STORES", "Stores"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.energy.mark-01", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xddc, 6,
        " MkI  ", "MkI"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.energy.mark-02", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xde5, 6,
        " Mk2  ", "Mk2"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.energy.mark-03", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xdee, 6,
        " Mk3  ", "Mk3"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.energy.mark-04", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xdf7, 6,
        " Mk4  ", "Mk4"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.energy.mark-05", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xe00, 6,
        " Mk5  ", "Mk5"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.energy.mark-06", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xe09, 6,
        " Mk6  ", "Mk6"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.energy.mark-07", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xe12, 6,
        " Mk7  ", "Mk7"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.energy.mark-08", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xe1b, 6,
        " Mk8  ", "Mk8"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.energy.mark-09", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xe24, 6,
        " Mk9  ", "Mk9"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.energy.mark-10", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0xe2d, 6,
        " MkI0 ", "MkI0"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.analysis.none", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x0c1c, 4,
        "None", "None"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.analysis.progress", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 0x0e55, 13,
        "Progress:   %", "Progress:   %"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.00-inner-system", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 978, 12,
        "Inner System", "Inner System"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.01-sun", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 991, 3,
        "Sun", "Sun"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.02-mercury", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 995, 8,
        "Mercury ", "Mercury"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.03-venus", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1004, 6,
        "Venus ", "Venus"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.04-earth", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1011, 6,
        "Earth ", "Earth"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.05-mars", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1018, 5,
        "Mars ", "Mars"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.06-jupiter", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1024, 8,
        "Jupiter ", "Jupiter"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.07-saturn", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1033, 7,
        "Saturn ", "Saturn"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.08-uranus", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1041, 7,
        "Uranus ", "Uranus"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.09-neptune", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1049, 8,
        "Neptune ", "Neptune"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.10-pluto", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1058, 6,
        "Pluto ", "Pluto"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.11-moon", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1065, 5,
        "Moon ", "Moon"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.12-phobos", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1071, 7,
        "Phobos ", "Phobos"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.13-deimos", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1079, 7,
        "Deimos ", "Deimos"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.14-amalthea", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1087, 9,
        "Amalthea ", "Amalthea"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.15-io", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1097, 3,
        "Io ", "Io"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.16-europa", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1101, 7,
        "Europa ", "Europa"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.17-ganymede", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1109, 9,
        "Ganymede ", "Ganymede"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.18-callisto", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1119, 9,
        "Callisto ", "Callisto"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.19-leda", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1129, 5,
        "Leda ", "Leda"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.20-himalia", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1135, 8,
        "Himalia ", "Himalia"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.21-elara", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1144, 6,
        "Elara ", "Elara"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.22-pasiphae", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1151, 9,
        "Pasiphae ", "Pasiphae"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.23-mimas", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1161, 6,
        "Mimas ", "Mimas"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.24-enceladus", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1168, 9,
        "Enceladus", "Enceladus"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.25-tethys", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1178, 7,
        "Tethys ", "Tethys"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.26-dione", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1186, 6,
        "Dione ", "Dione"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.27-rhea", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1193, 5,
        "Rhea ", "Rhea"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.28-titan", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1199, 6,
        "Titan ", "Titan"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.29-hyperion", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1206, 9,
        "Hyperion ", "Hyperion"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.30-iapetus", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1216, 8,
        "Iapetus ", "Iapetus"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.31-phoebe", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1225, 7,
        "Phoebe ", "Phoebe"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.32-miranda", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1233, 8,
        "Miranda ", "Miranda"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.33-ariel", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1242, 6,
        "Ariel ", "Ariel"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.34-umbriel", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1249, 8,
        "Umbriel ", "Umbriel"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.35-titania", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1258, 8,
        "Titania ", "Titania"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.36-oberon", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1267, 7,
        "Oberon ", "Oberon"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.37-triton", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1275, 7,
        "Triton ", "Triton"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.38-nereid", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1283, 7,
        "Nereid ", "Nereid"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.39-charon", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1291, 7,
        "Charon ", "Charon"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.40-asteroids", "2200AD4.BIN", "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d", 1299, 10,
        "Asteroids ", "Asteroids"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.00-inner-system", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 987, 14,
        "Sistema inter.", "Inner System", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.01-sun", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1002, 3,
        "Sol", "Sun", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.02-mercury", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1006, 9,
        "Mercurio ", "Mercury", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.03-venus", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1016, 6,
        "Venus ", "Venus", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.04-earth", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1023, 7,
        "Tierra ", "Earth", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.05-mars", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1031, 6,
        "Marte ", "Mars", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.06-jupiter", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1038, 8,
        "Jupiter ", "Jupiter", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.07-saturn", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1047, 8,
        "Saturno ", "Saturn", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.08-uranus", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1056, 6,
        "Urano ", "Uranus", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.09-neptune", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1063, 8,
        "Neptuno ", "Neptune", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.10-pluto", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1072, 7,
        "Pluton ", "Pluto", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.11-moon", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1080, 5,
        "Luna ", "Moon", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.12-phobos", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1086, 6,
        "Fobos ", "Phobos", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.13-deimos", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1093, 7,
        "Deimos ", "Deimos", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.14-amalthea", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1101, 8,
        "Amaltea ", "Amalthea", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.15-io", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1110, 3,
        "Io ", "Io", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.16-europa", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1114, 7,
        "Europa ", "Europa", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.17-ganymede", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1122, 10,
        "Ganimedes ", "Ganymede", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.18-callisto", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1133, 8,
        "Calisto ", "Callisto", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.19-leda", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1142, 5,
        "Leda ", "Leda", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.20-himalia", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1148, 8,
        "Himalia ", "Himalia", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.21-elara", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1157, 6,
        "Elara ", "Elara", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.22-pasiphae", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1164, 9,
        "Parsifae ", "Pasiphae", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.23-mimas", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1174, 6,
        "Mimas ", "Mimas", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.24-enceladus", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1181, 7,
        "Enclado", "Enceladus", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.25-tethys", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1189, 6,
        "Tetis ", "Tethys", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.26-dione", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1196, 6,
        "Dione ", "Dione", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.27-rhea", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1203, 4,
        "Rea ", "Rhea", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.28-titan", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1208, 6,
        "Titan ", "Titan", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.29-hyperion", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1215, 9,
        "Hiperion ", "Hyperion", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.30-iapetus", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1225, 7,
        "Japeto ", "Iapetus", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.31-phoebe", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1233, 5,
        "Febe ", "Phoebe", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.32-miranda", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1239, 8,
        "Miranda ", "Miranda", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.33-ariel", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1248, 6,
        "Ariel ", "Ariel", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.34-umbriel", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1255, 8,
        "Umbriel ", "Umbriel", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.35-titania", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1264, 8,
        "Titania ", "Titania", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.36-oberon", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1273, 7,
        "Oberon ", "Oberon", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.37-triton", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1281, 7,
        "Triton ", "Triton", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.38-nereid", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1289, 8,
        "Nereida ", "Nereid", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.39-charon", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1298, 7,
        "Charon ", "Charon", "es"},
    GameTextDefinition{Game::millennium, Platform::dos,
        "millennium.dos.celestial.40-asteroids", "2200AD4.BIN", "8865ba3c9e6ed535c7f9a97a725629d850bc1a765666d40db6a1b81e3e181e31", 1306, 11,
        "Asteroides ", "Asteroids", "es"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.prompt.hardware-failure", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 494705, 25,
        "General Hardware Failure.", "General hardware failure."},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.prompt.insert-deuteros", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 494739, 22,
        "Please Insert Deuteros", "Please insert Deuteros"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.prompt.data-disk-drive", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 494762, 24,
        "DATA Disk Into Drive DFO", "DATA disk into drive DFO"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.prompt.press-any-key", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 494797, 25,
        "Press Any Key When Ready.", "Press any key when ready."},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.prompt.yes", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 494823, 11,
        "Yes, Please", "Yes, please"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.prompt.no", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 494835, 10,
        "No, Thanks", "No, thanks"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.action.orbital-english", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 493138, 7,
        "Orbital", "Orbital", "en"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.action.city-english", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 493146, 4,
        "City", "City", "en"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.action.colony-english", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 493151, 6,
        "Colony", "Colony", "en"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.action.orbital-french", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x146c0, 8,
        "Orbitale", "Orbital", "fr"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.action.city-french", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x146c9, 5,
        "Ville", "City", "fr"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.action.colony-french", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x146cf, 7,
        "Colonie", "Colony", "fr"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.action.space", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 94100, 8,
        "Weltraum", "Space", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.action.city", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 94109, 4,
        "City", "City", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.action.colony", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 94114, 7,
        "Kolonie", "Colony", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.title.earth", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 98776, 4,
        "ERDE", "Earth", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.title.earth-french", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x15958, 4,
        "TERRE", "Earth", "fr"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.title.moon", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 98780, 3,
        "MOND", "Moon", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.title.the-sun", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 99508, 5,
        "THE SUN", "THE SUN"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.language.english", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 496812, 7,
        "english", "English"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.language.french", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 496823, 8,
        "francais", "French"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.language.german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 496835, 7,
        "deutsch", "German"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.title.numeric-separator", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 515120, 1,
        ".", "."},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.title.credit-french", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 79735, 28,
        "@1991 i.r.bird. v1(francais)", "@1991 i.r.bird. v1(French)", "fr"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.title.credit-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 90097, 27,
        "@1991 i.r.bird v1 (deutsch)", "@1991 i.r.bird v1 (German)", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.title.earth-city", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 90080, 9,
        "Erde City", "Earth City", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.title.earth-city-french", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x13764, 11,
        "Terre-Ville", "Earth City", "fr"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.title.news-bulletins-english", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 489714, 14,
        "News Bulletins", "News Bulletins"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.title.news-bulletins", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 90403, 20,
        "Nachrichtenbulletins", "News Bulletins", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.news.report-french", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 87090, 12,
        "RAPPORT INFO", "Report", "fr"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.news.report-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 97644, 7,
        "MELDUNG", "Report", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.news.report-english", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 496424, 12,
        "NEWS REPORTS", "Report"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.item-analysis", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 490895, 13,
        "ITEM ANALYSIS", "Item Analysis"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.orbital-factory-section", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x77b5b, 23,
        "Orbital Factory Section", "Orbital Factory Section"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.hydrogen-methanol-fuel", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x77b44, 22,
        "Hydrogen Methanol Fuel", "Hydrogen Methanol Fuel"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.unqualified-leader", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x77f8a, 14,
        "Team Leader Is", "Team leader is"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.unqualified-status", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x77f9b, 13,
        "Not Qualified", "Not qualified"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.unqualified-item", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x77fab, 14,
        "For This Item.", "for this item."},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.status-unassigned-name", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x9bcbc, 3,
        "None", "None"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.status-jackson", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x9bcc5, 7,
        "Jackson ", "Jackson"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.status-straker", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x9bccc, 7,
        "Straker ", "Straker"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.status-technician", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x77e5e, 10,
        "Technician", "Technician"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.status-technician-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x16732, 9,
        "Techniker", "Technician", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.status-doctor", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x77e69, 10,
        "Doctor    ", "Doctor"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.status-professor", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x77e74, 10,
        "Professor ", "Professor"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.cost.iron", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x779dd, 4,
        "Iron", "Iron"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.cost.iron-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x1620f, 5,
        "Eisen", "Iron", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.cost.titanium", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x779e2, 8,
        "Titanium", "Titanium"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.cost.titanium-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x16215, 5,
        "Titan", "Titanium", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.cost.aluminium", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x779eb, 9,
        "Aluminium", "Aluminium"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.cost.aluminium-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x1621b, 9,
        "Aluminium", "Aluminium", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.cost.carbon", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x779f5, 6,
        "Carbon", "Carbon"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.cost.carbon-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x16225, 9,
        "Kohlenstf", "Carbon", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.cost.copper", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x779fc, 6,
        "Copper", "Copper"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.cost.copper-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x1622f, 6,
        "Kupfer", "Copper", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.item-analysis-french", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x13db2, 15,
        "ANALYSE ARTICLE", "Item Analysis", "fr"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.hydrogen-methanol-fuel-french", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x13b2e, 13,
        "Carburant MeH", "Hydrogen Methanol Fuel", "fr"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.orbital-factory-section-french", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x13b3c, 22,
        "Section Usine Orbitale", "Orbital Factory Section", "fr"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.item-analysis-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x16638, 19,
        "GEGENSTANDS-ANALYSE", "Item Analysis", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.hydrogen-methanol-fuel-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x163a2, 29,
        "Wasserstoff-Methan-Treibstoff", "Hydrogen Methanol Fuel", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.orbital-factory-section-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x163c0, 24,
        "Abschnitt Weltraumfabrik", "Orbital Factory Section", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.title.production-english", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 489554, 10,
        "Production", "Production"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.title.production-french", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 79845, 10,
        "Production", "Production", "fr"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.title.production-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 90194, 10,
        "Produktion", "Production", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.shuttle-view.craft", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x7746c, 13,
        "Shuttle Craft", "Shuttle Craft"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.shuttle-view.ground", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x7846b, 14,
        "In Ground Bay ", "In Ground Bay"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.shuttle-view.ground-french", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x144e3, 14,
        "En Soute Sol  ", "In Ground Bay", "fr"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.shuttle-view.ground-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x16db1, 14,
        "In Bodenhangar", "In Ground Bay", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.shuttle-view.earth", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x799da, 4,
        "EARTH", "Earth"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.shuttle-view.fuel", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x78381, 5,
        "Fuel:", "Fuel:"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.shuttle-view.fuel-french", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x143eb, 5,
        "Carb.", "Fuel:", "fr"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.shuttle-view.fuel-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x16cbc, 9,
        "Treibstf:", "Fuel:", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.shuttle-view.crew", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x78398, 6,
        "Crew: ", "Crew:"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.shuttle-view.crew-french", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x14403, 10,
        "Equipage: ", "Crew:", "fr"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.shuttle-view.crew-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x16cd6, 6,
        "Crew: ", "Crew:", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.shuttle-view.not-installed", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x78441, 13,
        "Not Installed", "Not Installed"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.shuttle-view.not-installed-french", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x144bc, 12,
        "Non install}", "Not Installed", "fr"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.shuttle-view.not-installed-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x16d86, 14,
        "Nicht installt", "Not Installed", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.shuttle-view.cargo", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x783ca, 6,
        "Cargo:", "Cargo:"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.shuttle-view.cargo-french", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x1443f, 6,
        "Cargo:", "Cargo:", "fr"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.shuttle-view.cargo-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x16d03, 7,
        "Fracht:", "Cargo:", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.shuttle-view.free", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x77b0c, 4,
        "free", "free"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.shuttle-view.free-french", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x13acf, 5,
        "libre", "free", "fr"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.shuttle-view.free-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x1634a, 4,
        "frei", "free", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.shuttle-view.eta", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x78779, 4,
        "ETA:", "ETA:"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.shuttle-view.eta-french", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x14803, 4,
        "HEA:", "ETA:", "fr"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.shuttle-view.eta-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x170d2, 4,
        "GAZ:", "ETA:", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.earth-shuttle.resource-label", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x78a39, 3,
        "MeH", "MeH"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.earth-shuttle.resource-label-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x173c4, 3,
        "MeH", "MeH", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.earth-shuttle.resource-label-french", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x14aed, 3,
        "MeH", "MeH", "fr"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.new-shuttle", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x78666, 11,
        "New Shuttle", "New Shuttle"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.new-shuttle-french", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x146d7, 16,
        "Nouvelle Navette", "New Shuttle", "fr"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.new-shuttle-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x16faa, 12,
        "Neues Schiff", "New Shuttle", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.production.status-empty", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x7878a, 5,
        "Empty", "Empty"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.production.status-apprentice", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x77aeb, 10,
        "Apprentice", "Apprentice"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.production.status-apprentice-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x1632c, 8,
        "Lehrling", "Apprentice", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.production.status-unknown", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x78790, 7,
        "Unknown", "Unknown"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.production.status-empty-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x170e3, 4,
        "Leer", "Empty", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.production.status-empty-french", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x14817, 4,
        "Vide", "Empty", "fr"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.production.bay-artisan", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x77f24, 8,
        "Artisan ", "Artisan"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.production.bay-vacant", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x77f31, 8,
        " Vacant ", "Vacant"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.production.bay-vacant-french", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x13f79, 8,
        "  VIDE  ", "Vacant", "fr"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.production.assign-to-production", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x780d4, 20,
        "Assign To Production", "Assign to Production"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.production.bay-artisan-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x167fc, 12,
        "Facharbeiter", "Artisan", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.production.bay-vacant-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x1680d, 8,
        "  Frei  ", "Vacant", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.production.assign-to-production-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x169c9, 23,
        "Der Produktion zuweisen", "Assign to Production", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.production.send-team-to-bay", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x780c3, 16,
        "Send Team To Bay", "Send Team To Bay"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.production.send-team-to-bay-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x169b0, 24,
        "Team zum Hangar schicken", "Send Team To Bay", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.production.status-none", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x77ab0, 8,
        "None    ", "None"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.production.status-none-french", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x13a76, 5,
        "N}ant", "None", "fr"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.production.status-none-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x162f1, 5,
        "Keine", "None", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.training.return-to-pool", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 489867, 14,
        "Return To Pool", "Return To Pool"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.training.recruit", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 489882, 7,
        "Recruit", "Recruit"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.training.return-to-pool-french", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 80201, 14,
        "Retour au Pool", "Return To Pool", "fr"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.training.recruit-french", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 80216, 8,
        "Recruter", "Recruit", "fr"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.training.return-to-pool-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 90561, 15,
        "Zurück zum Pool", "Return To Pool", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.training.recruit-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 90577, 6,
        "Rekrut", "Recruit", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.title.training-english", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 489527, 8,
        "Training", "Training"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.title.training-french", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 79815, 9,
        "Formation", "Training", "fr"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.title.training-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 90164, 8,
        "Schulung", "Training", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.title.research-english", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 489545, 8,
        "Research", "Research"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.title.research-french", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 79835, 9,
        "Recherche", "Research", "fr"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.title.research-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 90184, 9,
        "Forschung", "Research", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.marker.team-english", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 491455, 13,
        "Team Working.", "Team working."},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.marker.project-english", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 491473, 10,
        "Project is", "Project is"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.marker.team-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 92337, 14,
        "Team arbeitet.", "Team working.", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.marker.project-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 92356, 11,
        "Projekt ist", "Project is", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.marker.percent-english", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 491488, 10,
        "% Complete", "% complete"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.marker.percent-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 92372, 16,
        "% fertiggestellt", "% complete", "de"},
    GameTextDefinition{Game::deuteros, Platform::atari_st,
        "deuteros.atari.start.credit-en", "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st", "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee", 0xaa3e, 16,
        "@ 1991 i.r.bird ", "© 1991 I. R. Bird", "en"},
    GameTextDefinition{Game::deuteros, Platform::atari_st,
        "deuteros.atari.start.credit-language-en", "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st", "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee", 0xaa4e, 7,
        "ENGLISH", "English", "en"},
    GameTextDefinition{Game::deuteros, Platform::atari_st,
        "deuteros.atari.start.credit-fr", "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st", "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee", 0x21f77, 19,
        "@1991 i.r.bird. v1(", "© 1991 I. R. Bird", "fr"},
    GameTextDefinition{Game::deuteros, Platform::atari_st,
        "deuteros.atari.start.credit-language-fr", "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st", "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee", 0x21f8a, 8,
        "francais", "French", "fr"},
    GameTextDefinition{Game::deuteros, Platform::atari_st,
        "deuteros.atari.start.credit-de", "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st", "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee", 0x26bf1, 19,
        "@1991 i.r.bird v1 (", "© 1991 I. R. Bird", "de"},
    GameTextDefinition{Game::deuteros, Platform::atari_st,
        "deuteros.atari.start.credit-language-de", "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st", "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee", 0x26c04, 7,
        "deutsch", "German", "de"},
    GameTextDefinition{Game::deuteros, Platform::atari_st,
        "deuteros.atari.production.none-en", "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st", "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee", 0xacf5, 4,
        "None", "None", "en"},
    GameTextDefinition{Game::deuteros, Platform::atari_st,
        "deuteros.atari.production.none-fr", "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st", "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee", 0x22271, 5,
        "Néant", "None", "fr"},
    GameTextDefinition{Game::deuteros, Platform::atari_st,
        "deuteros.atari.production.none-de", "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st", "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee", 0x26eeb, 5,
        "Keine", "None", "de"},
    GameTextDefinition{Game::deuteros, Platform::atari_st,
        "deuteros.atari.status.city-en", "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st", "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee", 0xaa32, 4,
        "City", "City", "en"},
    GameTextDefinition{Game::deuteros, Platform::atari_st,
        "deuteros.atari.status.city-fr", "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st", "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee", 0x21f6a, 5,
        "Ville", "City", "fr"},
    GameTextDefinition{Game::deuteros, Platform::atari_st,
        "deuteros.atari.status.city-de", "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st", "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee", 0x26be5, 4,
        "City", "City", "de"},
    GameTextDefinition{Game::deuteros, Platform::atari_st,
        "deuteros.atari.status.earth-en", "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st", "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee", 0xaa2c, 5,
        "Earth", "Earth", "en"},
    GameTextDefinition{Game::deuteros, Platform::atari_st,
        "deuteros.atari.status.earth-fr", "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st", "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee", 0x21f64, 5,
        "Terre", "Earth", "fr"},
    GameTextDefinition{Game::deuteros, Platform::atari_st,
        "deuteros.atari.status.earth-de", "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st", "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee", 0x26be0, 4,
        "Erde", "Earth", "de"},
    GameTextDefinition{Game::deuteros, Platform::atari_st,
        "deuteros.atari.sidebar.advance-time-en", "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st", "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee", 0xaaf3, 12,
        "Advance Time", "Advance Time", "en"},
    GameTextDefinition{Game::deuteros, Platform::atari_st,
        "deuteros.atari.sidebar.advance-time-fr", "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st", "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee", 0x22056, 12,
        "Avance Temps", "Advance Time", "fr"},
    GameTextDefinition{Game::deuteros, Platform::atari_st,
        "deuteros.atari.sidebar.advance-time-de", "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st", "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee", 0x26cd0, 17,
        "Zeitbeschleuniger", "Advance Time", "de"},
    GameTextDefinition{Game::deuteros, Platform::atari_st,
        "deuteros.atari.prompt.please-wait", "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st", "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee", 0x2db45, 11,
        "please wait", "please wait"},
    GameTextDefinition{Game::deuteros, Platform::atari_st,
        "deuteros.atari.start.language.english", "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st", "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee", 0xeaf0, 7,
        "english", "English", "en"},
    GameTextDefinition{Game::deuteros, Platform::atari_st,
        "deuteros.atari.start.language.french", "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st", "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee", 0xeafb, 8,
        "francais", "French", "fr"},
    GameTextDefinition{Game::deuteros, Platform::atari_st,
        "deuteros.atari.start.language.german", "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st", "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee", 0xeb07, 7,
        "deutsch", "German", "de"},
    GameTextDefinition{Game::deuteros, Platform::atari_st,
        "deuteros.atari.prompt.insert-deuteros", "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st", "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee", 0xd0d8, 22,
        "Please Insert Deuteros", "Please insert Deuteros"},
    GameTextDefinition{Game::deuteros, Platform::atari_st,
        "deuteros.atari.prompt.data-disk-drive", "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st", "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee", 0xd0ef, 23,
        "DATA Disk Into Drive A:", "DATA disk into drive A:"},
    GameTextDefinition{Game::deuteros, Platform::atari_st,
        "deuteros.atari.prompt.press-any-key", "Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].st", "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee", 0xd111, 25,
        "Press Any Key When Ready.", "Press any key when ready."},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.completed-hydrogen-methanol-fuel", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x787b2, 8,
        "MeH Fuel", "Hydrogen Methanol Fuel"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.completed-orbital-factory-section", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x787bb, 8,
        "OF Frame", "Orbital Factory Section"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.completed-hydrogen-methanol-fuel-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x17110, 12,
        "MeH-Treibstf", "Hydrogen Methanol Fuel", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.completed-orbital-factory-section-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x1711d, 10,
        "Element WF", "Orbital Factory Section", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.chart.hydrogen", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x77a03, 8,
        "Hydrogen", "Hydrogen"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.chart.methane", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x77a16, 7,
        "Methane", "Methane"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.chart.hydrogen-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x16236, 9,
        "Wasserstf", "Hydrogen", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.chart.methane-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x1624a, 6,
        "Methan", "Methane", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.chart.any-factory", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x77e39, 14,
        "by any factory", "by any factory"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.chart.any-factory-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x166fc, 16,
        "von jeder Fabrik", "by any factory", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.shuttle-chassis", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x77b2f, 6,
        "Shuttle Chassis", "Shuttle Chassis"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.shuttle-drive-unit", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x77b36, 13,
        "Shuttle Drive Unit", "Shuttle Drive Unit"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.shuttle-chassis-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x16378, 15,
        "Schiffs-Chassis", "Shuttle Chassis", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.shuttle-drive-unit-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x16388, 25,
        "Schiffs-Triebwerkseinheit", "Shuttle Drive Unit", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.completed-shuttle-chassis", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x787a0, 9,
        "S Chassis", "Shuttle Chassis"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.completed-shuttle-drive-unit", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x787aa, 7,
        "S Drive", "Shuttle Drive Unit"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.completed-shuttle-chassis-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x170fa, 9,
        "Chassis S", "Shuttle Chassis", "de"},
    GameTextDefinition{Game::deuteros, Platform::amiga,
        "deuteros.amiga.research.completed-shuttle-drive-unit-german", "Deuteros - The Next Millennium (1991)(Activision)(M3)(Disk 1 of 2).adf", "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38", 0x17104, 11,
        "Triebwerk S", "Shuttle Drive Unit", "de"},
};

LocalizedGameText localize_definition(const GameTextDefinition& definition,
    const std::string_view selected_language, const Translator& translator) {
    const auto language = canonical_launcher_language(selected_language);
    if (language == "en") {
        return {std::string(definition.id), std::string(definition.original_text),
            std::string(definition.canonical_english), language,
            std::string(definition.source_sha256), definition.source_offset,
            definition.source_size, std::string(definition.source_language), true, false};
    }
    if (!translator.has_translation(definition.canonical_english)) {
        throw std::runtime_error("Selected catalog lacks recovered game text: "
            + std::string(definition.id));
    }
    return {std::string(definition.id), std::string(definition.original_text),
        std::string(translator.translate(definition.canonical_english)), language,
        std::string(definition.source_sha256), definition.source_offset,
        definition.source_size, std::string(definition.source_language), true, true};
}

bool game_text_range_matches(const GameTextDefinition& definition,
    const std::span<const std::uint8_t> source_bytes) {
    if (definition.id == "deuteros.atari.production.none-fr") {
        // The Atari font encodes the accented letter as glyph $7d.
        constexpr std::array<std::uint8_t,5> encoded{'N',0x7d,'a','n','t'};
        if (definition.source_offset!=0x22271 || definition.source_size!=encoded.size()
            || definition.original_text!="Néant" || source_bytes.size()<0x22271+encoded.size())
            return false;
        const auto source=source_bytes.subspan(0x22271,encoded.size());
        return std::equal(source.begin(),source.end(),encoded.begin());
    }
    if (definition.id == "deuteros.amiga.shuttle-view.earth") {
        constexpr std::size_t offset = 0x799da, lower = 0x7aede, upper = 0x7aeee;
        if (definition.source_offset != offset || definition.source_size != 4
            || source_bytes.size() < upper + 16
            || to_hex(sha256(source_bytes.subspan(offset, 4))) !=
                "bd4971c53e6d56e2f85e7147bb6d02360c0b018d6862a6e46c2c787ba273c0d5"
            || to_hex(sha256(source_bytes.subspan(lower, 16))) !=
                "0c83d6d907159b6becdacff3091408f725e8c78da5b53672cb34a7edfb2ab35a"
            || to_hex(sha256(source_bytes.subspan(upper, 16))) !=
                "8f393244625f11de8cb4a7d9c6da6fd905b8a72bc5322f5162c4618fae94ff82")
            return false;
        auto table = lower;
        std::string decoded;
        for (std::size_t i = 0; i < 8; ++i) {
            const auto byte = source_bytes[offset + i / 2];
            const auto nibble = (i & 1U) ? byte & 15U : byte >> 4U;
            if (!nibble) return decoded == definition.original_text;
            if (nibble == 1) { table = table == lower ? upper : lower; continue; }
            const auto value = source_bytes[table + nibble];
            if (value < 0x20 || value > 0x7e) return false;
            decoded.push_back(value == 0x20 ? ' ' : static_cast<char>(value - 0x20));
        }
        return false;
    }
    if (definition.id == "deuteros.amiga.research.shuttle-chassis"
        || definition.id == "deuteros.amiga.research.shuttle-drive-unit") {
        // These two original names use the title's text substitution table.
        const bool chassis = definition.id == "deuteros.amiga.research.shuttle-chassis";
        const std::size_t offset = chassis ? 0x77b2f : 0x77b36;
        const std::size_t size = chassis ? 6 : 13;
        if (definition.source_offset != offset || definition.source_size != size
            || definition.original_text != (chassis ? "Shuttle Chassis" : "Shuttle Drive Unit")
            || source_bytes.size() <= 0x77d70 || source_bytes[offset + size] != 0
            || to_hex(sha256(source_bytes.subspan(offset, size))) != (chassis
                ? "91a4eeb59b0803bad480e23e06cdd4758146ccd0606cb402028220cafca0630c"
                : "657f83cdb8b7bfe0d694acef8c93e91abaa6982ace6ccb5defec327f24b4fee9")
            || to_hex(sha256(source_bytes.subspan(0x77888, 8))) !=
                "fccc3b5519512d0a9e649a5ef84f60d84779bb3a85064b27e62c6b6fbccd1d6a"
            || (chassis && to_hex(sha256(source_bytes.subspan(0x77d69, 7))) !=
                "687de21a9cc51a238747f752364cad4344072d37ae45a6ea3683b838828dff20")) return false;
        return true;
    }
    if (definition.id == "deuteros.amiga.research.status-jackson"
        || definition.id == "deuteros.amiga.research.status-straker") {
        const bool straker = definition.id == "deuteros.amiga.research.status-straker";
        const std::size_t offset = straker ? 0x9bccc : 0x9bcc5;
        constexpr std::size_t lower = 0x7aede, upper = 0x7aeee;
        if (definition.source_offset != offset || definition.source_size != 7
            || source_bytes.size() < offset + 7
            || to_hex(sha256(source_bytes.subspan(offset, 7))) != (straker
                ? "6083842237a80f78b09e0f744d96585c671fd4fd6d0aff2273309090e1bb86f8"
                : "ea18dc118bf0a337edf7875eacb0b132366adade87c2daea245d5234698e997e")
            || to_hex(sha256(source_bytes.subspan(lower, 16))) !=
                "0c83d6d907159b6becdacff3091408f725e8c78da5b53672cb34a7edfb2ab35a"
            || to_hex(sha256(source_bytes.subspan(upper, 16))) !=
                "8f393244625f11de8cb4a7d9c6da6fd905b8a72bc5322f5162c4618fae94ff82") return false;
        auto table = lower;
        std::string decoded;
        for (std::size_t i = 0; i < 14; ++i) {
            const auto byte = source_bytes[offset + i / 2];
            const auto nibble = (i & 1U) ? byte & 15U : byte >> 4U;
            if (!nibble) return decoded == definition.original_text;
            if (nibble == 1) { table = table == lower ? upper : lower; continue; }
            const auto value = source_bytes[table + nibble];
            if (value < 0x20 || value > 0x7e) return false;
            decoded.push_back(value == 0x20 ? ' ' : static_cast<char>(value - (decoded.empty() ? 0x20 : 0)));
        }
        return false;
    }
    if (definition.id == "deuteros.amiga.training.return-to-pool-german") {
        // The original Amiga string uses $81 for ü.
        constexpr std::array<std::uint8_t, 15> encoded{
            'Z', 'u', 'r', 0x81, 'c', 'k', ' ', 'z', 'u', 'm', ' ', 'P', 'o', 'o', 'l'};
        if (definition.source_offset != 90561 || definition.source_size != encoded.size()
            || definition.source_offset > source_bytes.size()
            || encoded.size() > source_bytes.size() - definition.source_offset) return false;
        const auto source = source_bytes.subspan(definition.source_offset, encoded.size());
        return std::equal(source.begin(), source.end(), encoded.begin());
    }
    if (definition.id == "deuteros.amiga.research.status-unassigned-name") {
        constexpr std::size_t offset = 0x9bcbc, lower = 0x7aede, upper = 0x7aeee;
        if (definition.source_offset != offset || definition.source_size != 3
            || source_bytes.size() < offset + 3
            || to_hex(sha256(source_bytes.subspan(offset, 3))) !=
                "72af2710dcc618c4b12e8430d3e06693469892eade087dd8af04b160bb29d975"
            || to_hex(sha256(source_bytes.subspan(lower, 16))) !=
                "0c83d6d907159b6becdacff3091408f725e8c78da5b53672cb34a7edfb2ab35a"
            || to_hex(sha256(source_bytes.subspan(upper, 16))) !=
                "8f393244625f11de8cb4a7d9c6da6fd905b8a72bc5322f5162c4618fae94ff82")
            return false;
        auto table = lower;
        std::string decoded;
        for (std::size_t i = 0; i < 6; ++i) {
            const auto byte = source_bytes[offset + i / 2];
            const auto nibble = (i & 1U) ? byte & 15U : byte >> 4U;
            if (!nibble) return decoded == definition.original_text;
            if (nibble == 1) { table = table == lower ? upper : lower; continue; }
            const auto value = source_bytes[table + nibble];
            if (value < 0x40 || value > 0x7e) return false;
            decoded.push_back(static_cast<char>(value - (decoded.empty() ? 0x20 : 0)));
        }
        return false;
    }
    if (definition.id == "deuteros.amiga.title.the-sun"
        || definition.id == "deuteros.amiga.title.earth"
        || definition.id == "deuteros.amiga.title.earth-french"
        || definition.id == "deuteros.amiga.title.moon") {
        // The title uses nibbles and two alternating lookup tables. Decode
        // only this hash-bound source range using the original lookup bytes.
        constexpr std::size_t lower = 0x7aede, upper = 0x7aeee;
        const bool earth = definition.id == "deuteros.amiga.title.earth";
        const bool french = definition.id == "deuteros.amiga.title.earth-french";
        const bool moon = definition.id == "deuteros.amiga.title.moon";
        const std::size_t offset = french ? 0x15958 : moon ? 0x181dc : earth ? 0x181d8 : 0x184b4;
        const std::size_t size = moon ? 3 : (earth || french) ? 4 : 5;
        if (definition.source_offset != offset || definition.source_size != size
            || source_bytes.size() < upper + 16
            || to_hex(sha256(source_bytes.subspan(offset, size))) != (french
                ? "b24bec2147aa0f14b4d0b6f4f10072f5051e84e9425c51f1dc07aed094e79fd0" : moon
                ? "375dbf72e359a6cde19cb4dc60a806aae2ec4dda4e6764ae3db7f411fd7f7be4" : earth
                ? "77e283c1c169fccaa266bb776f02f20f277782330ed2ed01d290b521c071b7be"
                : "8090d5d4a5801ab1dcc06e9a009cf4c37d15a85b0d6a2cd82e850464dd960557")
            || to_hex(sha256(source_bytes.subspan(lower, 16))) !=
                "0c83d6d907159b6becdacff3091408f725e8c78da5b53672cb34a7edfb2ab35a"
            || to_hex(sha256(source_bytes.subspan(upper, 16))) !=
                "8f393244625f11de8cb4a7d9c6da6fd905b8a72bc5322f5162c4618fae94ff82")
            return false;
        auto table = lower;
        std::string decoded;
        for (std::size_t i = 0; i < size * 2; ++i) {
            const auto byte = source_bytes[definition.source_offset + i / 2];
            const auto nibble = (i & 1U) ? byte & 15U : byte >> 4U;
            if (nibble == 0) return (french || i == (moon ? 5U : earth ? 6U : 9U))
                && decoded == definition.original_text;
            if (nibble == 1) { table = table == lower ? upper : lower; continue; }
            const auto value = source_bytes[table + nibble];
            if (value < 0x20 || value > 0x7e) return false;
            decoded.push_back(value == 0x20 ? ' ' : static_cast<char>(value - 0x20));
        }
        return false;
    }
    if (definition.source_offset > source_bytes.size()
        || definition.source_size > source_bytes.size() - definition.source_offset
        || definition.source_size != definition.original_text.size()) return false;
    const auto source = source_bytes.subspan(definition.source_offset, definition.source_size);
    for (std::size_t index = 0; index < source.size(); ++index) {
        if (source[index] != static_cast<std::uint8_t>(
                static_cast<unsigned char>(definition.original_text[index]))) return false;
    }
    return true;
}

} // namespace

std::span<const GameTextDefinition> game_text_definitions() {
    return definitions;
}

bool verify_game_text_source(const GameTextDefinition& definition,
    const std::span<const std::uint8_t> source_bytes) {
    return to_hex(sha256(source_bytes)) == definition.source_sha256
        && game_text_range_matches(definition, source_bytes);
}

LocalizedGameText localize_game_text(const Game game, const Platform platform,
    const std::string_view source_sha256, const std::string_view original_text,
    const std::string_view selected_language, const Translator& translator) {
    const auto language = canonical_launcher_language(selected_language);
    for (const auto& definition : definitions) {
        if (definition.game != game || definition.platform != platform
            || definition.source_sha256 != source_sha256
            || definition.original_text != original_text) continue;
        return localize_definition(definition, language, translator);
    }
    throw std::runtime_error("Uncatalogued user-presented original game text");
}

LocalizedGameText localize_game_text_at_source(const Game game, const Platform platform,
    const std::string_view source_leaf, const std::span<const std::uint8_t> source_bytes,
    const std::size_t source_offset, const std::size_t source_size,
    const std::string_view selected_language, const Translator& translator) {
    const auto source_sha256 = to_hex(sha256(source_bytes));
    for (const auto& definition : definitions) {
        if (definition.game != game || definition.platform != platform
            || definition.source_leaf != source_leaf
            || definition.source_sha256 != source_sha256
            || definition.source_offset != source_offset
            || definition.source_size != source_size) continue;
        if (!game_text_range_matches(definition, source_bytes))
            throw std::runtime_error("Recovered game-text source range is invalid");
        return localize_definition(definition, selected_language, translator);
    }
    throw std::runtime_error("Uncatalogued user-presented original game-text range");
}

std::vector<LocalizedGameText> localize_all_game_text_from_source(
    const Game game, const Platform platform, const std::string_view source_leaf,
    const std::span<const std::uint8_t> source_bytes,
    const std::string_view selected_language, const Translator& translator) {
    const auto admitted = admit_all_game_text_from_source(
        game, platform, source_leaf, source_bytes);
    std::vector<LocalizedGameText> localized;
    localized.reserve(admitted.size());
    for (const auto& token : admitted) {
        localized.push_back(localize_admitted_game_text(
            game, platform, token, selected_language, translator));
    }
    return localized;
}

std::vector<AdmittedGameText> admit_all_game_text_from_source(
    const Game game, const Platform platform, const std::string_view source_leaf,
    const std::span<const std::uint8_t> source_bytes) {
    const auto source_sha256 = to_hex(sha256(source_bytes));
    std::vector<const GameTextDefinition*> matches;
    for (const auto& definition : definitions) {
        if (definition.game == game && definition.platform == platform
            && definition.source_leaf == source_leaf
            && definition.source_sha256 == source_sha256) matches.push_back(&definition);
    }
    if (matches.empty()) throw std::runtime_error("Uncatalogued original game-text source leaf");
    std::ranges::sort(matches, {}, &GameTextDefinition::source_offset);
    std::size_t preceding_end = 0;
    std::vector<AdmittedGameText> admitted;
    admitted.reserve(matches.size());
    for (const auto* definition : matches) {
        if (!game_text_range_matches(*definition, source_bytes))
            throw std::runtime_error("Recovered game-text source range is invalid: "
                + std::string(definition->id));
        if (!admitted.empty() && definition->source_offset < preceding_end)
            throw std::runtime_error("Recovered game-text source ranges overlap");
        preceding_end = definition->source_offset + definition->source_size;
        admitted.push_back({std::string(definition->id), std::string(definition->original_text),
            std::string(definition->canonical_english), std::string(definition->source_leaf),
            std::string(definition->source_sha256), definition->source_offset,
            definition->source_size, std::string(definition->source_language)});
    }
    return admitted;
}

LocalizedGameText localize_admitted_game_text(const Game game, const Platform platform,
    const AdmittedGameText& admitted, const std::string_view selected_language,
    const Translator& translator) {
    for (const auto& definition : definitions) {
        if (definition.game == game && definition.platform == platform
            && definition.id == admitted.id
            && definition.original_text == admitted.original_text
            && definition.canonical_english == admitted.canonical_english
            && definition.source_leaf == admitted.source_leaf
            && definition.source_sha256 == admitted.source_sha256
            && definition.source_offset == admitted.source_offset
            && definition.source_size == admitted.source_size
            && definition.source_language == admitted.source_language) {
            return localize_definition(definition, selected_language, translator);
        }
    }
    throw std::runtime_error("Invalid admitted game-text provenance token");
}

namespace {

template <typename Projection>
LocalizedGameText localize_unique_admitted_game_text(const Game game,
    const Platform platform, const std::span<const AdmittedGameText> admitted,
    const std::string_view key, const std::string_view selected_language,
    const Translator& translator, Projection projection) {
    const AdmittedGameText* match = nullptr;
    for (const auto& token : admitted) {
        if (projection(token) != key) continue;
        if (match) throw std::runtime_error("Ambiguous admitted game-text lookup");
        match = &token;
    }
    if (!match) {
        throw std::runtime_error("Rendered game text lacks an admitted source token: "
            + std::string(key));
    }
    return localize_admitted_game_text(
        game, platform, *match, selected_language, translator);
}

} // namespace

LocalizedGameText localize_admitted_game_text_by_id(const Game game,
    const Platform platform, const std::span<const AdmittedGameText> admitted,
    const std::string_view id, const std::string_view selected_language,
    const Translator& translator) {
    return localize_unique_admitted_game_text(game, platform, admitted, id,
        selected_language, translator,
        [](const AdmittedGameText& token) -> std::string_view { return token.id; });
}

LocalizedGameText localize_admitted_game_text_by_original(const Game game,
    const Platform platform, const std::span<const AdmittedGameText> admitted,
    const std::string_view original_text, const std::string_view selected_language,
    const Translator& translator) {
    return localize_unique_admitted_game_text(game, platform, admitted, original_text,
        selected_language, translator,
        [](const AdmittedGameText& token) -> std::string_view { return token.original_text; });
}

std::vector<LocalizedGameText> localize_admitted_game_text_table(
    const Game game, const Platform platform,
    const std::span<const AdmittedGameText> admitted,
    const std::string_view selected_language, const Translator& translator) {
    if (admitted.empty())
        throw std::runtime_error("Player-visible game-text table is empty");

    const auto& first = admitted.front();
    std::size_t preceding_end = 0;
    std::vector<LocalizedGameText> localized;
    localized.reserve(admitted.size());
    for (const auto& token : admitted) {
        // A single original file can contain text in several languages.
        // Each token's language is checked against its own registry entry
        // by localize_admitted_game_text below.
        if (token.source_leaf != first.source_leaf
            || token.source_sha256 != first.source_sha256) {
            throw std::runtime_error("Player-visible game-text table mixes original sources");
        }
        if (!localized.empty() && token.source_offset < preceding_end)
            throw std::runtime_error("Player-visible game-text table is reordered or overlaps");
        preceding_end = token.source_offset + token.source_size;
        localized.push_back(localize_admitted_game_text(
            game, platform, token, selected_language, translator));
    }
    return localized;
}

} // namespace eon
