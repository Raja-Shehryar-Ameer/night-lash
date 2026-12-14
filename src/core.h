// ============================================================================
//  core.h  -  constants (enums / macros only: NO global variables), helpers
// ============================================================================
#ifndef NL_CORE_H
#define NL_CORE_H

#include <iostream>
#include <fstream>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <SFML/Window.hpp>

using namespace sf;
using namespace std;

// Fixed logic step (60 Hz).  Macros are preprocessor constants, not variables.
#define DT (1.0f / 60.0f)
#define GRAVITY 0.9f
#define PI_F 3.14159265f

enum Dims { SCR_W = 1152, SCR_H = 896, CELL = 64, ROWS = 14, SCOLS = 18, HUD_H = 64, ART = 4 };
enum Limits { MAX_EN = 48, MAX_PR = 96, MAX_FX = 160, MAX_IT = 24, MAX_RP = 16, MAX_LF = 12,
              MAX_ST = 16, MAX_SFXQ = 48, MAX_ORDER = 8, MAX_VOICES = 14, NUM_LEVELS = 5, MAX_OB = 48,
              MAX_AREA = 12 };

enum Modes { M_TITLE, M_SELECT, M_OPTIONS, M_CONTROLS, M_SCORES, M_INTRO, M_PLAY, M_PAUSE,
             M_CLEAR, M_GAMEOVER, M_VICTORY, M_NAME, M_ENDING, M_QUIT, M_CHARS };

enum Keys { K_LEFT, K_RIGHT, K_UP, K_DOWN, K_JUMP, K_ATTACK, K_SWITCH, K_W1, K_W2, K_W3, K_DASH,
            K_PAUSE, K_BACK, K_CONFIRM, K_SPECIAL, K_COUNT };

// ---------------- player ----------------
enum PlayerF { P_X, P_Y, P_VX, P_VY, P_W, P_H, P_FACE, P_HP, P_CARRY, P_INVUL, P_ATK, P_ATKCD,
               P_COYOTE, P_JBUF, P_ANIM, P_HURT, P_DEADT, P_SWANG, P_SWOMG, P_SWLEN, P_ROPECD,
               P_LADCD, P_DASHT, P_DASHCD, P_CHARGE, P_SHIELD, P_BOOST, P_SLOW, P_KIN, P_DJCOST,
               P_DROP, P_RESX, P_RESY, P_CLIMBANIM, P_DMGFLASH, P_MSGCD, P_GHOSTT, P_SPAWNX,
               P_SPAWNY, P_ABUF, P_LAUNCH, P_BARRIER, P_BUMP, P_SPCD, P_SPT, P_SPX, P_SPY, PF_COUNT };
enum PlayerI { PI_STATE, PI_GROUND, PI_CROUCH, PI_WEAPON, PI_AMMO, PI_NADES, PI_LIVES, PI_HASDJ,
               PI_DJUSED, PI_ROPE, PI_LIFT, PI_ATKTYPE, PI_SWINGID, PI_ABIL, PI_CHARGED, PI_BELT,
               PI_JUMPHELD, PI_SPACT, PI_COUNT };
enum PStates { PS_NORMAL, PS_CLIMB, PS_SWING, PS_DEAD };
enum Weapons { W_WHIP, W_GUN, W_NADE };
enum PFrames { FR_IDLE = 0, FR_RUN = 2, FR_JUMP = 8, FR_FALL = 9, FR_CROUCH = 10, FR_CRAWL = 11,
               FR_CLIMB = 15, FR_WHIP = 17, FR_CWHIP = 20, FR_AWHIP = 22, FR_SHOOT = 24,
               FR_CSHOOT = 26, FR_ASHOOT = 27, FR_THROW = 28, FR_HURT = 30, FR_DEAD = 31,
               FR_SWING = 33, FR_DASH = 35 };
enum PSize { PW_STAND = 40, PH_STAND = 88, PH_CROUCH = 60 };

// ---------------- game ----------------
enum GameF { G_TIME, G_LTIME, G_SPAWNT, G_HEALTHT, G_MODET, G_SHAKE, G_FADE, G_TS, G_GATEMSG,
             G_BOSSX, G_BOSSY, G_REDFLASH, G_BLINK, G_TALLY, G_ARENAX, G_LIGHTNING, G_SCARE, G_HEART,
             G_AMBIENT, G_REPEAT, G_THINKT, G_NOTICE, G_HITSTOP, G_CLEART, GF_COUNT };
