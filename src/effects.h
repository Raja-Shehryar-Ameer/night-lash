// ============================================================================
//  effects.h  -  visual effects, score pop-ups, items and projectile pools
// ============================================================================
#ifndef NL_EFFECTS_H
#define NL_EFFECTS_H
#include "physics.h"

int spawnFx(float fx[][XF_COUNT], int fxi[][XI_COUNT], int kind, float x, float y, float vx, float vy,
            float life, int val, int color, int face)
{
    int slot = -1;
    for (int i = 0; i < MAX_FX && slot < 0; i++)
        if (!fxi[i][XI_ON]) slot = i;
    // the pool is full: text pop-ups (goal hints, pickups, points) must never be lost,
    // so they replace the particle that is closest to finishing
    if (slot < 0 && (kind == FX_MSG || kind == FX_NUM))
    {
        float best = -1e9f;
        for (int i = 0; i < MAX_FX; i++)
        {
            if (fxi[i][XI_KIND] == FX_MSG || fxi[i][XI_KIND] == FX_NUM) continue;
            float done = fx[i][X_T] - fx[i][X_LIFE];
            if (done > best) { best = done; slot = i; }
        }
    }
    if (slot < 0) return -1;
    int i = slot;
    fxi[i][XI_ON] = 1;
    fxi[i][XI_KIND] = kind;
    fxi[i][XI_VAL] = val;
    fxi[i][XI_COLOR] = color;
    fxi[i][XI_FACE] = face;
    fx[i][X_X] = x;
    fx[i][X_Y] = y;
    fx[i][X_VX] = vx;
    fx[i][X_VY] = vy;
    fx[i][X_T] = 0;
    fx[i][X_LIFE] = life;
    return i;
}

void fxBurst(float fx[][XF_COUNT], int fxi[][XI_COUNT], int kind, float x, float y)
{
    float life = 0.4f;
    if (kind == FX_EXPLO) life = 0.55f;
    if (kind == FX_SPARK) life = 0.2f;
    if (kind == FX_DUST) life = 0.3f;
    if (kind == FX_MUZZLE) life = 0.08f;
    spawnFx(fx, fxi, kind, x, y, 0, 0, life, 0, 0, 1);
}

void popupNum(float fx[][XF_COUNT], int fxi[][XI_COUNT], float x, float y, int value)
{
    spawnFx(fx, fxi, FX_NUM, x, y, 0, -1.2f, 0.9f, value, FC_YELLOW, 1);
}

void popupMsg(float fx[][XF_COUNT], int fxi[][XI_COUNT], float x, float y, int msg, int color)
{
    spawnFx(fx, fxi, FX_MSG, x, y, 0, -0.8f, 1.1f, msg, color, 1);
}

// a slow, long-lived banner for goal / objective hints (stays readable for `life` seconds)
void popupBanner(float fx[][XF_COUNT], int fxi[][XI_COUNT], float x, float y, int msg, int color, float life)
{
    spawnFx(fx, fxi, FX_MSG, x, y, 0, -0.12f, life, msg, color, 1);
}

