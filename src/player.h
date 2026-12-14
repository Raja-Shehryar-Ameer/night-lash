// ============================================================================
//  player.h  -  movement (run/jump/duck/crouch-walk/ladders/rope swing/dash)
//               and weapons (laser whip, .44 magnum, grenades, arc lash)
// ============================================================================
#ifndef NL_PLAYER_H
#define NL_PLAYER_H
#include "projectiles.h"

bool pressed(const int keys[], const int prev[], int k) { return keys[k] && !prev[k]; }

bool ladderAtBody(char** lvl, int cols, float x, float y, float w, float h)
{
    int c = floorDiv(x + w / 2, CELL);
    int r0 = floorDiv(y + 10, CELL), r1 = floorDiv(y + h - 4, CELL);
    for (int r = r0; r <= r1; r++)
        if (cellAt(lvl, cols, r, c) == 'H') return true;
    return false;
}

bool ladderBelowFeet(char** lvl, int cols, float x, float y, float w, float h)
{
    int c = floorDiv(x + w / 2, CELL);
    int r = floorDiv(y + h + 2, CELL);
    return cellAt(lvl, cols, r, c) == 'H';
}

float handY(float pl[], int pli[])
{
    float feet = pl[P_Y] + pl[P_H];
    return pli[PI_CROUCH] ? feet - 34 : feet - 58;
}

void setCrouch(float pl[], int pli[], int on)
{
    if (on && !pli[PI_CROUCH])
    {
        pli[PI_CROUCH] = 1;
        pl[P_Y] += PH_STAND - PH_CROUCH;
        pl[P_H] = PH_CROUCH;
    }
    else if (!on && pli[PI_CROUCH])
    {
        pli[PI_CROUCH] = 0;
        pl[P_Y] -= PH_STAND - PH_CROUCH;
        pl[P_H] = PH_STAND;
    }
}

void resetPlayerForLife(float pl[], int pli[])
{
    pli[PI_STATE] = PS_NORMAL;
    pli[PI_CROUCH] = 0;
    pli[PI_GROUND] = 0;
    pli[PI_ROPE] = -1;
    pli[PI_LIFT] = -1;
    pli[PI_DJUSED] = 0;
    pli[PI_CHARGED] = 0;
    pl[P_W] = PW_STAND;
    pl[P_H] = PH_STAND;
    pl[P_X] = pl[P_RESX] - PW_STAND / 2.0f;
    pl[P_Y] = pl[P_RESY] - PH_STAND;
    pl[P_VX] = 0;
    pl[P_VY] = 0;
    pl[P_ATK] = 0;
    pl[P_ATKCD] = 0.2f;
    pl[P_HURT] = 0;
    pl[P_DASHT] = 0;
    pl[P_DASHCD] = 0;
    pl[P_CHARGE] = 0;
    pl[P_DROP] = 0;
    pl[P_ROPECD] = 0;
    pl[P_LADCD] = 0;
    pl[P_INVUL] = 2.0f;
    pl[P_COYOTE] = 0;
    pl[P_JBUF] = 0;
    pl[P_ABUF] = 0;
    pl[P_MSGCD] = 0;
    pl[P_LAUNCH] = 0;
    pl[P_BUMP] = 0;
    pl[P_BARRIER] = 0;
    pli[PI_SPACT] = 0;
    pl[P_SPT] = 0;
    pl[P_SPCD] = 0;
}

