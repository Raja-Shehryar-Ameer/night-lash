// ============================================================================
//  enemies.h  -  per-type state machines (ts = time scale for TIME DILATION)
// ============================================================================
#ifndef NL_ENEMIES_H
#define NL_ENEMIES_H
#include "combat.h"
#include "brain.h"

bool supportAt(char** lvl, int cols, int r, int c)
{
    return solidAt(lvl, cols, r, c) || oneWayAt(lvl, cols, r, c, true);
}

// gravity + tile collision for walking enemies. returns MoveFlags
int enemyPhysics(int i, float en[][EF_COUNT], int eni[][EI_COUNT], char** lvl, int cols, float lf[][LF_COUNT],
                 int lfi[][LI_COUNT], int nLift, float ts, bool dropThrough)
{
    en[i][E_VY] += GRAVITY * ts;
    if (en[i][E_VY] > 16) en[i][E_VY] = 16;
    float dx = en[i][E_VX] * ts, dy = en[i][E_VY] * ts;
    if (eni[i][EI_GROUND])
    {
        char under = tileUnderFeet(lvl, cols, en[i][E_X], en[i][E_Y], en[i][E_W], en[i][E_H], 0.5f);
        // belts nudge enemies (slower than their walk, so a crawler can still work against one)
        if (under == '<' || under == '{') dx -= 1.0f * ts;
        if (under == '>' || under == '}') dx += 1.0f * ts;
    }
    int li;
    int f = moveBox(lvl, cols, en[i][E_X], en[i][E_Y], en[i][E_W], en[i][E_H], dx, dy, dropThrough, true, lf,
                    lfi, nLift, li);
    if (f & MV_LAND) { en[i][E_VY] = 0; eni[i][EI_GROUND] = 1; }
    else
    {
        eni[i][EI_GROUND] = groundCheck(lvl, cols, en[i][E_X], en[i][E_Y], en[i][E_W], en[i][E_H], dropThrough,
                                        true, lf, lfi, nLift, li) ? 1 : 0;
        if (eni[i][EI_GROUND] && en[i][E_VY] > 0) en[i][E_VY] = 0;
    }
    if (f & MV_CEIL) en[i][E_VY] = 0;
    if (eni[i][EI_GROUND] && li >= 0 && lf[li][L_DX] != 0)
    {
        // ride the lift, but through the collision sweep (never shoved into a wall)
        int dummy;
        f |= moveBox(lvl, cols, en[i][E_X], en[i][E_Y], en[i][E_W], en[i][E_H], lf[li][L_DX], 0, dropThrough, true,
                     lf, lfi, 0, dummy) & MV_WALL;
    }
    return f;
}

bool edgeAhead(int i, float en[][EF_COUNT], int eni[][EI_COUNT], char** lvl, int cols)
{
    float fx = eni[i][EI_DIR] > 0 ? en[i][E_X] + en[i][E_W] + 2 : en[i][E_X] - 2;
    int c = floorDiv(fx, CELL);
    int r = floorDiv(en[i][E_Y] + en[i][E_H] + 2, CELL);
    char below = cellAt(lvl, cols, r, c);
    if (below == 'W' || below == 'G' || below == '^') return true;
    return !supportAt(lvl, cols, r, c);
}

void enemyShoot(float pr[][RF_COUNT], int pri[][RI_COUNT], int gi[], int sfxQ[], int type, float x, float y,
                float tx, float ty, float speed, float dmg, float spread)
{
    float dx = tx - x, dy = ty - y;
    float d = sqrt(dx * dx + dy * dy);
    if (d < 1) d = 1;
    float ang = atan2(dy, dx) + spread;
    float w = 28, h = 28;
    if (type == PT_DSHOT) { w = 20; h = 20; }
    if (type == PT_ORB) { w = 36; h = 36; }
    spawnProj(pr, pri, gi, type, 1, x, y, cos(ang) * speed, sin(ang) * speed, w, h, 6.0f, dmg);
    (void)sfxQ;
}

float floorBelow(char** lvl, int cols, float x, float fromY)
{
    int c = floorDiv(x, CELL);
    for (int r = clampi(floorDiv(fromY, CELL), 1, ROWS - 1); r < ROWS; r++)
        if (supportAt(lvl, cols, r, c)) return (float)(r * CELL);
    return 12.0f * CELL;
}

// while a boss is dying nothing may still kill the player: its shots vanish and Hart is safe
void bossDyingCleanup(float pl[], float pr[][RF_COUNT], int pri[][RI_COUNT])
{
    (void)pr;
    for (int k = 0; k < MAX_PR; k++) if (pri[k][RI_ON] && pri[k][RI_ENEMY]) pri[k][RI_ON] = 0;
    if (pl[P_INVUL] < 0.5f) pl[P_INVUL] = 0.5f;
}

float mindDecisionDelay(int phase) { return phase == 0 ? 1.05f : (phase == 1 ? 0.8f : 0.55f); }

