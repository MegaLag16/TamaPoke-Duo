#pragma once
#include <Arduino.h>

// Idiomas soportados. La fuente del firmware no tiene acentos: ambos textos van
// sin tildes ni enes (igual que ya iba el espanol).
enum Lang : uint8_t { LANG_ES = 0, LANG_EN, LANG_FR, LANG_DE, LANG_IT, LANG_PT, LANG_COUNT };
#define LANG_DEFAULT LANG_EN  // idioma por defecto: ingles

extern Lang gLang;  // idioma activo (definido en i18n.cpp)

// IDs de cadena. El orden debe coincidir con la tabla STRINGS de i18n.cpp.
enum StrId : uint16_t {
  // estado del bicho (statusMsg)
  S_EVOLVING, S_EATING, S_LIKES, S_HUNGRY, S_NEEDS_BATH,
  S_EXHAUSTED, S_SAD, S_CHUBBY, S_IS_SHINY, S_HAPPY,
  // ceremonias de despedida
  S_FAREWELL, S_RUNAWAY, S_GOODBYE,
  // huevo
  S_EGG_HDR, S_EGG_LEGEND, S_EGG_RARE, S_EGG_TOUCH, S_EGG_MOVES, S_EGG_ALMOST,
  // formatos compartidos
  S_POKEDEX_FMT,   // "POKEDEX %u/151"
  S_NAME_FMT,      // "%s%s Nv.%u"
  // dialogo soltar
  S_RELEASE_FMT, S_YES, S_NO,
  // minijuego y saco
  S_HITS_FMT, S_STR_GAIN_FMT, S_NEW_RECORD, S_RECORD_FMT, S_HIT_FAST,
  S_SCORE_FMT, S_GREAT_JOY, S_PLUS_JOY,
  // reloj / ajustes
  S_SET_TIME, S_HOUR, S_MIN, S_CLOCK_CANCEL, S_LANG_LABEL,
  // celebracion
  S_MEDAL_BANNER, S_GREAT, S_STREAK_DAYS_FMT,
  // ficha: perfil
  S_STREAK_FMT, S_VIN, S_BERRY_UNK, S_BERRY_RED, S_BERRY_BLUE, S_BERRY_GREEN,
  S_INFO_FMT, S_RENAME_HINT,
  // ficha: combate
  S_BATTLE, S_STAT_ATK, S_STAT_DEF, S_STAT_SPE, S_STAT_WGT, S_TRAIN_STR,
  // ficha: medallas
  S_MEDALS_FMT, S_BACK,
  // teclado y galeria
  S_NAME, S_DETAIL_BACK,
  // barras
  S_BAR_FOOD, S_BAR_JOY, S_BAR_ENE, S_BAR_HYG,
  // marcador en vivo del minijuego
  S_REC_FMT,
  // ficha: pagina de progreso
  S_PROGRESS, S_LVL_FMT, S_NEXT_LVL_FMT, S_EVO_LABEL, S_FINAL_FORM,
  S_EVO_READY, S_EVO_BLOCKED, S_EVO_IN_FMT, S_MISTAKES_FMT,
  // interruptor de sonido (ajustes)
  S_SND_ON, S_SND_OFF,
  S_EVO_TAP,        // texto del boton de evolucion
  S_FAREWELL_BTN,   // texto del boton de despedida (lleva el nombre: "%s ...", 20 letras mas)
  S_RUNAWAY_BTN,    // texto del boton de escapada por abandono (final triste)
  // dialogos de decision (evolucionar/mantener, despedirse/quedaros)
  S_EVO_Q, S_EVO_KEEP, S_FAR_Q, S_FAR_GO, S_FAR_STAY,
  S_CHOOSE_STARTER,  // titulo de la eleccion del inicial (primera vez)
  S_NO_SPRITES, S_LOAD_SPRITES,  // aviso cuando falta el sprite en la SD
  S_STAT_VIT,   // vitalidad (abreviatura de PS/HP en cada idioma)
  S_IV_FMT,     // valor individual junto a cada stat ("IV %u")
  // menu overlay (tap the name on the main screen) and the party
  S_MENU_TITLE, S_SETTINGS, S_CLOSE,
  S_PARTY_FMT,      // "PARTY %u/6"
  S_PARTY_EMPTY,    // empty slot marker
  S_PARTY_JOINED,   // "%s joined the party!"
  S_PARTY_FULL,     // prompt: pick someone to replace
  S_PARTY_LETGO,    // decline the swap
  // stats shortcut in the menu, and the training submenu behind the 5th icon
  S_STATS,          // menu row: jump straight to the stats card page
  S_TRAIN,          // training submenu title
  S_TR_ATK,         // row: train strength (the punching bag)
  S_TR_SPE,         // row: train speed (the ball game)
  S_TR_DEF,         // row: defence -- passive, shown for information only
  S_TR_DEF_HINT,    // why the defence row does nothing when tapped
  // moves card page + the move picker behind it
  S_MOVES,          // card page title
  S_MOVE_EMPTY,     // an unused move slot
  S_MOVE_PICK,      // picker title: choose what goes in this slot
  S_MOVE_TAP,       // hint on the moves page: tap a slot to change it
  S_MOVE_PWR,       // "PWR %u" next to an attacking move
  S_MOVE_STATUS,    // shown instead of power for a status move
  // level-up learn prompt
  S_LEARN_Q,        // "%s wants to learn" (name of the creature)
  S_LEARN_SKIP,     // decline the new move
  // battle
  S_BTL_USED,       // "%s used %s"
  S_BTL_SUPER, S_BTL_WEAK, S_BTL_IMMUNE,
  S_BTL_MISS, S_BTL_CRIT, S_BTL_FAINT,
  S_BTL_HURTSELF,   // confusion
  S_BTL_STATUS,     // "%s was %s" -- ailment name comes from S_AIL_*
  S_AIL_PARA, S_AIL_BURN, S_AIL_POISON, S_AIL_SLEEP, S_AIL_FREEZE, S_AIL_CONFUSE,
  S_BTL_WIN, S_BTL_LOSE,
  S_BTL_SENDS,      // "%s sends out %s"
  S_BTL_GO,         // "Go, %s!"
  S_GYMS,           // gym list title
  S_BADGES_FMT,     // "BADGES %u/8"
  S_TRAINER,        // player card title
  S_SPD_GAIN_FMT,   // "SPEED +%u" after the reaction test
  S_AVATAR_HINT,    // "tap: change avatar"
  S_MEDALS_TOTAL_FMT,  // "%u earned in all"
  S_EASY, S_HARD,   // gym ladder difficulty toggle
  S_PICK_FMT,       // "CHOSEN %u/%u"
  S_FIGHT,          // start the battle
  S_LOCKED,         // a gym not yet unlocked
  S_BTL_SWITCH,     // battle menu: bring on another creature
  S_BTL_BEAT,       // "%s defeated!" on the win screen
  S_BTL_NEWBADGE,   // a badge earned for the first time
  S_VOL_FMT,        // volume level, e.g. "VOL 7"
  S_BOX_FMT,        // "BOX %u/%u"
  S_BOX_SWAP,       // "swap with %s: pick a slot"
  S_BOX_BTN,        // the button on the party screen
  S_REVIVE,         // bring a banked creature back as a companion
  S_REVIVE_EGG,     // why it is unavailable right now
  // LAN battle
  S_LAN, S_LAN_HOST, S_LAN_JOIN, S_LAN_WAIT, S_LAN_READY, S_LAN_REFUSED,
  S_LAN_PICK, S_LAN_VS,
  S_LAN_GONE, S_LAN_WAITFOE, S_LAN_REMATCH,
  S_BTL_RUN,        // the third option in a fight: leave it
  S_EGG_REGION,     // hint under the egg's region pill
  S_WIN_TRAIN_FMT,  // "%s +%u" -- the training a gym win is worth
  S_WIN_MAXED,      // ... or that there is nowhere left to train
  S_CHOOSE_REGION,  // first boot: pick the region your starter comes from
  S_RETIRE,         // menu row: retire the creature on demand
  S_RETIRE_Q,       // ...and the confirmation
  S_RETIRE_COST,    // what retiring early costs the next creature
  S_EVO_SLOW,       // shown on the card while a creature carries that debt
  S_NEED_PACK,      // region chooser: this region's sprite pack is not on the SD
  // Letting a BANKED creature go for good, from the party or box detail sheet.
  // The confirmation itself reuses S_RELEASE_FMT / S_YES / S_NO, which the live
  // pet's own release dialog already owns -- the question is the same question.
  S_RELEASE_BTN,    // the button on the detail sheet
  S_RELEASE_GONE,   // ...and the warning under it: this one does not come back
  S_BOX_TAKE,       // box detail sheet: move this creature into the party
  S_RETIRE_GONE,    // retire confirm: an early retire is not banked either
  S_LAN_SILENT,     // the link died of silence, not because they left
  S_WILD,           // menu row: fight something from the wild
  S_WILD_APPEARS,   // "A wild %s appeared!"
  // Mini games. The six names go on 118 px tiles: nine letters at most.
  S_MG_TITLE,
  S_MG_N0, S_MG_N1, S_MG_N2, S_MG_N3, S_MG_N4, S_MG_N5,
  S_MG_STR,         // what a game trains, short; the others reuse S_STAT_* and S_BAR_JOY
  S_MG_WATCH, S_MG_YOURTURN, S_MG_NICE, S_MG_OOPS,   // pattern: nine letters at most
  S_MG_YUCK,        // caught a rotten berry
  S_MG_WHOSTHAT, S_MG_ITS_FMT,
  S_MG_PERFECT, S_MG_GOOD, S_MG_MISS, S_MG_COMBO_FMT,
  S_MG_FOUND, S_MG_JUMP,
  S_MG_HOLD, S_MG_THENSTART, S_MG_DRAG, S_MG_START,  // maze
  S_MG_TILTRIGHT, S_MG_ONCE, S_MG_RESET,
  S_MG_BACK,        // a button: eight letters at most
  S_SAVE,           // menu row: save now; 23 letters at most, all three
  S_SAVED,          // ...what the row says when it worked
  S_SAVE_FAIL,      // ...and when it did not
  S_RUN_Q,          // leaving a fight: the question, 26 letters at most
  S_RUN_STAY,       // ...and the way back to it: 16 at most, drawn large
  S_MG_N6, S_MG_N7, S_MG_N8, S_MG_N9, S_MG_N10, S_MG_N11, S_MG_N12,   // nine letters at most
  S_MG_STEER,       // surfing without a tilt sensor
  S_MG_HOOK, S_MG_REEL, S_MG_SOON, S_MG_AWAY,        // fishing
  S_MG_RUB, S_MG_FLICK, S_MG_HATS,
  S_MG_SPIN, S_MG_STOP,                              // slots
  // the visiting friend
  S_FR_INVITE,   // a button: 9 letters at most, and it is drawn large
  S_FR_HOME,   // the same button the other way: 14 at most
  S_FR_VISITING,   // tag on the party grid
  S_FR_WITH,   // status line under the name
  S_FR_PLAY,   // the three rows of the friend panel: 22 at most
  S_FR_SPAR,
  S_FR_SPARFUN,
  S_FR_R0,   // friendship, from rivals to best friends
  S_FR_R1,
  S_FR_R2,
  S_FR_R3,
  S_FR_R4,
  S_FR_BONUS,   // what a stronger friend adds
  S_FR_CAME,
  S_FR_BYE,
  S_FR_WANTS,   // before a low friendship battle
  S_FR_GIVEUP,   // how their battles end
  S_FR_BOND_FMT,
  S_FR_SPENT,
  S_FR_ASLEEP,   // why INVITE is off
  // swapping with the party
  S_SWAP,            // a button: 7 letters or it is drawn small
  S_SW_GROWING, S_SW_GROWN,   // on a party sheet: whether it goes on growing; 24 at most
  S_SW_REST,         // banner: who stepped back
  // daily missions
  S_MS_TITLE, S_MS_NEW, S_MS_ALL,
  S_MS_DONE, S_MS_ALLDONE,    // banner: 24 at most
  S_MS_K0,           // the kinds, in the order of MissionKind: 23 at most
  S_MS_K_END = S_MS_K0 + 12,
  // the farewell, said out loud. Wrapped at 25 letters: three lines and two
  S_FAR_WHY, S_FAR_LATER,
  // experience, mastery and starting over
  S_XP_DONE,         // today's limit: 24 letters at most
  S_XP_TODAY_FMT,    // progress page: 22 with the numbers
  S_MASTERY_FMT, S_TALENT_FMT, S_NEW_STAR,   // training results: 18 with the numbers
  S_NEWG,            // a button in SETTINGS: 11 at most
  S_NEWG_Q, S_NEWG_SUB1, S_NEWG_SUB2,        // first question: 25; small lines: 50
  S_NEWG_Q2, S_NEWG_SUB3, S_NEWG_ERASE,      // second one
  S_NEWG_KEEP,       // the way back: 22 at most
  // saves and the clock
  S_CLOCK_LOST,      // under the title of the clock screen: 28 at most
  S_RST_Q, S_RST_SUB, S_RST_YES,   // a game on the card: 25, 50, 22 at most
  // walking
  S_ST_TODAY_FMT,    // progress page: 28 with the numbers
  S_ST_FOUND,        // title of the panel: 22 at most
  S_ST_BERRY_FMT, S_ST_WILD_FMT,             // its rows: 22 with the number
  S_ST_GOAL,         // drawn large: 16 at most
  S_ST_DRINK,        // 25 at most
  STR_COUNT
};

const char *T(StrId id);       // texto en el idioma activo
const char *medalName(int i);  // banner de medalla (MED_COUNT)
const char *medalLabel(int i); // etiqueta corta de medalla
const char *medalDesc(int i);  // descripcion larga de medalla

void loadLang();             // lee el idioma de NVS (llamar en setup)
void setLang(Lang l);        // cambia y persiste el idioma
