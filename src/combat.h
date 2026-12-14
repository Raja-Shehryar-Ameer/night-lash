// ============================================================================
//  combat.h  -  enemy stats, spawning, damage, kills, drops, player damage,
//               explosions and destructible vines
// ============================================================================
#ifndef NL_COMBAT_H
#define NL_COMBAT_H
#include "effects.h"

// ---------------------------------------------------------------- fighters
// Quinn is the specification baseline (every multiplier 1, 100 HP, 10 bullets, 150 px whip).
// The other fighters trade strengths; the hitbox (P_W x P_H) is identical for all of them.
float fighterRun(int f) { return f == FT_LIGER ? 1.15f : (f == FT_BRILLANTE ? 0.95f : (f == FT_CAOCAO ? 0.97f : 1.0f)); }
float fighterJumpV(int f) { return f == FT_LIGER ? -17.6f : -17.0f; }
float fighterMaxHP(int f) { return f == FT_LIGER ? 85.0f : (f == FT_CAOCAO ? 110.0f : 100.0f); }
float fighterMelee(int f) { return f == FT_BRILLANTE ? 1.5f : (f == FT_MEPISTO ? 0.9f : (f == FT_CAOCAO ? 1.3f : 1.0f)); }
float fighterReach(int f) { return f == FT_BRILLANTE ? 128.0f : (f == FT_CAOCAO ? 175.0f : 150.0f); }   // Cao Cao: long sword
float fighterArmor(int f) { return f == FT_BRILLANTE ? 0.85f : (f == FT_CAOCAO ? 0.9f : 1.0f); }
float fighterShotSpeed(int f) { return f == FT_CAOCAO ? 15.0f * 1.15f : 15.0f; }   // Magnum bullet speed
float fighterDJStep(int f) { return f == FT_MEPISTO ? 12.5f : 25.0f; }     // double-jump cost rise
int fighterBonusAmmo(int f) { return f == FT_MEPISTO ? 5 : 0; }

// coins go straight into the persistent purse (they survive game over); a green "+n" pops up
void awardCoins(int gi[], int sfxQ[], float fx[][XF_COUNT], int fxi[][XI_COUNT], float x, float y, int n)
{
    gi[GI_COINS] += n;
    spawnFx(fx, fxi, FX_NUM, x, y, 0, -1.0f, 1.0f, n, FC_GREEN, 1);
    pushSfx(gi, sfxQ, S_COIN);
}

// coins dropped by a kill, scaled by the enemy's score value
int coinsForPoints(int points) { return points >= 50 ? points / 50 : 1; }

bool isBigBoss(int type)
{
    return type == ET_BOSS || type == ET_MIND || type == ET_BULL || type == ET_REAPER;
}

// changes an enemy's state; bosses restart their animation clock so one-shot animations begin on frame 0
void setEnemyState(int i, int s, float en[][EF_COUNT], int eni[][EI_COUNT])
{
    eni[i][EI_STATE] = s;
    eni[i][EI_PSTATE] = s;
    if (isBigBoss(eni[i][EI_TYPE])) en[i][E_ANIM] = 0;
}

// catches state changes made inside the AI (state = ...) and restarts the boss animation clock
void syncBossAnim(int i, float en[][EF_COUNT], int eni[][EI_COUNT])
{
    if (eni[i][EI_STATE] != eni[i][EI_PSTATE])
    {
        eni[i][EI_PSTATE] = eni[i][EI_STATE];
        if (isBigBoss(eni[i][EI_TYPE])) en[i][E_ANIM] = 0;
    }
}