// THE HOLLOW MIND: reflexes every frame, brain-chosen attacks, predictive aim
void updateMind(int i, float pl[], int pli[], float en[][EF_COUNT], int eni[][EI_COUNT], float pr[][RF_COUNT],
                int pri[][RI_COUNT], float fx[][XF_COUNT], int fxi[][XI_COUNT], float gf[], int gi[], int sfxQ[],
                char** lvl, int cols, float brain[])
{
    float ts = gf[G_TS];
    float dt = DT * ts;
    float& x = en[i][E_X];
    float& y = en[i][E_Y];
    float w = en[i][E_W], h = en[i][E_H];
    int& state = eni[i][EI_STATE];
    int& sub = eni[i][EI_SUB];
    float cx = x + w / 2, cy = y + h / 2;
    float pcx = pl[P_X] + pl[P_W] / 2, pcy = pl[P_Y] + pl[P_H] / 2;
    bool pAlive = pli[PI_STATE] != PS_DEAD;
    float arenaL = (float)(floorDiv(gf[G_BOSSX], SCR_W) * SCR_W + 70);
    float arenaR = arenaL + SCR_W - 140;
    float floorY = floorBelow(lvl, cols, cx, cy);
    if (floorY > 12 * CELL) floorY = 12.0f * CELL;

    if (state == 0)        // dormant until the arena seals
    {
        y = en[i][E_BY] - h - 80 + sin(en[i][E_ANIM] * 1.5f) * 8;
        return;
    }
    if (state == 99)       // dying
    {
        en[i][E_T1] -= DT;
        en[i][E_T2] -= DT;
        y -= 0.4f;
        bossDyingCleanup(pl, pr, pri);
        if (en[i][E_T2] <= 0)
        {
            en[i][E_T2] = 0.1f;
            spawnFx(fx, fxi, FX_EXPLO, x + randf(0, w), y + randf(0, h), 0, 0, 0.55f, 0, 0, 1);
            pushSfx(gi, sfxQ, S_EXPLODE);
            addShake(gf, 0.35f);
        }
        if (en[i][E_T1] <= 0)
        {
            eni[i][EI_ON] = 0;
            gi[GI_BOSSDEAD] = 1;
            gi[GI_SCORE] += 10000;
            gi[GI_KILLPTS] += 10000;
            awardCoins(gi, sfxQ, fx, fxi, cx, y - 30, 100);
            popupNum(fx, fxi, cx, y, 10000);
            pushSfx(gi, sfxQ, S_SCREAM);
            gf[G_LIGHTNING] = 1.0f;
            brainCloseWindow(brain, 0, pl[P_HP], 0);
            brainEndFight(brain, true);
            gi[GI_FIGHTDONE] = 1;
            for (int k = 0; k < 8; k++)
                spawnFx(fx, fxi, FX_EXPLO, x + randf(0, w), y + randf(0, h), 0, 0, 0.55f, 0, 0, 1);
        }
        return;
    }

    // ---------------- phase (it gets faster and sharper as it is hurt)
    float hpR = en[i][E_HP] / en[i][E_MAXHP];
    int phase = hpR > 0.6f ? 0 : (hpR > 0.3f ? 1 : 2);
    if (phase != eni[i][EI_PHASE])
    {
        eni[i][EI_PHASE] = phase;
        pushSfx(gi, sfxQ, S_ROAR);
        pushSfx(gi, sfxQ, S_THUNDER);
        addShake(gf, 0.6f);
        gf[G_LIGHTNING] = 0.9f;
        popupMsg(fx, fxi, cx, y - 20, MSG_ADAPT, FC_RED);
    }
    float tele = phase == 0 ? 1.0f : (phase == 1 ? 0.85f : 0.7f);
    eni[i][EI_DIR] = pcx < cx ? -1 : 1;
    // ---------------- predictive aim: lead the target by its velocity
    float dx = pcx - cx, dy = pcy - cy;
    float dist = sqrt(dx * dx + dy * dy);
    float lead = clampf(dist / 7.0f, 0, 45);
    float tx = pcx + pl[P_VX] * lead;
    float ty = pcy + (pli[PI_GROUND] ? 0 : pl[P_VY] * lead * 0.4f);
    tx = clampf(tx, arenaL, arenaR);
    if (en[i][E_OFF] > 0) en[i][E_OFF] -= dt;
    en[i][E_T1] -= dt;
    int forced = -1;

    // ---------------- reflex layer (only while not committed to an attack)
    if (state == 1 && pAlive)
    {
        for (int k = 0; k < MAX_PR; k++)
        {
            if (!pri[k][RI_ON] || pri[k][RI_ENEMY]) continue;
            float px = pr[k][R_X] + pr[k][R_W] / 2, py = pr[k][R_Y] + pr[k][R_H] / 2;
            float d = sqrt((px - cx) * (px - cx) + (py - cy) * (py - cy));
            if (pri[k][RI_TYPE] == PT_NADE && d < 190 && en[i][E_OFF] <= 0)
            {
                spawnFx(fx, fxi, FX_POOF, cx, cy, 0, 0, 0.4f, 0, 0, 1);
                x = clampf(x + (px < cx ? 300.0f : -300.0f), arenaL, arenaR - w);
                en[i][E_OFF] = phase == 2 ? 2.2f : 3.5f;
                pushSfx(gi, sfxQ, S_BLINK);
                popupMsg(fx, fxi, x + w / 2, y - 10, MSG_EVADE, FC_CYAN);
                break;
            }
            if (pri[k][RI_TYPE] == PT_LASH && d < 280 && (pr[k][R_VX] > 0) == (cx > px)) y -= 6.0f * ts;
        }
        if (phase >= 1 && fabs(pcx - cx) < 80 && pcy > y + h && en[i][E_T1] > 0.15f) forced = MA_WAVE;
        // a learned reflex: it blinks away from a diving Quake Stomp / a charging Warlord's Wave
        int fgt = gi[GI_FIGHTER];
        bool threat = pli[PI_SPACT] && ((fgt == FT_BRILLANTE && pl[P_SPT] <= 0) || fgt == FT_CAOCAO);
        if (threat && brainSpecialRate(brain) > 0.25f && en[i][E_OFF] <= 0 && dist < 330)
        {
            spawnFx(fx, fxi, FX_POOF, cx, cy, 0, 0, 0.4f, 0, 0, 1);
            x = clampf(x + (pcx < cx ? 300.0f : -300.0f), arenaL, arenaR - w);
            en[i][E_OFF] = phase == 2 ? 2.2f : 3.5f;
            pushSfx(gi, sfxQ, S_BLINK);
            popupMsg(fx, fxi, x + w / 2, y - 10, MSG_EVADE, FC_CYAN);
        }
    }

    // ---------------- brain layer: decide
    if (state == 1)
    {
        // it learns to hover outside the Shock Lash / Quake Stomp range when you rely on specials
        float keep = 300 + 90 * brainSpecialRate(brain);
        float side = cx < pcx ? -1.0f : 1.0f;
        float hx = pcx + side * keep - w / 2;
        if (hx < arenaL || hx + w > arenaR) hx = pcx - side * keep - w / 2;
        hx = clampf(hx, arenaL, arenaR - w);
        float hy = clampf(pcy - 240 - h / 2, 110, floorY - h - 120) + sin(en[i][E_ANIM] * 2.0f) * 16;
        x = approach(x, hx, 3.4f * ts);
        y = approach(y, hy, 2.6f * ts);
        if ((en[i][E_T1] <= 0 || forced >= 0) && pAlive)
        {
            int s = brainState(dist, !pli[PI_GROUND] && pli[PI_STATE] != PS_CLIMB, pli[PI_WEAPON], phase);
            brainCloseWindow(brain, s, pl[P_HP], en[i][E_HP]);
            int wraiths = 0;
            for (int k = 0; k < MAX_EN; k++) if (eni[k][EI_ON] && eni[k][EI_TYPE] == ET_WRAITH) wraiths++;
            int a = forced >= 0 ? forced : brainChoose(brain, s, wraiths, pli[PI_WEAPON] == W_GUN);
            brainOpenWindow(brain, s, a, pl[P_HP], en[i][E_HP]);
            gi[GI_THINK] = a;
            gf[G_THINKT] = 0;
            state = 10 + a;
            sub = 0;
            en[i][E_T3] = 0;
            float telegraph[MA_COUNT] = { 0.35f, 0.6f, 0.0f, 0.0f, 0.3f, 0.0f, 0.0f, 0.4f };
            en[i][E_T1] = telegraph[a] * tele;
        }
        return;
    }

    // ---------------- execution layer
    int a = state - 10;
    bool done = false;
    switch (a)
    {
    case MA_SPIT:
        if (sub == 0 && en[i][E_T1] <= 0)
        {
            int n = 3 + phase;
            for (int k = 0; k < n; k++)
            {
                float ang = atan2(ty - (cy + 30), tx - cx) + (k - (n - 1) / 2.0f) * 0.17f;
                spawnProj(pr, pri, gi, PT_SOUL, 1, cx, cy + 30, cos(ang) * 7.0f, sin(ang) * 7.0f, 30, 30, 4.0f, 18);
            }
            pushSfx(gi, sfxQ, S_SOUL);
            sub = 1;
            en[i][E_T1] = 0.45f;
        }
        else if (sub == 1 && en[i][E_T1] <= 0) done = true;
        break;
    case MA_LUNGE:
        if (sub == 0)
        {
            x += randf(-3, 3);
            if (en[i][E_T1] <= 0)
            {
                float lx = tx - cx, ly = ty - cy;
                float d = sqrt(lx * lx + ly * ly) + 1;
                float sp = phase == 2 ? 15.0f : 13.0f;
                en[i][E_VX] = lx / d * sp;
                en[i][E_VY] = ly / d * sp;
                sub = 1;
                en[i][E_T1] = 0.5f;
                pushSfx(gi, sfxQ, S_DASH);
            }
        }
        else if (sub == 1)
        {
            x += en[i][E_VX] * ts;
            y += en[i][E_VY] * ts;
            if (en[i][E_T1] <= 0) { sub = 2; en[i][E_T1] = 0.3f; }
        }
        else if (en[i][E_T1] <= 0) done = true;
        break;
    case MA_TENT:
        if (sub == 0)
        {
            int n = phase >= 1 ? 5 : 3;
            float gap = phase >= 1 ? 150.0f : 170.0f;
            for (int k = 0; k < n; k++)
            {
                float xk = clampf(tx + (k - (n - 1) / 2.0f) * gap, arenaL, arenaR);
                float fy = floorBelow(lvl, cols, xk, pcy - 40);
                int p = spawnProj(pr, pri, gi, PT_TENTACLE, 1, xk, fy - 100, 0, 0, 52, 200, 1.4f, 25);
                if (p >= 0) pr[p][R_ANIM] = -0.65f * tele;
                spawnFx(fx, fxi, FX_MARK, xk, fy - 10, 0, 0, 0.65f * tele, 0, 0, 1);
            }
            pushSfx(gi, sfxQ, S_TENTACLE);
            sub = 1;
            en[i][E_T1] = 1.1f;
        }
        else if (en[i][E_T1] <= 0) done = true;
        break;
    case MA_RAIN:
        if (sub == 0)
        {
            int n = 6 + phase;
            for (int k = 0; k < n; k++)
            {
                // jitter kept small so there is always a body-wide gap between two drops
                float xk = clampf(tx + (k - (n - 1) / 2.0f) * 95.0f + randf(-10, 10), arenaL, arenaR);
                int p = spawnProj(pr, pri, gi, PT_SOUL, 1, xk, 150, 0, 0, 30, 30, 3.0f, 18);
                if (p >= 0) pr[p][R_ANIM] = -0.55f * tele - k * 0.04f;
                spawnFx(fx, fxi, FX_MARK, xk, floorBelow(lvl, cols, xk, 200) - 10, 0, 0, 0.8f, 0, 0, 1);
            }
            pushSfx(gi, sfxQ, S_SOUL);
            sub = 1;
            en[i][E_T1] = 1.25f;
        }
        else if (en[i][E_T1] <= 0) done = true;
        break;
    case MA_BLINK:
        if (sub == 0 && en[i][E_T1] <= 0)
        {
            spawnFx(fx, fxi, FX_POOF, cx, cy, 0, 0, 0.4f, 0, 0, 1);
            x = clampf(pcx - pl[P_FACE] * 230 - w / 2, arenaL, arenaR - w);
            y = clampf(pcy - h / 2 - 30, 110, floorY - h);
            pushSfx(gi, sfxQ, S_BLINK);
            sub = 1;
            en[i][E_T1] = 0.28f * tele + 0.05f;
        }
        else if (sub == 1 && en[i][E_T1] <= 0) { sub = 2; en[i][E_T1] = 0.35f; pushSfx(gi, sfxQ, S_WHIP); }
        else if (sub == 2)
        {
            if (en[i][E_T3] == 0 && pAlive && overlap(x - 50, y + 30, w + 100, h - 30, pl[P_X], pl[P_Y], pl[P_W], pl[P_H]))
                if (hurtPlayer(25, cx, pl, pli, gf, gi, sfxQ)) en[i][E_T3] = 1;
            if (en[i][E_T1] <= 0) done = true;
        }
        break;
    case MA_SUMMON:
        if (sub == 0)
        {
            for (int k = 0; k < 2; k++)
            {
                float wx = clampf(pcx + (k ? 260.0f : -260.0f), arenaL, arenaR);
                int e = spawnEnemyAt(en, eni, ET_WRAITH, wx, pcy + 40, 0, 1);
                if (e >= 0) { en[e][E_T1] = 0.6f; spawnFx(fx, fxi, FX_POOF, wx, pcy, 0, 0, 0.4f, 0, 0, 1); }
            }
            pushSfx(gi, sfxQ, S_SHRIEK);
            sub = 1;
            en[i][E_T1] = 0.8f;
        }
        else if (en[i][E_T1] <= 0) done = true;
        break;
    case MA_MIRROR:
        if (sub == 0) { sub = 1; en[i][E_T1] = phase == 2 ? 3.2f : 2.6f; pushSfx(gi, sfxQ, S_POWER); }
        else if (en[i][E_T1] <= 0) done = true;
        break;
    case MA_WAVE:
        if (sub == 0 && en[i][E_T1] > 0)
        {
            // wind-up: it rises and shudders before it slams (readable, dodgeable)
            y -= 1.2f * ts;
            x += randf(-3, 3);
        }
        else if (sub == 0)
        {
            y = approach(y, floorY - h, 14.0f * ts);
            if (y >= floorY - h - 0.5f)
            {
                addShake(gf, 0.6f);
                pushSfx(gi, sfxQ, S_EXPLODE);
                float fy = floorY - 26;
                spawnProj(pr, pri, gi, PT_WAVE, 1, cx, fy, 7.0f, 0, 56, 52, 2.4f, 20);
                spawnProj(pr, pri, gi, PT_WAVE, 1, cx, fy, -7.0f, 0, 56, 52, 2.4f, 20);
                if (phase == 2)
                {
                    spawnProj(pr, pri, gi, PT_WAVE, 1, cx, fy, 4.4f, 0, 56, 52, 2.4f, 20);
                    spawnProj(pr, pri, gi, PT_WAVE, 1, cx, fy, -4.4f, 0, 56, 52, 2.4f, 20);
                }
                sub = 1;
                en[i][E_T1] = 0.7f;
            }
        }
        else if (en[i][E_T1] <= 0) done = true;
        break;
    default:
        done = true;
    }
    x = clampf(x, arenaL, arenaR - w);
    y = clampf(y, 100, floorY - h);
    if (done)
    {
        state = 1;
        float combo = phase == 1 ? 0.3f : (phase == 2 ? 0.55f : 0.0f);
        en[i][E_T1] = randf(0, 1) < combo ? 0.15f : mindDecisionDelay(phase) * diffSpawnDelay(gi[GI_DIFF]);
    }
}

