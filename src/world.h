// ============================================================================
//  world.h  -  level start / respawn, tiles, hazards, items, spawn director,
//              gate + boss arena, and the per-step simulation orchestrator
// ============================================================================
#ifndef NL_WORLD_H
#define NL_WORLD_H
#include "objects.h"

// the area director (defined below; startLevel plans the areas when a stage begins)
void planAreas(unsigned int seed, int rem[], int order[], int gi[], char** lvl, int cols, float gf[],
               float ob[][OB_COUNT], int obi[][OBI_COUNT], int area[][AR_COUNT]);

// ---------------------------------------------------------------- start level
bool startLevel(int level, char**& lvl, float**& tileT, float pl[], int pli[], float en[][EF_COUNT],
                int eni[][EI_COUNT], float pr[][RF_COUNT], int pri[][RI_COUNT], float fx[][XF_COUNT],
                int fxi[][XI_COUNT], float it[][IF_COUNT], int iti[][II_COUNT], float rp[][OF_COUNT],
                float lf[][LF_COUNT], int lfi[][LI_COUNT], float ob[][OB_COUNT], int obi[][OBI_COUNT], int area[][AR_COUNT], float st[][2], float gf[], int gi[], int rem[],
                int order[], bool freshRun)
{
    freeLevel(lvl, tileT);
    int cols = readLevelFile(level, lvl, tileT);
    if (cols <= 0) return false;
    gi[GI_COLS] = cols;
    gi[GI_LEVEL] = level;
    gi[GI_NLIFT] = 0;
    for (int i = 0; i < MAX_LF; i++) lfi[i][LI_ON] = 0;
    parseObjects(lvl, cols, lf, lfi, ob, obi, gi);          // before the markers: hooks take their '!' chains
    parseMarkers(lvl, cols, pl, rp, lf, lfi, ob, obi, area, st, it, iti, gf, gi);
    setupSpawner(level, rem, order, gi);
    planAreas((unsigned int)rand(), rem, order, gi, lvl, cols, gf, ob, obi, area);   // seeded per level start
    gi[GI_LASTAREA] = -1;
    for (int i = 0; i < MAX_EN; i++) eni[i][EI_ON] = 0;
    clearPools(fx, fxi, pri);
    (void)pr;
    if (freshRun)
    {
        pli[PI_LIVES] = 3;
        pl[P_CARRY] = 0;
        gi[GI_SCORE] = 0;
        gi[GI_RUNDEATHS] = 0;
    }
    // per-level loadout (spec: 10 bullets and 3 grenades per level)
    pli[PI_AMMO] = 10 + fighterBonusAmmo(gi[GI_FIGHTER]);     // Quinn: exactly the spec's 10
    pli[PI_NADES] = 3;
    pli[PI_WEAPON] = W_WHIP;
    pli[PI_HASDJ] = 0;
    pl[P_KIN] = 0;
    pl[P_DJCOST] = 0;
    pli[PI_ABIL] = level == 4 ? 1 : 0;
    pl[P_HP] = fighterMaxHP(gi[GI_FIGHTER]);
    pl[P_SHIELD] = 0;
    pl[P_BOOST] = 0;
    pl[P_SLOW] = 0;
    pl[P_FACE] = 1;
    pl[P_RESX] = pl[P_SPAWNX];
    pl[P_RESY] = pl[P_SPAWNY];
    resetPlayerForLife(pl, pli);
    pl[P_INVUL] = 0.5f;

    gf[G_LTIME] = 0;
    gf[G_SPAWNT] = level == 1 ? 3.0f : 2.0f;     // a moment to read the goal before the first hostile
    gf[G_HEALTHT] = 25.0f;
    gf[G_HITSTOP] = 0;
    gf[G_CLEART] = 0;
    // boss arena barrier: the arena floor starts right of the first 'y' column
    gf[G_ARENAX] = 0;
    for (int c = 0; c < cols && gf[G_ARENAX] == 0; c++)
        for (int r = 0; r < ROWS; r++) if (lvl[r][c] == 'y') { gf[G_ARENAX] = (float)((c + 1) * CELL); break; }
    gi[GI_LEFTSEEN] = remainingTotal(rem);
    gf[G_SHAKE] = 0;
    gf[G_TS] = 1;
    gf[G_GATEMSG] = 0;
    gf[G_REDFLASH] = 0;
    gi[GI_GATEOPEN] = 0;
    gi[GI_ARENA] = 0;
    gi[GI_BOSSDEAD] = 0;
    gi[GI_NOSPAWN] = 0;
    gi[GI_KILLPTS] = 0;
    gi[GI_LVLDEATHS] = 0;
    gi[GI_SCORE0] = gi[GI_SCORE];
    gi[GI_CAM] = floorDiv(pl[P_X] + pl[P_W] / 2, SCR_W);
    gi[GI_BOSS] = -1;
    if (level >= 4 && gf[G_BOSSX] > 0)
        gi[GI_BOSS] = spawnEnemyAt(en, eni, level == 4 ? ET_BOSS : ET_MIND, gf[G_BOSSX], gf[G_BOSSY], 0, -1);
    gi[GI_FIGHTDONE] = 0;
    gi[GI_THINK] = -1;
    gf[G_LIGHTNING] = 0;
    gf[G_SCARE] = 0;
    gf[G_AMBIENT] = randf(5, 10);
    // spell out the goal of the stage the moment play begins
    if (level <= 3)
        popupBanner(fx, fxi, gi[GI_CAM] * SCR_W + SCR_W / 2.0f, 250, MSG_GOAL, FC_YELLOW, 4.5f);
    return true;
}

void respawnPlayer(float pl[], int pli[], float en[][EF_COUNT], int eni[][EI_COUNT], int pri[][RI_COUNT], int gi[],
                   int rem[])
{
    resetPlayerForLife(pl, pli);
    pl[P_HP] = fighterMaxHP(gi[GI_FIGHTER]) + pl[P_CARRY];   // banked HP carries into the new life
    pl[P_CARRY] = 0;
    for (int i = 0; i < MAX_PR; i++) if (pri[i][RI_ENEMY]) pri[i][RI_ON] = 0;
    (void)en;
    (void)eni;
    (void)rem;                      // hostiles belong to their area: a respawn never removes or recycles them
    gi[GI_CAM] = floorDiv(pl[P_X] + pl[P_W] / 2, SCR_W);
}

// ---------------------------------------------------------------- spawning
bool cellFreeForBody(char** lvl, int cols, int r, int c)
{
    char a = cellAt(lvl, cols, r, c);
    if (isSolidCh(a) || a == 'W' || a == 'G' || a == '^' || a == 'X' || a == 'F') return false;
    return true;
}

bool groundSpot(char** lvl, int cols, int r, int c, bool wide)
{
    char s = cellAt(lvl, cols, r, c);
    if (!supportAt(lvl, cols, r, c) || s == '~' || s == 'E' || s == 'V' || s == '<' || s == '>' || isObjectCell(s))
        return false;
    if (!cellFreeForBody(lvl, cols, r - 1, c) || isSolidCh(cellAt(lvl, cols, r - 2, c))) return false;
    if (wide)
    {
        char s2 = cellAt(lvl, cols, r, c + 1);
        if (!supportAt(lvl, cols, r, c + 1) || s2 == '~' || s2 == 'E' || isObjectCell(s2)) return false;
        if (!cellFreeForBody(lvl, cols, r - 1, c + 1)) return false;
    }
    return true;
}