void playerAttack(const int keys[], const int prev[], float pl[], int pli[], float pr[][RF_COUNT],
                  int pri[][RI_COUNT], float fx[][XF_COUNT], int fxi[][XI_COUNT], int gi[], int sfxQ[])
{
    float face = pl[P_FACE];
    float feet = pl[P_Y] + pl[P_H];
    float cx = pl[P_X] + pl[P_W] / 2;
    int weapon = pli[PI_WEAPON];

    // ---- Arc Lash (bonus ability): hold attack with the whip, release when charged
    if (pli[PI_ABIL] && weapon == W_WHIP)
    {
        if (keys[K_ATTACK])          // charges from the moment it is pressed (0.6 s, as the HUD meter shows)
        {
            pl[P_CHARGE] += DT;
            if (pl[P_CHARGE] >= 0.6f && !pli[PI_CHARGED])
            {
                pli[PI_CHARGED] = 1;
                pushSfx(gi, sfxQ, S_CHARGED);
            }
        }
        if (!keys[K_ATTACK] && prev[K_ATTACK])
        {
            if (pli[PI_CHARGED])
            {
                float bx = face > 0 ? pl[P_X] + pl[P_W] + 20 : pl[P_X] - 20;
                spawnProj(pr, pri, gi, PT_LASH, 0, bx, handY(pl, pli), face * 11.0f, 0, 48, 64, 0.8f,
                          30 * fighterMelee(gi[GI_FIGHTER]));
                pushSfx(gi, sfxQ, S_LASH);
                pl[P_ATK] = 0.30f;
                pl[P_ATKCD] = 0.40f;
                pli[PI_ATKTYPE] = W_WHIP;
                gi[GI_SERIAL]++;
                pli[PI_SWINGID] = gi[GI_SERIAL];
            }
            pl[P_CHARGE] = 0;
            pli[PI_CHARGED] = 0;
        }
    }
    else
    {
        pl[P_CHARGE] = 0;
        pli[PI_CHARGED] = 0;
    }

    // attack buffer: a press made in the last 0.15 s of the cool-down fires as soon as it ends
    bool want = pressed(keys, prev, K_ATTACK);
    if (want && pl[P_ATKCD] > 0)
    {
        if (pl[P_ATKCD] <= 0.15f) pl[P_ABUF] = 0.15f;
        return;
    }
    if (!want && !(pl[P_ABUF] > 0 && pl[P_ATKCD] <= 0)) return;
    if (pl[P_ATKCD] > 0) return;
    pl[P_ABUF] = 0;
    if (weapon == W_WHIP)
    {
        pl[P_ATK] = 0.30f;
        pl[P_ATKCD] = 0.34f;
        pli[PI_ATKTYPE] = W_WHIP;
        gi[GI_SERIAL]++;
        pli[PI_SWINGID] = gi[GI_SERIAL];
        pushSfx(gi, sfxQ, S_WHIP);
    }
    else if (weapon == W_GUN)
    {
        if (pli[PI_AMMO] > 0)
        {
            pli[PI_AMMO]--;
            pl[P_ATK] = 0.20f;
            pl[P_ATKCD] = 0.28f;
            pli[PI_ATKTYPE] = W_GUN;
            float bx = face > 0 ? pl[P_X] + pl[P_W] + 14 : pl[P_X] - 14;
            float by = pli[PI_CROUCH] ? feet - 36 : feet - 62;
            float dmg = pl[P_BOOST] > 0 ? 20.0f : 10.0f;
            spawnProj(pr, pri, gi, PT_BULLET, 0, bx, by, face * fighterShotSpeed(gi[GI_FIGHTER]), 0, 28, 10, 3.0f, dmg);
            spawnFx(fx, fxi, FX_MUZZLE, bx + face * 10, by, 0, 0, 0.08f, 0, 0, face > 0 ? 1 : -1);
            pushSfx(gi, sfxQ, S_SHOOT);
            if (pli[PI_AMMO] == 0)
            {
                // last round: hand straight back to the whip so the next press is never a dead click
                pli[PI_WEAPON] = W_WHIP;
                pl[P_MSGCD] = 1.0f;
                popupMsg(fx, fxi, cx, pl[P_Y] - 10, MSG_GUNEMPTY, FC_ORANGE);
            }
        }
        else
        {
            // dry fire (only reachable by selecting the empty Magnum with the 2 key):
            // one click per press, but the pop-up at most once a second, then fall back to the whip
            pl[P_ATKCD] = 0.25f;
            pushSfx(gi, sfxQ, S_CLICK);
            if (pl[P_MSGCD] <= 0)
            {
                pl[P_MSGCD] = 1.0f;
                popupMsg(fx, fxi, cx, pl[P_Y] - 10, MSG_NOAMMO, FC_RED);
            }
            pli[PI_WEAPON] = W_WHIP;
        }
    }
    else
    {
        if (pli[PI_NADES] > 0)
        {
            pli[PI_NADES]--;
            pl[P_ATK] = 0.30f;
            pl[P_ATKCD] = 0.55f;
            pli[PI_ATKTYPE] = W_NADE;
            float bx = cx + face * 22;
            float by = pli[PI_CROUCH] ? feet - 40 : feet - 72;
            spawnProj(pr, pri, gi, PT_NADE, 0, bx, by, face * 7.0f + pl[P_VX] * 0.35f, pli[PI_CROUCH] ? -4.0f : -9.0f,
                      20, 20, 1.6f, 40);
            pushSfx(gi, sfxQ, S_THROW);
            if (pli[PI_NADES] == 0)
            {
                pli[PI_WEAPON] = pli[PI_AMMO] > 0 ? W_GUN : W_WHIP;
                pl[P_MSGCD] = 1.0f;
                popupMsg(fx, fxi, cx, pl[P_Y] - 10, MSG_NADEEMPTY, FC_ORANGE);
            }
        }
        else
        {
            pl[P_ATKCD] = 0.25f;
            pushSfx(gi, sfxQ, S_CLICK);
            if (pl[P_MSGCD] <= 0)
            {
                pl[P_MSGCD] = 1.0f;
                popupMsg(fx, fxi, cx, pl[P_Y] - 10, MSG_NONADES, FC_RED);
            }
            pli[PI_WEAPON] = pli[PI_AMMO] > 0 ? W_GUN : W_WHIP;
        }
    }
}

// next weapon in the Q / Tab cycle, skipping weapons that have nothing to fire
int nextWeapon(int pli[])
{
    for (int k = 1; k <= 3; k++)
    {
        int w = (pli[PI_WEAPON] + k) % 3;
        if (w == W_WHIP || (w == W_GUN && pli[PI_AMMO] > 0) || (w == W_NADE && pli[PI_NADES] > 0)) return w;
    }
    return W_WHIP;
}

// true when falling straight down from (x, feetY) ends in a pit, water, acid or spikes
bool deadlyBelow(char** lvl, int cols, float x, float feetY)
{
    int c = floorDiv(x, CELL);
    for (int r = floorDiv(feetY + 1, CELL); r < ROWS; r++)
    {
        if (r < 0) continue;
        char ch = cellAt(lvl, cols, r, c);
        if (ch == 'W' || ch == 'G' || ch == '^') return true;
        if (supportAt(lvl, cols, r, c)) return false;
    }
    return true;
}

bool headroomToStand(char** lvl, int cols, float pl[])
{
    return !solidOverlap(lvl, cols, pl[P_X], pl[P_Y] + pl[P_H] - PH_STAND, pl[P_W], PH_STAND);
}

// ============================================================================
//  Fighter specials (K_SPECIAL).  Each fighter has his own; all are deterministic.
//   QUINN     SHOCK LASH      electric ring r 220: stun 1.5 s (bosses 0.5 s) + 10 dmg          cd 7 s
//   LIGER     WILD POUNCE     4-tile low leap-dash, invulnerable; first hit 30 dmg; kill = half cd back  cd 5 s
//   BRILLANTE QUAKE STOMP     slam (or dive + slam): shockwave +-3 tiles, 35 dmg, knock-back     cd 7 s
//   MEPISTO   SHADOW STEP     teleport <= 3 tiles to the farthest safe spot, 2.5 s decoy         cd 6 s
//   CAO CAO   WARLORD'S WAVE  hold 0.4 s, release: piercing crescent, 45 dmg, blocks shots       cd 8 s
// PI_SPACT is 1 while a special is "on" (pose / pounce / dive / decoy alive / charging); P_SPT is its timer.
// ============================================================================
float fighterSpecialCooldown(int f)
{
    const float cd[FT_COUNT] = { 7.0f, 5.0f, 7.0f, 6.0f, 8.0f };
    return cd[clampi(f, 0, FT_COUNT - 1)];
}

// a special's strike on one enemy: the Reaper's guard blocks it from the front, boss windows still apply
bool specialHit(int e, float dmg, float fromX, float pl[], int pli[], float en[][EF_COUNT], int eni[][EI_COUNT],
                float fx[][XF_COUNT], int fxi[][XI_COUNT], float it[][IF_COUNT], int iti[][II_COUNT], float gf[], int gi[],
                int sfxQ[])
{
    if (reaperGuardBlocks(e, fromX, en, eni, fx, fxi, gi, sfxQ)) return false;
    return damageEnemy(e, dmg, pl, pli, en, eni, fx, fxi, it, iti, gf, gi, sfxQ);
}