// ============================================================================
//  Stage bosses (L2: EL TORO DE FUEGO, L3: SKULL REAPER)
//  State numbers are a contract with the renderer (see core.h / the report).
// ============================================================================
// the arena starts right of its barrier column (G_ARENAX, found when the level loads)
float arenaLeft(float gf[]) { return gf[G_ARENAX] > 0 ? gf[G_ARENAX] : (float)(floorDiv(gf[G_BOSSX], SCR_W) * SCR_W + CELL); }
float arenaRight(float gf[]) { return (float)((floorDiv(gf[G_BOSSX], SCR_W) + 1) * SCR_W); }

// shared dying sequence for the stage bosses (2.6 s of explosions, then points + clear)
void stageBossDying(int i, float pl[], float en[][EF_COUNT], int eni[][EI_COUNT], float pr[][RF_COUNT],
                    int pri[][RI_COUNT], float fx[][XF_COUNT], int fxi[][XI_COUNT], float it[][IF_COUNT],
                    int iti[][II_COUNT], float gf[], int gi[], int sfxQ[])
{
    float& x = en[i][E_X];
    float& y = en[i][E_Y];
    float w = en[i][E_W], h = en[i][E_H];
    en[i][E_T1] -= DT;
    en[i][E_T2] -= DT;
    en[i][E_VX] = 0;
    bossDyingCleanup(pl, pr, pri);
    if (en[i][E_T2] <= 0)
    {
        en[i][E_T2] = 0.12f;
        spawnFx(fx, fxi, FX_EXPLO, x + randf(0, w), y + randf(0, h), 0, 0, 0.55f, 0, 0, 1);
        pushSfx(gi, sfxQ, S_EXPLODE);
        addShake(gf, 0.3f);
    }
    if (en[i][E_T1] <= 0)
    {
        float fw, fh, hp, c;
        int pts;
        enemyStats(eni[i][EI_TYPE], fw, fh, hp, pts, c);
        eni[i][EI_ON] = 0;
        gi[GI_BOSSDEAD] = 1;
        gi[GI_SCORE] += pts;
        gi[GI_KILLPTS] += pts;
        popupNum(fx, fxi, x + w / 2, y, pts);
        (void)it;
        (void)iti;
        awardCoins(gi, sfxQ, fx, fxi, x + w / 2, y - 30, eni[i][EI_TYPE] == ET_BULL ? 25 : 35);
        for (int k = 0; k < 6; k++)
            spawnFx(fx, fxi, FX_EXPLO, x + randf(0, w), y + randf(0, h), 0, 0, 0.55f, 0, 0, 1);
    }
}

// keeps a stage boss on its arena floor: never outside the walls, never lost in a pit
void keepInArena(int i, float en[][EF_COUNT], float gf[])
{
    float L = arenaLeft(gf), R = arenaRight(gf);
    if (en[i][E_X] < L) { en[i][E_X] = L; en[i][E_VX] = 0; }
    if (en[i][E_X] + en[i][E_W] > R) { en[i][E_X] = R - en[i][E_W]; en[i][E_VX] = 0; }
    if (en[i][E_Y] > ROWS * CELL) { en[i][E_Y] = 200; en[i][E_X] = gf[G_BOSSX] - en[i][E_W] / 2; en[i][E_VY] = 0; }
}

// first moments of the fight (state 1): roar, and never start on top of the player
void stageBossIntro(int i, float pl[], float en[][EF_COUNT], int eni[][EI_COUNT], float gf[], int gi[], int sfxQ[])
{
    float pcx = pl[P_X] + pl[P_W] / 2;
    float ecx = en[i][E_X] + en[i][E_W] / 2;
    if (en[i][E_T2] == 0)
    {
        en[i][E_T2] = 1;
        pushSfx(gi, sfxQ, S_ROAR);
        addShake(gf, 0.5f);
        if (fabs(ecx - pcx) < en[i][E_W] / 2 + 220)
        {
            float L = arenaLeft(gf), R = arenaRight(gf);
            en[i][E_X] = pcx < (L + R) / 2 ? R - 120 - en[i][E_W] : L + 120;
        }
    }
    eni[i][EI_DIR] = pcx < en[i][E_X] + en[i][E_W] / 2 ? -1 : 1;
    en[i][E_T1] -= DT;
    if (en[i][E_T1] <= 0) { eni[i][EI_STATE] = 2; en[i][E_T1] = 1.0f; en[i][E_T2] = 0; }
}