// ============================================================================
//  Encounter areas.  Every screen of a level is one area with a DESIGNED set of hostiles.
//
//  planAreas() splits the specification's quota over the screens before play starts:
//   * the quota is laid out in the spec ORDER (e.g. L1: 4 crawlers -> 5 jumpers -> 6 insects) and
//     poured screen by screen from the start of the level towards the exit, so the types appear one
//     after another as you progress;
//   * each area takes about total / areas hostiles (a seeded jitter of +-1 decides the exact counts),
//     and an area is closed early rather than mixing in a third type, so an area never holds more
//     than 2 types, and 2 only where one type block ends and the next begins;
//   * terrain decides where a type may live (fish need a water surface, lurkers a ceiling, walkers a
//     floor; flyers, wraiths and shooters - which use a floor spot when there is no station - fit
//     anywhere).  A block that does not fit its planned area moves to the nearest area that does
//     (searching forward first) and still holds at most 2 types;
//   * boss-arena screens get nothing (AR_STATE 3).
//  Every hostile of the spec is assigned to exactly one area and nothing is ever recycled, so the per-type
//  totals always equal the specification (checked by sim_test for every level, difficulty and 200 seeds).
// ============================================================================
int arenaScreen(float gf[])
{
    return gf[G_BOSSX] > 0 ? floorDiv(gf[G_BOSSX], SCR_W) : -1;
}

// can this type live on screen s?
bool areaSuits(int type, int s, char** lvl, int cols, float ob[][OB_COUNT], int obi[][OBI_COUNT], int gi[])
{
    int c0 = s * SCOLS, c1 = c0 + SCOLS - 1;
    if (c1 >= cols) c1 = cols - 1;
    if (type == ET_INSECT || type == ET_DRONE || type == ET_WRAITH || type == ET_SHOOTER) return true;
    for (int r = 2; r < ROWS; r++)
        for (int c = c0; c <= c1; c++)
        {
            if (type == ET_FISH)
            {
                if (lvl[r][c] == 'W' && cellAt(lvl, cols, r - 1, c) != 'W' && !isSolidCh(cellAt(lvl, cols, r - 1, c))) return true;
            }
            else if (type == ET_LURKER)
            {
                if (r < ROWS - 2 && isSolidCh(cellAt(lvl, cols, r - 1, c)) && lvl[r][c] == '.' && lvl[r + 1][c] == '.') return true;
            }
            else if (groundSpot(lvl, cols, r, c, type == ET_LEOPARD) &&
                     !objectKeepOut(ob, obi, gi, c * (float)CELL, r * (float)CELL - 96, CELL, 96))
                return true;
        }
    return false;
}

// tiny deterministic generator for the plan (seeded once per level start)
int planRand(unsigned int& seed, int n)
{
    seed = seed * 1103515245u + 12345u;
    return n > 0 ? (int)((seed >> 16) % (unsigned int)n) : 0;
}

void planAreas(unsigned int seed, int rem[], int order[], int gi[], char** lvl, int cols, float gf[],
               float ob[][OB_COUNT], int obi[][OBI_COUNT], int area[][AR_COUNT])
{
    int nScr = clampi(cols / SCOLS, 0, MAX_AREA);
    int arena = arenaScreen(gf);
    for (int s = 0; s < MAX_AREA; s++)
    {
        for (int k = 0; k < AR_COUNT; k++) area[s][k] = 0;
        area[s][AR_TYPE1] = area[s][AR_TYPE2] = -1;
        area[s][AR_STATE] = 3;
    }
    int list[MAX_AREA], n = 0;                    // the areas that take hostiles, in level order
    for (int s = 0; s < nScr; s++) if (s != arena) list[n++] = s;
    if (n == 0) return;
    // the quota in spec order
    int seqT[64], seqN = 0;
    for (int k = 0; k < gi[GI_ORDERN]; k++)
        for (int q = 0; q < rem[order[k]] && seqN < 64; q++) seqT[seqN++] = order[k];
    // capacities: an even share, then a seeded +-1 swap between neighbours (totals unchanged)
    int cap[MAX_AREA];
    for (int a = 0; a < n; a++) cap[a] = seqN / n + (a < seqN % n ? 1 : 0);
    for (int a = 0; a + 1 < n; a++)
    {
        int roll = planRand(seed, 3);             // 0 keep, 1 move one forward, 2 move one back
        if (roll == 1 && cap[a] > 1) { cap[a]--; cap[a + 1]++; }
        else if (roll == 2 && cap[a + 1] > 1) { cap[a + 1]--; cap[a]++; }
    }
    // pour the sequence into the areas; close an area rather than give it a 3rd type
    int cnt[MAX_AREA][2], typ[MAX_AREA][2];
    for (int a = 0; a < n; a++) { cnt[a][0] = cnt[a][1] = 0; typ[a][0] = typ[a][1] = -1; }
    int a = 0, used = 0;
    for (int q = 0; q < seqN; q++)
    {
        int t = seqT[q];
        // close the current area when it is full, or when t would be its 3rd type
        while (a < n - 1 && (used >= cap[a] || (typ[a][0] >= 0 && typ[a][0] != t && typ[a][1] >= 0 && typ[a][1] != t)))
        {
            if (used < cap[a]) cap[a + 1] += cap[a] - used;    // unused room moves on to the next area
            a++;
            used = 0;
        }
        int slot = (typ[a][0] < 0 || typ[a][0] == t) ? 0 : 1;
        typ[a][slot] = t;
        cnt[a][slot]++;
        used++;
    }
    // terrain: move a block that cannot live in its area to the nearest area that suits it
    for (int b = 0; b < n; b++)
        for (int sl = 0; sl < 2; sl++)
        {
            int t = typ[b][sl];
            if (t < 0 || cnt[b][sl] == 0 || areaSuits(t, list[b], lvl, cols, ob, obi, gi)) continue;
            int best = -1;
            for (int d = 1; d < n && best < 0; d++)
                for (int dir = 1; dir >= -1 && best < 0; dir -= 2)
                {
                    int j = b + d * dir;
                    if (j < 0 || j >= n || !areaSuits(t, list[j], lvl, cols, ob, obi, gi)) continue;
                    if (typ[j][0] == t || typ[j][1] == t || typ[j][1] < 0) best = j;
                }
            if (best < 0) continue;                // nowhere better: keep it (fallback spots are used)
            int dst = typ[best][0] == t ? 0 : (typ[best][1] == t ? 1 : (typ[best][0] < 0 ? 0 : 1));
            typ[best][dst] = t;
            cnt[best][dst] += cnt[b][sl];
            cnt[b][sl] = 0;
            if (sl == 0) { typ[b][0] = typ[b][1]; cnt[b][0] = cnt[b][1]; typ[b][1] = -1; cnt[b][1] = 0; sl = -1; }
            else typ[b][1] = -1;
        }
    // keep the two types of an area in spec order
    for (int b = 0; b < n; b++)
    {
        int r0 = -1, r1 = -1;
        for (int k = 0; k < gi[GI_ORDERN]; k++) { if (order[k] == typ[b][0]) r0 = k; if (order[k] == typ[b][1]) r1 = k; }
        if (typ[b][1] >= 0 && r1 < r0)
        {
            int tt = typ[b][0], tc = cnt[b][0];
            typ[b][0] = typ[b][1]; cnt[b][0] = cnt[b][1];
            typ[b][1] = tt; cnt[b][1] = tc;
        }
        int s = list[b];
        area[s][AR_TYPE1] = cnt[b][0] > 0 ? typ[b][0] : -1;
        area[s][AR_SPAWN1] = cnt[b][0];
        area[s][AR_TYPE2] = cnt[b][1] > 0 ? typ[b][1] : -1;
        area[s][AR_SPAWN2] = cnt[b][1];
        if (area[s][AR_TYPE1] < 0 && area[s][AR_TYPE2] >= 0)
        {
            area[s][AR_TYPE1] = area[s][AR_TYPE2]; area[s][AR_SPAWN1] = area[s][AR_SPAWN2];
            area[s][AR_TYPE2] = -1; area[s][AR_SPAWN2] = 0;
        }
        area[s][AR_TOTAL] = area[s][AR_LEFT] = cnt[b][0] + cnt[b][1];
        area[s][AR_STATE] = area[s][AR_TOTAL] > 0 ? 0 : 3;
    }
}