void enemyStats(int type, float& w, float& h, float& hp, int& points, float& contact)
{
    w = 48; h = 48; hp = 20; points = 50; contact = 15;
    switch (type)
    {
    case ET_CRAWLER: w = 60; h = 40; hp = 20; points = 50; contact = 15; break;
    case ET_JUMPER:  w = 44; h = 84; hp = 20; points = 75; contact = 20; break;
    case ET_INSECT:  w = 56; h = 36; hp = 10; points = 75; contact = 10; break;
    case ET_LEOPARD: w = 92; h = 44; hp = 10; points = 100; contact = 20; break;
    case ET_SHOOTER: w = 44; h = 88; hp = 10; points = 100; contact = 15; break;
    case ET_WARRIOR: w = 48; h = 92; hp = 40; points = 125; contact = 15; break;
    case ET_FISH:    w = 56; h = 40; hp = 20; points = 100; contact = 15; break;
    case ET_DRONE:   w = 56; h = 44; hp = 30; points = 125; contact = 15; break;
    case ET_SLIME:   w = 60; h = 40; hp = 30; points = 60; contact = 15; break;
    case ET_MINI:    w = 36; h = 24; hp = 10; points = 30; contact = 10; break;
    case ET_BOSS:    w = 200; h = 184; hp = 900; points = 5000; contact = 25; break;
    case ET_LURKER:  w = 56; h = 48; hp = 20; points = 100; contact = 20; break;
    case ET_WRAITH:  w = 52; h = 84; hp = 20; points = 150; contact = 20; break;
    case ET_MIND:    w = 220; h = 210; hp = 1400; points = 10000; contact = 25; break;
    case ET_BULL:    w = 300; h = 110; hp = 500; points = 3000; contact = 20; break;   // matches the 2x art
    case ET_REAPER:  w = 70; h = 110; hp = 650; points = 4000; contact = 15; break;
    }
}

float enemyContact(int type)
{
    float w, h, hp, c;
    int p;
    enemyStats(type, w, h, hp, p, c);
    return c;
}

// Places an enemy with its bottom-centre at (cx, bottom). Returns slot or -1.
int spawnEnemyAt(float en[][EF_COUNT], int eni[][EI_COUNT], int type, float cx, float bottom, int counted,
                 int dir)
{
    for (int i = 0; i < MAX_EN; i++)
    {
        if (eni[i][EI_ON]) continue;
        float w, h, hp, contact;
        int points;
        enemyStats(type, w, h, hp, points, contact);
        for (int k = 0; k < EF_COUNT; k++) en[i][k] = 0;
        for (int k = 0; k < EI_COUNT; k++) eni[i][k] = 0;
        eni[i][EI_ON] = 1;
        eni[i][EI_TYPE] = type;
        eni[i][EI_STATE] = 0;
        eni[i][EI_DIR] = dir >= 0 ? 1 : -1;
        eni[i][EI_COUNTED] = counted;
        eni[i][EI_STATION] = -1;
        eni[i][EI_AREA] = -1;           // set by the area director for its hostiles
        eni[i][EI_HITID] = -1;
        eni[i][EI_LASHID] = -1;
        eni[i][EI_NADEID] = -1;
        en[i][E_W] = w;
        en[i][E_H] = h;
        en[i][E_HP] = hp;
        en[i][E_MAXHP] = hp;
        en[i][E_X] = cx - w / 2;
        en[i][E_Y] = bottom - h;
        en[i][E_BX] = cx;
        en[i][E_BY] = bottom;
        en[i][E_T1] = randf(0.3f, 0.9f);
        en[i][E_ANIM] = randf(0, 1);
        return i;
    }
    return -1;
}

void cutVine(char** lvl, float** tileT, int r, int c, float fx[][XF_COUNT], int fxi[][XI_COUNT], int gi[],
             int sfxQ[])
{
    if (lvl[r][c] != 'V') return;
    lvl[r][c] = 'v';
    tileT[r][c] = 6.0f;
    for (int k = 0; k < 4; k++)
        spawnFx(fx, fxi, FX_DEBRIS, c * CELL + randf(8, 56), r * CELL + randf(8, 56), randf(-3, 3),
                randf(-6, -2), 0.6f, 1, 0, 1);
    pushSfx(gi, sfxQ, S_VINECUT);
}

void dropCoins(float it[][IF_COUNT], int iti[][II_COUNT], float cx, float cy, int value, float life)
{
    int k = spawnItem(it, iti, IK_COIN, cx, cy, life);
    if (k >= 0)
    {
        iti[k][II_VAL] = value;
        it[k][I_VY] = -3.0f;
    }
}

void rollDrop(int type, float cx, float cy, float it[][IF_COUNT], int iti[][II_COUNT])
{
    int roll = rand() % 100;
    if (type == ET_CRAWLER)
    {
        if (roll < 27) spawnItem(it, iti, IK_AMMO, cx, cy, 10.0f);
        else if (roll < 45) spawnItem(it, iti, IK_NADE, cx, cy, 10.0f);
        else if (roll < 60) spawnItem(it, iti, IK_BOOST, cx, cy, 10.0f);
    }
    else if (type != ET_FISH && type != ET_MINI && type != ET_BOSS && type != ET_MIND)
    {
        if (roll < 12) spawnItem(it, iti, IK_AMMO, cx, cy, 10.0f);
        else if (roll < 16) spawnItem(it, iti, IK_NADE, cx, cy, 10.0f);
    }
}

