// ============================================================================
//  projectiles.h  -  bullets, grenades, arc lash and all enemy shots
// ============================================================================
#ifndef NL_PROJECTILES_H
#define NL_PROJECTILES_H
#include "enemies.h"

// true when a bullet travelling with velocity vx hits the warrior's raised shield
bool shieldBlocks(int e, float vx, float en[][EF_COUNT], int eni[][EI_COUNT])
{
    if (eni[e][EI_TYPE] == ET_REAPER) return eni[e][EI_STATE] == 6 && vx * eni[e][EI_DIR] < 0;   // guard
    if (eni[e][EI_TYPE] != ET_WARRIOR) return false;
    int s = eni[e][EI_STATE];
    if (s != 0 && s != 3) return false;
    (void)en;
    return vx * eni[e][EI_DIR] < 0;
}

void updateProjectiles(float pl[], int pli[], float en[][EF_COUNT], int eni[][EI_COUNT], float pr[][RF_COUNT],
                       int pri[][RI_COUNT], float fx[][XF_COUNT], int fxi[][XI_COUNT], float it[][IF_COUNT],
                       int iti[][II_COUNT], float gf[], int gi[], int sfxQ[], char** lvl, float** tileT, int cols,
                       float lf[][LF_COUNT], int lfi[][LI_COUNT], float ob[][OB_COUNT], int obi[][OBI_COUNT])
{
    float ts = gf[G_TS];
    float camL = (float)(gi[GI_CAM] * SCR_W);
    float pcx = pl[P_X] + pl[P_W] / 2, pcy = pl[P_Y] + pl[P_H] / 2;
    for (int i = 0; i < MAX_PR; i++)
    {
        if (!pri[i][RI_ON]) continue;
        int type = pri[i][RI_TYPE];
        float& x = pr[i][R_X];
        float& y = pr[i][R_Y];
        float w = pr[i][R_W], h = pr[i][R_H];
        pr[i][R_LIFE] -= DT * ts;
        pr[i][R_ANIM] += DT * ts;
        bool kill = false;

        if (type == PT_NADE)
        {
            pr[i][R_VY] += 0.45f * ts;
            if (pr[i][R_VY] > 14) pr[i][R_VY] = 14;
            float vyBefore = pr[i][R_VY];
            int li;
            int f = moveBox(lvl, cols, x, y, w, h, pr[i][R_VX] * ts, pr[i][R_VY] * ts, false, true, lf, lfi,
                            gi[GI_NLIFT], li);
            if (f & MV_WALL) pr[i][R_VX] = -pr[i][R_VX] * 0.5f;
            if (f & MV_CEIL) pr[i][R_VY] = 0;
            bool boom = pr[i][R_LIFE] <= 0;
            if (f & MV_LAND)
            {
                if (pri[i][RI_BOUNCE] == 0)
                {
                    pri[i][RI_BOUNCE] = 1;
                    pr[i][R_VY] = -vyBefore * 0.45f;
                    pr[i][R_VX] *= 0.6f;
                }
                else boom = true;
            }
            for (int e = 0; e < MAX_EN && !boom; e++)
                if (eni[e][EI_ON] && !(eni[e][EI_TYPE] == ET_FISH && eni[e][EI_STATE] == 0) &&
                    overlap(x, y, w, h, en[e][E_X], en[e][E_Y], en[e][E_W], en[e][E_H]))
                    boom = true;
            int wr = floorDiv(y + h / 2, CELL), wc = floorDiv(x + w / 2, CELL);
            char wch = cellAt(lvl, cols, wr, wc);
            if (wch == 'W' || wch == 'G')
            {
                spawnFx(fx, fxi, FX_SPLASH, x + w / 2, wr * CELL - 8, 0, 0, 0.4f, 0, 0, 1);
                pushSfx(gi, sfxQ, S_SPLASH);
                kill = true;
            }
            else if (boom)
            {
                explode(x + w / 2, y + h / 2, 110, 40, lvl, tileT, cols, pl, pli, en, eni, pr, pri, fx, fxi, it, iti,
                        gf, gi, sfxQ, pri[i][RI_ID], ob, obi);
                kill = true;
            }
            if (y > ROWS * CELL + 50) kill = true;
        }
        else if (type == PT_TENTACLE || type == PT_SPIKE)
        {
            // erupts from the floor after its warning sigil; harmful only while extended
            float an = pr[i][R_ANIM];
            if (an > 0.75f || pr[i][R_LIFE] <= 0) kill = true;
            else if (an >= 0 && an < 0.6f && pli[PI_STATE] != PS_DEAD &&
                     overlap(x + 8, y + 20, w - 16, h - 20, pl[P_X], pl[P_Y], pl[P_W], pl[P_H]))
                hurtPlayer(pr[i][R_DMG], x + w / 2, pl, pli, gf, gi, sfxQ);
        }
        else if (type == PT_SOUL && pr[i][R_ANIM] < 0)
        {
            // soul rain hovers at the ceiling until its moment comes
        }
        else
        {
            if (type == PT_ORB) pr[i][R_VY] += 0.3f * ts;
            if (type == PT_SOUL)
            {
                if (pr[i][R_VX] == 0 && pr[i][R_VY] == 0) pr[i][R_VY] = 8.5f;
                else if (pr[i][R_ANIM] < 1.2f && pr[i][R_VX] != 0)
                {
                    float ang = atan2(pr[i][R_VY], pr[i][R_VX]);
                    float want = atan2(pcy - (y + h / 2), pcx - (x + w / 2));
                    float d = want - ang;
                    while (d > PI_F) d -= 2 * PI_F;
                    while (d < -PI_F) d += 2 * PI_F;
                    ang += clampf(d, -0.018f * ts, 0.018f * ts);
                    float sp = sqrt(pr[i][R_VX] * pr[i][R_VX] + pr[i][R_VY] * pr[i][R_VY]);
                    pr[i][R_VX] = cos(ang) * sp;
                    pr[i][R_VY] = sin(ang) * sp;
                }
            }
            if (type == PT_MISSILE)
            {
                float ang = atan2(pr[i][R_VY], pr[i][R_VX]);
                float want = atan2(pcy - (y + h / 2), pcx - (x + w / 2));
                float d = want - ang;
                while (d > PI_F) d -= 2 * PI_F;
                while (d < -PI_F) d += 2 * PI_F;
                float turn = 0.05f * ts;
                ang += clampf(d, -turn, turn);
                float sp = sqrt(pr[i][R_VX] * pr[i][R_VX] + pr[i][R_VY] * pr[i][R_VY]);
                sp = approach(sp, 5.4f, 0.15f);
                pr[i][R_VX] = cos(ang) * sp;
                pr[i][R_VY] = sin(ang) * sp;
                if (((int)(pr[i][R_ANIM] * 30)) % 3 == 0)
                    spawnFx(fx, fxi, FX_DUST, x + w / 2, y + h / 2, 0, 0, 0.3f, 0, 0, 1);
            }
            x += pr[i][R_VX] * ts;
            y += pr[i][R_VY] * ts;
            float cx = x + w / 2, cy = y + h / 2;
            if (type != PT_WAVE && solidAt(lvl, cols, floorDiv(cy, CELL), floorDiv(cx, CELL)))
            {
                kill = true;
                if (type == PT_ORB || type == PT_MISSILE)
                {
                    fxBurst(fx, fxi, FX_EXPLO, cx, cy);
                    pushSfx(gi, sfxQ, S_EXPLODE);
                }
                else fxBurst(fx, fxi, FX_SPARK, cx, cy);
            }
            if (type == PT_WAVE)
            {
                int c = floorDiv(pr[i][R_VX] > 0 ? x + w : x, CELL);
                int r = floorDiv(y + h - 4, CELL);
                if (solidAt(lvl, cols, r, c) || !supportAt(lvl, cols, r + 1, floorDiv(cx, CELL))) kill = true;
            }
            if (pr[i][R_LIFE] <= 0) kill = true;
            if (cx < camL - 200 || cx > camL + SCR_W + 200 || cy > ROWS * CELL + 100 || cy < -200) kill = true;

            if (!kill && !pri[i][RI_ENEMY] && (type == PT_BULLET || type == PT_LASH || type == PT_CRESCENT) &&
                hitObjects(x, y, w, h, type == PT_BULLET ? OH_BULLET : OH_LASH, pl, en, eni, ob, obi, lvl, it, iti, fx, fxi,
                           gi, sfxQ) && type == PT_BULLET)
                kill = true;
            if (!kill && !pri[i][RI_ENEMY])
            {
                // player bullet / lash vs enemies
                for (int e = 0; e < MAX_EN && !kill; e++)
                {
                    if (!eni[e][EI_ON]) continue;
                    if (!overlap(x, y, w, h, en[e][E_X], en[e][E_Y], en[e][E_W], en[e][E_H])) continue;
                    if (eni[e][EI_TYPE] == ET_FISH && eni[e][EI_STATE] == 0) continue;
                    if (eni[e][EI_TYPE] == ET_WRAITH && (eni[e][EI_STATE] == 0 || eni[e][EI_STATE] == 4)) continue;
                    if (eni[e][EI_TYPE] == ET_MIND && eni[e][EI_STATE] == 10 + MA_MIRROR)
                    {
                        // MIRROR SHELL: bullets come back at you, the lash is absorbed
                        pushSfx(gi, sfxQ, S_BLOCK);
                        fxBurst(fx, fxi, FX_SPARK, cx, cy);
                        if (type == PT_LASH || type == PT_CRESCENT) kill = true;
                        else
                        {
                            pri[i][RI_ENEMY] = 1;
                            pr[i][R_VX] = -pr[i][R_VX];
                            pr[i][R_DMG] = 15;
                            pr[i][R_LIFE] = 3.0f;
                            x += pr[i][R_VX] * 2;
                            popupMsg(fx, fxi, en[e][E_X] + en[e][E_W] / 2, en[e][E_Y] - 10, MSG_REFLECT, FC_CYAN);
                        }
                        break;
                    }
                    if (type == PT_LASH || type == PT_CRESCENT)
                    {
                        // piercing: each enemy is struck once per lash / crescent
                        if (eni[e][EI_LASHID] == pri[i][RI_ID]) continue;
                        eni[e][EI_LASHID] = pri[i][RI_ID];
                        if (type == PT_CRESCENT && reaperGuardBlocks(e, cx, en, eni, fx, fxi, gi, sfxQ)) { kill = true; break; }
                        damageEnemy(e, pr[i][R_DMG], pl, pli, en, eni, fx, fxi, it, iti, gf, gi, sfxQ);
                    }
                    else
                    {
                        if (shieldBlocks(e, pr[i][R_VX], en, eni))
                        {
                            // block spark + clank, never the hit flash (E_T2 is the warrior's shield-raise cue)
                            if (eni[e][EI_TYPE] == ET_WARRIOR) en[e][E_T2] = 0.35f;
                            pushSfx(gi, sfxQ, S_BLOCK);
                            fxBurst(fx, fxi, FX_SPARK, cx, cy);
                            popupMsg(fx, fxi, en[e][E_X] + en[e][E_W] / 2, en[e][E_Y] - 8, MSG_BLOCK, FC_GRAY);
                        }
                        else damageEnemy(e, pr[i][R_DMG], pl, pli, en, eni, fx, fxi, it, iti, gf, gi, sfxQ);
                        kill = true;
                    }
                }
                // Warlord's Wave blocks every enemy shot it touches (not ground eruptions / shockwaves)
                if (type == PT_CRESCENT)
                    for (int k = 0; k < MAX_PR; k++)
                        if (pri[k][RI_ON] && pri[k][RI_ENEMY] && pri[k][RI_TYPE] != PT_WAVE && pri[k][RI_TYPE] != PT_TENTACLE &&
                            pri[k][RI_TYPE] != PT_SPIKE && overlap(x, y, w, h, pr[k][R_X], pr[k][R_Y], pr[k][R_W], pr[k][R_H]))
                        {
                            pri[k][RI_ON] = 0;
                            fxBurst(fx, fxi, FX_SPARK, pr[k][R_X] + pr[k][R_W] / 2, pr[k][R_Y] + pr[k][R_H] / 2);
                            pushSfx(gi, sfxQ, S_BLOCK);
                        }
                // bullets can shoot down missiles
                for (int k = 0; k < MAX_PR && !kill; k++)
                    if (pri[k][RI_ON] && pri[k][RI_ENEMY] && pri[k][RI_TYPE] == PT_MISSILE &&
                        overlap(x, y, w, h, pr[k][R_X], pr[k][R_Y], pr[k][R_W], pr[k][R_H]))
                    {
                        pri[k][RI_ON] = 0;
                        fxBurst(fx, fxi, FX_EXPLO, pr[k][R_X] + 16, pr[k][R_Y] + 10);
                        pushSfx(gi, sfxQ, S_EXPLODE);
                        if (type != PT_LASH && type != PT_CRESCENT) kill = true;
                    }
            }
            else if (!kill && pri[i][RI_ENEMY] && pli[PI_STATE] != PS_DEAD)
            {
                float shrink = type == PT_WAVE ? 8.0f : 4.0f;
                if (overlap(x + shrink, y + shrink, w - 2 * shrink, h - 2 * shrink, pl[P_X], pl[P_Y], pl[P_W], pl[P_H]))
                {
                    if (hurtPlayer(pr[i][R_DMG], cx, pl, pli, gf, gi, sfxQ) || type != PT_WAVE)
                    {
                        if (type != PT_WAVE) kill = true;
                        if (type == PT_ORB || type == PT_MISSILE) fxBurst(fx, fxi, FX_EXPLO, cx, cy);
                    }
                }
            }
        }
        if (kill) pri[i][RI_ON] = 0;
    }
}

#endif