enum GameI { GI_MODE, GI_LEVEL, GI_SCORE, GI_SEL, GI_DIFF, GI_MUSVOL, GI_SFXVOL, GI_UNLOCK,
             GI_CAM, GI_RUNDEATHS, GI_FROML1, GI_LVLDEATHS, GI_KILLPTS, GI_GATEOPEN, GI_BOSS,
             GI_ARENA, GI_SFXN, GI_COLS, GI_SERIAL, GI_STEP, GI_SCORE0, GI_NAMEPOS, GI_NAMESLOT,
             GI_PREVMODE, GI_FOCUS, GI_MUSIC, GI_BOSSDEAD, GI_NROPE, GI_NLIFT, GI_NST, GI_ORDERN,
             GI_MAXALIVE, GI_BONUS1, GI_BONUS2, GI_BONUS3, GI_BONUS4, GI_DIDSAVE, GI_NOSPAWN,
             GI_AUTOPLAY, GI_THINK, GI_FIGHTDONE, GI_NOTICE, GI_LEFTSEEN, GI_COINS, GI_FIGHTER,
             GI_OWNED, GI_BOSSSEEN, GI_COINS0, GI_BEST1, GI_BEST2, GI_BEST3, GI_BEST4, GI_BEST5, GI_MAPCOIN1,
             GI_MAPCOIN2, GI_MAPCOIN3, GI_MAPCOIN4, GI_MAPCOIN5, GI_NOB, GI_RUNLV, GI_RUNSCORE, GI_CONTS, GI_LASTAREA,
             GI_COUNT };   // stage records + coins on each map + the CONTINUE run record (menus.h)
enum Diff { D_CASUAL, D_NORMAL, D_HARD };
// playable fighters (GI_FIGHTER) + shop prices in coins (GI_COINS / GI_OWNED: see the shop in menus.h)
enum Fighter { FT_QUINN, FT_LIGER, FT_BRILLANTE, FT_MEPISTO, FT_CAOCAO, FT_COUNT };
enum FighterPrice { PRICE_LIGER = 150, PRICE_BRILLANTE = 300, PRICE_MEPISTO = 500, PRICE_CAOCAO = 800 };
// what the HUD objective line should say (objectiveState() in world.h)
enum ObjState { OBJ_HOSTILES, OBJ_EXIT, OBJ_BOSSGO, OBJ_BOSSFIGHT, OBJ_BOSSDOWN };

// ---------------- enemies ----------------
enum EType { ET_CRAWLER, ET_JUMPER, ET_INSECT, ET_LEOPARD, ET_SHOOTER, ET_WARRIOR, ET_FISH,
             ET_DRONE, ET_SLIME, ET_MINI, ET_BOSS, ET_LURKER, ET_WRAITH, ET_MIND, ET_BULL,
             ET_REAPER, ET_COUNT };
enum EnemyF { E_X, E_Y, E_VX, E_VY, E_W, E_H, E_HP, E_T1, E_T2, E_T3, E_BX, E_BY, E_FLASH, E_ANIM,
              E_OFF, E_MAXHP, E_AGE, E_IDLE, E_STUN, E_ENTER, EF_COUNT };   // E_ENTER > 0: entering (harmless)
enum EnemyI { EI_ON, EI_TYPE, EI_STATE, EI_DIR, EI_GROUND, EI_HITID, EI_COUNTED, EI_STATION,
              EI_LASHID, EI_PHASE, EI_NADEID, EI_SUB, EI_PSTATE, EI_AREA, EI_COUNT };   // EI_AREA: owning area (-1 none)

// ---------------- projectiles ----------------
enum PType { PT_BULLET, PT_NADE, PT_LASH, PT_BOLT, PT_FIRE, PT_ORB, PT_DSHOT, PT_WAVE, PT_MISSILE,
             PT_SOUL, PT_TENTACLE, PT_SKULL, PT_SPIKE, PT_CRESCENT };
enum ProjF { R_X, R_Y, R_VX, R_VY, R_W, R_H, R_LIFE, R_DMG, R_ANIM, RF_COUNT };
enum ProjI { RI_ON, RI_TYPE, RI_ENEMY, RI_BOUNCE, RI_ID, RI_COUNT };

// ---------------- effects ----------------
enum FxKind { FX_EXPLO, FX_SPARK, FX_DUST, FX_SPLASH, FX_POOF, FX_MUZZLE, FX_NUM, FX_MSG, FX_GHOST,
              FX_DEBRIS, FX_MARK, FX_RING, FX_QUAKE };