int aliveCounted(int eni[][EI_COUNT])
{
    int n = 0;
    for (int i = 0; i < MAX_EN; i++) if (eni[i][EI_ON] && eni[i][EI_COUNTED]) n++;
    return n;
}

int areaLeftTotal(int area[][AR_COUNT])
{
    int n = 0;
    for (int s = 0; s < MAX_AREA; s++) n += area[s][AR_LEFT];
    return n;
}

// A hostile ENTERS its area (never pops in next to you):
//  walkers walk / leap in from the screen edge away from the player (the floor spot nearest that edge,
//  >= 260 px from the player), flyers swoop in from off-screen, fish leap out of the water, shooters drop
//  onto their station, lurkers already hang from the ceiling, wraiths materialise >= 260 px away.
//  Every newcomer spends 0.5 s "entering" (E_ENTER): harmless, then it fights.
int spawnInArea(int type, int a, float pl[], float en[][EF_COUNT], int eni[][EI_COUNT], float fx[][XF_COUNT],
                int fxi[][XI_COUNT], int gi[], char** lvl, int cols, float st[][2], float ob[][OB_COUNT],
                int obi[][OBI_COUNT])
{
    int c0 = a * SCOLS, c1 = c0 + SCOLS - 1;
    if (c1 >= cols) c1 = cols - 1;
    float camL = (float)(a * SCR_W);
    float pcx = pl[P_X] + pl[P_W] / 2, pcy = pl[P_Y] + pl[P_H] / 2;
    bool fromRight = pcx - camL < SCR_W / 2;      // the far side of the screen
    int e = -1;
    (void)fx;
    (void)fxi;
    if (type == ET_INSECT || type == ET_DRONE)
    {
        float x = fromRight ? camL + SCR_W + 40 : camL - 40;
        float y = clampf(pcy - 120 + randf(-70, 70), 130, 560);
        e = spawnEnemyAt(en, eni, type, x, y + 20, 1, fromRight ? -1 : 1);
        if (e < 0) return -1;
        en[e][E_BY] = y;
        en[e][E_VX] = fromRight ? -2.6f : 2.6f;
        en[e][E_T1] = 1.0f;
    }
    else if (type == ET_WRAITH)
    {
        float side = fromRight ? 1.0f : -1.0f;
        float x = clampf(pcx + side * randf(300, 420), camL + 40, camL + SCR_W - 40);
        if (fabs(x - pcx) < 260) x = clampf(pcx - side * 360, camL + 40, camL + SCR_W - 40);
        if (fabs(x - pcx) < 260) return -1;
        float y = clampf(pcy - 40 + randf(-80, 60), 140, 640);
        e = spawnEnemyAt(en, eni, ET_WRAITH, x, y + 42, 1, x < pcx ? 1 : -1);
        if (e < 0) return -1;
        en[e][E_T1] = 0.8f;
    }
    else if (type == ET_FISH || type == ET_LURKER)
    {
        int candR[ROWS * SCOLS], candC[ROWS * SCOLS], n = 0;
        for (int pass = 0; pass < 2 && n == 0; pass++)
            for (int r = 2; r < ROWS; r++)
                for (int c = c0; c <= c1; c++)
                {
                    float cx = c * CELL + CELL / 2.0f;
                    float minD = pass == 0 ? 260.0f : (type == ET_FISH ? 0.0f : 200.0f);
                    if (fabs(cx - pcx) < minD) continue;
                    if (type == ET_FISH)
                    {
                        if (lvl[r][c] != 'W' || cellAt(lvl, cols, r - 1, c) == 'W' || isSolidCh(cellAt(lvl, cols, r - 1, c))) continue;
                        bool used = false;
                        for (int i = 0; i < MAX_EN; i++)
                            if (eni[i][EI_ON] && eni[i][EI_TYPE] == ET_FISH && fabs(en[i][E_BX] - cx) < 70) used = true;
                        if (used) continue;
                    }
                    else
                    {
                        if (r >= ROWS - 2 || !isSolidCh(cellAt(lvl, cols, r - 1, c)) || lvl[r][c] != '.' || lvl[r + 1][c] != '.') continue;
                        bool floorOk = false;
                        for (int rr = r + 1; rr < ROWS; rr++)
                            if (supportAt(lvl, cols, rr, c)) { floorOk = cellAt(lvl, cols, rr - 1, c) != 'W'; break; }
                        if (!floorOk) continue;
                    }
                    candR[n] = r;
                    candC[n] = c;
                    n++;
                }
        if (n == 0) return -1;
        int k = rand() % n;
        float cx = candC[k] * CELL + CELL / 2.0f;
        if (type == ET_FISH)
        {
            float surf = (float)(candR[k] * CELL);
            e = spawnEnemyAt(en, eni, ET_FISH, cx, surf + 60, 1, 1);
            if (e < 0) return -1;
            en[e][E_BX] = cx;
            en[e][E_BY] = surf;
            // it leaps out of the water at once - or, when it had to surface close to you, after 1.5 s
            en[e][E_T1] = fabs(cx - pcx) >= 260 ? 0.05f : 1.5f;
        }
        else
        {
            e = spawnEnemyAt(en, eni, ET_LURKER, cx, candR[k] * CELL + 48.0f, 1, 1);
            if (e < 0) return -1;
            en[e][E_BY] = (float)(candR[k] * CELL);
        }
    }
    else
    {
        // shooters prefer a free station on this screen and drop onto it
        if (type == ET_SHOOTER)
            for (int s = 0; s < gi[GI_NST] && e < 0; s++)
            {
                if (st[s][0] < camL || st[s][0] >= camL + SCR_W || fabs(st[s][0] - pcx) < 160) continue;
                bool taken = false;
                for (int i = 0; i < MAX_EN; i++)
                    if (eni[i][EI_ON] && eni[i][EI_TYPE] == ET_SHOOTER && eni[i][EI_STATION] == s) taken = true;
                if (taken) continue;
                float drop = solidOverlap(lvl, cols, st[s][0] - 22, st[s][1] - 88 - 160, 44, 160) ? 0.0f : 160.0f;
                e = spawnEnemyAt(en, eni, ET_SHOOTER, st[s][0], st[s][1] - drop, 1, st[s][0] < pcx ? 1 : -1);
                if (e >= 0) { eni[e][EI_STATION] = s; en[e][E_T1] = 1.2f; }
            }
        if (e < 0)
        {
            // walkers: the floor spot nearest the far screen edge (then the near edge), >= 260 px from you
            bool wide = type == ET_LEOPARD;
            int bestR = -1, bestC = -1;
            for (int side = 0; side < 2 && bestR < 0; side++)
            {
                bool right = side == 0 ? fromRight : !fromRight;
                for (int d = 0; d < SCOLS - (wide ? 1 : 0) && bestR < 0; d++)
                {
                    int c = right ? c1 - (wide ? 1 : 0) - d : c0 + d;
                    for (int r = ROWS - 1; r >= 2; r--)
                    {
                        if (!groundSpot(lvl, cols, r, c, wide)) continue;
                        if (objectKeepOut(ob, obi, gi, c * (float)CELL, r * (float)CELL - 96, wide ? 2.0f * CELL : (float)CELL, 96))
                            continue;
                        float cx = c * CELL + (wide ? (float)CELL : CELL / 2.0f), cy = r * CELL - 44.0f;
                        if ((cx - pcx) * (cx - pcx) + (cy - pcy) * (cy - pcy) < 260.0f * 260.0f) continue;
                        bestR = r;
                        bestC = c;
                        break;
                    }
                }
            }
            if (bestR < 0) return -1;
            float cx = bestC * CELL + (wide ? (float)CELL : CELL / 2.0f);
            int inward = cx < camL + SCR_W / 2 ? 1 : -1;
            e = spawnEnemyAt(en, eni, type, cx, (float)(bestR * CELL), 1, inward);
            if (e < 0) return -1;
            eni[e][EI_GROUND] = 1;
        }
    }
    eni[e][EI_AREA] = a;
    en[e][E_ENTER] = 0.5f;
    return e;
}

