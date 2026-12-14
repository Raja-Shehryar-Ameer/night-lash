// ============================================================================
//  objects.h  -  the 15 interactive level objects (3 per stage)
//
//  Data lives in ob[MAX_OB][OB_COUNT] / obi[MAX_OB][OBI_COUNT] (locals of main(), see core.h).
//  Solid / one-way objects become tile cells so moveBox, groundCheck, enemies and lasers
//  treat them like terrain:  '@' cinder-crate (solid), '`' slate slab (one-way),
//  '{' / '}' slag drum (solid belt moving left / right).  tileFor() draws nothing for them;
//  the renderer draws every object from ob[] (drawObjects).
//  Moving platforms (crane hook, chandelier) drive a lift slot with LI_AXIS == 2, so riders
//  are carried by the existing lift code (no embedding, enemies ride too).
//  All rules are deterministic (no rand()).
// ============================================================================
#ifndef NL_OBJECTS_H
#define NL_OBJECTS_H
#include "player.h"

char objectChar(int kind)
{
    const char ch[LO_COUNT] = { '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', 'd', 'm', 'S', 'C', 'U' };
    return ch[clampi(kind, 0, LO_COUNT - 1)];
}

int objectKindOf(char c)
{
    for (int k = 0; k < LO_COUNT; k++) if (objectChar(k) == c) return k;
    return -1;
}

int addObject(float ob[][OB_COUNT], int obi[][OBI_COUNT], int gi[], int kind, float x, float y, float w, float h)
{
    int n = gi[GI_NOB];
    if (n >= MAX_OB) return -1;
    for (int k = 0; k < OB_COUNT; k++) ob[n][k] = 0;
    for (int k = 0; k < OBI_COUNT; k++) obi[n][k] = 0;
    obi[n][OBI_ON] = 1;
    obi[n][OBI_KIND] = kind;
    obi[n][OBI_DIR] = 1;
    ob[n][OB_X] = x;
    ob[n][OB_Y] = y;
    ob[n][OB_W] = w;
    ob[n][OB_H] = h;
    ob[n][OB_PX] = x + w / 2;
    ob[n][OB_PY] = y + h / 2;
    gi[GI_NOB] = n + 1;
    return n;
}

// pendulum platforms: amplitude (rad) and period (s)
float swingAmp(int kind) { return kind == LO_HOOK ? PI_F / 4 : 0.35f; }
float swingPeriod(int kind) { return kind == LO_HOOK ? 3.0f : 4.0f; }

// places a hook / chandelier platform for the current angle and records the lift displacement
void placeSwing(int k, float ob[][OB_COUNT], int obi[][OBI_COUNT], float lf[][LF_COUNT], bool first)
{
    int L = obi[k][OBI_DIR];                     // HOOK / CHANDELIER keep their lift slot here
    float len = ob[k][OB_T];                     // ... and their chain length in OB_T
    float a = ob[k][OB_ANG];
    float cx = ob[k][OB_PX] + sin(a) * len, top = ob[k][OB_PY] + cos(a) * len;
    float nx = cx - LIFT_W / 2.0f, ny = top;
    lf[L][L_DX] = first ? 0 : nx - lf[L][L_X];
    lf[L][L_DY] = first ? 0 : ny - lf[L][L_Y];
    lf[L][L_X] = nx;
    lf[L][L_Y] = ny;
    ob[k][OB_X] = nx;
    ob[k][OB_Y] = ny;
}