enum FxF { X_X, X_Y, X_VX, X_VY, X_T, X_LIFE, XF_COUNT };
enum FxI { XI_ON, XI_KIND, XI_VAL, XI_COLOR, XI_FACE, XI_COUNT };
enum Msgs { MSG_NOAMMO, MSG_NONADES, MSG_BLOCK, MSG_CHECK, MSG_LOCKED, MSG_AMMO, MSG_NADE,
            MSG_BOOST, MSG_HEALTH, MSG_TIME, MSG_DJUMP, MSG_GATE, MSG_CHARGED, MSG_STUN, MSG_BANK,
            MSG_ADAPT, MSG_REFLECT, MSG_EVADE, MSG_GOAL, MSG_GUNEMPTY, MSG_NADEEMPTY, MSG_LASTONE,
            MSG_BOSSGO, MSG_BOSSDOWN, MSG_HACK, MSG_AREACLEAR, MSG_LEFT };   // MSG_LEFT + n = "n HOSTILES LEFT" (keep last)

// ---------------- items ----------------
enum IKind { IK_AMMO, IK_NADE, IK_BOOST, IK_HEALTH, IK_TIME, IK_DJUMP, IK_COIN };
enum ItemF { I_X, I_Y, I_VY, I_T, I_LIFE, IF_COUNT };
enum ItemI { II_ON, II_KIND, II_VAL, II_COUNT };

// ---------------- ropes / lifts / stations ----------------
enum RopeF { O_AX, O_AY, O_LEN, O_ANG, O_OMG, OF_COUNT };
enum LiftF { L_X, L_Y, L_MIN, L_MAX, L_V, L_DX, L_DY, LF_COUNT };
enum LiftI { LI_ON, LI_AXIS, LI_COUNT };
enum LiftDims { LIFT_W = 128, LIFT_H = 24 };

// ---------------- interactive level objects (src/objects.h; drawn by drawObjects in render.h)
// ob[i][OB_X..OB_H]: current world AABB of the body / platform (HOOK + CHANDELIER: the moving platform)
// OB_PX/OB_PY: pivot (HOOK, CHANDELIER) or centre (WHEEL); OB_ANG: swing / rotation angle (rad)
// OB_ANIM: free-running animation clock; OB_T: state timer
// OBI_STATE: 0 idle, 1 active (compressing / primed / lit / erupting / shaking / triggered),
//            2 spent (broken / fallen / collapsed / cooldown); OBI_DIR: drum direction +-1
enum LevelObj { LO_JACK, LO_FUSE, LO_CRATE, LO_BUOY, LO_HOOK, LO_BEACON, LO_GEYSER, LO_SLAB, LO_WHEEL, LO_COIL,
                LO_DRUM, LO_TERMINAL, LO_GURNEY, LO_CHANDELIER, LO_LANTERN, LO_COUNT };
enum ObjF { OB_X, OB_Y, OB_W, OB_H, OB_T, OB_ANIM, OB_ANG, OB_PX, OB_PY, OB_COUNT };
enum ObjI { OBI_ON, OBI_KIND, OBI_STATE, OBI_DIR, OBI_COUNT };

// ---------------- encounter areas (one per screen; world.h planAreas / updateAreas)
// area[s][AR_TOTAL] hostiles planned for screen s, AR_LEFT not yet defeated, AR_ALIVE alive now,
// AR_STATE 0 dormant / 1 active / 2 cleared / 3 empty (nothing planned, e.g. a boss arena),
// AR_TYPE1 / AR_TYPE2 its enemy types (-1 none) in spec order, AR_SPAWN1 / AR_SPAWN2 still to enter
enum AreaF { AR_TOTAL, AR_LEFT, AR_ALIVE, AR_STATE, AR_TYPE1, AR_TYPE2, AR_SPAWN1, AR_SPAWN2, AR_COUNT };

// ---------------- the Hollow Mind's learning brain (one float array) ----------------
// Telemetry gathered while you play every level + a Q-table the final boss learns.
enum TelIdx { TL_WHIP, TL_GUN, TL_NADE, TL_JUMPS, TL_AIRT, TL_CROUCHT, TL_TIME, TL_DASH, TL_DISTSUM,
              TL_DISTN, TL_DEATHS, TL_CLEARS, TL_FIGHTS, TL_PWINS, TL_HITS, TL_DREAMS, TL_SPECIAL, TEL_COUNT };