// the active area runs its waves; dormant areas wake when you step on their screen; nothing else spawns
void updateAreas(float pl[], int pli[], float en[][EF_COUNT], int eni[][EI_COUNT], float fx[][XF_COUNT], int fxi[][XI_COUNT],
                 float gf[], int gi[], int rem[], char** lvl, int cols, float st[][2], float ob[][OB_COUNT],
                 int obi[][OBI_COUNT], int area[][AR_COUNT])
{
    int cam = gi[GI_CAM];
    // book-keeping: a hostile that is gone (killed, or lost to a pit / water / acid / laser) is defeated
    for (int s = 0; s < MAX_AREA; s++)
    {
        int alive = 0;
        for (int i = 0; i < MAX_EN; i++) if (eni[i][EI_ON] && eni[i][EI_COUNTED] && eni[i][EI_AREA] == s) alive++;
        if (alive < area[s][AR_ALIVE])
        {
            area[s][AR_LEFT] -= area[s][AR_ALIVE] - alive;
            if (area[s][AR_LEFT] < 0) area[s][AR_LEFT] = 0;
            if (s == cam) gf[G_SPAWNT] = fmaxf(gf[G_SPAWNT], randf(1.0f, 2.0f) * diffSpawnDelay(gi[GI_DIFF]));
        }
        area[s][AR_ALIVE] = alive;
        if (area[s][AR_STATE] == 1 && area[s][AR_LEFT] <= 0)
        {
            area[s][AR_STATE] = 2;                                 // cleared for good
            // a quiet ribbon - unless this clear finishes the stage (then the gate / boss banner speaks)
            if (areaLeftTotal(area) > 0)
                spawnFx(fx, fxi, FX_MSG, pl[P_X] + pl[P_W] / 2, pl[P_Y] - 20, 0, -0.5f, 1.2f, MSG_AREACLEAR, FC_GREEN, 1);
        }
    }
    if (cam != gi[GI_LASTAREA])
    {
        gi[GI_LASTAREA] = cam;
        gf[G_SPAWNT] = randf(0.6f, 1.0f);           // the first wave of a (re)visited area
    }
    if (gi[GI_NOSPAWN] || pli[PI_STATE] == PS_DEAD || cam < 0 || cam >= MAX_AREA) return;
    int* A = area[cam];
    if (A[AR_STATE] == 0)
    {
        A[AR_STATE] = 1;
        // lurkers are already hanging from the ceiling when you arrive
        for (int sl = 0; sl < 2; sl++)
        {
            int tsl = sl == 0 ? AR_TYPE1 : AR_TYPE2, nsl = sl == 0 ? AR_SPAWN1 : AR_SPAWN2;
            while (A[tsl] == ET_LURKER && A[nsl] > 0 && A[AR_ALIVE] < gi[GI_MAXALIVE] &&
                   spawnInArea(ET_LURKER, cam, pl, en, eni, fx, fxi, gi, lvl, cols, st, ob, obi) >= 0)
            {
                A[nsl]--;
                rem[ET_LURKER]--;
                A[AR_ALIVE]++;
            }
        }
    }
    if (A[AR_STATE] != 1 || A[AR_SPAWN1] + A[AR_SPAWN2] <= 0) return;
    gf[G_SPAWNT] -= DT * gf[G_TS];
    if (gf[G_SPAWNT] > 0 || A[AR_ALIVE] >= gi[GI_MAXALIVE]) return;
    int nsl = A[AR_SPAWN1] > 0 ? AR_SPAWN1 : AR_SPAWN2;
    int type = nsl == AR_SPAWN1 ? A[AR_TYPE1] : A[AR_TYPE2];
    if (spawnInArea(type, cam, pl, en, eni, fx, fxi, gi, lvl, cols, st, ob, obi) >= 0)
    {
        A[nsl]--;
        rem[type]--;
        A[AR_ALIVE]++;
        // the first wave enters in quick succession; after that, 1-2 s after each defeat
        gf[G_SPAWNT] = (A[AR_ALIVE] < gi[GI_MAXALIVE] ? randf(0.3f, 0.5f) : randf(1.0f, 2.0f)) * diffSpawnDelay(gi[GI_DIFF]);
    }
    else gf[G_SPAWNT] = 0.5f;                       // no valid entrance right now (e.g. you stand on it): retry
}

// test / arena helper: every area counts as cleared (nothing left to spawn or defeat)
void clearAllAreas(int area[][AR_COUNT], int rem[])
{
    for (int s = 0; s < MAX_AREA; s++)
    {
        area[s][AR_SPAWN1] = area[s][AR_SPAWN2] = 0;
        area[s][AR_LEFT] = area[s][AR_ALIVE] = 0;
        if (area[s][AR_STATE] != 3) area[s][AR_STATE] = 2;
    }
    for (int t = 0; t < ET_COUNT; t++) rem[t] = 0;
}

// ---------------------------------------------------------------- tiles
bool boxOnCell(float x, float y, float w, float h, int r, int c)
{
    return overlap(x, y, w, h, (float)(c * CELL), (float)(r * CELL), (float)CELL, (float)CELL);
}

bool anyBodyOnCell(float pl[], float en[][EF_COUNT], int eni[][EI_COUNT], int r, int c)
{
    if (boxOnCell(pl[P_X], pl[P_Y], pl[P_W], pl[P_H], r, c)) return true;
    for (int i = 0; i < MAX_EN; i++)
        if (eni[i][EI_ON] && boxOnCell(en[i][E_X], en[i][E_Y], en[i][E_W], en[i][E_H], r, c)) return true;
    return false;
}