// EL TORO DE FUEGO: 0 dormant, 1 intro roar, 2 run, 3 lower-head telegraph, 4 charge,
// 5 stunned (wall), 6 upward horn strike, 7 horn-sweep leap + shockwave, 8 turn, 99 dying
void updateBull(int i, float pl[], int pli[], float en[][EF_COUNT], int eni[][EI_COUNT], float pr[][RF_COUNT],
                int pri[][RI_COUNT], float fx[][XF_COUNT], int fxi[][XI_COUNT], float it[][IF_COUNT],
                int iti[][II_COUNT], float gf[], int gi[], int sfxQ[], char** lvl, int cols, float lf[][LF_COUNT],
                int lfi[][LI_COUNT])
{
    float ts = gf[G_TS], dt = DT * ts;
    int& state = eni[i][EI_STATE];
    int& dir = eni[i][EI_DIR];
    float& x = en[i][E_X];
    float& y = en[i][E_Y];
    float w = en[i][E_W], h = en[i][E_H];
    float ecx = x + w / 2;
    float pcx = pl[P_X] + pl[P_W] / 2, pfeet = pl[P_Y] + pl[P_H];
    float adx = fabs(pcx - ecx);
    int toward = pcx < ecx ? -1 : 1;
    bool pAlive = pli[PI_STATE] != PS_DEAD;
    if (state == 0) { en[i][E_VX] = 0; enemyPhysics(i, en, eni, lvl, cols, lf, lfi, 0, ts, false); return; }
    if (state == 99) { stageBossDying(i, pl, en, eni, pr, pri, fx, fxi, it, iti, gf, gi, sfxQ); return; }
    if (state == 1)
    {
        stageBossIntro(i, pl, en, eni, gf, gi, sfxQ);
        enemyPhysics(i, en, eni, lvl, cols, lf, lfi, 0, ts, false);
        return;
    }
    int phase = en[i][E_HP] < en[i][E_MAXHP] * 0.5f ? 1 : 0;
    if (phase != eni[i][EI_PHASE])
    {
        eni[i][EI_PHASE] = phase;
        pushSfx(gi, sfxQ, S_ROAR);
        addShake(gf, 0.6f);
    }
    en[i][E_T1] -= dt;
    if (state == 2)                 // run: keep a fighting distance, then pick a move
    {
        if (toward != dir && adx > 60) { state = 8; en[i][E_T1] = 0.25f; en[i][E_VX] = 0; }
        else
        {
            float sp = phase ? 2.6f : 2.0f;
            // keep a fighting gap measured from its flank (the body is 300 px wide)
            en[i][E_VX] = adx > w / 2 + 180 ? dir * sp : (adx < w / 2 + 70 ? -dir * 1.2f : 0);
            if (en[i][E_T1] <= 0 && pAlive)
            {
                int roll = rand() % 100;
                en[i][E_VX] = 0;
                if (pfeet < y - 30 && adx < w / 2 + 80) { state = 6; en[i][E_T1] = phase ? 0.32f : 0.4f; en[i][E_T3] = 0; }
                else if (roll < 50) { state = 3; en[i][E_T1] = phase ? 0.5f : 0.6f; pushSfx(gi, sfxQ, S_GROWL); }
                else if (roll < 85) { state = 7; en[i][E_T1] = 0.35f; en[i][E_T3] = 0; }
                else en[i][E_T1] = randf(0.5f, 0.9f);
            }
        }
    }
    else if (state == 8)            // turn around (short, visible)
    {
        en[i][E_VX] = 0;
        if (en[i][E_T1] <= 0) { dir = toward; state = 2; en[i][E_T1] = 0.4f; }
    }
    else if (state == 3)            // lower the head: the charge is coming
    {
        en[i][E_VX] = 0;
        if (en[i][E_T1] <= 0) { state = 4; dir = toward; en[i][E_T1] = 2.6f; pushSfx(gi, sfxQ, S_DASH); }
    }
    else if (state == 4)            // charge until a wall stops it
    {
        en[i][E_VX] = dir * (phase ? 11.0f : 9.5f);
        if (((int)(en[i][E_ANIM] * 20)) % 2 == 0)    // fire puffs from the tail (visual only)
            spawnFx(fx, fxi, FX_DUST, dir > 0 ? x + 10 : x + w - 10, y + h - 14, 0, -1, 0.3f, 0, 0, 1);
        if (en[i][E_T1] <= 0) { state = 2; en[i][E_T1] = 0.8f; }
    }
    else if (state == 5)            // stunned against the wall: the punish window
    {
        en[i][E_VX] = 0;
        if (en[i][E_T1] <= 0) { state = 2; en[i][E_T1] = 0.9f; }
    }
    else if (state == 6)            // horn strike upward (anti-air): rear up, then gore the air above
    {
        en[i][E_VX] = 0;
        if (en[i][E_T3] == 0 && en[i][E_T1] <= 0) { en[i][E_T3] = 1; en[i][E_T1] = 0.3f; pushSfx(gi, sfxQ, S_WHIP); }
        else if (en[i][E_T3] == 1)
        {
            if (pAlive && overlap(x - 10, y - 130, w + 20, 150, pl[P_X], pl[P_Y], pl[P_W], pl[P_H]))
                if (hurtPlayer(22, ecx, pl, pli, gf, gi, sfxQ)) en[i][E_T3] = 2;
            if (en[i][E_T1] <= 0) { en[i][E_T3] = 3; en[i][E_T1] = 0.45f; }
        }
        else if (en[i][E_T3] == 2 && en[i][E_T1] <= 0) { en[i][E_T3] = 3; en[i][E_T1] = 0.45f; }
        else if (en[i][E_T3] == 3 && en[i][E_T1] <= 0) { state = 2; en[i][E_T1] = 0.8f; }
    }
    else if (state == 7)            // horn-sweep leap toward you; shockwave when it lands
    {
        if (en[i][E_T3] == 0)
        {
            en[i][E_VX] = 0;
            if (en[i][E_T1] <= 0 && eni[i][EI_GROUND])
            {
                en[i][E_T3] = 1;
                dir = toward;
                float air = 2 * 13.5f / GRAVITY;
                en[i][E_VY] = -13.5f;
                en[i][E_VX] = clampf((pcx - ecx) / air, -8.5f, 8.5f);
                eni[i][EI_GROUND] = 0;
                pushSfx(gi, sfxQ, S_JUMP);
            }
        }
        else if (en[i][E_T3] == 1 && eni[i][EI_GROUND] && en[i][E_VY] >= 0)
        {
            en[i][E_T3] = 2;
            en[i][E_VX] = 0;
            en[i][E_T1] = 0.6f;
            addShake(gf, 0.5f);
            pushSfx(gi, sfxQ, S_EXPLODE);
            float fy = y + h - 26;
            spawnProj(pr, pri, gi, PT_WAVE, 1, ecx + 60, fy, 6.5f, 0, 56, 52, 2.4f, 18);
            spawnProj(pr, pri, gi, PT_WAVE, 1, ecx - 60, fy, -6.5f, 0, 56, 52, 2.4f, 18);
        }
        else if (en[i][E_T3] == 2 && en[i][E_T1] <= 0) { state = 2; en[i][E_T1] = phase ? 0.6f : 0.9f; }
    }
    int f = enemyPhysics(i, en, eni, lvl, cols, lf, lfi, 0, ts, false);
    if (state == 4 && (f & MV_WALL))
    {
        state = 5;
        en[i][E_T1] = 1.5f;
        en[i][E_VX] = 0;
        addShake(gf, 0.7f);
        pushSfx(gi, sfxQ, S_EXPLODE);
        popupMsg(fx, fxi, ecx, y - 20, MSG_STUN, FC_CYAN);
    }
    keepInArena(i, en, gf);
}