enum MindAct { MA_SPIT, MA_LUNGE, MA_TENT, MA_RAIN, MA_BLINK, MA_SUMMON, MA_MIRROR, MA_WAVE, MA_COUNT };
enum BrainSizes { BS_STATES = 54, BS_MEM = 240 };
enum BrainLayout { BR_GEN = 0, BR_TEL = 1, BR_Q = BR_TEL + TEL_COUNT, BR_ATT = BR_Q + BS_STATES * MA_COUNT,
                   BR_HIT = BR_ATT + MA_COUNT, BR_SAVE_END = BR_HIT + MA_COUNT,
                   BR_MEMN = BR_SAVE_END, BR_MEM = BR_MEMN + 1, BR_W_ON = BR_MEM + BS_MEM * 4,
                   BR_W_S, BR_W_A, BR_W_PHP, BR_W_BHP, BR_PREVG, BR_PREVATK, BR_PREVDEAD, BR_LAST1,
                   BR_LAST2, BR_DELTA, BR_PREVSP, BR_SIZE };

// ---------------- assets ----------------
enum Tex { TX_PLAYER, TX_WHIP, TX_CRAWLER, TX_JUMPER, TX_INSECT, TX_LEOPARD, TX_SHOOTER, TX_WARRIOR,
           TX_FISH, TX_DRONE, TX_SLIME, TX_BOSS, TX_LURKER, TX_WRAITH, TX_MIND, TX_TILES, TX_TILESDARK,
           TX_ITEMS, TX_PROJ, TX_FX, TX_FONT, TX_HUD, TX_OVERLAY, TX_LOGO, TX_HORROR, TX_VIGNETTE, TX_FOG,
           TX_BGT, TX_FAR1, TX_FAR2, TX_FAR3, TX_FAR4, TX_FAR5, TX_MID1, TX_MID2, TX_MID3, TX_MID4, TX_MID5,
           TX_NEAR1, TX_NEAR2, TX_NEAR3, TX_NEAR4, TX_NEAR5, TX_LIGER, TX_BRILLANTE, TX_MEPISTO, TX_BULL,
           TX_REAPER, TX_SLASH, TX_PORTRAITS, TX_CAOCAO, TX_OBJECTS, TX_SPECIALS, TX_COUNT };
enum Snd { S_WHIP, S_SHOOT, S_CLICK, S_THROW, S_EXPLODE, S_JUMP, S_DJUMP, S_HURT, S_EHIT, S_EDIE,
           S_PICKUP, S_HEALTH, S_POWER, S_CRUMBLE, S_SPLASH, S_BOLT, S_FIREBALL, S_MENU, S_SELECT,
           S_PAUSE, S_CHECK, S_GATE, S_DASH, S_CHARGED, S_LASH, S_ROAR, S_BLOCK, S_VINECUT,
           S_GRAB, S_ZAP, S_GROWL, S_CLEAR, S_GAMEOVER, S_VICTORY, S_HEART, S_WHISPER, S_SCREAM,
           S_THUNDER, S_SHRIEK, S_CREAK, S_SOUL, S_TENTACLE, S_BLINK, S_COIN,
           S_COUNT };
enum Mus { MU_NONE = -1, MU_TITLE, MU_L1, MU_L2, MU_L3, MU_BONUS, MU_BOSS, MU_WARD, MU_MIND, MU_COUNT };
enum FontColor { FC_WHITE, FC_YELLOW, FC_RED, FC_CYAN, FC_GREEN, FC_GRAY, FC_ORANGE, FC_BLACK };
enum Overlay { OV_BLACK, OV_WHITE, OV_BLUE, OV_RED, OV_NAVY, OV_GOLD, OV_CYAN };

enum TileId {
    T_STEEL_TOP = 0, T_STEEL = 1, T_GIRDER = 2, T_GIRDER_L = 3, T_GIRDER_R = 4, T_COLUMN = 5,
    T_CRUMBLE0 = 6, T_CRUMBLE1 = 7, T_CRUMBLE2 = 8, T_LADDER = 9, T_LADDER_TOP = 10, T_BELT0 = 11,
    T_HAZARD = 15, T_DECK_TOP = 16, T_DECK = 17, T_CONT_R = 18, T_CONT_B = 19, T_CONT_G = 20,
    T_CONT_R_TOP = 21, T_CONT_B_TOP = 22, T_CONT_G_TOP = 23, T_MESH = 24, T_FENCE = 25, T_PIER = 26,
    T_CRATE = 27, T_TRUSS = 28, T_ROCK_TOP = 29, T_ROCK = 30, T_LEDGE = 31, T_WATER_TOP0 = 32,
    T_WATER0 = 36, T_FALL0 = 38, T_VINE_G0 = 42, T_VINE_FULL = 45, T_ROPE = 46, T_BRANCH = 47,
    T_SPIKES = 48, T_LOG = 49, T_LEAVES = 50, T_LAB_TOP = 51, T_LAB = 52, T_ELEC_OFF = 53,
    T_ELEC_ON0 = 54, T_LASER_EMIT = 56, T_LASER0 = 57, T_GEL0 = 59, T_LIFT = 61, T_PIPE = 62,
    T_CATWALK = 63, T_GATE_T_LOCK = 64, T_GATE_B_LOCK = 65, T_GATE_T_OPEN = 66,
    T_GATE_B_OPEN = 67, T_CHECK_OFF = 68, T_CHECK_ON0 = 69, T_DIRT = 71, T_LASER_EMIT_OFF = 72,
    T_BARRIER0 = 73, T_MESH_PANEL = 75, T_WINDOW = 76, T_BEAM_BG = 77, T_WARD_TOP = 78, T_WARD = 79,
    T_PLANK = 80, T_IRON = 81, T_CANDLE0 = 82, T_LAMP0 = 84, T_LAMP1 = 85, T_COBWEB = 86, T_CHAIN = 87,
    T_GRAVE = 88, T_BLOOD = 89
};