void updateTiles(char** lvl, float** tileT, int cols, float pl[], float en[][EF_COUNT], int eni[][EI_COUNT],
                 float fx[][XF_COUNT], int fxi[][XI_COUNT], int gi[], int sfxQ[])
{
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < cols; c++)
        {
            char ch = lvl[r][c];
            if (ch == '~' && tileT[r][c] > 0)
            {
                tileT[r][c] += DT;
                if (tileT[r][c] >= 0.5f)
                {
                    lvl[r][c] = 'o';
                    tileT[r][c] = 4.0f;
                    pushSfx(gi, sfxQ, S_CRUMBLE);
                    for (int k = 0; k < 5; k++)
                        spawnFx(fx, fxi, FX_DEBRIS, c * CELL + randf(4, 60), r * CELL + randf(0, 40), randf(-2, 2),
                                randf(-3, 1), 0.9f, 0, 0, 1);
                }
            }
            else if (ch == 'o')
            {
                tileT[r][c] -= DT;
                if (tileT[r][c] <= 0)
                {
                    if (anyBodyOnCell(pl, en, eni, r, c) || anyBodyOnCell(pl, en, eni, r - 1, c)) tileT[r][c] = 0.3f;
                    else { lvl[r][c] = '~'; tileT[r][c] = 0; }
                }
            }
            else if (ch == 'v')
            {
                tileT[r][c] -= DT;
                if (tileT[r][c] <= 0)
                {
                    if (anyBodyOnCell(pl, en, eni, r, c)) tileT[r][c] = 0.3f;
                    else { lvl[r][c] = 'V'; tileT[r][c] = 0; }
                }
            }
        }
}

// ---------------------------------------------------------------- hazards
void updateHazards(char** lvl, int cols, float pl[], int pli[], float fx[][XF_COUNT], int fxi[][XI_COUNT], float gf[],
                   int gi[], int sfxQ[])
{
    if (pli[PI_STATE] == PS_DEAD) return;
    float x = pl[P_X], y = pl[P_Y], w = pl[P_W], h = pl[P_H];
    float cx = x + w / 2;
    if (y > ROWS * CELL + 10) { killPlayer(pl, pli, gf, gi, sfxQ, true); return; }
    // water: drowning
    int wr = floorDiv(y + h - 20, CELL), wc = floorDiv(cx, CELL);
    if (cellAt(lvl, cols, wr, wc) == 'W')
    {
        spawnFx(fx, fxi, FX_SPLASH, cx, wr * CELL - 8, 0, 0, 0.4f, 0, 0, 1);
        if (gi[GI_AUTOPLAY] == 2) { pl[P_Y] = wr * CELL - h - 200; pl[P_VY] = -10; return; }
        killPlayer(pl, pli, gf, gi, sfxQ, true);
        return;
    }
    int r0 = floorDiv(y, CELL), r1 = floorDiv(y + h - 1, CELL);
    int c0 = floorDiv(x, CELL), c1 = floorDiv(x + w - 1, CELL);
    for (int r = r0; r <= r1; r++)
        for (int c = c0; c <= c1; c++)
        {
            char ch = cellAt(lvl, cols, r, c);
            if (ch == '^' && overlap(x, y, w, h, (float)(c * CELL + 6), (float)(r * CELL + 30), CELL - 12.0f, 34.0f))
            {
                hurtPlayer(30, cx + (pl[P_VX] > 0 ? 40.0f : -40.0f), pl, pli, gf, gi, sfxQ);
                pl[P_VY] = -12;
            }
            if (ch == 'G' && overlap(x, y, w, h, (float)(c * CELL), (float)(r * CELL + 14), (float)CELL, (float)CELL))
            {
                if (hurtPlayer(35, cx, pl, pli, gf, gi, sfxQ)) pushSfx(gi, sfxQ, S_ZAP);
                if (pli[PI_STATE] != PS_DEAD) { pl[P_VY] = -15.5f; pli[PI_GROUND] = 0; }
                spawnFx(fx, fxi, FX_SPLASH, cx, r * CELL, 0, 0, 0.4f, 0, 0, 1);
            }
        }
    // electrified floor under the feet
    if (pli[PI_GROUND])
    {
        int fr = (int)floor((y + h) / CELL + 0.5f);
        for (int c = c0; c <= c1; c++)
            if (cellAt(lvl, cols, fr, c) == 'E' && elecState(gf[G_TIME], c) == 2)
            {
                if (hurtPlayer(20, cx, pl, pli, gf, gi, sfxQ)) pushSfx(gi, sfxQ, S_ZAP);
                if (pli[PI_STATE] != PS_DEAD) { pl[P_VY] = -11; pli[PI_GROUND] = 0; }
                break;
            }
    }
    // laser beams on this screen
    int sc0 = gi[GI_CAM] * SCOLS;
    for (int c = sc0; c < sc0 + SCOLS && c < cols; c++)
        for (int r = 0; r < ROWS; r++)
        {
            if (lvl[r][c] != 'L' || laserState(gf[G_TIME], c) != 2) continue;
            int rb = r + 1;
            while (rb < ROWS && !beamBlocker(lvl[rb][c])) rb++;
            if (overlap(x, y, w, h, (float)(c * CELL + 22), (float)((r + 1) * CELL), 20.0f, (float)((rb - r - 1) * CELL)))
            {
                if (hurtPlayer(25, cx + (pl[P_FACE] > 0 ? 40.0f : -40.0f), pl, pli, gf, gi, sfxQ)) pushSfx(gi, sfxQ, S_ZAP);
            }
        }
}

// ---------------------------------------------------------------- items
// an empty cell with safe, solid footing below it (a pickup resting here can be walked to)
bool healthSpot(char** lvl, int cols, int r, int c)
{
    if (r < 1 || r >= ROWS - 1 || c < 0 || c >= cols) return false;
    if (lvl[r][c] != '.' || isSolidCh(cellAt(lvl, cols, r - 1, c))) return false;
    char below = cellAt(lvl, cols, r + 1, c);
    if (!supportAt(lvl, cols, r + 1, c) || below == '~' || below == 'E' || below == 'V' || below == 'o' ||
        isObjectCell(below))
        return false;
    return true;
}

void applyItem(int kind, float pl[], int pli[], float fx[][XF_COUNT], int fxi[][XI_COUNT], int gi[], int sfxQ[])
{
    float cx = pl[P_X] + pl[P_W] / 2, ty = pl[P_Y] - 14;
    switch (kind)
    {
    case IK_AMMO: pli[PI_AMMO] = clampi(pli[PI_AMMO] + 3, 0, 15); popupMsg(fx, fxi, cx, ty, MSG_AMMO, FC_GREEN);
        pushSfx(gi, sfxQ, S_PICKUP); break;
    case IK_NADE: pli[PI_NADES] = clampi(pli[PI_NADES] + 1, 0, 5); popupMsg(fx, fxi, cx, ty, MSG_NADE, FC_GREEN);
        pushSfx(gi, sfxQ, S_PICKUP); break;
    case IK_BOOST: pl[P_BOOST] = 8.0f; popupMsg(fx, fxi, cx, ty, MSG_BOOST, FC_ORANGE); pushSfx(gi, sfxQ, S_POWER); break;
    case IK_HEALTH:
    {
        // restore 100 HP; anything above the cap is banked for the next life
        float maxHP = fighterMaxHP(gi[GI_FIGHTER]);
        float total = pl[P_HP] + 100;
        float cap = pl[P_HP] > maxHP ? pl[P_HP] : maxHP;   // keep existing over-health
        if (total > cap) pl[P_CARRY] = clampf(pl[P_CARRY] + (total - cap), 0, 100);
        pl[P_HP] = total < cap ? total : cap;
        pl[P_SHIELD] = 4.0f;
        popupMsg(fx, fxi, cx, ty, MSG_HEALTH, FC_GREEN);
        if (pl[P_CARRY] > 0) popupMsg(fx, fxi, cx, ty - 22, MSG_BANK, FC_YELLOW);
        pushSfx(gi, sfxQ, S_HEALTH);
        break;
    }
    case IK_TIME: pl[P_SLOW] = 7.0f; popupMsg(fx, fxi, cx, ty, MSG_TIME, FC_CYAN); pushSfx(gi, sfxQ, S_POWER); break;
    case IK_COIN: break;      // handled by updateItems (it needs the coin's value)
    case IK_DJUMP:
        if (!pli[PI_HASDJ]) { pl[P_KIN] = 0; pl[P_DJCOST] = 0; }
        pli[PI_HASDJ] = 1;
        popupMsg(fx, fxi, cx, ty, MSG_DJUMP, FC_ORANGE);
        pushSfx(gi, sfxQ, S_POWER);
        break;
    }
}