// Converts object marker chars into objects.  Call BEFORE parseMarkers (it consumes the '!' chain
// cells under hook / chandelier pivots and appends their lift slots).
void parseObjects(char** lvl, int cols, float lf[][LF_COUNT], int lfi[][LI_COUNT], float ob[][OB_COUNT],
                  int obi[][OBI_COUNT], int gi[])
{
    gi[GI_NOB] = 0;
    for (int i = 0; i < MAX_OB; i++) obi[i][OBI_ON] = 0;
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < cols; c++)
        {
            int kind = objectKindOf(lvl[r][c]);
            if (kind < 0) continue;
            float x = (float)(c * CELL), top = (float)(r * CELL), bottom = (float)((r + 1) * CELL);
            int k = -1;
            switch (kind)
            {
            case LO_JACK: k = addObject(ob, obi, gi, kind, x + 4, bottom - 16, 56, 16); break;
            case LO_GURNEY: k = addObject(ob, obi, gi, kind, x, bottom - 24, 64, 24); break;
            case LO_FUSE: k = addObject(ob, obi, gi, kind, x + 12, top + 8, 40, 48); break;
            case LO_CRATE: k = addObject(ob, obi, gi, kind, x, top, 64, 64); break;
            case LO_SLAB: k = addObject(ob, obi, gi, kind, x, top, 64, 24); break;
            case LO_BUOY: k = addObject(ob, obi, gi, kind, x + 4, top + 4, 56, 56); break;
            case LO_COIL: k = addObject(ob, obi, gi, kind, x + 2, top + 2, 60, 60); break;
            case LO_BEACON: k = addObject(ob, obi, gi, kind, x + 16, bottom - 96, 32, 96); break;
            case LO_LANTERN: k = addObject(ob, obi, gi, kind, x + 16, bottom - 80, 32, 64); break;
            case LO_TERMINAL: k = addObject(ob, obi, gi, kind, x + 8, bottom - 80, 48, 80); break;
            case LO_GEYSER: k = addObject(ob, obi, gi, kind, x + 6, bottom - 4 * CELL, 52, 4.0f * CELL); break;
            case LO_WHEEL:
                k = addObject(ob, obi, gi, kind, x + 32 - 152, top + 32 - 152, 304, 304);
                break;
            case LO_DRUM:
            {
                int c1 = c;
                while (c1 + 1 < cols && lvl[r][c1 + 1] == 'd') c1++;
                k = addObject(ob, obi, gi, kind, x, top, (c1 - c + 1) * (float)CELL, (float)CELL);
                for (int cc = c; cc <= c1; cc++) lvl[r][cc] = '}';
                if (k >= 0) ob[k][OB_T] = 1.5f;
                c = c1;
                continue;
            }
            case LO_HOOK:
            case LO_CHANDELIER:
            {
                int n = 0;
                while (r + 1 + n < ROWS && lvl[r + 1 + n][c] == '!') { lvl[r + 1 + n][c] = '.'; n++; }
                k = addObject(ob, obi, gi, kind, x, bottom, LIFT_W, kind == LO_HOOK ? 24.0f : 20.0f);
                if (k >= 0 && gi[GI_NLIFT] < MAX_LF)
                {
                    int L = gi[GI_NLIFT]++;
                    lfi[L][LI_ON] = 1;
                    lfi[L][LI_AXIS] = 2;                 // driven by the object, skipped by updateLifts
                    lf[L][L_V] = 0;
                    obi[k][OBI_DIR] = L;
                    ob[k][OB_PX] = x + CELL / 2.0f;
                    ob[k][OB_PY] = top + CELL / 2.0f;
                    ob[k][OB_T] = n * (float)CELL + 16;  // chain length from the pivot to the platform top
                    ob[k][OB_ANIM] = (c % 3) * 0.7f;     // neighbours swing out of phase
                    ob[k][OB_ANG] = swingAmp(kind) * sin(2 * PI_F * ob[k][OB_ANIM] / swingPeriod(kind));
                    placeSwing(k, ob, obi, lf, true);
                }
                break;
            }
            }
            if (kind == LO_CRATE) lvl[r][c] = '@';
            else if (kind == LO_SLAB) lvl[r][c] = '`';
            else lvl[r][c] = '.';
            (void)k;
        }
}

// moving platforms first each frame (like updateLifts), so riders see this frame's displacement
void updateSwingPlatforms(float ob[][OB_COUNT], int obi[][OBI_COUNT], float lf[][LF_COUNT], int gi[], float ts)
{
    for (int k = 0; k < gi[GI_NOB]; k++)
    {
        int kind = obi[k][OBI_KIND];
        if (!obi[k][OBI_ON] || (kind != LO_HOOK && kind != LO_CHANDELIER)) continue;
        ob[k][OB_ANIM] += DT * ts;
        ob[k][OB_ANG] = swingAmp(kind) * sin(2 * PI_F * ob[k][OB_ANIM] / swingPeriod(kind));
        placeSwing(k, ob, obi, lf, false);
    }
}