void killEnemy(int i, float pl[], int pli[], float en[][EF_COUNT], int eni[][EI_COUNT], float fx[][XF_COUNT],
               int fxi[][XI_COUNT], float it[][IF_COUNT], int iti[][II_COUNT], float gf[], int gi[], int sfxQ[])
{
    int type = eni[i][EI_TYPE];
    float w, h, hp, contact;
    int points;
    enemyStats(type, w, h, hp, points, contact);
    float cx = en[i][E_X] + en[i][E_W] / 2, cy = en[i][E_Y] + en[i][E_H] / 2;
    if (isBigBoss(type))
    {
        // boss enters its dying sequence; the level flow awards points
        setEnemyState(i, 99, en, eni);
        en[i][E_T1] = 2.6f;
        en[i][E_HP] = 0;
        pushSfx(gi, sfxQ, S_ROAR);
        // its summoned minions die with it (a stray wraith must not kill you during the victory)
        for (int k = 0; k < MAX_EN; k++)
            if (k != i && eni[k][EI_ON] && !eni[k][EI_COUNTED] &&
                (eni[k][EI_TYPE] == ET_DRONE || eni[k][EI_TYPE] == ET_WRAITH))
            {
                fxBurst(fx, fxi, FX_POOF, en[k][E_X] + en[k][E_W] / 2, en[k][E_Y] + en[k][E_H] / 2);
                eni[k][EI_ON] = 0;
            }
        if (pl[P_INVUL] < 3.0f) pl[P_INVUL] = 3.0f;
        return;
    }
    gi[GI_SCORE] += points;
    gi[GI_KILLPTS] += points;
    popupNum(fx, fxi, cx, en[i][E_Y] - 10, points);
    fxBurst(fx, fxi, FX_POOF, cx, cy);
    pushSfx(gi, sfxQ, S_EDIE);
    if (pli[PI_HASDJ]) pl[P_KIN] = clampf(pl[P_KIN] + 10, 0, 100);
    rollDrop(type, cx, cy, it, iti);
    dropCoins(it, iti, cx + 20, cy, coinsForPoints(points), 9.0f);
    eni[i][EI_ON] = 0;
    if (type == ET_SLIME)
    {
        for (int k = 0; k < 2; k++)
        {
            int m = spawnEnemyAt(en, eni, ET_MINI, cx + (k ? 20 : -20), en[i][E_Y] + en[i][E_H], 0, k ? 1 : -1);
            if (m >= 0)
            {
                eni[m][EI_AREA] = eni[i][EI_AREA];
                en[m][E_VX] = k ? 3.5f : -3.5f;
                en[m][E_VY] = -7;
                en[m][E_T1] = 0.6f;
            }
        }
    }
    (void)gf;
}