// nearest-point distance from (x, y) to an enemy's box
float distToEnemy(int e, float en[][EF_COUNT], float x, float y)
{
    float nx = clampf(x, en[e][E_X], en[e][E_X] + en[e][E_W]), ny = clampf(y, en[e][E_Y], en[e][E_Y] + en[e][E_H]);
    return sqrt((nx - x) * (nx - x) + (ny - y) * (ny - y));
}

void shockLash(float pl[], int pli[], float en[][EF_COUNT], int eni[][EI_COUNT], float fx[][XF_COUNT], int fxi[][XI_COUNT],
               float it[][IF_COUNT], int iti[][II_COUNT], float gf[], int gi[], int sfxQ[])
{
    float cx = pl[P_X] + pl[P_W] / 2, cy = pl[P_Y] + pl[P_H] / 2;
    spawnFx(fx, fxi, FX_RING, cx, cy, 0, 0, 0.35f, 220, FC_CYAN, 1);
    pushSfx(gi, sfxQ, S_ZAP);
    addShake(gf, 0.15f);
    for (int e = 0; e < MAX_EN; e++)
    {
        if (!eni[e][EI_ON] || distToEnemy(e, en, cx, cy) > 220) continue;
        if (specialHit(e, 10, cx, pl, pli, en, eni, fx, fxi, it, iti, gf, gi, sfxQ) && eni[e][EI_ON])
        {
            float s = isBigBoss(eni[e][EI_TYPE]) ? 0.5f : 1.5f;
            if (en[e][E_STUN] < s) en[e][E_STUN] = s;
        }
    }
}

// Brillante's landing slam: ground shockwave 3 tiles each way at the feet
void quakeSlam(float pl[], int pli[], float en[][EF_COUNT], int eni[][EI_COUNT], float ob[][OB_COUNT], int obi[][OBI_COUNT],
               char** lvl, float fx[][XF_COUNT], int fxi[][XI_COUNT], float it[][IF_COUNT], int iti[][II_COUNT], float gf[],
               int gi[], int sfxQ[])
{
    float cx = pl[P_X] + pl[P_W] / 2, feet = pl[P_Y] + pl[P_H];
    spawnFx(fx, fxi, FX_QUAKE, cx, feet, 0, 0, 0.4f, 192, FC_ORANGE, 1);
    pushSfx(gi, sfxQ, S_EXPLODE);
    addShake(gf, 0.4f);
    hitObjects(cx - 192, feet - 80, 384, 80, OH_LASH, pl, en, eni, ob, obi, lvl, it, iti, fx, fxi, gi, sfxQ);
    for (int e = 0; e < MAX_EN; e++)
    {
        if (!eni[e][EI_ON] || !overlap(cx - 192, feet - 96, 384, 100, en[e][E_X], en[e][E_Y], en[e][E_W], en[e][E_H])) continue;
        float away = en[e][E_X] + en[e][E_W] / 2 < cx ? -1.0f : 1.0f;
        if (specialHit(e, 35, cx, pl, pli, en, eni, fx, fxi, it, iti, gf, gi, sfxQ) && eni[e][EI_ON] &&
            !isBigBoss(eni[e][EI_TYPE]))
        {
            // knock-back: shoved 48 px away through the collision sweep (never into a wall) and popped up
            int li;
            float lfDummy[1][LF_COUNT];
            int lfiDummy[1][LI_COUNT];
            moveBox(lvl, gi[GI_COLS], en[e][E_X], en[e][E_Y], en[e][E_W], en[e][E_H], away * 48.0f, 0, false, true,
                    lfDummy, lfiDummy, 0, li);
            en[e][E_VY] = -6.0f;
            eni[e][EI_GROUND] = 0;
        }
    }
}

// Mepisto: the farthest safe spot up to 3 tiles ahead.  Walks the path in 8 px steps: stops at the first
// solid tile (never passes through one); a spot is safe if the body is clear and nothing deadly is below.
bool shadowSpot(char** lvl, int cols, float pl[], float& outX)
{
    float face = pl[P_FACE] > 0 ? 1.0f : -1.0f;
    float best = -1;
    for (int d = 8; d <= 192; d += 8)
    {
        float nx = pl[P_X] + face * d;
        if (nx < 0 || nx + pl[P_W] > cols * CELL) break;
        // a wall: stop here.  1 px of margin each side, because solidOverlap tolerates 0.5 px and the sweep
        // in moveBox assumes the body starts outside every wall (found by the specials fuzz on Linux)
        if (solidOverlap(lvl, cols, nx - 1, pl[P_Y] - 1, pl[P_W] + 2, pl[P_H] + 1)) break;
        bool hazard = false;
        int r0 = floorDiv(pl[P_Y], CELL), r1 = floorDiv(pl[P_Y] + pl[P_H] - 1, CELL);
        int c0 = floorDiv(nx, CELL), c1 = floorDiv(nx + pl[P_W] - 1, CELL);
        for (int r = r0; r <= r1; r++)
            for (int c = c0; c <= c1; c++)
            {
                char ch = cellAt(lvl, cols, r, c);
                if (ch == 'W' || ch == 'G' || ch == '^') hazard = true;
            }
        float feet = pl[P_Y] + pl[P_H];
        if (hazard || deadlyBelow(lvl, cols, nx + 2, feet) || deadlyBelow(lvl, cols, nx + pl[P_W] - 2, feet)) continue;
        best = nx;
    }
    if (best < 0) return false;
    outX = best;
    return true;
}