void updateItems(float it[][IF_COUNT], int iti[][II_COUNT], float pl[], int pli[], float fx[][XF_COUNT],
                 int fxi[][XI_COUNT], float gf[], int gi[], int sfxQ[], char** lvl, int cols, float lf[][LF_COUNT],
                 int lfi[][LI_COUNT])
{
    for (int i = 0; i < MAX_IT; i++)
    {
        if (!iti[i][II_ON]) continue;
        it[i][I_T] += DT;
        if (it[i][I_LIFE] > 0 && iti[i][II_KIND] == IK_COIN)    // dropped coins drift up, then hover
        {
            it[i][I_LIFE] -= DT;
            if (it[i][I_LIFE] <= 0) { iti[i][II_ON] = 0; continue; }
            it[i][I_Y] += it[i][I_VY];
            it[i][I_VY] = approach(it[i][I_VY], 0, 0.15f);
        }
        else if (it[i][I_LIFE] > 0)   // timed (dropped / spawned) items fall and expire
        {
            it[i][I_LIFE] -= DT;
            if (it[i][I_LIFE] <= 0) { iti[i][II_ON] = 0; continue; }
            it[i][I_VY] += 0.5f;
            if (it[i][I_VY] > 12) it[i][I_VY] = 12;
            float bx = it[i][I_X] + 16, by = it[i][I_Y] + 8;
            int li;
            int f = moveBox(lvl, cols, bx, by, 32, 56, 0, it[i][I_VY], false, true, lf, lfi, gi[GI_NLIFT], li);
            if (f & MV_LAND) it[i][I_VY] = 0;
            it[i][I_X] = bx - 16;
            it[i][I_Y] = by - 8;
            char under = cellAt(lvl, cols, floorDiv(it[i][I_Y] + 60, CELL), floorDiv(it[i][I_X] + 32, CELL));
            if (it[i][I_Y] > ROWS * CELL || under == 'W' || under == 'G') { iti[i][II_ON] = 0; continue; }
        }
        if (pli[PI_STATE] != PS_DEAD &&
            overlap(it[i][I_X] + 10, it[i][I_Y] + 10, 44, 50, pl[P_X], pl[P_Y], pl[P_W], pl[P_H]))
        {
            if (iti[i][II_KIND] == IK_COIN)
                awardCoins(gi, sfxQ, fx, fxi, it[i][I_X] + 32, it[i][I_Y], iti[i][II_VAL] > 0 ? iti[i][II_VAL] : 1);
            else applyItem(iti[i][II_KIND], pl, pli, fx, fxi, gi, sfxQ);
            iti[i][II_ON] = 0;
        }
    }
    // health regeneration pickup: every 25 s, lasts 6 s.  It must be somewhere you can actually
    // reach in those 6 s: first choice is along the floor you are standing on, else a spot
    // within a short hop of your height on this screen.
    gf[G_HEALTHT] -= DT;
    if (gf[G_HEALTHT] <= 0)
    {
        gf[G_HEALTHT] = 1.0f;                          // retry soon if no good spot exists right now
        if (pli[PI_STATE] == PS_DEAD) return;
        int c0 = gi[GI_CAM] * SCOLS, c1 = c0 + SCOLS - 1;
        if (c1 >= cols) c1 = cols - 1;
        float pcx = pl[P_X] + pl[P_W] / 2, feet = pl[P_Y] + pl[P_H];
        int pc = floorDiv(pcx, CELL);
        int fr = (int)floor(feet / CELL + 0.5f);       // the row the player stands on
        int candR[ROWS * SCOLS], candC[ROWS * SCOLS];
        int n = 0;
        if (pli[PI_GROUND])
            for (int dir = -1; dir <= 1; dir += 2)
                for (int c = pc + dir; c >= c0 && c <= c1 && abs(c - pc) <= 9; c += dir)
                {
                    if (!cellFreeForBody(lvl, cols, fr - 1, c) || isSolidCh(cellAt(lvl, cols, fr - 2, c))) break;
                    char flo = cellAt(lvl, cols, fr, c);
                    if (!supportAt(lvl, cols, fr, c) || flo == 'o') break;     // the floor ends here
                    if (abs(c - pc) >= 2 && healthSpot(lvl, cols, fr - 1, c)) { candR[n] = fr - 1; candC[n] = c; n++; }
                }
        if (n == 0)
            for (int r = 2; r <= ROWS - 2; r++)
                for (int c = c0 + 1; c < c1; c++)
                {
                    if (!healthSpot(lvl, cols, r, c)) continue;
                    float dy = (r + 1) * CELL - feet;
                    if (dy < -130 || dy > 200 || abs(c - pc) < 2 || abs(c - pc) > 8) continue;
                    candR[n] = r;
                    candC[n] = c;
                    n++;
                }
        if (n == 0) return;
        int k = rand() % n;
        float ix = candC[k] * CELL + CELL / 2.0f, iy = (candR[k] + 1) * CELL - 32.0f;
        int slot = spawnItem(it, iti, IK_HEALTH, ix, iy, 6.0f);
        if (slot >= 0) { it[slot][I_VY] = 0; spawnFx(fx, fxi, FX_POOF, ix, iy, 0, 0, 0.4f, 0, 0, 1); }
        gf[G_HEALTHT] = 25.0f;
    }
}

// ---------------------------------------------------------------- ropes idle
void updateRopes(float rp[][OF_COUNT], int nRope, int pli[])
{
    for (int k = 0; k < nRope; k++)
    {
        if (pli[PI_STATE] == PS_SWING && pli[PI_ROPE] == k) continue;
        rp[k][O_OMG] += -(GRAVITY / rp[k][O_LEN]) * sin(rp[k][O_ANG]);
        rp[k][O_OMG] *= 0.985f;
        rp[k][O_ANG] += rp[k][O_OMG];
        if (fabs(rp[k][O_ANG]) < 0.02f && fabs(rp[k][O_OMG]) < 0.001f) rp[k][O_OMG] += 0.0015f;
    }
}

// ---------------------------------------------------------------- checkpoints / gate / arena
// stages 2 and 3 end in a stage-boss arena (after the quota); 4 and 5 have their bosses from the start
bool levelHasBoss(int level) { return level >= 2; }

// what the HUD objective line should say right now (ObjState in core.h)
int objectiveState(int gi[], int rem[], int eni[][EI_COUNT])
{
    if (gi[GI_BOSSDEAD]) return OBJ_BOSSDOWN;
    if (gi[GI_ARENA]) return OBJ_BOSSFIGHT;
    int lv = gi[GI_LEVEL];
    if (remainingTotal(rem) + aliveCounted(eni) > 0 && !gi[GI_GATEOPEN]) return OBJ_HOSTILES;
    if (lv == 1) return OBJ_EXIT;
    return OBJ_BOSSGO;
}