// SKULL REAPER: 0 dormant, 1 intro, 2 walk, 3 afterimage dash, 4 scythe combo, 5 ranged,
// 6 guard (front blocks), 7 stagger, 99 dying
void updateReaper(int i, float pl[], int pli[], float en[][EF_COUNT], int eni[][EI_COUNT], float pr[][RF_COUNT],
                  int pri[][RI_COUNT], float fx[][XF_COUNT], int fxi[][XI_COUNT], float it[][IF_COUNT],
                  int iti[][II_COUNT], float gf[], int gi[], int sfxQ[], char** lvl, int cols,
                  float lf[][LF_COUNT], int lfi[][LI_COUNT])
{
    float ts = gf[G_TS], dt = DT * ts;
    int& state = eni[i][EI_STATE];
    int& dir = eni[i][EI_DIR];
    int& sub = eni[i][EI_SUB];
    float& x = en[i][E_X];
    float& y = en[i][E_Y];
    float w = en[i][E_W], h = en[i][E_H];
    float ecx = x + w / 2;
    float pcx = pl[P_X] + pl[P_W] / 2, pcy = pl[P_Y] + pl[P_H] / 2;
    float adx = fabs(pcx - ecx);
    int toward = pcx < ecx ? -1 : 1;
    bool pAlive = pli[PI_STATE] != PS_DEAD;
    if (state == 0) { en[i][E_VX] = 0; enemyPhysics(i, en, eni, lvl, cols, lf, lfi, 0, ts, false); return; }
    if (state == 99) { stageBossDying(i, pl, en, eni, pr, pri, fx, fxi, it, iti, gf, gi, sfxQ); return; }
    if (state == 1)
    {
        stageBossIntro(i, pl, en, eni, gf, gi, sfxQ);
        enemyPhysics(i, en, eni, lvl, cols, lf, lfi, 0, ts, false);
        return;
    }
    int phase = en[i][E_HP] < en[i][E_MAXHP] * 0.5f ? 1 : 0;
    if (phase != eni[i][EI_PHASE])
    {
        eni[i][EI_PHASE] = phase;
        pushSfx(gi, sfxQ, S_SHRIEK);
        addShake(gf, 0.5f);
    }
    float tele = phase ? 0.8f : 1.0f;
    if (en[i][E_OFF] > 0) en[i][E_OFF] -= 40 * DT;      // stagger meter drains
    en[i][E_T1] -= dt;
    if (state == 2)                 // walk toward you, then choose
    {
        dir = toward;
        en[i][E_VX] = adx > 120 ? dir * (phase ? 2.0f : 1.6f) : 0;
        if (en[i][E_T1] <= 0 && pAlive)
        {
            en[i][E_VX] = 0;
            int roll = rand() % 100;
            int guardChance = pli[PI_WEAPON] == W_GUN ? 40 : 15;
            if (adx < 150) { state = 4; sub = 0; en[i][E_T1] = 0.35f * tele; en[i][E_T3] = 0; }
            else if (roll < guardChance) { state = 6; en[i][E_T1] = 1.0f; }
            else if (roll < guardChance + 35)
            {
                state = 5;
                sub = rand() % 2;
                en[i][E_T1] = 0.45f * tele;
                en[i][E_T3] = 0;
            }
            else if (roll < guardChance + 70)
            {
                state = 3;
                en[i][E_T1] = 0.55f * tele;
                en[i][E_T3] = 0;
                pushSfx(gi, sfxQ, S_SHRIEK);
            }
            else en[i][E_T1] = randf(0.4f, 0.8f);
        }
    }
    else if (state == 3)            // afterimage dash: crouch + glow (telegraph), then a low slide
    {
        if (en[i][E_T3] == 0)
        {
            en[i][E_VX] = 0;
            if (en[i][E_T1] <= 0) { en[i][E_T3] = 1; dir = toward; en[i][E_T1] = 0.7f; pushSfx(gi, sfxQ, S_DASH); }
        }
        else
        {
            en[i][E_VX] = dir * 15.0f;
            if (((int)(en[i][E_ANIM] * 30)) % 2 == 0) spawnFx(fx, fxi, FX_POOF, ecx, y + h / 2, 0, 0, 0.3f, 0, 0, 1);
            bool past = (ecx - pcx) * dir > 260;
            if (en[i][E_T1] <= 0 || past) { state = 2; en[i][E_VX] = 0; en[i][E_T1] = 0.7f; }
        }
    }
    else if (state == 4)            // scythe combo: wind-up, slash, step (2 swings, 3 in phase 2)
    {
        en[i][E_VX] = 0;
        if (en[i][E_T3] == 0)
        {
            dir = toward;
            if (en[i][E_T1] <= 0) { en[i][E_T3] = 1; en[i][E_T1] = 0.2f; pushSfx(gi, sfxQ, S_WHIP); }
        }
        else
        {
            float hx = dir > 0 ? x + w - 10 : x - 100;
            if (en[i][E_T3] == 1 && pAlive && overlap(hx, y + 10, 110, h - 10, pl[P_X], pl[P_Y], pl[P_W], pl[P_H]))
                if (hurtPlayer(20, ecx, pl, pli, gf, gi, sfxQ)) en[i][E_T3] = 2;
            if (en[i][E_T1] <= 0)
            {
                sub++;
                if (sub >= (phase ? 3 : 2)) { state = 2; en[i][E_T1] = 0.8f; en[i][E_T3] = 0; }
                else { en[i][E_T3] = 0; en[i][E_T1] = 0.3f * tele; x += dir * 18; }
            }
        }
    }
    else if (state == 5)            // ranged: raise the scythe, then skull bolts (sub 0) or a spike line (sub 1)
    {
        en[i][E_VX] = 0;
        if (en[i][E_T3] == 0 && en[i][E_T1] <= 0)
        {
            en[i][E_T3] = 1;
            dir = toward;
            if (sub == 0)
            {
                int n = phase ? 5 : 3;
                float base = atan2(pcy - (y + 40), pcx - ecx);
                for (int k = 0; k < n; k++)
                {
                    float a = base + (k - (n - 1) / 2.0f) * 0.22f;
                    spawnProj(pr, pri, gi, PT_SKULL, 1, ecx + dir * 30, y + 40, cos(a) * 5.5f, sin(a) * 5.5f, 30, 30,
                              4.0f, 15);
                }
                pushSfx(gi, sfxQ, S_SOUL);
            }
            else
            {
                int n = phase ? 6 : 5;
                for (int k = 0; k < n; k++)
                {
                    float sx = ecx + dir * (110 + k * 96.0f);
                    if (sx < arenaLeft(gf) + 20 || sx > arenaRight(gf) - 20) break;
                    float fy = floorBelow(lvl, cols, sx, y + h - 10);
                    int p = spawnProj(pr, pri, gi, PT_SPIKE, 1, sx, fy - 40, 0, 0, 40, 80, 1.6f, 18);
                    if (p >= 0) pr[p][R_ANIM] = -(0.5f * tele + k * 0.12f);
                    spawnFx(fx, fxi, FX_MARK, sx, fy - 10, 0, 0, 0.5f * tele + k * 0.12f, 0, 0, 1);
                }
                pushSfx(gi, sfxQ, S_TENTACLE);
            }
            en[i][E_T1] = 0.7f;
        }
        else if (en[i][E_T3] == 1 && en[i][E_T1] <= 0) { state = 2; en[i][E_T1] = phase ? 0.6f : 0.9f; }
    }
    else if (state == 6)            // guard: holds its facing; hit it from behind (jump over it)
    {
        en[i][E_VX] = 0;
        if (en[i][E_T1] <= 0) { state = 2; en[i][E_T1] = 0.5f; }
    }
    else if (state == 7)            // stagger: the punish window
    {
        en[i][E_VX] = 0;
        if (en[i][E_T1] <= 0) { state = 2; en[i][E_T1] = 0.6f; }
    }
    enemyPhysics(i, en, eni, lvl, cols, lf, lfi, 0, ts, false);
    keepInArena(i, en, gf);
}