// starts / runs the special (called from the NORMAL state of updatePlayer, before movement)
void playerSpecial(const int keys[], const int prev[], float pl[], int pli[], float en[][EF_COUNT], int eni[][EI_COUNT],
                   float pr[][RF_COUNT], int pri[][RI_COUNT], float fx[][XF_COUNT], int fxi[][XI_COUNT],
                   float it[][IF_COUNT], int iti[][II_COUNT], float ob[][OB_COUNT], int obi[][OBI_COUNT], float gf[],
                   int gi[], int sfxQ[], char** lvl, int cols)
{
    int f = gi[GI_FIGHTER];
    float face = pl[P_FACE] > 0 ? 1.0f : -1.0f;
    float cx = pl[P_X] + pl[P_W] / 2, feet = pl[P_Y] + pl[P_H];
    if (pli[PI_SPACT])
    {
        if (f == FT_QUINN || f == FT_MEPISTO || f == FT_LIGER)
        {
            pl[P_SPT] -= DT;
            if (pl[P_SPT] <= 0)
            {
                pli[PI_SPACT] = 0;
                pl[P_SPT] = 0;
                if (f == FT_LIGER) pl[P_VX] = clampf(pl[P_VX], -5.0f, 5.0f);   // the leap ends crisply (~4 tiles)
            }
        }
        else if (f == FT_BRILLANTE && pl[P_SPT] > 0)          // slam pose after a grounded stomp
        {
            pl[P_SPT] -= DT;
            if (pl[P_SPT] <= 0) { pli[PI_SPACT] = 0; pl[P_SPT] = 0; }
        }
        else if (f == FT_CAOCAO)                              // charging: release after 0.4 s fires the wave
        {
            if (keys[K_SPECIAL]) pl[P_SPT] += DT;
            else
            {
                if (pl[P_SPT] >= 0.4f)
                {
                    float bx = face > 0 ? pl[P_X] + pl[P_W] + 30 : pl[P_X] - 30;
                    spawnProj(pr, pri, gi, PT_CRESCENT, 0, bx, pl[P_Y] + pl[P_H] / 2, face * 12.0f, 0, 64, 120, 2.0f, 45);
                    pl[P_SPCD] = fighterSpecialCooldown(f);
                    pushSfx(gi, sfxQ, S_LASH);
                    addShake(gf, 0.12f);
                }
                pli[PI_SPACT] = 0;
                pl[P_SPT] = 0;
            }
        }
        return;
    }
    if (!pressed(keys, prev, K_SPECIAL) || pl[P_SPCD] > 0 || pl[P_DASHT] > 0) return;
    if (f == FT_QUINN)
    {
        shockLash(pl, pli, en, eni, fx, fxi, it, iti, gf, gi, sfxQ);
        pli[PI_SPACT] = 1;
        pl[P_SPT] = 0.35f;
        pl[P_SPCD] = fighterSpecialCooldown(f);
    }
    else if (f == FT_LIGER)
    {
        if (pli[PI_CROUCH] && !headroomToStand(lvl, cols, pl)) return;
        setCrouch(pl, pli, 0);
        pli[PI_SPACT] = 1;
        pl[P_SPT] = 0.3f;
        pl[P_SPY] = 0;                                     // no enemy hit yet
        pl[P_VY] = pli[PI_GROUND] ? -6.0f : fminf(pl[P_VY], -3.0f);
        pl[P_LAUNCH] = 0.3f;
        pli[PI_GROUND] = 0;
        pl[P_SPCD] = fighterSpecialCooldown(f);
        pushSfx(gi, sfxQ, S_DASH);
    }
    else if (f == FT_BRILLANTE)
    {
        pl[P_SPCD] = fighterSpecialCooldown(f);
        pli[PI_SPACT] = 1;
        if (pli[PI_GROUND]) { quakeSlam(pl, pli, en, eni, ob, obi, lvl, fx, fxi, it, iti, gf, gi, sfxQ); pl[P_SPT] = 0.25f; }
        else { pl[P_SPT] = 0; pl[P_VX] = 0; pl[P_VY] = 16.0f; pushSfx(gi, sfxQ, S_DASH); }    // dive
    }
    else if (f == FT_MEPISTO)
    {
        float nx;
        if (!shadowSpot(lvl, cols, pl, nx)) { pushSfx(gi, sfxQ, S_CLICK); return; }
        pl[P_SPX] = cx;                                    // the decoy stays where you stood
        pl[P_SPY] = feet;
        spawnFx(fx, fxi, FX_POOF, cx, feet - 44, 0, 0, 0.4f, 0, 0, 1);
        pl[P_X] = nx;
        spawnFx(fx, fxi, FX_POOF, nx + pl[P_W] / 2, feet - 44, 0, 0, 0.4f, 0, 0, 1);
        pli[PI_SPACT] = 1;
        pl[P_SPT] = 2.5f;
        pl[P_SPCD] = fighterSpecialCooldown(f);
        pushSfx(gi, sfxQ, S_BLINK);
    }
    else if (f == FT_CAOCAO)
    {
        pli[PI_SPACT] = 1;                                 // start charging (no cooldown until it fires)
        pl[P_SPT] = 0;
        pushSfx(gi, sfxQ, S_CHARGED);
    }
}

// Wild Pounce contact: the first enemy touched takes 30; a kill gives half the cool-down back
void pounceHits(float pl[], int pli[], float en[][EF_COUNT], int eni[][EI_COUNT], float fx[][XF_COUNT], int fxi[][XI_COUNT],
                float it[][IF_COUNT], int iti[][II_COUNT], float gf[], int gi[], int sfxQ[])
{
    if (pl[P_SPY] != 0) return;
    for (int e = 0; e < MAX_EN; e++)
    {
        if (!eni[e][EI_ON] || !overlap(pl[P_X], pl[P_Y], pl[P_W], pl[P_H], en[e][E_X], en[e][E_Y], en[e][E_W], en[e][E_H]))
            continue;
        pl[P_SPY] = 1;
        bool boss = isBigBoss(eni[e][EI_TYPE]);
        if (specialHit(e, 30, pl[P_X] + pl[P_W] / 2, pl, pli, en, eni, fx, fxi, it, iti, gf, gi, sfxQ) &&
            (!eni[e][EI_ON] || (boss && eni[e][EI_STATE] == 99)))
            pl[P_SPCD] = fmaxf(0, pl[P_SPCD] - fighterSpecialCooldown(FT_LIGER) / 2);
        if (gf[G_HITSTOP] < 0.06f) gf[G_HITSTOP] = 0.06f;
        return;
    }
}