// returns true if the hit landed
bool damageEnemy(int i, float dmg, float pl[], int pli[], float en[][EF_COUNT], int eni[][EI_COUNT],
                 float fx[][XF_COUNT], int fxi[][XI_COUNT], float it[][IF_COUNT], int iti[][II_COUNT],
                 float gf[], int gi[], int sfxQ[])
{
    if (!eni[i][EI_ON]) return false;
    int type = eni[i][EI_TYPE];
    if (type == ET_FISH && eni[i][EI_STATE] == 0) return false;          // submerged
    if (type == ET_BOSS && (eni[i][EI_STATE] == 99 || eni[i][EI_STATE] == 0)) return false;
    if (type == ET_BOSS && eni[i][EI_STATE] == 6) dmg *= 1.5f;           // stunned
    if ((type == ET_BULL || type == ET_REAPER) && eni[i][EI_STATE] <= 1) return false;   // dormant / intro
    if ((type == ET_BULL || type == ET_REAPER) && eni[i][EI_STATE] == 99) return false;
    if (type == ET_BULL && eni[i][EI_STATE] == 5) dmg *= 1.5f;           // stunned against the wall
    if (type == ET_REAPER && eni[i][EI_STATE] == 7) dmg *= 1.25f;        // staggered
    if (type == ET_REAPER && eni[i][EI_STATE] != 7 && eni[i][EI_STATE] != 99)
    {
        // big hits (a grenade, or a quick burst of damage) stagger the Reaper
        en[i][E_OFF] += dmg;
        if (dmg >= 35 || en[i][E_OFF] >= 90)
        {
            setEnemyState(i, 7, en, eni);
            en[i][E_T1] = 0.9f;
            en[i][E_OFF] = 0;
            en[i][E_VX] = 0;
        }
    }
    if (type == ET_WRAITH && (eni[i][EI_STATE] == 0 || eni[i][EI_STATE] == 4)) return false;   // not yet solid
    if (type == ET_MIND)
    {
        int s = eni[i][EI_STATE];
        if (s == 0 || s == 99) return false;
        if (s == 10 + MA_BLINK && eni[i][EI_SUB] == 0) return false;     // phased out
    }
    en[i][E_HP] -= dmg;
    // hit flash at most once per 0.15 s: E_FLASH keeps counting below 0 as a cooldown
    if (en[i][E_FLASH] == 0 || en[i][E_FLASH] <= -0.03f) en[i][E_FLASH] = 0.12f;
    pushSfx(gi, sfxQ, S_EHIT);
    fxBurst(fx, fxi, FX_SPARK, en[i][E_X] + en[i][E_W] / 2 + randf(-10, 10), en[i][E_Y] + en[i][E_H] / 2 + randf(-10, 10));
    if (en[i][E_HP] <= 0) killEnemy(i, pl, pli, en, eni, fx, fxi, it, iti, gf, gi, sfxQ);
    return true;
}

// SKULL REAPER guard (state 6): blocks anything coming at its front; a hit from behind
// breaks the guard and staggers it.  Returns true when the hit is blocked.
bool reaperGuardBlocks(int e, float fromX, float en[][EF_COUNT], int eni[][EI_COUNT], float fx[][XF_COUNT],
                       int fxi[][XI_COUNT], int gi[], int sfxQ[])
{
    if (eni[e][EI_TYPE] != ET_REAPER || eni[e][EI_STATE] != 6) return false;
    float ecx = en[e][E_X] + en[e][E_W] / 2;
    if ((fromX - ecx) * eni[e][EI_DIR] > 0)
    {
        pushSfx(gi, sfxQ, S_BLOCK);
        fxBurst(fx, fxi, FX_SPARK, ecx + eni[e][EI_DIR] * 30, en[e][E_Y] + 40);
        popupMsg(fx, fxi, ecx, en[e][E_Y] - 10, MSG_BLOCK, FC_GRAY);
        return true;
    }
    setEnemyState(e, 7, en, eni);  // guard broken from behind
    en[e][E_T1] = 1.0f;
    en[e][E_VX] = 0;
    pushSfx(gi, sfxQ, S_EHIT);
    return false;
}

void killPlayer(float pl[], int pli[], float gf[], int gi[], int sfxQ[], bool pit)
{
    if (pli[PI_STATE] == PS_DEAD) return;
    pli[PI_STATE] = PS_DEAD;
    pl[P_DEADT] = 0;
    pl[P_HP] = 0;
    pl[P_VX] = 0;
    pl[P_VY] = pit ? 0 : -9;
    pl[P_ATK] = 0;
    pl[P_DASHT] = 0;
    pli[PI_CROUCH] = 0;
    pli[PI_LIVES]--;
    gi[GI_RUNDEATHS]++;
    gi[GI_LVLDEATHS]++;
    gf[G_REDFLASH] = 0.6f;
    pushSfx(gi, sfxQ, S_HURT);
    if (pit) pushSfx(gi, sfxQ, S_SPLASH);
}