// returns 1 when the level has been cleared this step
int updateFlow(char** lvl, int cols, float pl[], int pli[], float en[][EF_COUNT], int eni[][EI_COUNT],
               float fx[][XF_COUNT], int fxi[][XI_COUNT], float gf[], int gi[], int sfxQ[], int rem[], int area[][AR_COUNT])
{
    if (pli[PI_STATE] == PS_DEAD) return 0;
    float x = pl[P_X], y = pl[P_Y], w = pl[P_W], h = pl[P_H];
    int r0 = floorDiv(y, CELL), r1 = floorDiv(y + h - 1, CELL);
    int c0 = floorDiv(x, CELL), c1 = floorDiv(x + w - 1, CELL);
    if (gf[G_GATEMSG] > 0) gf[G_GATEMSG] -= DT;
    for (int r = r0; r <= r1; r++)
        for (int c = c0; c <= c1; c++)
        {
            if (r < 0 || r >= ROWS || c < 0 || c >= cols) continue;
            if (lvl[r][c] == 'K')
            {
                for (int rr = 0; rr < ROWS; rr++)
                    for (int cc = 0; cc < cols; cc++) if (lvl[rr][cc] == 'Q') lvl[rr][cc] = 'K';
                lvl[r][c] = 'Q';
                pl[P_RESX] = c * CELL + CELL / 2.0f;
                pl[P_RESY] = (float)((r + 1) * CELL);
                pushSfx(gi, sfxQ, S_CHECK);
                popupMsg(fx, fxi, c * CELL + 32.0f, r * CELL - 10.0f, MSG_CHECK, FC_GREEN);
            }
            if (lvl[r][c] == 'X')
            {
                if (gi[GI_GATEOPEN] && !levelHasBoss(gi[GI_LEVEL])) return 1;
                if (gf[G_GATEMSG] <= 0)
                {
                    // say WHY it is shut and how much is left to do
                    gf[G_GATEMSG] = 2.0f;
                    int left = remainingTotal(rem) + aliveCounted(eni);
                    popupBanner(fx, fxi, c * CELL + 32.0f, r * CELL - 90.0f, MSG_LOCKED, FC_RED, 1.8f);
                    popupBanner(fx, fxi, c * CELL + 32.0f, r * CELL - 60.0f, MSG_LEFT + left, FC_YELLOW, 1.8f);
                    pushSfx(gi, sfxQ, S_CLICK);
                }
            }
        }
    if (gi[GI_LEVEL] < 4 && !gi[GI_GATEOPEN])
    {
        // progress call-outs as the quota runs down
        int left = remainingTotal(rem) + aliveCounted(eni);
        if (left < gi[GI_LEFTSEEN])
        {
            gi[GI_LEFTSEEN] = left;
            float bx = gi[GI_CAM] * SCR_W + SCR_W / 2.0f;
            if (left == 1) popupBanner(fx, fxi, bx, 230, MSG_LASTONE, FC_ORANGE, 2.0f);
            else if (left == 10 || left == 5 || left == 3 || left == 2)
                popupBanner(fx, fxi, bx, 230, MSG_LEFT + left, FC_YELLOW, 1.6f);
        }
        if (left == 0)
        {
            gi[GI_GATEOPEN] = 1;
            pushSfx(gi, sfxQ, S_GATE);
            float bx = gi[GI_CAM] * SCR_W + SCR_W / 2.0f;
            if (levelHasBoss(gi[GI_LEVEL]) && gf[G_BOSSX] > 0)
            {
                // quota done: the stage boss now waits (dormant) in the arena at the end of the stage
                int type = gi[GI_LEVEL] == 2 ? ET_BULL : ET_REAPER;
                gi[GI_BOSS] = spawnEnemyAt(en, eni, type, gf[G_BOSSX], gf[G_BOSSY], 0, -1);
                popupBanner(fx, fxi, bx, 230, MSG_BOSSGO, FC_ORANGE, 3.5f);
            }
            else popupBanner(fx, fxi, bx, 230, MSG_GATE, FC_GREEN, 3.0f);
        }
    }
    // boss arena
    if (levelHasBoss(gi[GI_LEVEL]) && gi[GI_BOSS] >= 0 && !gi[GI_ARENA])
    {
        int arena = floorDiv(gf[G_BOSSX], SCR_W);
        float gateX = gf[G_ARENAX] > 0 ? gf[G_ARENAX] + 36 : arena * SCR_W + 100.0f;
        if (gi[GI_CAM] == arena && x > gateX)
        {
            gi[GI_ARENA] = 1;
            gi[GI_NOSPAWN] = 1;
            clearAllAreas(area, rem);
            for (int i = 0; i < MAX_EN; i++)
                if (eni[i][EI_ON] && eni[i][EI_COUNTED]) eni[i][EI_ON] = 0;
            for (int r = 0; r < ROWS; r++)
                for (int c = 0; c < cols; c++) if (lvl[r][c] == 'y') lvl[r][c] = 'Y';
            int b = gi[GI_BOSS];
            if (eni[b][EI_ON])
            {
                setEnemyState(b, 1, en, eni);
                en[b][E_T1] = (eni[b][EI_TYPE] == ET_BULL || eni[b][EI_TYPE] == ET_REAPER) ? 1.3f : 2.0f;
                en[b][E_T2] = 0;
            }
            // the respawn point moves inside the sealed arena: dying can never lock you out
            bool found = false;
            int cFrom = gf[G_ARENAX] > 0 ? floorDiv(gf[G_ARENAX], CELL) : arena * SCOLS;
            for (int c = cFrom; c < arena * SCOLS + SCOLS && c < cols && !found; c++)
                for (int r = 0; r < ROWS && !found; r++)
                    if (lvl[r][c] == 'K' || lvl[r][c] == 'Q')
                    {
                        for (int rr = 0; rr < ROWS; rr++)
                            for (int cc = 0; cc < cols; cc++) if (lvl[rr][cc] == 'Q') lvl[rr][cc] = 'K';
                        lvl[r][c] = 'Q';
                        pl[P_RESX] = c * CELL + CELL / 2.0f;
                        pl[P_RESY] = (float)((r + 1) * CELL);
                        found = true;
                    }
            if (!found && pli[PI_GROUND]) { pl[P_RESX] = x + w / 2; pl[P_RESY] = y + h; }
            if (gi[GI_LEVEL] == 5) { pushSfx(gi, sfxQ, S_SCREAM); gf[G_LIGHTNING] = 1.0f; }
            pushSfx(gi, sfxQ, S_ROAR);
            addShake(gf, 0.8f);
        }
    }
    if (levelHasBoss(gi[GI_LEVEL]) && gi[GI_BOSSDEAD])
    {
        if (gf[G_CLEART] == 0 && gi[GI_LEVEL] <= 3)
            popupBanner(fx, fxi, gi[GI_CAM] * SCR_W + SCR_W / 2.0f, 230, MSG_BOSSDOWN, FC_GREEN, 2.0f);
        // a 2 s victory beat after the boss falls (its own timer: the menu clock is not reset here)
        gf[G_CLEART] += DT;
        if (gf[G_CLEART] > 2.0f) return 1;
    }
    return 0;
}