// whip hit-box resolution (enemies, enemy shots, vines)
void whipHits(float pl[], int pli[], float en[][EF_COUNT], int eni[][EI_COUNT], float pr[][RF_COUNT],
              int pri[][RI_COUNT], float fx[][XF_COUNT], int fxi[][XI_COUNT], float it[][IF_COUNT],
              int iti[][II_COUNT], float gf[], int gi[], int sfxQ[], char** lvl, float** tileT, int cols,
              float ob[][OB_COUNT], int obi[][OBI_COUNT])
{
    if (pli[PI_ATKTYPE] != W_WHIP || pl[P_ATK] <= 0) return;
    float el = 0.30f - pl[P_ATK];
    if (el < 0.06f || el > 0.21f) return;
    float face = pl[P_FACE];
    float hy = handY(pl, pli);
    float reach = fighterReach(gi[GI_FIGHTER]);
    float wx = face > 0 ? pl[P_X] + pl[P_W] - 4 : pl[P_X] - reach + 4;
    // tall enough to reach low crawlers from a standing strike (spec: one whip hit kills them)
    float wy = hy - 24, ww = reach, wh = 24 + (pl[P_Y] + pl[P_H] - hy);
    float pcx = pl[P_X] + pl[P_W] / 2;
    for (int e = 0; e < MAX_EN; e++)
    {
        if (!eni[e][EI_ON] || eni[e][EI_HITID] == pli[PI_SWINGID]) continue;
        if (overlap(wx, wy, ww, wh, en[e][E_X], en[e][E_Y], en[e][E_W], en[e][E_H]))
        {
            eni[e][EI_HITID] = pli[PI_SWINGID];
            if (reaperGuardBlocks(e, pcx, en, eni, fx, fxi, gi, sfxQ)) continue;
            if (damageEnemy(e, 20 * fighterMelee(gi[GI_FIGHTER]), pl, pli, en, eni, fx, fxi, it, iti, gf, gi, sfxQ))
            {
                // hit-stop: freeze the action for a few frames so the crack of the whip lands
                float stop = eni[e][EI_ON] ? 0.05f : 0.075f;
                if (gf[G_HITSTOP] < stop) gf[G_HITSTOP] = stop;
                addShake(gf, 0.08f);
            }
        }
    }
    for (int k = 0; k < MAX_PR; k++)
    {
        if (!pri[k][RI_ON] || !pri[k][RI_ENEMY] || pri[k][RI_TYPE] == PT_WAVE || pri[k][RI_TYPE] == PT_TENTACLE ||
            pri[k][RI_TYPE] == PT_SPIKE) continue;
        if (overlap(wx, wy, ww, wh, pr[k][R_X], pr[k][R_Y], pr[k][R_W], pr[k][R_H]))
        {
            pri[k][RI_ON] = 0;
            fxBurst(fx, fxi, FX_SPARK, pr[k][R_X] + pr[k][R_W] / 2, pr[k][R_Y] + pr[k][R_H] / 2);
            pushSfx(gi, sfxQ, S_BLOCK);
        }
    }
    hitObjects(wx, wy, ww, wh, OH_WHIP, pl, en, eni, ob, obi, lvl, it, iti, fx, fxi, gi, sfxQ);
    int r0 = floorDiv(wy, CELL), r1 = floorDiv(wy + wh, CELL);
    int c0 = floorDiv(wx, CELL), c1 = floorDiv(wx + ww, CELL);
    for (int r = r0; r <= r1; r++)
        for (int c = c0; c <= c1; c++)
            if (r >= 0 && r < ROWS && c >= 0 && c < cols && lvl[r][c] == 'V') cutVine(lvl, tileT, r, c, fx, fxi, gi, sfxQ);
}

void tryGrabRope(float pl[], int pli[], float rp[][OF_COUNT], int nRope, int gi[], int sfxQ[])
{
    float hx = pl[P_X] + pl[P_W] / 2, hy = pl[P_Y] + 4;
    for (int k = 0; k < nRope; k++)
    {
        float ax = rp[k][O_AX], ay = rp[k][O_AY], len = rp[k][O_LEN], ang = rp[k][O_ANG];
        float dx = sin(ang), dy = cos(ang);
        float t = (hx - ax) * dx + (hy - ay) * dy;          // projection along rope
        if (t < 40 || t > len + 10) continue;
        float px = ax + dx * t, py = ay + dy * t;
        float dist = sqrt((hx - px) * (hx - px) + (hy - py) * (hy - py));
        if (dist > 30) continue;
        float d = clampf(t, 70, len);
        pli[PI_STATE] = PS_SWING;
        pli[PI_ROPE] = k;
        setCrouch(pl, pli, 0);
        pl[P_SWLEN] = d;
        pl[P_SWANG] = ang;
        pl[P_SWOMG] = clampf((pl[P_VX] * cos(ang) - pl[P_VY] * sin(ang)) / d, -0.07f, 0.07f);
        pl[P_VX] = 0;
        pl[P_VY] = 0;
        pli[PI_DJUSED] = 0;
        pushSfx(gi, sfxQ, S_GRAB);
        return;
    }
}