void updateEnemies(float pl[], int pli[], float en[][EF_COUNT], int eni[][EI_COUNT], float pr[][RF_COUNT],
                   int pri[][RI_COUNT], float fx[][XF_COUNT], int fxi[][XI_COUNT], float it[][IF_COUNT],
                   int iti[][II_COUNT], float gf[], int gi[], int sfxQ[], char** lvl, int cols,
                   float lf[][LF_COUNT], int lfi[][LI_COUNT], int rem[], float st[][2], float brain[])
{
    float ts = gf[G_TS];
    float dt = DT * ts;
    float realX = pl[P_X] + pl[P_W] / 2, realY = pl[P_Y] + pl[P_H] / 2, realFeet = pl[P_Y] + pl[P_H];
    // Mepisto's Shadow Step decoy: ordinary hostiles chase and aim at the shadow instead (bosses are not fooled)
    bool decoy = gi[GI_FIGHTER] == FT_MEPISTO && pli[PI_SPACT] && pl[P_SPT] > 0;
    bool pAlive = pli[PI_STATE] != PS_DEAD;
    float camL = (float)(gi[GI_CAM] * SCR_W);
    int nLift = gi[GI_NLIFT];
    (void)st;
    (void)rem;                      // (hostiles are never sent back to a queue any more)

    for (int i = 0; i < MAX_EN; i++)
    {
        if (!eni[i][EI_ON]) continue;
        // an area's hostiles only live while you are in that area (elsewhere they wait, frozen)
        int home = eni[i][EI_AREA];
        if (home >= 0 && home != gi[GI_CAM]) continue;
        bool airEntrant = en[i][E_ENTER] > 0 && !eni[i][EI_GROUND];     // dropping / leaping in
        int type = eni[i][EI_TYPE];
        bool fooled = decoy && !isBigBoss(type);
        float pcx = fooled ? pl[P_SPX] : realX;
        float pfeet = fooled ? pl[P_SPY] : realFeet;
        float pcy = fooled ? pl[P_SPY] - PH_STAND / 2.0f : realY;
        float& x = en[i][E_X];
        float& y = en[i][E_Y];
        float w = en[i][E_W], h = en[i][E_H];
        float ecx = x + w / 2;
        int& state = eni[i][EI_STATE];
        int& dir = eni[i][EI_DIR];
        float toward = pcx < ecx ? -1.0f : 1.0f;
        float adx = fabs(pcx - ecx);
        bool onCam = ecx > camL - 20 && ecx < camL + SCR_W + 20;
        if (en[i][E_FLASH] > -0.2f) en[i][E_FLASH] -= DT;
        syncBossAnim(i, en, eni);          // a state set elsewhere (damage, arena wake) restarts the clip
        en[i][E_ANIM] += dt;
        bool stunned = en[i][E_STUN] > 0 && eni[i][EI_STATE] != 99;   // fuse-box / Shock Lash: frozen, harmless
        if (en[i][E_STUN] > 0) en[i][E_STUN] -= DT;
        if (stunned) continue;
        en[i][E_AGE] += DT;

        switch (type)
        {
        // ------------------------------------------------------------ crawler
        case ET_CRAWLER:
        {
            en[i][E_VX] = dir * 1.6f;
            int f = enemyPhysics(i, en, eni, lvl, cols, lf, lfi, nLift, ts, false);
            if ((f & MV_WALL) || (eni[i][EI_GROUND] && edgeAhead(i, en, eni, lvl, cols))) dir = -dir;
            break;
        }
        // ------------------------------------------------------------ blue jumper
        case ET_JUMPER:
        {
            if (state == 0)            // grounded, waiting
            {
                en[i][E_VX] = 0;
                if (eni[i][EI_GROUND]) en[i][E_T1] -= dt;
                dir = (int)toward;
                // a clear crouch telegraph (0.32 s) before every leap
                if (en[i][E_T1] <= 0) { state = 1; en[i][E_T1] = 0.32f; }
            }
            else if (state == 1)       // crouch before leap
            {
                en[i][E_T1] -= dt;
                if (en[i][E_T1] <= 0)
                {
                    state = 2;
                    dir = (int)toward;
                    float dist = clampf(adx, 60, 420);
                    en[i][E_VX] = dir * clampf(dist / 28.0f, 2.5f, 5.8f);
                    en[i][E_VY] = -randf(11.5f, 15.0f);
                    eni[i][EI_GROUND] = 0;
                }
            }
            int f = enemyPhysics(i, en, eni, lvl, cols, lf, lfi, nLift, ts, false);
            if (state == 2)
            {
                if (f & MV_WALL) en[i][E_VX] = -en[i][E_VX] * 0.4f;
                if (eni[i][EI_GROUND] && en[i][E_VY] >= 0)
                {
                    state = 0;
                    en[i][E_VX] = 0;
                    en[i][E_T1] = randf(0.55f, 1.1f);
                }
            }
            break;
        }
        // ------------------------------------------------------------ insect
        case ET_INSECT:
        {
            float targetY = clampf(pcy - 110, 100, 600);
            en[i][E_T2] += dt;
            en[i][E_T1] -= dt;
            if (state == 0)            // cruise on a sine path toward Hart
            {
                en[i][E_VX] = approach(en[i][E_VX], toward * 2.6f, 0.08f);
                en[i][E_BY] = approach(en[i][E_BY], targetY, 1.2f * ts);
                y = en[i][E_BY] + sin(en[i][E_T2] * 3.0f) * 36.0f - h / 2;
                if (adx < 230 && en[i][E_T1] <= 0 && pAlive) { state = 1; en[i][E_T3] = 1.2f; }
            }
            else if (state == 1)       // hover + buzz for 0.3 s (telegraph), then swoop to Hart's height
            {
                en[i][E_T3] -= dt;
                if (en[i][E_T3] > 0.9f)
                {
                    en[i][E_VX] = approach(en[i][E_VX], 0, 0.3f);
                    x += randf(-1.5f, 1.5f);
                }
                else y = approach(y, pcy - h / 2, 4.2f * ts);
                if (en[i][E_T3] <= 0) { state = 2; en[i][E_T3] = 1.0f; }
            }
            else                       // climb back
            {
                y = approach(y, en[i][E_BY] - h / 2, 3.0f * ts);
                en[i][E_T3] -= dt;
                if (en[i][E_T3] <= 0) { state = 0; en[i][E_T1] = 1.6f; en[i][E_T2] = 0; en[i][E_BY] = y + h / 2; }
            }
            x += en[i][E_VX] * ts;
            if (en[i][E_VX] != 0) dir = en[i][E_VX] > 0 ? 1 : -1;
            break;
        }
        // ------------------------------------------------------------ leopard
        case ET_LEOPARD:
        {
            bool sees = pAlive && adx < 640 && fabs(pfeet - (y + h)) < 170 && onCam;
            if (state == 0)            // prowl
            {
                en[i][E_VX] = dir * 1.3f;
                if (sees) { state = 1; pushSfx(gi, sfxQ, S_GROWL); en[i][E_T2] = 0; }
            }
            else if (state == 1)       // sprint
            {
                dir = (int)toward;
                en[i][E_VX] = approach(en[i][E_VX], dir * 6.2f, 0.35f);
                en[i][E_T2] += dt;
                if (!sees && en[i][E_T2] > 2.0f) state = 0;
                if (adx < 240 && eni[i][EI_GROUND] && fabs(pfeet - (y + h)) < 120)
                {
                    state = 2;                 // crouch 0.22 s (telegraph), then pounce
                    en[i][E_T3] = 0.22f;
                    en[i][E_VX] = 0;
                    pushSfx(gi, sfxQ, S_GROWL);
                }
            }
            else if (state == 2 && en[i][E_T3] > 0)
            {
                en[i][E_VX] = 0;
                en[i][E_T3] -= dt;
                if (en[i][E_T3] <= 0)
                {
                    dir = (int)toward;
                    en[i][E_VY] = -9.5f;
                    en[i][E_VX] = dir * 8.5f;
                    eni[i][EI_GROUND] = 0;
                    en[i][E_T3] = -1;          // airborne
                }
            }
            else if (state == 3)       // recover after landing
            {
                en[i][E_VX] = approach(en[i][E_VX], 0, 0.5f);
                en[i][E_T1] -= dt;
                if (en[i][E_T1] <= 0) state = sees ? 1 : 0;
            }
            int f = enemyPhysics(i, en, eni, lvl, cols, lf, lfi, nLift, ts, false);
            if (state == 0 && ((f & MV_WALL) || (eni[i][EI_GROUND] && edgeAhead(i, en, eni, lvl, cols)))) dir = -dir;
            if (state == 1 && (f & MV_WALL)) { state = 3; en[i][E_T1] = 0.5f; }
            if (state == 2 && en[i][E_T3] < 0 && eni[i][EI_GROUND] && en[i][E_VY] >= 0) { state = 3; en[i][E_T1] = 0.6f; }
            break;
        }
        // ------------------------------------------------------------ green shooter
        case ET_SHOOTER:
        {
            en[i][E_VX] = 0;
            dir = (int)toward;
            en[i][E_T1] -= dt;
            if (state == 0 && en[i][E_T1] <= 0 && onCam && pAlive && adx < 1000) { state = 1; en[i][E_T1] = 0.45f; }
            else if (state == 1 && en[i][E_T1] <= 0)
            {
                state = 2;
                en[i][E_T1] = 0.25f;
                float bx = dir > 0 ? x + w + 10 : x - 10;
                spawnProj(pr, pri, gi, PT_BOLT, 1, bx, y + h - 24, dir * 6.5f, 0, 40, 14, 6.0f, 15);
                pushSfx(gi, sfxQ, S_BOLT);
            }
            else if (state == 2 && en[i][E_T1] <= 0) { state = 0; en[i][E_T1] = randf(1.8f, 2.7f); }
            enemyPhysics(i, en, eni, lvl, cols, lf, lfi, nLift, ts, false);
            break;
        }
        // ------------------------------------------------------------ tribal warrior
        case ET_WARRIOR:
        {
            if (en[i][E_T2] > 0) en[i][E_T2] -= DT;
            if (state == 0)            // advance with shield
            {
                if (adx > 12) dir = (int)toward;
                en[i][E_VX] = dir * 1.35f;
                if (eni[i][EI_GROUND] && edgeAhead(i, en, eni, lvl, cols))
                {
                    en[i][E_OFF] += dt;
                    if (en[i][E_OFF] < 2.5f) en[i][E_VX] = 0;
                }
                else en[i][E_OFF] = 0;
                if (pAlive && adx < 115 && fabs(pfeet - (y + h)) < 90) { state = 1; en[i][E_T1] = 0.4f; en[i][E_VX] = 0; }
            }
            else if (state == 1)       // wind-up
            {
                en[i][E_VX] = 0;
                en[i][E_T1] -= dt;
                if (en[i][E_T1] <= 0) { state = 2; en[i][E_T1] = 0.25f; en[i][E_T3] = 0; pushSfx(gi, sfxQ, S_WHIP); }
            }
            else if (state == 2)       // club strike
            {
                en[i][E_T1] -= dt;
                float hx = dir > 0 ? x + w - 6 : x - 66;
                if (en[i][E_T3] == 0 && pAlive && overlap(hx, y + 14, 72, 48, pl[P_X], pl[P_Y], pl[P_W], pl[P_H]))
                {
                    if (hurtPlayer(25, ecx, pl, pli, gf, gi, sfxQ)) en[i][E_T3] = 1;
                }
                if (en[i][E_T1] <= 0) { state = 3; en[i][E_T1] = 0.7f; }
            }
            else                       // recover
            {
                en[i][E_VX] = 0;
                en[i][E_T1] -= dt;
                if (en[i][E_T1] <= 0) state = 0;
            }
            enemyPhysics(i, en, eni, lvl, cols, lf, lfi, nLift, ts, false);
            break;
        }
        // ------------------------------------------------------------ leaping fish
        case ET_FISH:
        {
            float surface = en[i][E_BY];
            if (state == 0)            // submerged
            {
                y = surface + 18;
                en[i][E_T1] -= dt;
                if (en[i][E_T1] <= 0 && pAlive && onCam)
                {
                    state = 1;
                    // it leaps to about your hand height (so a fish is always within reach of a strike)
                    float rise = clampf(surface - (pfeet - 70), 110, 230);
                    en[i][E_VY] = -clampf(sqrt(2 * GRAVITY * 0.8f * rise), 12.5f, 18.0f) - randf(0, 0.8f);
                    en[i][E_T3] = 0;
                    spawnFx(fx, fxi, FX_SPLASH, ecx, surface - 40, 0, 0, 0.4f, 0, 0, 1);
                    pushSfx(gi, sfxQ, S_SPLASH);
                }
            }
            else
            {
                en[i][E_VY] += GRAVITY * 0.8f * ts;
                y += en[i][E_VY] * ts;
                dir = (int)toward;
                if (en[i][E_VY] >= 0 && en[i][E_T3] == 0)
                {
                    en[i][E_T3] = 1;
                    en[i][E_T2] = 0.35f;
                    enemyShoot(pr, pri, gi, sfxQ, PT_FIRE, ecx + dir * 24, y + h / 2, pcx, pcy, 5.0f, 15, 0);
                    pushSfx(gi, sfxQ, S_FIREBALL);
                }
                if (en[i][E_T2] > 0) en[i][E_T2] -= dt;
                if (en[i][E_VY] > 0 && y + h / 2 >= surface)
                {
                    state = 0;
                    en[i][E_T1] = randf(1.3f, 2.6f);
                    spawnFx(fx, fxi, FX_SPLASH, ecx, surface - 40, 0, 0, 0.4f, 0, 0, 1);
                }
            }
            break;
        }
        // ------------------------------------------------------------ sentry drone
        case ET_DRONE:
        {
            float side = ecx < pcx ? -1.0f : 1.0f;
            float tx = pcx + side * 300 - w / 2, ty = clampf(pcy - 150, 90, 560);   // a jump-whip reaches it
            if (eni[i][EI_AREA] >= 0)
            {
                // keep station on the open side of its screen (never pinned in a corner over the edge)
                float L = (float)(eni[i][EI_AREA] * SCR_W) + 20, R = L + SCR_W - 40;
                if (tx < L || tx + w > R) tx = pcx - side * 300 - w / 2;
                tx = clampf(tx, L, R - w);
            }
            x = approach(x, tx, 2.4f * ts);
            y = approach(y, ty + sin(en[i][E_ANIM] * 2.0f) * 20, 2.0f * ts);
            dir = (int)toward;
            en[i][E_T1] -= dt;
            if (en[i][E_T1] <= 0 && onCam && pAlive)
            {
                en[i][E_T1] = 2.3f;
                for (int k = -1; k <= 1; k++)
                    enemyShoot(pr, pri, gi, sfxQ, PT_DSHOT, ecx, y + h / 2 + 6, pcx, pcy, 4.6f, 15, k * 0.26f);
                pushSfx(gi, sfxQ, S_BOLT);
            }
            break;
        }
        // ------------------------------------------------------------ gel slimes
        case ET_SLIME:
        case ET_MINI:
        {
            if (state == 0 && eni[i][EI_GROUND])
            {
                en[i][E_VX] = approach(en[i][E_VX], 0, 0.4f);
                en[i][E_T1] -= dt;
                if (en[i][E_T1] <= 0)
                {
                    state = 1;
                    dir = (int)toward;
                    en[i][E_VY] = type == ET_MINI ? -6.0f : -7.5f;
                    en[i][E_VX] = dir * (type == ET_MINI ? 3.4f : 2.7f);
                    eni[i][EI_GROUND] = 0;
                }
            }
            int f = enemyPhysics(i, en, eni, lvl, cols, lf, lfi, nLift, ts, false);
            if (f & MV_WALL) en[i][E_VX] = -en[i][E_VX];
            if (state == 1 && eni[i][EI_GROUND] && en[i][E_VY] >= 0)
            {
                state = 0;
                en[i][E_T1] = randf(0.45f, 0.9f);
            }
            break;
        }
        // ------------------------------------------------------------ lurker (ceiling husk)
        case ET_LURKER:
        {
            if (state == 0)            // hanging, waiting for prey to pass beneath
            {
                en[i][E_VX] = 0;
                en[i][E_VY] = 0;
                y = en[i][E_BY];
                // drops when you walk beneath it - or, if you never do, after a while once you are near
                if (onCam) en[i][E_T2] += dt;
                if (pAlive && ((adx < 85 && pcy > y + h) || (en[i][E_T2] > 6.0f && adx < 420) || en[i][E_T2] > 9.0f))
                {
                    state = 1;
                    pushSfx(gi, sfxQ, S_SHRIEK);
                    en[i][E_VY] = 2;
                    eni[i][EI_GROUND] = 0;
                }
            }
            else
            {
                if (state == 2)
                {
                    dir = (int)toward;
                    en[i][E_VX] = approach(en[i][E_VX], dir * 3.4f, 0.3f);
                }
                int f = enemyPhysics(i, en, eni, lvl, cols, lf, lfi, nLift, ts, false);
                if (state == 1 && eni[i][EI_GROUND]) { state = 2; addShake(gf, 0.15f); }
                if (state == 2 && (f & MV_WALL) && eni[i][EI_GROUND]) { en[i][E_VY] = -7; eni[i][EI_GROUND] = 0; }
            }
            break;
        }
        // ------------------------------------------------------------ wraith (phases in and out)
        case ET_WRAITH:
        {
            en[i][E_T1] -= dt;
            if (state == 0)            // materialising (cannot be hit)
            {
                if (en[i][E_T1] <= 0) { state = 1; en[i][E_T1] = randf(1.8f, 2.8f); }
            }
            else if (state == 1)       // stalking
            {
                dir = (int)toward;
                x = approach(x, pcx - w / 2, 1.3f * ts);
                y = approach(y, pcy - h / 2 - 10 + sin(en[i][E_ANIM] * 2.5f) * 14, 1.0f * ts);
                if (en[i][E_T1] <= 0 && pAlive) { state = 2; en[i][E_T1] = 0.4f; pushSfx(gi, sfxQ, S_SHRIEK); }
            }
            else if (state == 2)       // telegraph
            {
                x += randf(-1.5f, 1.5f);
                if (en[i][E_T1] <= 0)
                {
                    float lx = pcx - ecx, ly = pcy - (y + h / 2);
                    float d = sqrt(lx * lx + ly * ly) + 1;
                    en[i][E_VX] = lx / d * 9.5f;
                    en[i][E_VY] = ly / d * 9.5f;
                    state = 3;
                    en[i][E_T1] = 0.45f;
                }
            }
            else if (state == 3)       // lunge through walls
            {
                x += en[i][E_VX] * ts;
                y += en[i][E_VY] * ts;
                if (en[i][E_T1] <= 0) { state = 4; en[i][E_T1] = 0.5f; }
            }
            else                       // fading out -> reappear behind Hart
            {
                if (en[i][E_T1] <= 0)
                {
                    x = pcx - pl[P_FACE] * randf(240, 340) - w / 2;
                    y = clampf(pcy - h / 2 - randf(0, 80), 100, 640);
                    state = 0;
                    en[i][E_T1] = 0.6f;
                }
            }
            break;
        }
        // ------------------------------------------------------------ THE HOLLOW MIND
        case ET_MIND:
            updateMind(i, pl, pli, en, eni, pr, pri, fx, fxi, gf, gi, sfxQ, lvl, cols, brain);
            break;
        case ET_BULL:
            updateBull(i, pl, pli, en, eni, pr, pri, fx, fxi, it, iti, gf, gi, sfxQ, lvl, cols, lf, lfi);
            break;
        case ET_REAPER:
            updateReaper(i, pl, pli, en, eni, pr, pri, fx, fxi, it, iti, gf, gi, sfxQ, lvl, cols, lf, lfi);
            break;
        // ------------------------------------------------------------ boss
        case ET_BOSS:
        {
            if (state == 0) { enemyPhysics(i, en, eni, lvl, cols, lf, lfi, nLift, ts, true); break; }
            if (state == 99)
            {
                en[i][E_T1] -= DT;
                en[i][E_T2] -= DT;
                bossDyingCleanup(pl, pr, pri);
                if (en[i][E_T2] <= 0)
                {
                    en[i][E_T2] = 0.12f;
                    spawnFx(fx, fxi, FX_EXPLO, x + randf(0, w), y + randf(0, h), 0, 0, 0.55f, 0, 0, 1);
                    pushSfx(gi, sfxQ, S_EXPLODE);
                    addShake(gf, 0.3f);
                }
                if (en[i][E_T1] <= 0)
                {
                    eni[i][EI_ON] = 0;
                    gi[GI_BOSSDEAD] = 1;
                    gi[GI_SCORE] += 5000;
                    gi[GI_KILLPTS] += 5000;
                    awardCoins(gi, sfxQ, fx, fxi, ecx, y - 30, 60);
                    popupNum(fx, fxi, ecx, y, 5000);
                    for (int k = 0; k < 6; k++)
                        spawnFx(fx, fxi, FX_EXPLO, x + randf(0, w), y + randf(0, h), 0, 0, 0.55f, 0, 0, 1);
                }
                break;
            }
            int phase = en[i][E_HP] < en[i][E_MAXHP] * 0.5f ? 1 : 0;
            if (phase != eni[i][EI_PHASE])
            {
                eni[i][EI_PHASE] = phase;
                pushSfx(gi, sfxQ, S_ROAR);
                addShake(gf, 0.6f);
            }
            en[i][E_T1] -= dt;
            float mouthX = dir > 0 ? x + w + 10 : x - 10;
            if (state == 1)            // stalk
            {
                dir = (int)toward;
                en[i][E_VX] = adx > 260 ? dir * (phase ? 1.6f : 1.1f) : (adx < 160 ? -dir * 1.2f : 0);
                if (en[i][E_T1] <= 0)
                {
                    int roll = rand() % 100;
                    int drones = 0;
                    for (int k = 0; k < MAX_EN; k++) if (eni[k][EI_ON] && eni[k][EI_TYPE] == ET_DRONE) drones++;
                    en[i][E_VX] = 0;
                    if (phase && roll < 22 && drones < 2) { state = 8; en[i][E_T1] = 0.8f; }
                    else if (roll < 50) { state = 2; en[i][E_T1] = 0.7f; }
                    else if (roll < 78) { state = 4; en[i][E_T1] = 0.8f; pushSfx(gi, sfxQ, S_GROWL); }
                    else { state = 7; en[i][E_T1] = 0.5f; en[i][E_T3] = 0; }
                }
            }
            else if (state == 2 && en[i][E_T1] <= 0)    // volley
            {
                for (int k = 0; k < 3; k++)
                {
                    float T = 46.0f + k * 12.0f;
                    float ox = mouthX, oy = y + 70;
                    float vx = clampf((pcx - ox + randf(-60, 60)) / T, -11, 11);
                    float vy = (pcy - oy) / T - 0.5f * 0.3f * T;
                    spawnProj(pr, pri, gi, PT_ORB, 1, ox, oy, vx, vy, 36, 36, 6.0f, 20);
                }
                pushSfx(gi, sfxQ, S_FIREBALL);
                state = 3;
                en[i][E_T1] = 0.35f;
            }
            else if (state == 3 && en[i][E_T1] <= 0) { state = 1; en[i][E_T1] = phase ? randf(0.7f, 1.2f) : randf(1.1f, 1.8f); }
            else if (state == 4 && en[i][E_T1] <= 0)    // charge
            {
                state = 5;
                dir = (int)toward;
                en[i][E_VX] = dir * (phase ? 11.0f : 9.5f);
            }
            else if (state == 6)                        // stunned
            {
                en[i][E_VX] = 0;
                if (en[i][E_T1] <= 0) { state = 1; en[i][E_T1] = 1.0f; }
            }
            else if (state == 7)                        // missiles
            {
                if (en[i][E_T3] == 0 && en[i][E_T1] <= 0.3f)
                {
                    en[i][E_T3] = 1;
                    for (int k = 0; k < (phase ? 3 : 2); k++)
                        spawnProj(pr, pri, gi, PT_MISSILE, 1, x + 56 + k * 20, y + 10, -dir * 2.0f + k, -7.0f, 36, 20,
                                  4.5f, 25);
                    pushSfx(gi, sfxQ, S_THROW);
                }
                if (en[i][E_T1] <= 0) { state = 1; en[i][E_T1] = randf(1.0f, 1.6f); }
            }
            else if (state == 8 && en[i][E_T1] <= 0)    // summon drones
            {
                for (int k = 0; k < 2; k++)
                {
                    int d = spawnEnemyAt(en, eni, ET_DRONE, ecx + (k ? 220 : -220), y - 40, 0, 1);
                    if (d >= 0) en[d][E_T1] = 1.5f + k;
                }
                pushSfx(gi, sfxQ, S_POWER);
                state = 1;
                en[i][E_T1] = 1.2f;
            }
            int f = enemyPhysics(i, en, eni, lvl, cols, lf, lfi, nLift, ts, true);
            if (state == 5 && (f & MV_WALL))
            {
                state = 6;
                en[i][E_T1] = 1.5f;
                en[i][E_VX] = 0;
                addShake(gf, 0.7f);
                pushSfx(gi, sfxQ, S_EXPLODE);
                popupMsg(fx, fxi, ecx, y - 20, MSG_STUN, FC_CYAN);
                if (phase)
                {
                    float fy = y + h - 30;
                    spawnProj(pr, pri, gi, PT_WAVE, 1, ecx, fy, 6.5f, 0, 56, 52, 2.6f, 20);
                    spawnProj(pr, pri, gi, PT_WAVE, 1, ecx, fy, -6.5f, 0, 56, 52, 2.6f, 20);
                }
            }
            break;
        }
        }

        syncBossAnim(i, en, eni);          // state changed by this frame's AI: start its clip at frame 0

        // ---------- contact damage ----------
        if (airEntrant && eni[i][EI_GROUND] && eni[i][EI_TYPE] != ET_FISH)       // lands: a puff of dust
            spawnFx(fx, fxi, FX_DUST, x + w / 2, y + h - 8, 0, 0, 0.3f, 0, 0, 1);
        // an entering hostile (E_ENTER > 0: walking in / swooping in / leaping out) cannot hurt you
        bool harmful = en[i][E_ENTER] <= 0;
        if (en[i][E_ENTER] > 0) en[i][E_ENTER] -= DT;
        // once in, it stays inside its own screen
        if (home >= 0 && en[i][E_ENTER] <= 0)
        {
            float L = (float)(home * SCR_W), R = L + SCR_W;
            if (x < L) { x = L; en[i][E_VX] = 0; eni[i][EI_DIR] = 1; }
            if (x + w > R) { x = R - w; en[i][E_VX] = 0; eni[i][EI_DIR] = -1; }
        }
        if (type == ET_FISH && state == 0) harmful = false;
        if (type == ET_BOSS && (state == 0 || state == 99)) harmful = false;
        // dormant / intro / stunned / staggered / dying stage bosses do not hurt on contact
        if ((type == ET_BULL || type == ET_REAPER) && (state <= 1 || state == 99 || state == 5 || state == 7))
            harmful = false;
        if (type == ET_WRAITH && (state == 0 || state == 4)) harmful = false;
        // the Mind's body only hurts while it is attacking with it (lunge / slam); hovering it can
        // be jumped at and whipped without an unavoidable bump
        if (type == ET_MIND && !((state == 10 + MA_LUNGE && eni[i][EI_SUB] == 1) ||
                                 (state == 10 + MA_WAVE && eni[i][EI_SUB] == 0 && en[i][E_T1] <= 0)))
            harmful = false;
        // the charging Iron Warden lowers its head: its top 60 px are not a ram (it can be jumped)
        float top = (type == ET_BOSS && state == 5) ? 60.0f : 6.0f;
        if (type == ET_REAPER && state == 3) top = h - 56;     // the dash is a low slide: jump it
        if (type == ET_BULL && state == 4) top = 46;           // head down while charging: a running jump clears it
        if (eni[i][EI_ON] && harmful && pAlive &&
            overlap(x + 6, y + top, w - 12, h - 4 - top, pl[P_X], pl[P_Y], pl[P_W], pl[P_H]) &&
            hurtPlayer(enemyContact(type), x + w / 2, pl, pli, gf, gi, sfxQ))
        {
            // recoil: walkers back off after landing a hit, so you are never pinned and chain-hit
            float away = x + w / 2 < pcx ? -1.0f : 1.0f;
            if (type == ET_CRAWLER || type == ET_LURKER || type == ET_SLIME || type == ET_MINI) { dir = (int)away; en[i][E_VX] = away * 2.0f; }
            if (type == ET_LEOPARD && state != 0) { state = 3; en[i][E_T1] = 0.8f; en[i][E_VX] = away * 3.0f; }
            if (type == ET_JUMPER && state == 2) en[i][E_VX] = away * 2.5f;
        }

        // ---------- fell into a pit / water: back into the queue ----------
        if (eni[i][EI_ON] && type != ET_FISH && type != ET_INSECT && type != ET_DRONE && type != ET_WRAITH &&
            type != ET_MIND && type != ET_BULL && type != ET_REAPER && !(type == ET_LURKER && state == 0))
        {
            int cr = floorDiv(y + h - 8, CELL), cc = floorDiv(x + w / 2, CELL);
            bool drowned = cellAt(lvl, cols, cr, cc) == 'W' || cellAt(lvl, cols, cr, cc) == 'G';
            if (y > ROWS * CELL + 60 || drowned)
            {
                if (drowned) spawnFx(fx, fxi, FX_SPLASH, x + w / 2, cr * CELL - 8, 0, 0, 0.4f, 0, 0, 1);
                eni[i][EI_ON] = 0;          // lost to a pit / water / acid: it counts as defeated (no points)
                if (type == ET_BOSS) { eni[i][EI_ON] = 1; y = 200; x = gf[G_BOSSX] - w / 2; en[i][E_VY] = 0; }
            }
        }
        if (eni[i][EI_ON]) (void)it, (void)iti;
    }
}

#endif