bool bodyOnRect(float pl[], int pli[], float en[][EF_COUNT], int eni[][EI_COUNT], float x, float y, float w, float h)
{
    if (pli[PI_STATE] != PS_DEAD && overlap(pl[P_X], pl[P_Y], pl[P_W], pl[P_H], x, y, w, h)) return true;
    for (int i = 0; i < MAX_EN; i++)
        if (eni[i][EI_ON] && overlap(en[i][E_X], en[i][E_Y], en[i][E_W], en[i][E_H], x, y, w, h)) return true;
    return false;
}

// is the player standing on the floor right under a pad (jack-pad, gurney spring)?
bool standingOnPad(float pl[], int pli[], float ob[][OB_COUNT], int k)
{
    if (!pli[PI_GROUND] || pli[PI_STATE] != PS_NORMAL || pli[PI_LIFT] >= 0) return false;
    float padBottom = ob[k][OB_Y] + ob[k][OB_H];
    if (fabs(pl[P_Y] + pl[P_H] - padBottom) > 2.0f) return false;
    float ov = fminf(pl[P_X] + pl[P_W], ob[k][OB_X] + ob[k][OB_W]) - fmaxf(pl[P_X], ob[k][OB_X]);
    return ov >= 12.0f;
}

// a bumper sets (never adds) the player's velocity away from its centre
void bump(float pl[], int pli[], float cx, float cy, float speed)
{
    float dx = pl[P_X] + pl[P_W] / 2 - cx, dy = pl[P_Y] + pl[P_H] / 2 - cy;
    float d = sqrt(dx * dx + dy * dy);
    if (d < 1) { dx = 0; dy = -1; d = 1; }
    pl[P_VX] = dx / d * speed;
    pl[P_VY] = dy / d * speed - 2.0f;            // a little lift so a side hit does not glue you to the floor
    pl[P_BUMP] = 0.2f;                           // horizontal control returns after 0.2 s
    pl[P_LAUNCH] = 0.25f;
    pli[PI_GROUND] = 0;
}

// circle (centre, radius) vs the player's box
bool circleHitsPlayer(float pl[], float cx, float cy, float rad)
{
    float nx = clampf(cx, pl[P_X], pl[P_X] + pl[P_W]), ny = clampf(cy, pl[P_Y], pl[P_Y] + pl[P_H]);
    return (nx - cx) * (nx - cx) + (ny - cy) * (ny - cy) < rad * rad;
}

void activateCheckpoint(int k, char** lvl, int cols, float pl[], float ob[][OB_COUNT], int obi[][OBI_COUNT],
                        float fx[][XF_COUNT], int fxi[][XI_COUNT], int gi[], int sfxQ[])
{
    float cx = ob[k][OB_X] + ob[k][OB_W] / 2, bottom = ob[k][OB_Y] + ob[k][OB_H];
    if (obi[k][OBI_KIND] == LO_LANTERN) bottom += 16;       // lanterns hang 16 px above their floor
    bottom = (float)(floorDiv(bottom + 1, CELL) * CELL);
    if (obi[k][OBI_STATE] == 1 && fabs(pl[P_RESX] - cx) < 1 && fabs(pl[P_RESY] - bottom) < 1) return;
    for (int rr = 0; rr < ROWS; rr++)
        for (int cc = 0; cc < cols; cc++) if (lvl[rr][cc] == 'Q') lvl[rr][cc] = 'K';
    pl[P_RESX] = cx;
    pl[P_RESY] = bottom;
    if (obi[k][OBI_STATE] != 1)
    {
        pushSfx(gi, sfxQ, S_CHECK);
        popupMsg(fx, fxi, cx, ob[k][OB_Y] - 16, MSG_CHECK, FC_GREEN);
    }
    obi[k][OBI_STATE] = 1;      // lit (beacons and lanterns stay lit; lanterns light the dark)
}