// returns true if damage was applied
bool hurtPlayer(float dmg, float srcX, float pl[], int pli[], float gf[], int gi[], int sfxQ[])
{
    if (pli[PI_STATE] == PS_DEAD || pl[P_INVUL] > 0 || pl[P_DASHT] > 0) return false;
    if (pli[PI_SPACT] && gi[GI_FIGHTER] == FT_LIGER) return false;      // Wild Pounce: invulnerable
    if (gi[GI_AUTOPLAY] == 2) return false;    // test harness: god mode
    if (pl[P_BARRIER] > 0)                     // clue-terminal barrier soaks one hit
    {
        pl[P_BARRIER] = 0;
        pl[P_INVUL] = 0.8f;
        pushSfx(gi, sfxQ, S_BLOCK);
        return false;
    }
    dmg *= diffDamage(gi[GI_DIFF]);
    dmg *= fighterArmor(gi[GI_FIGHTER]);
    if (pl[P_SHIELD] > 0) dmg *= 0.25f;
    pl[P_HP] -= dmg;
    gf[G_REDFLASH] = 0.25f;
    if (pl[P_HP] <= 0.5f)
    {
        killPlayer(pl, pli, gf, gi, sfxQ, false);
        return true;
    }
    pl[P_INVUL] = 1.2f;
    pl[P_HURT] = 0.3f;
    float cx = pl[P_X] + pl[P_W] / 2;
    float away = cx < srcX ? -1.0f : 1.0f;
    pl[P_VX] = away * 6.5f;
    pl[P_VY] = -6.5f;
    pl[P_ATK] = 0;
    pli[PI_GROUND] = 0;
    if (pli[PI_STATE] == PS_CLIMB || pli[PI_STATE] == PS_SWING)
    {
        pli[PI_STATE] = PS_NORMAL;
        pl[P_ROPECD] = 0.5f;
        pl[P_LADCD] = 0.4f;
    }
    pushSfx(gi, sfxQ, S_HURT);
    return true;
}

// ---------------------------------------------------------------- level-object hits
enum ObjHit { OH_WHIP, OH_BULLET, OH_LASH, OH_BLAST };

// A strike / shot / lash / blast meets the level objects.  For OH_BLAST, (x, y) is the centre and w the
// radius.  Fuse-boxes break (1 coin + a stun flash on nearby enemies), cinder-crates break to the lash or a
// blast (1 coin), clue terminals are hacked by the whip or a bullet (2 coins the first time + a 1-hit barrier,
// once per life).  Returns true when a bullet should stop.
bool hitObjects(float x, float y, float w, float h, int how, float pl[], float en[][EF_COUNT], int eni[][EI_COUNT],
                float ob[][OB_COUNT], int obi[][OBI_COUNT], char** lvl, float it[][IF_COUNT], int iti[][II_COUNT],
                float fx[][XF_COUNT], int fxi[][XI_COUNT], int gi[], int sfxQ[])
{
    bool stop = false;
    if (how == OH_BLAST) { float r = w; x -= r; y -= r; w = 2 * r; h = 2 * r; }
    for (int k = 0; k < gi[GI_NOB]; k++)
    {
        if (!obi[k][OBI_ON]) continue;
        int kind = obi[k][OBI_KIND];
        if (!overlap(x, y, w, h, ob[k][OB_X], ob[k][OB_Y], ob[k][OB_W], ob[k][OB_H])) continue;
        float cx = ob[k][OB_X] + ob[k][OB_W] / 2, cy = ob[k][OB_Y] + ob[k][OB_H] / 2;
        if (kind == LO_FUSE && obi[k][OBI_STATE] == 0)
        {
            obi[k][OBI_STATE] = 2;
            dropCoins(it, iti, cx, cy, 1, 9.0f);
            for (int e = 0; e < MAX_EN; e++)
            {
                if (!eni[e][EI_ON] || isBigBoss(eni[e][EI_TYPE])) continue;
                float ex = en[e][E_X] + en[e][E_W] / 2, ey = en[e][E_Y] + en[e][E_H] / 2;
                if ((ex - cx) * (ex - cx) + (ey - cy) * (ey - cy) < 96.0f * 96.0f)
                {
                    en[e][E_STUN] = 0.5f;
                    en[e][E_FLASH] = 0.12f;
                }
            }
            fxBurst(fx, fxi, FX_SPARK, cx, cy);
            fxBurst(fx, fxi, FX_EXPLO, cx, cy);
            pushSfx(gi, sfxQ, S_ZAP);
            stop = true;
        }
        else if (kind == LO_CRATE && obi[k][OBI_STATE] != 2 && (how == OH_LASH || how == OH_BLAST))
        {
            int r = floorDiv(ob[k][OB_PY], CELL), c = floorDiv(ob[k][OB_PX], CELL);
            if (r >= 0 && r < ROWS) lvl[r][c] = '.';
            obi[k][OBI_STATE] = 2;
            ob[k][OB_T] = 3.0f;
            ob[k][OB_ANG] = 0;
            ob[k][OB_Y] = ROWS * CELL + 200.0f;          // smashed, not falling
            dropCoins(it, iti, cx, cy, 1, 9.0f);
            for (int q = 0; q < 5; q++)
                spawnFx(fx, fxi, FX_DEBRIS, cx + q * 8 - 16, cy, (q - 2) * 1.5f, -4.0f - q % 2, 0.8f, 0, 0, 1);
            pushSfx(gi, sfxQ, S_CRUMBLE);
        }
        else if (kind == LO_TERMINAL && obi[k][OBI_STATE] == 0 && (how == OH_WHIP || how == OH_BULLET))
        {
            obi[k][OBI_STATE] = 2;                       // spent for this life
            pl[P_BARRIER] = 1;
            if (ob[k][OB_ANG] == 0) { ob[k][OB_ANG] = 1; awardCoins(gi, sfxQ, fx, fxi, cx, ob[k][OB_Y] - 20, 2); }
            popupMsg(fx, fxi, cx, ob[k][OB_Y] - 40, MSG_HACK, FC_CYAN);
            pushSfx(gi, sfxQ, S_POWER);
            stop = true;
        }
    }
    return stop;
}