// ============================================================================
//  small helpers
// ============================================================================
float randf(float a, float b)
{
    return a + (b - a) * (float)(rand() % 10001) / 10000.0f;
}

int randi(int a, int b)   // inclusive
{
    if (b <= a) return a;
    return a + rand() % (b - a + 1);
}

float clampf(float v, float a, float b)
{
    if (v < a) return a;
    if (v > b) return b;
    return v;
}

int clampi(int v, int a, int b)
{
    if (v < a) return a;
    if (v > b) return b;
    return v;
}

float signf(float v)
{
    if (v > 0) return 1.0f;
    if (v < 0) return -1.0f;
    return 0.0f;
}

float approach(float v, float target, float step)
{
    if (v < target) { v += step; if (v > target) v = target; }
    else if (v > target) { v -= step; if (v < target) v = target; }
    return v;
}

bool overlap(float ax, float ay, float aw, float ah, float bx, float by, float bw, float bh)
{
    return ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}

int floorDiv(float v, int d)
{
    return (int)floor(v / (float)d);
}

// --- C-string helpers (no std::string) ---
int strLen(const char* s)
{
    int n = 0;
    while (s[n] != '\0') n++;
    return n;
}

void strCopy(char* dst, const char* src)
{
    int i = 0;
    while (src[i] != '\0') { dst[i] = src[i]; i++; }
    dst[i] = '\0';
}

void strAppend(char* dst, const char* src)
{
    int n = strLen(dst);
    int i = 0;
    while (src[i] != '\0') { dst[n + i] = src[i]; i++; }
    dst[n + i] = '\0';
}

void intToStr(int v, char* out, int minDigits)
{
    char tmp[16];
    int n = 0;
    bool neg = v < 0;
    unsigned int u = neg ? (unsigned int)(-v) : (unsigned int)v;
    do { tmp[n++] = (char)('0' + u % 10); u /= 10; } while (u > 0 && n < 15);
    while (n < minDigits && n < 15) tmp[n++] = '0';
    int k = 0;
    if (neg) out[k++] = '-';
    while (n > 0) out[k++] = tmp[--n];
    out[k] = '\0';
}

void appendInt(char* dst, int v, int minDigits)
{
    char b[16];
    intToStr(v, b, minDigits);
    strAppend(dst, b);
}

void timeToStr(float secs, char* out)   // M:SS
{
    int s = (int)secs;
    out[0] = '\0';
    appendInt(out, s / 60, 1);
    strAppend(out, ":");
    appendInt(out, s % 60, 2);
}

// --- sound queue (logic never touches SFML audio objects directly) ---
void pushSfx(int gi[], int sfxQ[], int id)
{
    if (gi[GI_SFXN] < MAX_SFXQ)
    {
        sfxQ[gi[GI_SFXN]] = id;
        gi[GI_SFXN]++;
    }
}

float diffDamage(int diff)
{
    if (diff == D_CASUAL) return 0.6f;
    if (diff == D_HARD) return 1.5f;
    return 1.0f;
}

float diffSpawnDelay(int diff)
{
    if (diff == D_CASUAL) return 1.3f;
    if (diff == D_HARD) return 0.75f;
    return 1.0f;
}

const char* diffName(int d)
{
    if (d == D_CASUAL) return "CASUAL";
    if (d == D_HARD) return "HARDBOILED";
    return "NORMAL";
}

const char* levelName(int lv)
{
    if (lv == 1) return "THE CONSTRUCTION SITE";
    if (lv == 2) return "THE PORT";
    if (lv == 3) return "CLIFFS, WATERFALLS AND JUNGLE";
    if (lv == 4) return "BONUS: THE NEON FOUNDRY";
    return "FINAL: THE HOLLOW WARD";
}

#endif
