#pragma once
#include "i18n.h"
// What the newer mini games say. It sits apart from i18n.cpp, one line for each text
// with its six languages side by side, so that a game and its words are added together.
// The number is the most characters that fit where the text is drawn; mgtext.cpp counts
// them as it compiles, so a translation that is too long does not build. No accents: the
// font has none. A %d is a number.
//
//   id              most  ES                         EN                         FR                         DE                         IT                         PT
#define MG_TEXTS(X) \
  X(N_CAVE,          9, "CUEVA",                   "CAVE",                    "GROTTE",                  "HOEHLE",                  "GROTTA",                  "CAVERNA") \
  X(N_EMBER,         9, "ASCUAS",                  "EMBER",                   "BRAISE",                  "GLUT",                    "BRACE",                   "BRASA") \
  X(N_BOARD,         9, "TABLAS",                  "BOARDS",                  "PLANCHES",                "BRETTER",                 "TAVOLE",                  "TABUAS") \
  X(N_TUG,           9, "SOGA",                    "TUG",                     "CORDE",                   "TAUZIEHEN",               "FUNE",                    "CORDA") \
  X(N_BOMB,          9, "PATATA",                  "POTATO",                  "PATATE",                  "KARTOFFEL",               "PATATA",                  "BATATA") \
  X(N_ROAR,          9, "RUGIDO",                  "ROAR",                    "RUGIR",                   "GEBRUELL",                "RUGGITO",                 "RUGIDO") \
  X(N_SLIDE,         9, "ALUD",                    "BOULDERS",                "EBOULIS",                 "LAWINE",                  "FRANA",                   "AVALANCHE") \
  X(N_PIN,           9, "PINBALL",                 "PINBALL",                 "FLIPPER",                 "FLIPPER",                 "FLIPPER",                 "PINBALL") \
  X(N_FLIP,          9, "VOLTORB",                 "FLIP",                    "VOLTORB",                 "VOLTORB",                 "VOLTORB",                 "VOLTORB") \
  X(N_STACK,         9, "TORRE",                   "STACK",                   "TOUR",                    "TURM",                    "TORRE",                   "TORRE") \
  X(N_SAFARI,        9, "SAFARI",                  "SAFARI",                  "SAFARI",                  "SAFARI",                  "SAFARI",                  "SAFARI") \
  X(N_SLICE,         9, "TAJOS",                   "SLICE",                   "TRANCHE",                 "SCHNITT",                 "FETTE",                   "CORTES") \
  X(N_FLY,           9, "VUELO",                   "FLIGHT",                  "ENVOL",                   "FLUG",                    "VOLO",                    "VOO") \
  X(N_DITTO,         9, "DITTO",                   "DITTO",                   "DITTO",                   "DITTO",                   "DITTO",                   "DITTO") \
  X(N_SHELL,         9, "CONCHAS",                 "SHELLS",                  "COQUILLES",               "MUSCHELN",                "GUSCI",                   "CONCHAS") \
  X(N_WIRE,          9, "CABLES",                  "WIRES",                   "CABLES",                  "KABEL",                   "CAVI",                    "FIOS") \
  X(N_BRICK,         9, "LADRILLOS",               "BRICKS",                  "BRIQUES",                 "STEINE",                  "MATTONI",                 "TIJOLOS") \
  /* several games */ \
  X(OUCH,           12, "AY!",                     "OUCH!",                   "AIE!",                    "AUA!",                    "AHIA!",                   "AI!") \
  X(KABOOM,         12, "BUUUM!",                  "KABOOM!",                 "BADABOUM!",               "KAWUMM!",                 "KABOOM!",                 "CABUM!") \
  X(CLEARED,        12, "COMPLETO!",               "CLEARED!",                "GAGNE!",                  "GESCHAFFT!",              "COMPLETO!",               "COMPLETO!") \
  X(PERFECT,        14, "PERFECTO!",               "PERFECT!",                "PARFAIT!",                "PERFEKT!",                "PERFETTO!",               "PERFEITO!") \
  X(CLAP,           12, "PALMADA!",                "CLAP!",                   "CLAP!",                   "KLATSCH!",                "BATTI!",                  "PALMA!") \
  X(RIVAL_N,        18, "RIVAL %d",                "RIVAL %d",                "RIVAL %d",                "GEGNER %d",               "RIVALE %d",               "RIVAL %d") \
  X(ROUND_N,        18, "RONDA %d",                "ROUND %d",                "MANCHE %d",               "RUNDE %d",                "TURNO %d",                "RODADA %d") \
  /* hurdles */ \
  X(FASTER,         14, "MAS RAPIDO!",             "FASTER!",                 "PLUS VITE!",              "SCHNELLER!",              "PIU VELOCE!",             "MAIS RAPIDO!") \
  X(RUN_TAP,        26, "TOCA: SALTITO",           "TAP: HOP",                "TOUCHE: PETIT SAUT",      "TIPPEN: HUEPFEN",         "TOCCA: SALTELLO",         "TOQUE: PULINHO") \
  X(RUN_HOLD,       23, "MANTEN: SALTO ALTO",      "HOLD: JUMP HIGH",         "MAINTIENS: SAUT HAUT",    "HALTEN: HOCH SPRINGEN",   "TIENI: SALTO ALTO",       "SEGURE: PULO ALTO") \
  /* before a microphone game */ \
  X(SHH,            12, "SHHH...",                 "SHH...",                  "CHUT...",                 "PSST...",                 "SHHH...",                 "SHHH...") \
  X(LISTENING,      32, "ESCUCHANDO LA SALA",      "LISTENING TO THE ROOM",   "J'ECOUTE LA PIECE",       "ICH HOERE DEN RAUM",      "ASCOLTO LA STANZA",       "OUVINDO A SALA") \
  X(TRY_IT,         32, "PRUEBA AHORA:",           "TRY IT NOW:",             "ESSAIE:",                 "PROBIER ES JETZT:",       "PROVA ORA:",              "TENTE AGORA:") \
  X(NO_MIC,         24, "SIN MICROFONO",           "NO MICROPHONE",           "PAS DE MICRO",            "KEIN MIKROFON",           "NESSUN MICROFONO",        "SEM MICROFONE") \
  X(NO_MIC2,        32, "APAGA Y ENCIENDE",        "TURN IT OFF AND ON",      "ETEINS ET RALLUME",       "AUS- UND EINSCHALTEN",    "SPEGNI E RIACCENDI",      "DESLIGUE E LIGUE") \
  X(HOW_CAVE,       32, "UNA PALMADA DA LUZ",      "CLAP TO LIGHT THE CAVE",  "UN CLAP ECLAIRE LA GROTTE", "KLATSCHEN MACHT LICHT",  "BATTI LE MANI PER LA LUCE", "PALMAS ILUMINAM A CAVERNA") \
  X(HOW_EMBER,      32, "SOPLA, PERO SUAVE",       "BLOW, BUT GENTLY",        "SOUFFLE, MAIS DOUCEMENT", "PUSTE, ABER SANFT",       "SOFFIA, MA PIANO",        "SOPRE, MAS DE LEVE") \
  X(HOW_BOARD,      32, "GRITA HIYA!",             "SHOUT HIYA!",             "CRIE HIYA!",              "RUF HIYA!",               "GRIDA HIYA!",             "GRITE HIYA!") \
  X(HOW_TUG,        32, "GRITA CON EL TAMBOR",     "SHOUT ON THE DRUM BEAT",  "CRIE AVEC LE TAMBOUR",    "RUF IM TAKT DER TROMMEL", "GRIDA COL TAMBURO",       "GRITE COM O TAMBOR") \
  X(HOW_BOMB,       32, "PALMADA PARA DEVOLVERLA", "CLAP TO THROW IT BACK",   "UN CLAP POUR LA RENVOYER", "KLATSCH SIE ZURUECK",    "BATTI PER RILANCIARLA",   "UMA PALMA DEVOLVE") \
  X(HOW_ROAR,       32, "RUGE MAS FUERTE",         "ROAR LOUDER THAN IT",     "RUGIS PLUS FORT",         "BRUELL LAUTER",           "RUGGISCI PIU FORTE",      "RUJA MAIS ALTO") \
  X(HOW_SLIDE,      32, "1 PALMADA IZQ, 2 DER",    "1 CLAP LEFT, 2 RIGHT",    "1 CLAP GAUCHE, 2 DROITE", "1x LINKS, 2x RECHTS",     "1 COLPO SX, 2 DX",        "1 PALMA ESQ, 2 DIR") \
  /* Zubat cave */ \
  X(CAVE_OUT,       14, "FUERA!",                  "OUT!",                    "DEHORS!",                 "DRAUSSEN!",               "FUORI!",                  "SAIU!") \
  X(CAVE_CLAP,      24, "PALMADA PARA VER",        "CLAP TO SEE",             "UN CLAP POUR VOIR",       "KLATSCHEN: SEHEN",        "BATTI PER VEDERE",        "PALMA PARA VER") \
  X(CAVE_DRAG,      24, "ARRASTRA: ANDAR",         "DRAG TO WALK",            "GLISSE POUR MARCHER",     "ZIEHEN: LAUFEN",          "TRASCINA PER ANDARE",     "ARRASTE PARA ANDAR") \
  /* ember */ \
  X(EMBER_LIT,      14, "ENCENDIDO!",              "LIT!",                    "ALLUME!",                 "ES BRENNT!",              "ACCESO!",                 "ACESO!") \
  X(EMBER_OUT,      20, "SE APAGO",                "IT WENT OUT",             "C'EST ETEINT",            "AUSGEGANGEN",             "SI E SPENTO",             "APAGOU") \
  X(EMBER_HARD,     23, "DEMASIADO FUERTE!",       "TOO HARD!",               "TROP FORT!",              "ZU STARK!",               "TROPPO FORTE!",           "FORTE DEMAIS!") \
  X(EMBER_BLOW,     23, "SOPLA",                   "BLOW",                    "SOUFFLE",                 "PUSTE",                   "SOFFIA",                  "SOPRE") \
  X(EMBER_GOOD,     23, "ASI, ASI",                "JUST RIGHT",              "COMME CA",                "GENAU SO",                "COSI VA BENE",            "ASSIM MESMO") \
  /* board break */ \
  X(BOARD_SMASH,    12, "CRAC!",                   "SMASH!",                  "CRAC!",                   "KRACH!",                  "CRAC!",                   "CRAC!") \
  X(BOARD_HOW,      22, "GRITA EN EL CENTRO!",     "SHOUT IN THE MIDDLE!",    "CRIE AU MILIEU!",         "RUF IN DER MITTE!",       "GRIDA AL CENTRO!",        "GRITE NO MEIO!") \
  /* tug of war */ \
  X(TUG_HEAVE,      14, "TIRA!",                   "HEAVE!",                  "HO HISSE!",               "HAU RUCK!",               "OH ISSA!",                "PUXA!") \
  X(TUG_GOOD,       14, "BIEN",                    "GOOD",                    "BIEN",                    "GUT",                     "BENE",                    "BOA") \
  X(TUG_OFF,        18, "FUERA DE RITMO",          "OFF BEAT",                "A CONTRETEMPS",           "AUS DEM TAKT",            "FUORI TEMPO",             "FORA DO RITMO") \
  X(TUG_WIN,        16, "GANASTE!",                "YOU WIN!",                "GAGNE!",                  "GEWONNEN!",               "HAI VINTO!",              "GANHOU!") \
  X(TUG_LOSE,       20, "TE ARRASTRARON!",         "PULLED OVER!",            "ENTRAINE!",               "UMGEZOGEN!",              "TRASCINATO!",             "ARRASTADO!") \
  X(TUG_HOW,        26, "GRITA CON EL TAMBOR",     "SHOUT ON THE BEAT",       "CRIE EN RYTHME",          "RUF IM TAKT",             "GRIDA A TEMPO",           "GRITE NO RITMO") \
  /* hot potato */ \
  X(BOMB_SOON,      18, "MUY PRONTO",              "TOO SOON",                "TROP TOT",                "ZU FRUEH",                "TROPPO PRESTO",           "CEDO DEMAIS") \
  X(BOMB_GOT,       14, "BIEN!",                   "GOT IT!",                 "TOUCHE!",                 "ERWISCHT!",               "PRESO!",                  "PEGOU!") \
  X(BOMB_HOW,       27, "PALMADA CUANDO LLEGUE",   "CLAP WHEN IT ARRIVES",    "CLAP QUAND ELLE ARRIVE",  "KLATSCH, WENN SIE KOMMT", "BATTI QUANDO ARRIVA",     "PALMA QUANDO CHEGAR") \
  /* roar contest */ \
  X(ROAR_WON,       16, "MAS FUERTE!",             "LOUDER!",                 "PLUS FORT!",              "LAUTER!",                 "PIU FORTE!",              "MAIS ALTO!") \
  X(ROAR_HOLD,      22, "AGUANTA MAS",             "HOLD IT LONGER",          "TIENS PLUS LONGTEMPS",    "LAENGER HALTEN",          "TIENI DI PIU",            "SEGURE MAIS") \
  X(ROAR_WEAK,      22, "MAS VOLUMEN",             "NOT LOUD ENOUGH",         "PAS ASSEZ FORT",          "NICHT LAUT GENUG",        "TROPPO PIANO",            "POUCO VOLUME") \
  X(ROAR_GO,        18, "RUGE TU!",                "ROAR BACK!",              "RUGIS!",                  "BRUELL ZURUECK!",         "RUGGISCI!",               "RUJA!") \
  X(ROAR_LINE,      23, "PASA LA LINEA DORADA",    "PAST THE GOLD LINE",      "PASSE LA LIGNE D'OR",     "UEBER DIE GOLDLINIE",     "OLTRE LA LINEA D'ORO",    "PASSE A LINHA DOURADA") \
  X(ROAR_LISTEN,    18, "ESCUCHA...",              "LISTEN...",               "ECOUTE...",               "HOER ZU...",              "ASCOLTA...",              "ESCUTE...") \
  X(ROAR_YOU,        3, "TU",                      "YOU",                     "TOI",                     "DU",                      "TU",                      "EU") \
  X(ROAR_IT,         3, "EL",                      "IT",                      "LUI",                     "ER",                      "LUI",                     "ELE") \
  /* rockslide */ \
  X(SLIDE_MISS,     18, "FALLASTE",                "MISSED",                  "RATE",                    "DANEBEN",                 "MANCATO",                 "ERROU") \
  X(SLIDE_1,         9, "1 PALMA",                 "1 CLAP",                  "1 CLAP",                  "1 MAL",                   "1 COLPO",                 "1 PALMA") \
  X(SLIDE_2,         9, "2 PALMAS",                "2 CLAPS",                 "2 CLAPS",                 "2 MAL",                   "2 COLPI",                 "2 PALMAS") \
  /* pinball, and the brick wall */ \
  X(PIN_WILD,       22, "UNO SALVAJE!",            "A WILD ONE!",             "UN SAUVAGE!",             "EIN WILDES!",             "UNO SELVATICO!",          "UM SELVAGEM!") \
  X(PIN_CAUGHT,     18, "ATRAPADO!",               "CAUGHT!",                 "ATTRAPE!",                "GEFANGEN!",               "PRESO!",                  "CAPTURADO!") \
  X(BALL_LOST,      20, "BOLA PERDIDA",            "BALL LOST",               "BALLE PERDUE",            "BALL VERLOREN",           "PALLA PERSA",             "BOLA PERDIDA") \
  X(GAME_OVER,      20, "FIN",                     "GAME OVER",               "FINI",                    "VORBEI",                  "FINE",                    "FIM") \
  X(PIN_HOW,        25, "TOCA IZQ O DER",          "TAP LEFT OR RIGHT",       "TOUCHE GAUCHE OU DROITE", "TIPPE LINKS ODER RECHTS", "TOCCA A SX O A DX",       "TOQUE ESQ OU DIR") \
  X(BRICK_WIDE,     18, "MAS ANCHO!",              "WIDER!",                  "PLUS LARGE!",             "BREITER!",                "PIU LARGO!",              "MAIS LARGO!") \
  X(BRICK_FREE,     18, "LIBRE!",                  "SET FREE!",               "LIBERE!",                 "BEFREIT!",                "LIBERO!",                 "LIVRE!") \
  /* Voltorb Flip */ \
  X(FLIP_KEPT,      12, "GUARDADO!",               "KEPT!",                   "GARDE!",                  "BEHALTEN!",               "TENUTO!",                 "GUARDADO!") \
  X(FLIP_BOARD,     20, "TABLERO %d DE 5",         "BOARD %d OF 5",           "GRILLE %d SUR 5",         "FELD %d VON 5",           "TAVOLO %d DI 5",          "TABULEIRO %d DE 5") \
  X(FLIP_KEEP,      11, "TOMAR %d",                "KEEP %d",                 "GARDER %d",               "NIMM %d",                 "TIENI %d",                "PEGAR %d") \
  X(FLIP_TAP,       26, "TOCA: GIRAR",             "TAP TO FLIP",             "TOUCHE: RETOURNER",       "TIPPEN: AUFDECKEN",       "TOCCA: GIRARE",           "TOQUE: VIRAR") \
  X(FLIP_HOLD,      23, "MANTEN: MARCAR",          "HOLD TO MARK",            "MAINTIENS: MARQUER",      "HALTEN: MARKIEREN",       "TIENI: SEGNARE",          "SEGURE: MARCAR") \
  /* Snorlax stack */ \
  X(STACK_AGAIN,    20, "PERFECTO OTRA VEZ!",      "PERFECT AGAIN!",          "ENCORE PARFAIT!",         "WIEDER PERFEKT!",         "ANCORA PERFETTO!",        "PERFEITO DE NOVO!") \
  X(STACK_FELL,     18, "OH NO!",                  "OH NO!",                  "OH NON!",                 "OH NEIN!",                "OH NO!",                  "AH NAO!") \
  X(STACK_HOW,      19, "TOCA: SOLTAR",            "TAP TO DROP",             "TOUCHE: LACHER",          "TIPPEN: FALLEN",          "TOCCA: LASCIA",           "TOQUE: SOLTAR") \
  /* photo safari */ \
  X(PHOTO_RARE,     20, "UNO RARO!",               "RARE FIND!",              "RARE!",                   "SELTEN!",                 "RARO!",                   "RARO!") \
  X(PHOTO_BEST,     20, "FOTO PERFECTA!",          "PERFECT SHOT!",           "PHOTO PARFAITE!",         "PERFEKTES FOTO!",         "FOTO PERFETTA!",          "FOTO PERFEITA!") \
  X(PHOTO_POSE,     20, "BUENA POSE!",             "NICE POSE!",              "BELLE POSE!",             "TOLLE POSE!",             "BELLA POSA!",             "BELA POSE!") \
  X(PHOTO_OK,       20, "LA TIENES",               "GOT IT",                  "C'EST PRIS",              "IM KASTEN",               "PRESA",                   "PEGOU") \
  X(PHOTO_NONE,     20, "NO HAY NADIE",            "NOBODY THERE",            "PERSONNE",                "NIEMAND DA",              "NON C'E NESSUNO",         "NINGUEM ALI") \
  X(PHOTO_FILM,     20, "FOTOS %d",                "FILM %d",                 "PHOTOS %d",               "FILM %d",                 "FOTO %d",                 "FOTOS %d") \
  X(PHOTO_HOW,      26, "TOCA CUANDO POSEN",       "TAP THEM WHEN THEY POSE", "TOUCHE QUAND ILS POSENT", "TIPPE, WENN SIE POSIEREN", "TOCCA QUANDO POSANO",    "TOQUE QUANDO POSAREM") \
  /* Scyther slice */ \
  X(SLICE_COMBO,    20, "COMBO! +%d",              "COMBO! +%d",              "COMBO! +%d",              "COMBO! +%d",              "COMBO! +%d",              "COMBO! +%d") \
  X(SLICE_HOW,      30, "DESLIZA PARA CORTAR",     "SWIPE TO SLICE",          "GLISSE POUR TRANCHER",    "WISCHEN ZUM SCHNEIDEN",   "SCORRI PER TAGLIARE",     "DESLIZE PARA CORTAR") \
  /* Butterfree flight */ \
  X(FLY_HOW,        20, "TOCA: ALETEAR",           "TAP TO FLAP",             "TOUCHE: VOLER",           "TIPPEN: FLATTERN",        "TOCCA: VOLARE",           "TOQUE: VOAR") \
  /* find the Ditto */ \
  X(DITTO_QUICK,    13, "RAPIDO!",                 "QUICK!",                  "RAPIDE!",                 "SCHNELL!",                "VELOCE!",                 "RAPIDO!") \
  X(DITTO_FOUND,    13, "LO TIENES!",              "FOUND!",                  "TROUVE!",                 "GEFUNDEN!",               "TROVATO!",                "ACHOU!") \
  X(DITTO_NO,       16, "ESE NO ES",               "NOT THAT ONE",            "PAS CELUI-LA",            "DAS NICHT",               "NON QUELLO",              "ESSE NAO") \
  X(DITTO_HOW,      24, "CUAL ES DITTO?",          "WHICH ONE IS DITTO?",     "LEQUEL EST DITTO?",       "WELCHES IST DITTO?",      "QUAL E DITTO?",           "QUAL E O DITTO?") \
  /* shell shuffle */ \
  X(SHELL_YES,      18, "AHI ESTA!",               "THERE IT IS!",            "LA VOILA!",               "DA IST ER!",              "ECCOLA!",                 "ALI ESTA!") \
  X(SHELL_NO,       18, "VACIA!",                  "EMPTY!",                  "VIDE!",                   "LEER!",                   "VUOTO!",                  "VAZIA!") \
  X(SHELL_WATCH,    28, "MIRA LA BOLA",            "WATCH THE BALL",          "SUIS LA BALLE",           "PASS AUF DEN BALL AUF",   "SEGUI LA PALLA",          "OLHE A BOLA") \
  X(SHELL_WHERE,    28, "DONDE ESTA?",             "WHERE IS IT?",            "OU EST-ELLE?",            "WO IST ER?",              "DOV'E?",                  "ONDE ESTA?") \
  /* Rotom's wires */ \
  X(WIRE_ON,        18, "CON LUZ!",                "POWER ON!",               "COURANT!",                "STROM AN!",               "ACCESO!",                 "LIGADO!") \
  X(WIRE_LIT,       22, "LUZ %d DE %d",            "LIT %d OF %d",            "ALLUMES %d SUR %d",       "AN %d VON %d",            "ACCESI %d DI %d",         "LUZ %d DE %d") \
  X(WIRE_HOW,       24, "TOCA PARA GIRAR",         "TAP TO TURN",             "TOUCHE POUR TOURNER",     "TIPPEN ZUM DREHEN",       "TOCCA PER GIRARE",        "TOQUE PARA GIRAR")

enum MgText : uint8_t {
#define X(id, most, ...) MT_##id,
  MG_TEXTS(X)
#undef X
  MT_COUNT
};
const char *mgT(MgText t);          // in the language of the moment