void updatePlayer(const int keys[], const int prev[], float pl[], int pli[], float en[][EF_COUNT],
                  int eni[][EI_COUNT], float pr[][RF_COUNT], int pri[][RI_COUNT], float fx[][XF_COUNT],
                  int fxi[][XI_COUNT], float it[][IF_COUNT], int iti[][II_COUNT], float gf[], int gi[], int sfxQ[],
                  char** lvl, float** tileT, int cols, float lf[][LF_COUNT], int lfi[][LI_COUNT],
                  float rp[][OF_COUNT], float ob[][OB_COUNT], int obi[][OBI_COUNT])
{
    int nLift = gi[GI_NLIFT];
    int li = -1;
    // ------------------------------------------------------------ dead
    if (pli[PI_STATE] == PS_DEAD)
    {
        pl[P_DEADT] += DT;
        if (pl[P_Y] < ROWS * CELL + 200)
        {
            pl[P_VY] += 0.6f;
            if (pl[P_VY] > 14) pl[P_VY] = 14;
            if (pl[P_Y] < ROWS * CELL)
            {
                int f = moveBox(lvl, cols, pl[P_X], pl[P_Y], pl[P_W], pl[P_H], 0, pl[P_VY], false, true, lf, lfi,
                                nLift, li);
                if (f & MV_LAND) pl[P_VY] = 0;
            }
            else pl[P_Y] += pl[P_VY];
        }
        return;
    }

    // ------------------------------------------------------------ timers
    float* timers[] = { &pl[P_INVUL], &pl[P_ATK], &pl[P_ATKCD], &pl[P_COYOTE], &pl[P_JBUF], &pl[P_HURT],
                        &pl[P_ROPECD], &pl[P_LADCD], &pl[P_DASHCD], &pl[P_SHIELD], &pl[P_BOOST], &pl[P_SLOW],
                        &pl[P_DROP], &pl[P_MSGCD], &pl[P_DMGFLASH], &pl[P_ABUF], &pl[P_LAUNCH], &pl[P_BUMP], &pl[P_SPCD] };
    for (int k = 0; k < 19; k++)
        if (*timers[k] > 0) { *timers[k] -= DT; if (*timers[k] < 0) *timers[k] = 0; }
    pl[P_ANIM] += DT;

    // ------------------------------------------------------------ weapon select
    if (pressed(keys, prev, K_SWITCH)) { pli[PI_WEAPON] = nextWeapon(pli); pushSfx(gi, sfxQ, S_MENU); }
    if (pressed(keys, prev, K_W1)) { pli[PI_WEAPON] = W_WHIP; pushSfx(gi, sfxQ, S_MENU); }
    if (pressed(keys, prev, K_W2)) { pli[PI_WEAPON] = W_GUN; pushSfx(gi, sfxQ, S_MENU); }
    if (pressed(keys, prev, K_W3)) { pli[PI_WEAPON] = W_NADE; pushSfx(gi, sfxQ, S_MENU); }

    int dirIn = (keys[K_RIGHT] ? 1 : 0) - (keys[K_LEFT] ? 1 : 0);
    bool ladderHere = ladderAtBody(lvl, cols, pl[P_X], pl[P_Y], pl[P_W], pl[P_H]);
    bool ladderDown = pli[PI_GROUND] && ladderBelowFeet(lvl, cols, pl[P_X], pl[P_Y], pl[P_W], pl[P_H]);
    bool upJump = pressed(keys, prev, K_UP) && !ladderHere;
    if (pressed(keys, prev, K_JUMP) || upJump) pl[P_JBUF] = 0.12f;
    bool jumpHeld = keys[K_JUMP] || (keys[K_UP] && pli[PI_STATE] == PS_NORMAL);

    // ============================================================ CLIMB
    if (pli[PI_STATE] == PS_CLIMB)
    {
        int c = floorDiv(pl[P_X] + pl[P_W] / 2, CELL);
        pl[P_X] = c * CELL + (CELL - pl[P_W]) / 2.0f;
        float vy = keys[K_UP] ? -3.6f : (keys[K_DOWN] ? 3.6f : 0.0f);
        pl[P_CLIMBANIM] += fabs(vy);
        int f = moveBox(lvl, cols, pl[P_X], pl[P_Y], pl[P_W], pl[P_H], 0, vy, true, false, lf, lfi, nLift, li);
        if (vy < 0 && cellAt(lvl, cols, floorDiv(pl[P_Y] + pl[P_H] - 2, CELL), c) != 'H')
        {
            int top = floorDiv(pl[P_Y] + pl[P_H] - 2, CELL) + 1;
            pl[P_Y] = top * CELL - pl[P_H];
            pli[PI_STATE] = PS_NORMAL;
            pli[PI_GROUND] = 1;
            pl[P_VY] = 0;
        }
        else if (vy > 0 && (f & MV_LAND))
        {
            pli[PI_STATE] = PS_NORMAL;
            pli[PI_GROUND] = 1;
        }
        else if (!ladderAtBody(lvl, cols, pl[P_X], pl[P_Y], pl[P_W], pl[P_H]))
        {
            pli[PI_STATE] = PS_NORMAL;
            pl[P_VY] = 0;
        }
        if (pli[PI_STATE] == PS_CLIMB && pl[P_JBUF] > 0 && (pressed(keys, prev, K_JUMP)))
        {
            pli[PI_STATE] = PS_NORMAL;
            pl[P_JBUF] = 0;
            pl[P_VY] = -11.0f;
            pl[P_VX] = dirIn * 4.0f;
            if (dirIn) pl[P_FACE] = (float)dirIn;
            pl[P_LADCD] = 0.3f;
            pushSfx(gi, sfxQ, S_JUMP);
        }
        return;
    }

    // ============================================================ SWING
    if (pli[PI_STATE] == PS_SWING)
    {
        int k = pli[PI_ROPE];
        float d = pl[P_SWLEN];
        float ang = pl[P_SWANG], om = pl[P_SWOMG];
        om += dirIn * 0.0012f;
        om += -(GRAVITY / d) * sin(ang);
        om *= 0.997f;
        float oang = ang;
        ang += om;
        if (ang > 1.35f) { ang = 1.35f; om = 0; }
        if (ang < -1.35f) { ang = -1.35f; om = 0; }
        if (keys[K_UP]) d = clampf(d - 2.5f, 70, rp[k][O_LEN]);
        if (keys[K_DOWN]) d = clampf(d + 2.5f, 70, rp[k][O_LEN]);
        float nx = rp[k][O_AX] + sin(ang) * d - pl[P_W] / 2;
        float ny = rp[k][O_AY] + cos(ang) * d - 4;
        if (solidOverlap(lvl, cols, nx, ny, pl[P_W], pl[P_H]))
        {
            ang = oang;
            om = -om * 0.3f;
        }
        else
        {
            pl[P_X] = nx;
            pl[P_Y] = ny;
        }
        pl[P_SWLEN] = d;
        pl[P_SWANG] = ang;
        pl[P_SWOMG] = om;
        rp[k][O_ANG] = ang;
        rp[k][O_OMG] = om;
        float tvx = d * om * cos(ang);
        if (fabs(tvx) > 0.5f) pl[P_FACE] = tvx > 0 ? 1.0f : -1.0f;
        playerAttack(keys, prev, pl, pli, pr, pri, fx, fxi, gi, sfxQ);
        whipHits(pl, pli, en, eni, pr, pri, fx, fxi, it, iti, gf, gi, sfxQ, lvl, tileT, cols, ob, obi);
        if (pressed(keys, prev, K_JUMP))
        {
            pli[PI_STATE] = PS_NORMAL;
            pli[PI_ROPE] = -1;
            pl[P_JBUF] = 0;
            if (keys[K_DOWN]) { pl[P_VX] = 0; pl[P_VY] = 0; }
            else
            {
                pl[P_VX] = clampf(tvx, -11, 11);
                pl[P_VY] = clampf(-d * om * sin(ang), -12, 12) - 7.0f;
                pushSfx(gi, sfxQ, S_JUMP);
            }
            pl[P_ROPECD] = 0.35f;
        }
        return;
    }

    // ============================================================ NORMAL
    bool ground = pli[PI_GROUND] != 0;
    // crouch / stand
    bool wantCrouch = keys[K_DOWN] && ground && !ladderDown && pl[P_DASHT] <= 0;
    if (wantCrouch) setCrouch(pl, pli, 1);
    else if (pli[PI_CROUCH] && !solidOverlap(lvl, cols, pl[P_X], pl[P_Y] - (PH_STAND - PH_CROUCH), pl[P_W], PH_STAND))
        setCrouch(pl, pli, 0);

    // ladder grab
    // (a crouched body only grabs when it can stand up: never stand into a low ceiling)
    if (pl[P_LADCD] <= 0 && pl[P_DASHT] <= 0 && (!pli[PI_CROUCH] || headroomToStand(lvl, cols, pl)) &&
        ((keys[K_UP] && ladderHere) || (keys[K_DOWN] && ladderDown)))
    {
        setCrouch(pl, pli, 0);
        pli[PI_STATE] = PS_CLIMB;
        pl[P_VX] = 0;
        pl[P_VY] = 0;
        pl[P_ATK] = 0;
        int c = floorDiv(pl[P_X] + pl[P_W] / 2, CELL);
        pl[P_X] = c * CELL + (CELL - pl[P_W]) / 2.0f;
        if (keys[K_DOWN] && ladderDown) pl[P_Y] += 6;
        pli[PI_GROUND] = 0;
        return;
    }

    // dash (bonus ability)
    if (pli[PI_ABIL] && pressed(keys, prev, K_DASH) && pl[P_DASHCD] <= 0)
    {
        if (headroomToStand(lvl, cols, pl)) setCrouch(pl, pli, 0);   // under a low ceiling: slide crouched
        pl[P_DASHT] = 0.18f;
        pl[P_DASHCD] = 0.9f;
        pushSfx(gi, sfxQ, S_DASH);
    }

    playerSpecial(keys, prev, pl, pli, en, eni, pr, pri, fx, fxi, it, iti, ob, obi, gf, gi, sfxQ, lvl, cols);
    int fighter = gi[GI_FIGHTER];
    bool pouncing = fighter == FT_LIGER && pli[PI_SPACT];
    bool diving = fighter == FT_BRILLANTE && pli[PI_SPACT] && pl[P_SPT] <= 0;

    // horizontal control
    bool planted = ground && pl[P_ATK] > 0 && pli[PI_ATKTYPE] != W_NADE;
    float target = dirIn * (pli[PI_CROUCH] ? 2.4f : 5.0f) * fighterRun(gi[GI_FIGHTER]);
    if (planted) target = 0;
    if (pl[P_HURT] > 0.12f || pl[P_BUMP] > 0) target = pl[P_VX];     // knock-back / bumper keeps its push
    // fair knockback: a hit never carries you over a ledge into a pit, water or spikes
    // (you are only pushed back while there is safe ground to be pushed onto)
    if (pl[P_HURT] > 0 && fabs(pl[P_VX]) > 0.5f)
    {
        float feetY = pl[P_Y] + pl[P_H];
        float ahead = pl[P_VX] > 0 ? pl[P_X] + pl[P_W] + fabs(pl[P_VX]) * 6 : pl[P_X] - fabs(pl[P_VX]) * 6;
        float here = pl[P_X] + pl[P_W] / 2;
        if (!deadlyBelow(lvl, cols, here, feetY) && deadlyBelow(lvl, cols, ahead, feetY))
        {
            pl[P_VX] = 0;
            target = 0;
        }
    }
    pl[P_VX] = approach(pl[P_VX], target, ground ? 1.0f : 0.45f);
    if (pouncing)
    {
        // Wild Pounce: 14 px/frame forward (dash collision); it never carries you off a ledge into a pit
        pl[P_VX] = pl[P_FACE] * 14.0f;
        float feetY = pl[P_Y] + pl[P_H];
        float ahead = pl[P_VX] > 0 ? pl[P_X] + pl[P_W] + 14 : pl[P_X] - 14;
        if (!deadlyBelow(lvl, cols, pl[P_X] + pl[P_W] / 2, feetY) && deadlyBelow(lvl, cols, ahead, feetY))
        {
            pl[P_VX] = 0;
            pli[PI_SPACT] = 0;
            pl[P_SPT] = 0;
            pouncing = false;
        }
    }
    if (diving) pl[P_VX] = 0;
    if (dirIn != 0 && pl[P_ATK] <= 0 && pl[P_HURT] <= 0.12f) pl[P_FACE] = (float)dirIn;

    if (pl[P_DASHT] > 0)
    {
        pl[P_DASHT] -= DT;
        pl[P_VX] = pl[P_FACE] * 15.0f;
        pl[P_VY] = 0;
        pl[P_GHOSTT] -= DT;
        if (pl[P_GHOSTT] <= 0)
        {
            pl[P_GHOSTT] = 0.03f;
            spawnFx(fx, fxi, FX_GHOST, pl[P_X], pl[P_Y], 0, 0, 0.18f, FR_DASH, 0, pl[P_FACE] > 0 ? 1 : -1);
        }
        if (pl[P_DASHT] <= 0) pl[P_VX] = pl[P_FACE] * 5.0f;
    }

    // jumping
    if (pl[P_JBUF] > 0 && pl[P_DASHT] <= 0)
    {
        char under = tileUnderFeet(lvl, cols, pl[P_X], pl[P_Y], pl[P_W], pl[P_H], 0.5f);
        bool onOneWay = ground && (isOneWayCh(under) || (under == 'H'));
        if ((ground || pl[P_COYOTE] > 0) && keys[K_DOWN] && onOneWay)
        {
            pl[P_DROP] = 0.25f;
            pl[P_JBUF] = 0;
            pli[PI_GROUND] = 0;
            ground = false;
            setCrouch(pl, pli, 0);
            pl[P_VY] = 1;
        }
        else if (ground || pl[P_COYOTE] > 0)
        {
            if (pli[PI_CROUCH] && !solidOverlap(lvl, cols, pl[P_X], pl[P_Y] - (PH_STAND - PH_CROUCH), pl[P_W], PH_STAND))
                setCrouch(pl, pli, 0);
            if (!pli[PI_CROUCH])
            {
                pl[P_VY] = fighterJumpV(gi[GI_FIGHTER]);
                pl[P_JBUF] = 0;
                pl[P_COYOTE] = 0;
                pli[PI_GROUND] = 0;
                ground = false;
                pushSfx(gi, sfxQ, S_JUMP);
            }
        }
        else if (pli[PI_HASDJ] && !pli[PI_DJUSED] && pl[P_KIN] >= pl[P_DJCOST] && pressed(keys, prev, K_JUMP))
        {
            pl[P_VY] = -15.5f;
            pl[P_JBUF] = 0;
            pli[PI_DJUSED] = 1;
            pl[P_KIN] -= pl[P_DJCOST];
            pl[P_DJCOST] = clampf(pl[P_DJCOST] + fighterDJStep(gi[GI_FIGHTER]), 0, 4 * fighterDJStep(gi[GI_FIGHTER]));
            pushSfx(gi, sfxQ, S_DJUMP);
            for (int s = -1; s <= 1; s += 2)
                spawnFx(fx, fxi, FX_DUST, pl[P_X] + pl[P_W] / 2 + s * 14, pl[P_Y] + pl[P_H] - 8, s * 1.5f, 1, 0.3f, 0, 0, 1);
        }
    }
    // variable jump height (not for launches from pads, springs, bumpers and updrafts)
    if (!jumpHeld && pl[P_VY] < -6 && pl[P_DASHT] <= 0 && pl[P_LAUNCH] <= 0) pl[P_VY] = -6;

    // gravity
    if (pl[P_DASHT] <= 0)
    {
        pl[P_VY] += GRAVITY;
        if (pl[P_VY] > 18) pl[P_VY] = 18;
    }

    // belts and lifts
    float extra = 0;
    if (ground)
    {
        char under = tileUnderFeet(lvl, cols, pl[P_X], pl[P_Y], pl[P_W], pl[P_H], 0.5f);
        if (under == '<' || under == '{') extra = -1.8f;      // belts and slag drums
        if (under == '>' || under == '}') extra = 1.8f;
        if (pli[PI_LIFT] >= 0)
        {
            int L = pli[PI_LIFT];
            extra += lf[L][L_DX];
            if (lf[L][L_DY] != 0)
            {
                int dummy;
                moveBox(lvl, cols, pl[P_X], pl[P_Y], pl[P_W], pl[P_H], 0, lf[L][L_DY], true, true, lf, lfi, 0, dummy);
            }
        }
    }

    if (diving) pl[P_VY] = 16.0f;                   // Quake Stomp dive: straight down
    float preVy = pl[P_VY];
    int f = moveBox(lvl, cols, pl[P_X], pl[P_Y], pl[P_W], pl[P_H], pl[P_VX] + extra, pl[P_VY], pl[P_DROP] > 0, true,
                    lf, lfi, nLift, li);
    if (pouncing)
    {
        pounceHits(pl, pli, en, eni, fx, fxi, it, iti, gf, gi, sfxQ);
        if (f & MV_WALL) { pli[PI_SPACT] = 0; pl[P_SPT] = 0; }
    }
    if (diving && (f & MV_LAND))
    {
        quakeSlam(pl, pli, en, eni, ob, obi, lvl, fx, fxi, it, iti, gf, gi, sfxQ);
        pl[P_SPT] = 0.25f;                          // slam pose, then idle
    }
    if (f & MV_WALL)
    {
        pl[P_VX] = 0;
        if (pl[P_DASHT] > 0) pl[P_DASHT] = 0;
    }
    if (f & MV_CEIL) pl[P_VY] = 0;
    if (f & MV_LAND)
    {
        pl[P_VY] = 0;
        pli[PI_GROUND] = 1;
        pli[PI_LIFT] = li;
        pli[PI_DJUSED] = 0;
        if (preVy > 9)
        {
            spawnFx(fx, fxi, FX_DUST, pl[P_X] + pl[P_W] / 2, pl[P_Y] + pl[P_H] - 16, 0, 0, 0.3f, 0, 0, 1);
        }
    }
    else
    {
        int g = groundCheck(lvl, cols, pl[P_X], pl[P_Y], pl[P_W], pl[P_H], pl[P_DROP] > 0, true, lf, lfi, nLift, li);
        pli[PI_GROUND] = (g != 0 && pl[P_VY] >= 0) ? 1 : 0;
        pli[PI_LIFT] = (g == 2) ? li : -1;
        if (pli[PI_GROUND]) { pl[P_VY] = 0; pli[PI_DJUSED] = 0; }
    }
    if (pli[PI_GROUND]) pl[P_COYOTE] = 0.1f;
    else if (pli[PI_CROUCH] &&
             !solidOverlap(lvl, cols, pl[P_X], pl[P_Y] - (PH_STAND - PH_CROUCH), pl[P_W], PH_STAND))
        setCrouch(pl, pli, 0);   // only stand up in mid-air when there is head-room

    // kinetic energy for the double jump
    if (pli[PI_HASDJ] && pli[PI_GROUND]) pl[P_KIN] = clampf(pl[P_KIN] + fabs(pl[P_VX]) * 0.06f, 0, 100);

    // trigger crumbling girders
    if (pli[PI_GROUND] && pli[PI_LIFT] < 0)
    {
        int r = (int)floor((pl[P_Y] + pl[P_H]) / CELL + 0.5f);
        int c0 = floorDiv(pl[P_X] + 1, CELL), c1 = floorDiv(pl[P_X] + pl[P_W] - 1, CELL);
        for (int c = c0; c <= c1; c++)
            if (r >= 0 && r < ROWS && c >= 0 && c < cols && lvl[r][c] == '~' && tileT[r][c] <= 0)
                tileT[r][c] = 0.0001f;
    }

    // rope grab (mid-air)
    if (!pli[PI_GROUND] && pl[P_ROPECD] <= 0 && pl[P_DASHT] <= 0 && !pouncing && !diving &&
        (!pli[PI_CROUCH] || headroomToStand(lvl, cols, pl)))
    {
        tryGrabRope(pl, pli, rp, gi[GI_NROPE], gi, sfxQ);
        if (pli[PI_STATE] == PS_SWING) return;
    }

    playerAttack(keys, prev, pl, pli, pr, pri, fx, fxi, gi, sfxQ);
    whipHits(pl, pli, en, eni, pr, pri, fx, fxi, it, iti, gf, gi, sfxQ, lvl, tileT, cols, ob, obi);

    // keep inside the level horizontally
    float maxX = (float)(cols * CELL) - pl[P_W];
    if (pl[P_X] < 0) pl[P_X] = 0;
    if (pl[P_X] > maxX) pl[P_X] = maxX;
}

#endif