const char* msgText(int m)
{
    switch (m)
    {
    case MSG_NOAMMO: return "NO AMMO";
    case MSG_NONADES: return "NO GRENADES";
    case MSG_BLOCK: return "BLOCKED";
    case MSG_CHECK: return "CHECKPOINT";
    case MSG_LOCKED: return "EXIT LOCKED";
    case MSG_AMMO: return "+3 BULLETS";
    case MSG_NADE: return "+1 GRENADE";
    case MSG_BOOST: return "MAGNUM X2";
    case MSG_HEALTH: return "+100 HP";
    case MSG_TIME: return "TIME DILATION";
    case MSG_DJUMP: return "DOUBLE JUMP";
    case MSG_GATE: return "ALL CLEAR - EXIT OPEN!";
    case MSG_CHARGED: return "ARC LASH READY";
    case MSG_STUN: return "STUNNED";
    case MSG_BANK: return "HP BANKED";
    case MSG_ADAPT: return "IT IS ADAPTING...";
    case MSG_REFLECT: return "REFLECTED!";
    case MSG_EVADE: return "EVADED";
    case MSG_GOAL: return "CLEAR EVERY AREA TO OPEN THE EXIT";
    case MSG_GUNEMPTY: return "MAGNUM EMPTY - WHIP READY";
    case MSG_NADEEMPTY: return "OUT OF GRENADES";
    case MSG_LASTONE: return "LAST HOSTILE!";
    case MSG_BOSSGO: return "ALL CLEAR - THE BOSS AWAITS AHEAD";
    case MSG_BOSSDOWN: return "BOSS DEFEATED!";
    case MSG_HACK: return "HACKED: BARRIER UP";
    case MSG_AREACLEAR: return "AREA CLEAR";
    }
    if (m > MSG_LEFT)
    {
        // "n HOSTILES LEFT" without building strings at run time (no static buffers)
        const char* left[41] = { "", "1 HOSTILE LEFT", "2 HOSTILES LEFT", "3 HOSTILES LEFT", "4 HOSTILES LEFT",
            "5 HOSTILES LEFT", "6 HOSTILES LEFT", "7 HOSTILES LEFT", "8 HOSTILES LEFT", "9 HOSTILES LEFT",
            "10 HOSTILES LEFT", "11 HOSTILES LEFT", "12 HOSTILES LEFT", "13 HOSTILES LEFT", "14 HOSTILES LEFT",
            "15 HOSTILES LEFT", "16 HOSTILES LEFT", "17 HOSTILES LEFT", "18 HOSTILES LEFT", "19 HOSTILES LEFT",
            "20 HOSTILES LEFT", "21 HOSTILES LEFT", "22 HOSTILES LEFT", "23 HOSTILES LEFT", "24 HOSTILES LEFT",
            "25 HOSTILES LEFT", "26 HOSTILES LEFT", "27 HOSTILES LEFT", "28 HOSTILES LEFT", "29 HOSTILES LEFT",
            "30 HOSTILES LEFT", "31 HOSTILES LEFT", "32 HOSTILES LEFT", "33 HOSTILES LEFT", "34 HOSTILES LEFT",
            "35 HOSTILES LEFT", "36 HOSTILES LEFT", "37 HOSTILES LEFT", "38 HOSTILES LEFT", "39 HOSTILES LEFT",
            "40+ HOSTILES LEFT" };
        int n = m - MSG_LEFT;
        return left[n > 40 ? 40 : n];
    }
    return "";
}

void updateFx(float fx[][XF_COUNT], int fxi[][XI_COUNT])
{
    for (int i = 0; i < MAX_FX; i++)
    {
        if (!fxi[i][XI_ON]) continue;
        fx[i][X_T] += DT;
        fx[i][X_X] += fx[i][X_VX];
        fx[i][X_Y] += fx[i][X_VY];
        if (fxi[i][XI_KIND] == FX_DEBRIS) fx[i][X_VY] += 0.5f;
        if (fx[i][X_T] >= fx[i][X_LIFE]) fxi[i][XI_ON] = 0;
    }
}

int spawnItem(float it[][IF_COUNT], int iti[][II_COUNT], int kind, float x, float y, float life)
{
    for (int i = 0; i < MAX_IT; i++)
    {
        if (iti[i][II_ON]) continue;
        iti[i][II_ON] = 1;
        iti[i][II_KIND] = kind;
        iti[i][II_VAL] = 0;
        it[i][I_X] = x - 32;
        it[i][I_Y] = y - 32;
        it[i][I_VY] = -5.0f;
        it[i][I_T] = 0;
        it[i][I_LIFE] = life;
        return i;
    }
    return -1;
}

int spawnProj(float pr[][RF_COUNT], int pri[][RI_COUNT], int gi[], int type, int enemy, float x, float y,
              float vx, float vy, float w, float h, float life, float dmg)
{
    for (int i = 0; i < MAX_PR; i++)
    {
        if (pri[i][RI_ON]) continue;
        pri[i][RI_ON] = 1;
        pri[i][RI_TYPE] = type;
        pri[i][RI_ENEMY] = enemy;
        pri[i][RI_BOUNCE] = 0;
        gi[GI_SERIAL]++;
        pri[i][RI_ID] = gi[GI_SERIAL];
        pr[i][R_X] = x - w / 2;
        pr[i][R_Y] = y - h / 2;
        pr[i][R_VX] = vx;
        pr[i][R_VY] = vy;
        pr[i][R_W] = w;
        pr[i][R_H] = h;
        pr[i][R_LIFE] = life;
        pr[i][R_DMG] = dmg;
        pr[i][R_ANIM] = 0;
        return i;
    }
    return -1;
}

void clearPools(float fx[][XF_COUNT], int fxi[][XI_COUNT], int pri[][RI_COUNT])
{
    (void)fx;
    for (int i = 0; i < MAX_FX; i++) fxi[i][XI_ON] = 0;
    for (int i = 0; i < MAX_PR; i++) pri[i][RI_ON] = 0;
}

void addShake(float gf[], float amount)
{
    if (gf[G_SHAKE] < amount) gf[G_SHAKE] = amount;
}

#endif