void explode(float x, float y, float radius, float dmg, char** lvl, float** tileT, int cols, float pl[],
             int pli[], float en[][EF_COUNT], int eni[][EI_COUNT], float pr[][RF_COUNT], int pri[][RI_COUNT],
             float fx[][XF_COUNT], int fxi[][XI_COUNT], float it[][IF_COUNT], int iti[][II_COUNT], float gf[],
             int gi[], int sfxQ[], int nadeId, float ob[][OB_COUNT], int obi[][OBI_COUNT])
{
    hitObjects(x, y, radius, 0, OH_BLAST, pl, en, eni, ob, obi, lvl, it, iti, fx, fxi, gi, sfxQ);
    fxBurst(fx, fxi, FX_EXPLO, x, y);
    for (int k = 0; k < 3; k++)
        spawnFx(fx, fxi, FX_EXPLO, x + randf(-40, 40), y + randf(-40, 30), 0, 0, 0.5f, 0, 0, 1);
    pushSfx(gi, sfxQ, S_EXPLODE);
    addShake(gf, 0.35f);
    for (int i = 0; i < MAX_EN; i++)
    {
        if (!eni[i][EI_ON] || eni[i][EI_NADEID] == nadeId) continue;
        float ex = en[i][E_X] + en[i][E_W] / 2, ey = en[i][E_Y] + en[i][E_H] / 2;
        float dx = fabs(ex - x) - en[i][E_W] / 2, dy = fabs(ey - y) - en[i][E_H] / 2;
        if (dx < 0) dx = 0;
        if (dy < 0) dy = 0;
        if (dx * dx + dy * dy <= radius * radius)
        {
            eni[i][EI_NADEID] = nadeId;
            if (!reaperGuardBlocks(i, x, en, eni, fx, fxi, gi, sfxQ))
                damageEnemy(i, dmg, pl, pli, en, eni, fx, fxi, it, iti, gf, gi, sfxQ);
        }
    }
    for (int i = 0; i < MAX_PR; i++)
        if (pri[i][RI_ON] && pri[i][RI_ENEMY] && pri[i][RI_TYPE] != PT_WAVE && pri[i][RI_TYPE] != PT_TENTACLE &&
            pri[i][RI_TYPE] != PT_SPIKE)
        {
            float px = pr[i][R_X] + pr[i][R_W] / 2, py = pr[i][R_Y] + pr[i][R_H] / 2;
            if ((px - x) * (px - x) + (py - y) * (py - y) < radius * radius) pri[i][RI_ON] = 0;
        }
    int r0 = floorDiv(y - radius, CELL), r1 = floorDiv(y + radius, CELL);
    int c0 = floorDiv(x - radius, CELL), c1 = floorDiv(x + radius, CELL);
    for (int r = r0; r <= r1; r++)
        for (int c = c0; c <= c1; c++)
            if (r >= 0 && r < ROWS && c >= 0 && c < cols && lvl[r][c] == 'V') cutVine(lvl, tileT, r, c, fx, fxi, gi, sfxQ);
}

#endif