// ---------------------------------------------------------------- horror atmosphere
// lightning storms, whispers and creaks in the dark, heartbeat at low HP, jump scares
void updateAtmosphere(char** lvl, int cols, float pl[], int pli[], float gf[], int gi[], int sfxQ[])
{
    int lv = gi[GI_LEVEL];
    if (gf[G_LIGHTNING] > 0) gf[G_LIGHTNING] -= DT * 1.6f;
    if (gf[G_SCARE] > 0) gf[G_SCARE] -= DT;
    gf[G_AMBIENT] -= DT;
    if (gf[G_AMBIENT] <= 0)
    {
        gf[G_AMBIENT] = randf(9, 20);
        int roll = rand() % 3;
        if (lv == 1 || (lv == 5 && roll == 0) || (lv == 3 && roll == 1))
        {
            gf[G_LIGHTNING] = lv == 3 ? 0.5f : 0.9f;
            pushSfx(gi, sfxQ, S_THUNDER);
        }
        else if (lv == 5) pushSfx(gi, sfxQ, roll == 1 ? S_WHISPER : S_CREAK);
    }
    // heartbeat when close to death
    if (pli[PI_STATE] != PS_DEAD && pl[P_HP] < 30)
    {
        gf[G_HEART] -= DT;
        if (gf[G_HEART] <= 0) { gf[G_HEART] = 0.85f; pushSfx(gi, sfxQ, S_HEART); }
    }
    else gf[G_HEART] = 0;
    // jump-scare triggers (J) fire once
    if (pli[PI_STATE] == PS_DEAD) return;
    int r0 = floorDiv(pl[P_Y], CELL), r1 = floorDiv(pl[P_Y] + pl[P_H] - 1, CELL);
    int c0 = floorDiv(pl[P_X], CELL), c1 = floorDiv(pl[P_X] + pl[P_W] - 1, CELL);
    for (int r = r0; r <= r1; r++)
        for (int c = c0; c <= c1; c++)
            if (r >= 0 && r < ROWS && c >= 0 && c < cols && lvl[r][c] == 'J')
            {
                lvl[r][c] = '.';
                gf[G_SCARE] = 0.45f;
                gf[G_LIGHTNING] = 0.6f;
                addShake(gf, 0.45f);
                pushSfx(gi, sfxQ, S_SCREAM);
            }
}

// ---------------------------------------------------------------- one fixed step of gameplay// returns: 0 continue, 1 level cleared, 2 game over
int stepGame(const int keys[], const int prev[], float pl[], int pli[], float en[][EF_COUNT], int eni[][EI_COUNT],
             float pr[][RF_COUNT], int pri[][RI_COUNT], float fx[][XF_COUNT], int fxi[][XI_COUNT],
             float it[][IF_COUNT], int iti[][II_COUNT], float rp[][OF_COUNT], float lf[][LF_COUNT],
             int lfi[][LI_COUNT], float ob[][OB_COUNT], int obi[][OBI_COUNT], int area[][AR_COUNT], float st[][2], float gf[], int gi[], int sfxQ[], char** lvl, float** tileT,
             int rem[], int order[], float brain[])
{
    int cols = gi[GI_COLS];
    if (gf[G_SHAKE] > 0) gf[G_SHAKE] -= DT;
    // hit-stop: the world holds still for a few frames after a whip hit.  Presses made
    // during the freeze are buffered so no input is ever swallowed.
    if (gf[G_HITSTOP] > 0)
    {
        gf[G_HITSTOP] -= DT;
        if (pressed(keys, prev, K_JUMP) || (pressed(keys, prev, K_UP) && pli[PI_STATE] == PS_NORMAL))
            pl[P_JBUF] = 0.12f;
        if (pressed(keys, prev, K_ATTACK)) pl[P_ABUF] = 0.15f;
        return 0;
    }
    gf[G_TIME] += DT;
    gf[G_LTIME] += DT;
    gf[G_TS] = pl[P_SLOW] > 0 ? 0.5f : 1.0f;
    if (gf[G_REDFLASH] > 0) gf[G_REDFLASH] -= DT;

    updateLifts(lf, lfi, gi[GI_NLIFT], gf[G_TS]);
    updateSwingPlatforms(ob, obi, lf, gi, gf[G_TS]);
    updateRopes(rp, gi[GI_NROPE], pli);
    updatePlayer(keys, prev, pl, pli, en, eni, pr, pri, fx, fxi, it, iti, gf, gi, sfxQ, lvl, tileT, cols, lf, lfi, rp,
                 ob, obi);
    // flip-screen camera: snap to the screen that contains the player.  A few pixels of
    // hysteresis stop the view ping-ponging when the body jitters on a screen boundary.
    if (pli[PI_STATE] != PS_DEAD)
    {
        int maxCam = cols / SCOLS - 1;
        float pcx = pl[P_X] + pl[P_W] / 2;
        int cam = clampi(floorDiv(pcx, SCR_W), 0, maxCam);
        int cur = gi[GI_CAM];
        if (cam != cur && cur >= 0 && cur <= maxCam && abs(cam - cur) == 1)
        {
            float edge = (float)((cam > cur ? cam : cur) * SCR_W);
            if (fabs(pcx - edge) < 8.0f) cam = cur;
        }
        gi[GI_CAM] = cam;
    }
    updateHazards(lvl, cols, pl, pli, fx, fxi, gf, gi, sfxQ);
    updateEnemies(pl, pli, en, eni, pr, pri, fx, fxi, it, iti, gf, gi, sfxQ, lvl, cols, lf, lfi, rem, st, brain);
    updateObjects(pl, pli, en, eni, ob, obi, fx, fxi, gf, gi, sfxQ, lvl, cols);
    updateProjectiles(pl, pli, en, eni, pr, pri, fx, fxi, it, iti, gf, gi, sfxQ, lvl, tileT, cols, lf, lfi, ob, obi);
    updateTiles(lvl, tileT, cols, pl, en, eni, fx, fxi, gi, sfxQ);
    updateItems(it, iti, pl, pli, fx, fxi, gf, gi, sfxQ, lvl, cols, lf, lfi);
    updateAreas(pl, pli, en, eni, fx, fxi, gf, gi, rem, lvl, cols, st, ob, obi, area);
    (void)order;
    updateFx(fx, fxi);
    brainObserve(brain, pl, pli, en, eni);
    updateAtmosphere(lvl, cols, pl, pli, gf, gi, sfxQ);
    int res = updateFlow(lvl, cols, pl, pli, en, eni, fx, fxi, gf, gi, sfxQ, rem, area);
    if (res == 1) return 1;
    if (pli[PI_STATE] == PS_DEAD && pl[P_DEADT] > 1.6f)
    {
        if (pli[PI_LIVES] <= 0) return 2;
        respawnPlayer(pl, pli, en, eni, pri, gi, rem);
        resetObjectsForLife(ob, obi, gi);
    }
    return 0;
}

// level-clear bonuses (spec scoring table). Fills GI_BONUS1..4 for the tally screen.
void awardLevelBonuses(float gf[], int gi[])
{
    int lv = gi[GI_LEVEL];
    int clear = lv == 1 ? 1000 : lv == 2 ? 1500 : lv == 3 ? 2000 : lv == 4 ? 3000 : 5000;
    int speed = 0;
    if (lv == 1)
    {
        float t = gf[G_LTIME];
        if (t < 30) speed = 1200;
        else if (t < 45) speed = 1000;
        else if (t < 60) speed = 500;
    }
    int nodeath = (lv == 3 && gi[GI_FROML1] && gi[GI_RUNDEATHS] == 0) ? 5000 : 0;
    gi[GI_BONUS1] = clear;
    gi[GI_BONUS2] = speed;
    gi[GI_BONUS3] = nodeath;
    gi[GI_BONUS4] = gi[GI_KILLPTS];
    gi[GI_SCORE] += clear + speed + nodeath;
    int coinBonus[6] = { 0, 15, 20, 25, 40, 60 };
    gi[GI_COINS] += coinBonus[clampi(lv, 1, 5)];
}

#endif