void updateObjects(float pl[], int pli[], float en[][EF_COUNT], int eni[][EI_COUNT], float ob[][OB_COUNT],
                   int obi[][OBI_COUNT], float fx[][XF_COUNT], int fxi[][XI_COUNT], float gf[], int gi[], int sfxQ[],
                   char** lvl, int cols)
{
    float ts = gf[G_TS];
    bool alive = pli[PI_STATE] != PS_DEAD;
    float pcx = pl[P_X] + pl[P_W] / 2;
    for (int k = 0; k < gi[GI_NOB]; k++)
    {
        if (!obi[k][OBI_ON]) continue;
        int kind = obi[k][OBI_KIND];
        int& state = obi[k][OBI_STATE];
        float& t = ob[k][OB_T];
        if (kind != LO_HOOK && kind != LO_CHANDELIER) ob[k][OB_ANIM] += DT * ts;
        float x = ob[k][OB_X], y = ob[k][OB_Y], w = ob[k][OB_W], h = ob[k][OB_H];
        switch (kind)
        {
        case LO_JACK:               // step on -> compress 6 frames -> launch ~3.5 tiles -> 24-frame cooldown
            if (state == 0 && alive && standingOnPad(pl, pli, ob, k)) { state = 1; t = 0.098f; }   // 6 frames
            else if (state == 1)
            {
                t -= DT;
                if (t <= 0)
                {
                    if (alive && standingOnPad(pl, pli, ob, k))
                    {
                        pl[P_VY] = -20.5f;
                        pl[P_LAUNCH] = 0.45f;
                        pli[PI_GROUND] = 0;
                        pushSfx(gi, sfxQ, S_DJUMP);
                        spawnFx(fx, fxi, FX_DUST, x + w / 2, y + 4, 0, 0, 0.3f, 0, 0, 1);
                    }
                    state = 2;
                    t = 0.4f;
                }
            }
            else if (state == 2) { t -= DT; if (t <= 0) state = 0; }
            break;
        case LO_GURNEY:             // bounce pad: 2 bounces, then it collapses for 4 s
            if (t > 0) t -= DT;
            if (state == 2) { if (t <= 0) { state = 0; ob[k][OB_ANG] = 0; } break; }
            if (alive && t <= 0 && standingOnPad(pl, pli, ob, k))
            {
                pl[P_VY] = -18.0f;
                pl[P_LAUNCH] = 0.4f;
                pli[PI_GROUND] = 0;
                pushSfx(gi, sfxQ, S_JUMP);
                ob[k][OB_ANG] += 1;                  // bounce counter
                if (ob[k][OB_ANG] >= 2) { state = 2; t = 4.0f; pushSfx(gi, sfxQ, S_CRUMBLE); }
                else { state = 1; t = 0.2f; }
            }
            break;
        case LO_BUOY:               // bumper with a 12-frame lockout
            if (t > 0) { t -= DT; if (t <= 0) state = 0; }
            if (alive && t <= 0 && circleHitsPlayer(pl, x + w / 2, y + h / 2, w / 2))
            {
                bump(pl, pli, x + w / 2, y + h / 2, 10.0f);
                state = 1;
                t = 0.2f;
                pushSfx(gi, sfxQ, S_GRAB);
            }
            break;
        case LO_COIL:               // idle 2 s, primed 1 s; a primed touch launches harder and hurts
            t += DT * ts;
            if (ob[k][OB_ANG] > 0) ob[k][OB_ANG] -= DT;           // contact lockout
            if (state == 0 && t >= 2.0f) { state = 1; t = 0; }
            else if (state == 1 && t >= 1.0f) { state = 0; t = 0; }
            else if (state == 2 && t >= 0.5f) { state = 0; t = 0; }
            if (alive && ob[k][OB_ANG] <= 0 && circleHitsPlayer(pl, x + w / 2, y + h / 2, w / 2))
            {
                if (state == 1)
                {
                    hurtPlayer(10, x + w / 2, pl, pli, gf, gi, sfxQ);
                    bump(pl, pli, x + w / 2, y + h / 2, 14.0f);
                    pushSfx(gi, sfxQ, S_ZAP);
                    state = 2;
                    t = 0;
                }
                else { bump(pl, pli, x + w / 2, y + h / 2, 9.0f); pushSfx(gi, sfxQ, S_GRAB); }
                ob[k][OB_ANG] = 0.2f;
            }
            break;
        case LO_GEYSER:             // 1 s off (last 0.3 s sputters), 2 s on: the updraft lifts you
            t += DT * ts;
            if (state == 0 && t >= 1.0f) { state = 1; t = 0; pushSfx(gi, sfxQ, S_SPLASH); }
            else if (state == 1 && t >= 2.0f) { state = 0; t = 0; }
            if (state == 1 && alive && pli[PI_STATE] == PS_NORMAL && overlap(x, y, w, h, pl[P_X], pl[P_Y], pl[P_W], pl[P_H]))
            {
                pl[P_VY] -= 1.6f * ts;
                if (pl[P_VY] < -7.0f) pl[P_VY] = -7.0f;
                pl[P_LAUNCH] = 0.1f;
                pli[PI_GROUND] = 0;
            }
            break;
        case LO_SLAB:               // one-way: 30 frames of jitter under your weight, falls, back after 2.5 s
        case LO_CRATE:              // solid: 20 frames of shaking when stood on, falls, back after 3 s
        {
            int r = floorDiv(ob[k][OB_PY], CELL), c = floorDiv(ob[k][OB_PX], CELL);
            float cellX = (float)(c * CELL), cellY = (float)(r * CELL);
            bool on = alive && pli[PI_GROUND] && fabs(pl[P_Y] + pl[P_H] - cellY) < 1.0f &&
                      pl[P_X] + pl[P_W] > cellX + 1 && pl[P_X] < cellX + CELL - 1;
            if (state == 0)
            {
                ob[k][OB_X] = cellX;
                ob[k][OB_Y] = cellY;
                if (on) { state = 1; t = kind == LO_SLAB ? 0.5f : 0.333f; }
            }
            else if (state == 1)
            {
                t -= DT;
                ob[k][OB_X] = cellX + ((int)(ob[k][OB_ANIM] * 40) % 2 ? 2.0f : -2.0f);
                if (t <= 0)
                {
                    state = 2;
                    t = kind == LO_SLAB ? 2.5f : 3.0f;
                    ob[k][OB_ANG] = 0;                 // fall speed of the falling body (drawn only)
                    lvl[r][c] = '.';
                    pushSfx(gi, sfxQ, S_CRUMBLE);
                }
            }
            else
            {
                t -= DT;
                if (ob[k][OB_Y] < ROWS * CELL + 100) { ob[k][OB_ANG] += 0.6f; ob[k][OB_Y] += ob[k][OB_ANG]; }
                if (t <= 0)
                {
                    if (bodyOnRect(pl, pli, en, eni, cellX, cellY, CELL, CELL)) t = 0.3f;    // never respawn into a body
                    else
                    {
                        state = 0;
                        ob[k][OB_X] = cellX;
                        ob[k][OB_Y] = cellY;
                        lvl[r][c] = kind == LO_SLAB ? '`' : '@';
                    }
                }
            }
            break;
        }
        case LO_WHEEL:              // rotating briar wheel: only its 4 thorn tips hurt
        {
            ob[k][OB_ANG] += 1.2f * DT * ts;
            if (ob[k][OB_ANG] > 2 * PI_F) ob[k][OB_ANG] -= 2 * PI_F;
            if (!alive) break;
            for (int q = 0; q < 4; q++)
            {
                float a = ob[k][OB_ANG] + q * PI_F / 2;
                float tx = ob[k][OB_PX] + cos(a) * 128, ty = ob[k][OB_PY] + sin(a) * 128;
                if (circleHitsPlayer(pl, tx, ty, 22)) { hurtPlayer(15, tx, pl, pli, gf, gi, sfxQ); break; }
            }
            break;
        }
        case LO_DRUM:               // conveyor top that flips every 1.5 s (12-frame strobe warning)
        {
            t -= DT * ts;
            state = t <= 0.2f ? 1 : 0;
            if (t <= 0)
            {
                obi[k][OBI_DIR] = -obi[k][OBI_DIR];
                t = 1.5f;
                state = 0;
                int r = floorDiv(y + 1, CELL);
                for (int c = floorDiv(x + 1, CELL); c * CELL < x + w; c++)
                    if (r >= 0 && r < ROWS && c >= 0 && c < cols) lvl[r][c] = obi[k][OBI_DIR] > 0 ? '}' : '{';
                pushSfx(gi, sfxQ, S_CLICK);
            }
            break;
        }
        case LO_CHANDELIER:         // the brass centre carries you; the flames at both ends burn
            if (alive)
            {
                if (overlap(x - 36, y - 40, 32, 40, pl[P_X], pl[P_Y], pl[P_W], pl[P_H]))
                    hurtPlayer(15, x - 20, pl, pli, gf, gi, sfxQ);
                else if (overlap(x + w + 4, y - 40, 32, 40, pl[P_X], pl[P_Y], pl[P_W], pl[P_H]))
                    hurtPlayer(15, x + w + 20, pl, pli, gf, gi, sfxQ);
            }
            break;
        case LO_BEACON:
        case LO_LANTERN:            // checkpoints (the lantern is also a light source while lit)
            if (alive && overlap(x - 16, y, w + 32, h + 16, pl[P_X], pl[P_Y], pl[P_W], pl[P_H]))
                activateCheckpoint(k, lvl, cols, pl, ob, obi, fx, fxi, gi, sfxQ);
            break;
        default:
            break;                  // FUSE / TERMINAL react to hits (hitObjects in combat.h)
        }
    }
    (void)pcx;
}

// a new life: terminals can be hacked again (once per life)
void resetObjectsForLife(float ob[][OB_COUNT], int obi[][OBI_COUNT], int gi[])
{
    for (int k = 0; k < gi[GI_NOB]; k++)
        if (obi[k][OBI_ON] && obi[k][OBI_KIND] == LO_TERMINAL && obi[k][OBI_STATE] == 2) { obi[k][OBI_STATE] = 0; ob[k][OB_T] = 0; }
}

// spawn keep-out: no enemy is placed on a pad, inside an updraft, against a bumper or a wheel
bool objectKeepOut(float ob[][OB_COUNT], int obi[][OBI_COUNT], int gi[], float x, float y, float w, float h)
{
    for (int k = 0; k < gi[GI_NOB]; k++)
    {
        if (!obi[k][OBI_ON]) continue;
        int kind = obi[k][OBI_KIND];
        float m = 0;
        if (kind == LO_JACK || kind == LO_GURNEY || kind == LO_GEYSER) m = 40;
        else if (kind == LO_BUOY || kind == LO_COIL) m = 48;
        else if (kind == LO_WHEEL) m = 24;
        else continue;
        if (overlap(x, y, w, h, ob[k][OB_X] - m, ob[k][OB_Y] - m, ob[k][OB_W] + 2 * m, ob[k][OB_H] + 2 * m)) return true;
    }
    return false;
}

// lit lanterns for the lighting pass: returns how many, fills up to `cap` centres
int litLanterns(float ob[][OB_COUNT], int obi[][OBI_COUNT], int gi[], float xs[], float ys[], int cap)
{
    int n = 0;
    for (int k = 0; k < gi[GI_NOB] && n < cap; k++)
        if (obi[k][OBI_ON] && obi[k][OBI_KIND] == LO_LANTERN && obi[k][OBI_STATE] == 1)
        {
            xs[n] = ob[k][OB_X] + ob[k][OB_W] / 2;
            ys[n] = ob[k][OB_Y] + ob[k][OB_H] / 2;
            n++;
        }
    return n;
}

#endif
