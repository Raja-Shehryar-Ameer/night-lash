// ============================================================================
//  render.h  -  all drawing. Only Sprite::setTexture / setTextureRect /
//               setScale / setPosition and RenderWindow::draw are used.
//
//  Crispness rules used everywhere in this file:
//   * every scale factor is a whole number (art x4 in the world, UI x2,
//     text x2 / x3 / x5); solid fills come from ONE texel of overlay.png
//     scaled to a whole-pixel rectangle;
//   * every world sprite is snapped to the x4 art grid (snapArt), so nothing
//     crawls or shimmers when the camera shakes or a parallax layer drifts;
//   * UI and text are placed on whole screen pixels.
// ============================================================================
#ifndef NL_RENDER_H
#define NL_RENDER_H
#include "world.h"

// hud.png atlas layout (art px; see tools/gen_ui.py)
enum UiAtlas { UI_SC = 2, UI_GREY_X = 48, UI_LIFE_X = 96, UI_MINI_Y = 16, UI_LOCK_X = 64, UI_STAR_X = 76,
               UI_FRAME_Y = 32, UI_BAR_Y = 56, UI_BAR4_Y = 64, UI_FILL_X = 16, UI_TROUGH_X = 24, UI_TICK_X = 26,
               UI_MARK_X = 28, UI_HL_Y = 72, UI_DIV_X = 4, UI_RULE_X = 8, UI_STRIP_X = 120 };
enum FrameStyle { FS_MAIN, FS_GOLD, FS_RED, FS_SLOT };
enum BarColor { BC_RED, BC_GOLD, BC_GREEN, BC_CYAN, BC_PURPLE, BC_GRAY, BC_ORANGE, BC_WHITE };
enum MiniIcon { MI_BOOST, MI_TIME, MI_SHIELD, MI_DJUMP, MI_DASH, MI_LASH };
// font.png: 7x10 cells (glyph 5x7 at +1,+1 with baked outline), advance 6, 60 px per colour block
enum FontSheet { FONT_CW = 7, FONT_CH = 10, FONT_ADV = 6, FONT_BLOCK = 60, FONT_FADE = 8 };
// the only three text sizes used on screen
enum TextSize { TXT_S = 2, TXT_M = 3, TXT_L = 5 };
enum UiAtlas2 { UI_CHIP_Y = 96, UI_COIN_X = 72 };

// Playable fighter sheets (tools/gen_fighters.py): FF_COLS x FF_ROWS frames per block, 4 blocks
// stacked vertically (normal, white hit flash, dash after-image, shield ring). Frames are aligned on a
// feet-centre anchor at the bottom centre of each cell; the cell size is read from the texture size.
// They are drawn at native 1x, mirrored with a negative x scale.
enum FighterFrame { FF_IDLE = 0, FF_RUN = 6, FF_JUMP = 12, FF_FALL = 13, FF_CROUCH = 14, FF_CRAWL = 15, FF_CLIMB = 17,
                    FF_ATK = 19, FF_CATK = 22, FF_AATK = 24, FF_SHOOT = 26, FF_THROW = 27, FF_HURT = 29, FF_DEAD = 30,
                    FF_DASH = 32, FF_SWING = 33, FF_COUNT = 34, FF_COLS = 12, FF_ROWS = 3 };
enum FighterBlock { FB_NORMAL, FB_FLASH, FB_GHOST, FB_RING, FB_DECOY, FB_COUNT };
// specials.png (tools/gen_fighters.py build_specials): Quinn's rings (4 radii), stun sparks, quake wave,
// teleport flash (art px, drawn x4) and Cao Cao's big crescent (native x1)
enum SpecialSheet { SP_RING_Y = 0, SP_RING_S = 112, SP_STUN_Y = 112, SP_STUN_W = 16, SP_STUN_H = 8, SP_QUAKE_Y = 120,
                    SP_QUAKE_W = 32, SP_QUAKE_H = 16, SP_FLASH_Y = 136, SP_FLASH_S = 24, SP_CRES_Y = 160, SP_CRES_W = 224,
                    SP_CRES_H = 136, UI_SPECIAL_Y = 108 };
// melee arcs (slash.png): one row per fighter (Liger claw, Brillante kick, Mepisto magic), 4 frames,
// arc pivot at (SLASH_PX, SLASH_PY) inside the frame
enum SlashSheet { SLASH_W = 112, SLASH_H = 96, SLASH_PX = 8, SLASH_PY = 48 };
// boss sheets: frames in a grid, then a white-flash copy of the grid below
enum BossSheet { BULL_COLS = 6, BULL_FRAMES = 27, BULL_SC = 2, REAP_COLS = 8, REAP_FRAMES = 39, REAP_SC = 1 };
enum BullFrame { BF_IDLE = 0, BF_INTRO = 1, BF_RUN = 5, BF_LOWER = 13, BF_CHARGE = 15, BF_STUN = 19, BF_HORN = 21,
                 BF_SWEEP = 22, BF_TURN = 23, BF_FX = 25 };
enum ReaperFrame { RPF_IDLE = 0, RPF_INTRO = 3, RPF_WALK = 9, RPF_CROUCH = 17, RPF_SLIDE = 19, RPF_MELEE = 20,
                   RPF_BOLTS = 23, RPF_SPIKES = 27, RPF_GUARD = 31, RPF_HURT = 32, RPF_DEAD = 35, RPF_GHOST = 38 };
// items.png: coin frames after the 6 power-up kinds (2 frames each)
enum CoinFrames { CF_SMALL = 12, CF_BIG = 16, CF_SPARK = 20 };
// horror.png: Skull Reaper spike eruption (3 heights, 16x24) and skull bolt (2 frames, 16x16)
enum ReaperArt { RA_SPIKE_Y = 80, RA_SKULL_X = 48, RA_SKULL_Y = 80 };
// objects.png (tools/gen_objects.py): one row per object, frames left to right, art px
enum ObjSheet { OS_JACK_Y = 0, OS_JACK_W = 16, OS_JACK_H = 24, OS_FUSE_Y = 24, OS_FUSE_W = 12, OS_FUSE_H = 20,
                OS_CRATE_Y = 44, OS_BUOY_Y = 60, OS_BUOY_W = 16, OS_BUOY_H = 20, OS_HOOK_Y = 80, OS_HOOK_W = 32,
                OS_HOOK_H = 42, OS_BEACON_Y = 122, OS_BEACON_W = 12, OS_BEACON_H = 36, OS_GEYSER_BASE_Y = 158,
                OS_GEYSER_BASE_W = 24, OS_GEYSER_BASE_H = 20, OS_GEYSER_PLUME_Y = 178, OS_GEYSER_PLUME_W = 16,
                OS_GEYSER_PLUME_H = 64, OS_SLAB_Y = 242, OS_SLAB_W = 20, OS_SLAB_H = 12, OS_WHEEL_Y = 254,
                OS_WHEEL_W = 64, OS_WHEEL_H = 64, OS_COIL_Y = 318, OS_COIL_W = 16, OS_COIL_H = 16, OS_DRUM_Y = 334,
                OS_TERMINAL_Y = 350, OS_TERMINAL_W = 12, OS_TERMINAL_H = 16, OS_GURNEY_Y = 366, OS_GURNEY_W = 24,
                OS_GURNEY_H = 20, OS_CHANDELIER_Y = 386, OS_CHANDELIER_W = 32, OS_CHANDELIER_H = 32,
                OS_LANTERN_Y = 418, OS_LANTERN_W = 10, OS_LANTERN_H = 20, OS_GANTRY_Y = 444, OS_GANTRY_W = 24, OS_GANTRY_H = 8, OS_CHAIN_Y = 438, OS_CHAIN_W = 4,
                OS_CHAIN_H = 6 };
// slash.png rows 3-4: Cao Cao's own crescent and his blue sword-wave (his Magnum shots)
enum CaoFx { CAO_WAVE_ROW = 4 };

void drawSub(RenderWindow& win, Sprite& spr, Texture& tex, int sx, int sy, int sw, int sh, float x, float y,
             float scx, float scy)
{
    if (sw <= 0 || sh <= 0) return;
    spr.setTexture(tex);
    spr.setTextureRect(IntRect(sx, sy, sw, sh));
    spr.setScale(scx, scy);
    spr.setPosition((float)floor(x), (float)floor(y));
    win.draw(spr);
}

// nearest multiple of the art pixel (x4) - keeps every world sprite on the art grid
float snapArt(float v)
{
    return (float)(floor(v / ART + 0.5f) * ART);
}

void drawArt(RenderWindow& win, Sprite& spr, Texture& tex, int sx, int sy, int sw, int sh, float x, float y,
             float scx, float scy)
{
    drawSub(win, spr, tex, sx, sy, sw, sh, snapArt(x), snapArt(y), scx, scy);
}

// ---------------------------------------------------------------- bitmap font (ASCII 32..127)
int textW(const char* s, int scale)
{
    int n = strLen(s);
    return n > 0 ? n * FONT_ADV * scale - scale : 0;
}

// colour 0..7 (FontColor) + FONT_FADE * fadeLevel (0 opaque, 1 = 60 %, 2 = 28 %)
void drawTextRaw(RenderWindow& win, Sprite& spr, Texture& font, const char* s, float x, float y, int scale, int color)
{
    float x0 = (float)floor(x), y0 = (float)floor(y);
    color = clampi(color, 0, 3 * FONT_FADE - 1);
    for (int i = 0; s[i] != '\0'; i++)
    {
        int ch = (unsigned char)s[i];
        if (ch >= 'a' && ch <= 'z') ch = ch - 'a' + 'A';
        if (ch < 32 || ch > 127) ch = '?';
        if (ch == ' ') continue;
        int g = ch - 32;
        drawSub(win, spr, font, (g % 16) * FONT_CW, color * FONT_BLOCK + (g / 16) * FONT_CH, FONT_CW, FONT_CH,
                x0 + i * FONT_ADV * scale - scale, y0 - scale, (float)scale, (float)scale);
    }
}

void drawText(RenderWindow& win, Sprite& spr, Texture& font, const char* s, float x, float y, int scale, int color)
{
    drawTextRaw(win, spr, font, s, x, y, scale, color);
}

void drawTextC(RenderWindow& win, Sprite& spr, Texture& font, const char* s, float cx, float y, int scale, int color)
{
    drawText(win, spr, font, s, (float)floor(cx - textW(s, scale) / 2.0f), y, scale, color);
}

void drawTextR(RenderWindow& win, Sprite& spr, Texture& font, const char* s, float rx, float y, int scale, int color)
{
    drawText(win, spr, font, s, rx - textW(s, scale), y, scale, color);
}

// ---------------------------------------------------------------- flat fills and UI pieces
// one interior texel of the tint sheet, scaled to a whole-pixel rectangle
void drawOverlay(RenderWindow& win, Sprite& spr, Texture& ov, int kind, int alpha, float x, float y, float w, float h)
{
    alpha = clampi(alpha, 0, 15);
    if (alpha == 0) return;
    float x0 = (float)floor(x), y0 = (float)floor(y);
    float x1 = (float)floor(x + w), y1 = (float)floor(y + h);
    if (x1 <= x0 || y1 <= y0) return;
    drawSub(win, spr, ov, alpha * 4 + 1, kind * 4 + 1, 1, 1, x0, y0, x1 - x0, y1 - y0);
}

// 9-slice frame (8 px corners in the atlas, drawn at x2 -> 16 px corners)
void drawFrame(RenderWindow& win, Sprite& spr, Texture& hud, int style, float x, float y, float w, float h)
{
    int tx = style * 24, ty = UI_FRAME_Y;
    x = (float)floor(x); y = (float)floor(y); w = (float)floor(w); h = (float)floor(h);
    if (w < 32) w = 32;
    if (h < 32) h = 32;
    drawSub(win, spr, hud, tx, ty, 8, 8, x, y, UI_SC, UI_SC);
    drawSub(win, spr, hud, tx + 16, ty, 8, 8, x + w - 16, y, UI_SC, UI_SC);
    drawSub(win, spr, hud, tx, ty + 16, 8, 8, x, y + h - 16, UI_SC, UI_SC);
    drawSub(win, spr, hud, tx + 16, ty + 16, 8, 8, x + w - 16, y + h - 16, UI_SC, UI_SC);
    if (w > 32)
    {
        drawSub(win, spr, hud, tx + 8, ty, 1, 8, x + 16, y, w - 32, UI_SC);
        drawSub(win, spr, hud, tx + 8, ty + 16, 1, 8, x + 16, y + h - 16, w - 32, UI_SC);
    }
    if (h > 32)
    {
        drawSub(win, spr, hud, tx, ty + 8, 8, 1, x, y + 16, UI_SC, h - 32);
        drawSub(win, spr, hud, tx + 16, ty + 8, 8, 1, x + w - 16, y + 16, UI_SC, h - 32);
    }
}

// the one panel component every menu / card uses: dark fill + framed border
void drawBox(RenderWindow& win, Sprite& spr, Texture tex[], int style, float x, float y, float w, float h, int fill)
{
    drawOverlay(win, spr, tex[TX_OVERLAY], OV_NAVY, fill, x + 4, y + 4, w - 8, h - 8);
    drawFrame(win, spr, tex[TX_HUD], style, x, y, w, h);
}

// horizontal rule with faded ends
void drawRule(RenderWindow& win, Sprite& spr, Texture& hud, float x, float y, float w)
{
    x = (float)floor(x);
    if (w < 40) w = 40;
    w = (float)floor(w);
    drawSub(win, spr, hud, UI_RULE_X, UI_HL_Y, 8, 1, x, y, UI_SC, UI_SC);
    drawSub(win, spr, hud, UI_RULE_X + 8, UI_HL_Y, 1, 1, x + 16, y, w - 32, UI_SC);
    drawSub(win, spr, hud, UI_RULE_X + 9, UI_HL_Y, 8, 1, x + w - 16, y, UI_SC, UI_SC);
}

// vertical divider, 48 px tall
void drawDivider(RenderWindow& win, Sprite& spr, Texture& hud, float x, float y)
{
    drawSub(win, spr, hud, UI_DIV_X, UI_HL_Y, 1, 24, x, y, UI_SC, UI_SC);
}

// selection highlight bar (36 px tall); gold = 0, cyan = 1, zebra stripe = 2
void drawHighlight(RenderWindow& win, Sprite& spr, Texture& hud, int kind, float x, float y, float w)
{
    drawSub(win, spr, hud, kind, UI_HL_Y, 1, 18, x, y, (float)floor(w), UI_SC);
}

// framed meter. w = inner width in screen px, big: 12 px fill (20 px total) / small: 8 px (16 total)
void drawMeter(RenderWindow& win, Sprite& spr, Texture& hud, float x, float y, int w, bool big, float frac, int color)
{
    x = (float)floor(x); y = (float)floor(y);
    int ah = big ? 6 : 4;
    int fx = big ? 0 : 8;
    int fy = big ? UI_BAR_Y : UI_BAR4_Y;
    drawSub(win, spr, hud, fx, UI_BAR_Y, 2, ah + 4, x, y, UI_SC, UI_SC);
    drawSub(win, spr, hud, fx + 2, UI_BAR_Y, 1, ah + 4, x + 4, y, (float)w, UI_SC);
    drawSub(win, spr, hud, fx + 3, UI_BAR_Y, 2, ah + 4, x + 4 + w, y, UI_SC, UI_SC);
    drawSub(win, spr, hud, UI_TROUGH_X, fy, 1, ah, x + 4, y + 4, (float)w, UI_SC);
    int fw = ((int)(clampf(frac, 0, 1) * w + 1.0f)) / 2 * 2;    // whole UI pixels
    if (frac > 0 && fw < 2) fw = 2;
    if (fw > w) fw = w;
    if (fw > 0) drawSub(win, spr, hud, UI_FILL_X + color, fy, 1, ah, x + 4, y + 4, (float)fw, UI_SC);
}

// a thin mark inside a meter (segment tick / threshold)
void drawMeterMark(RenderWindow& win, Sprite& spr, Texture& hud, float x, float y, int w, bool big, float frac, int color)
{
    int ah = big ? 6 : 4;
    int fy = big ? UI_BAR_Y : UI_BAR4_Y;
    float mx = (float)floor(x) + 4 + ((int)(clampf(frac, 0, 1) * w)) / 2 * 2;
    if (color < 0) drawSub(win, spr, hud, UI_TICK_X, fy, 1, ah, mx, y + 4, UI_SC, UI_SC);
    else drawSub(win, spr, hud, UI_FILL_X + color, fy, 1, ah, mx, y + 4, UI_SC, UI_SC);
}

// ---------------------------------------------------------------- player frame selection
int playerFrame(float pl[], int pli[])
{
    float t = pl[P_ANIM];
    if (pli[PI_STATE] == PS_DEAD) return pl[P_DEADT] < 0.35f ? FR_DEAD : FR_DEAD + 1;
    if (pl[P_HURT] > 0.12f) return FR_HURT;
    if (pli[PI_SPACT]) return FR_WHIP + 2;                 // Shock Lash: the whip cracked overhead
    if (pli[PI_STATE] == PS_SWING) return FR_SWING + (pl[P_SWOMG] * pl[P_FACE] > 0 ? 0 : 1);
    if (pli[PI_STATE] == PS_CLIMB) return FR_CLIMB + (((int)(pl[P_CLIMBANIM] / 22)) % 2);
    if (pl[P_DASHT] > 0) return FR_DASH;
    bool air = !pli[PI_GROUND];
    if (pl[P_ATK] > 0)
    {
        float el;
        if (pli[PI_ATKTYPE] == W_WHIP)
        {
            el = 0.30f - pl[P_ATK];
            int k = el < 0.06f ? 0 : (el < 0.20f ? 1 : 2);
            if (pli[PI_CROUCH]) return FR_CWHIP + (k == 0 ? 0 : 1);
            if (air) return FR_AWHIP + (k == 0 ? 0 : 1);
            return FR_WHIP + k;
        }
        if (pli[PI_ATKTYPE] == W_GUN)
        {
            el = 0.20f - pl[P_ATK];
            if (pli[PI_CROUCH]) return FR_CSHOOT;
            if (air) return FR_ASHOOT;
            return FR_SHOOT + (el < 0.08f ? 1 : 0);
        }
        el = 0.30f - pl[P_ATK];
        return FR_THROW + (el < 0.1f ? 0 : 1);
    }
    if (air) return pl[P_VY] < 0 ? FR_JUMP : FR_FALL;
    if (pli[PI_CROUCH]) return fabs(pl[P_VX]) > 0.3f ? FR_CRAWL + ((int)(t * 8)) % 4 : FR_CROUCH;
    if (fabs(pl[P_VX]) > 0.5f) return FR_RUN + ((int)(t * 12)) % 6;
    return FR_IDLE + ((int)(t * 1.5f)) % 2;
}

void enemyFrameInfo(int type, int& tex, int& fw, int& fh)
{
    tex = TX_CRAWLER;
    fw = 18; fh = 12;
    switch (type)
    {
    case ET_CRAWLER: tex = TX_CRAWLER; fw = 18; fh = 12; break;
    case ET_JUMPER: tex = TX_JUMPER; fw = 20; fh = 24; break;
    case ET_INSECT: tex = TX_INSECT; fw = 20; fh = 14; break;
    case ET_LEOPARD: tex = TX_LEOPARD; fw = 30; fh = 14; break;
    case ET_SHOOTER: tex = TX_SHOOTER; fw = 22; fh = 24; break;
    case ET_WARRIOR: tex = TX_WARRIOR; fw = 24; fh = 26; break;
    case ET_FISH: tex = TX_FISH; fw = 22; fh = 16; break;
    case ET_DRONE: tex = TX_DRONE; fw = 20; fh = 16; break;
    case ET_SLIME: case ET_MINI: tex = TX_SLIME; fw = 18; fh = 14; break;
    case ET_BOSS: tex = TX_BOSS; fw = 64; fh = 56; break;
    case ET_LURKER: tex = TX_LURKER; fw = 24; fh = 20; break;
    case ET_WRAITH: tex = TX_WRAITH; fw = 24; fh = 28; break;
    case ET_MIND: tex = TX_MIND; fw = 80; fh = 72; break;
    }
}

int enemyFrame(int i, float en[][EF_COUNT], int eni[][EI_COUNT])
{
    int type = eni[i][EI_TYPE], s = eni[i][EI_STATE];
    float a = en[i][E_ANIM];
    switch (type)
    {
    case ET_CRAWLER: return ((int)(a * 6)) % 2;
    case ET_JUMPER: return s == 1 ? 0 : (s == 2 ? 1 : 2);
    case ET_INSECT: return ((int)(a * 14)) % 3;
    case ET_LEOPARD:
        if (s == 2) return 4;
        if (s == 3) return 5;
        return ((int)(a * (s == 1 ? 14 : 6))) % 4;
    case ET_SHOOTER: return s;
    case ET_WARRIOR:
        if (s == 1) return 3;
        if (s == 2) return 4;
        if (en[i][E_T2] > 0) return 2;
        return s == 3 ? 2 : ((int)(a * 4)) % 2;
    case ET_FISH:
        if (en[i][E_T2] > 0) return 2;
        if (s == 1 && en[i][E_VY] > 3) return 3;
        return ((int)(a * 6)) % 2;
    case ET_DRONE: return ((int)(a * 12)) % 2;
    case ET_SLIME: return ((int)(a * 4)) % 2;
    case ET_MINI: return 2 + ((int)(a * 5)) % 2;
    case ET_BOSS:
        if (s == 2) return 2;
        if (s == 3) return 3;
        if (s == 4 || s == 6) return 4;
        if (s == 5) return 5 + ((int)(a * 10)) % 2;          // charging ram, head lowered
        return ((int)(a * (s == 5 ? 10 : 3))) % 2;
    case ET_LURKER:
        if (s == 0) return ((int)(a * 2)) % 2;
        if (s == 1) return 2;
        return 3 + ((int)(a * 10)) % 2;
    case ET_WRAITH:
        if (s == 0) return en[i][E_T1] > 0.3f ? 3 : 4;
        if (s == 4) return en[i][E_T1] > 0.25f ? 4 : 3;
        if (s == 2 || s == 3) return 2;
        return ((int)(a * 3)) % 2;
    case ET_MIND:
    {
        if (s == 10 + MA_BLINK && eni[i][EI_SUB] == 0) return 5;
        if (s == 10 + MA_SPIT || s == 10 + MA_RAIN || s == 10 + MA_TENT || s == 10 + MA_SUMMON) return 2;
        int base = eni[i][EI_PHASE] >= 1 ? 3 : 0;
        return base + ((int)(a * 2)) % 2;
    }
    }
    return 0;
}

// Hit flash: white for the first ~3 frames after a hit. damageEnemy re-arms it at most once per 0.15 s,
// so a stream of hits reads as short pulses instead of a solid white silhouette.
bool hitFlashOn(float flash, float t)
{
    (void)t;
    return flash > 0.075f;
}

bool castsShadow(int type)
{
    return type != ET_WRAITH && type != ET_FISH;
}

// soft contact shadow on the surface below an object (strong 2.5D cue).
// 14 pre-sized shadows (6..32 art px wide) live in horror.png, so the shadow
// is always drawn at the world's x4 scale instead of being stretched.
void drawShadow(RenderWindow& win, Sprite& spr, Texture& horror, char** lvl, int cols, float cx, float feet, float w,
                float camX, float camY)
{
    int c = floorDiv(cx, CELL);
    int r0 = clampi(floorDiv(feet + 2, CELL), 0, ROWS - 1);
    for (int r = r0; r < ROWS && r < r0 + 7; r++)
    {
        if (!(solidAt(lvl, cols, r, c) || oneWayAt(lvl, cols, r, c, true))) continue;
        float gy = (float)(r * CELL);
        float hgt = gy - feet;
        if (hgt < -4) return;
        float k = clampf(1.0f - hgt / 420.0f, 0.25f, 1.0f);
        int aw = (int)(w * 1.35f * k / ART + 0.5f);
        int idx = clampi((aw - 6 + 1) / 2, 0, 13);
        drawArt(win, spr, horror, 32 * (idx % 8), 64 + 8 * (idx / 8), 32, 8, cx - 64 - camX, gy - 20 - camY, ART, ART);
        return;
    }
}

int layerTex(int base, int level) { return base + clampi(level, 1, 5) - 1; }

// tileable parallax strip (576x224 art drawn at x4 -> 2304 px wide); offset snapped to the art grid
void drawParallax(RenderWindow& win, Sprite& spr, Texture& t, float offset)
{
    float w = 2304.0f;
    float o = (float)fmod(snapArt(offset), w);
    if (o < 0) o += w;
    drawSub(win, spr, t, 0, 0, 576, 224, -o, 0, ART, ART);
    drawSub(win, spr, t, 0, 0, 576, 224, -o + w, 0, ART, ART);
}

// ---------------------------------------------------------------- playable fighters
int fighterTex(int ft)
{
    if (ft == FT_LIGER) return TX_LIGER;
    if (ft == FT_BRILLANTE) return TX_BRILLANTE;
    if (ft == FT_CAOCAO) return TX_CAOCAO;
    return TX_MEPISTO;
}

// fighter animation frame for the current player state (same rules and timings as playerFrame)
int fighterFrame(float pl[], int pli[], int f)
{
    float t = pl[P_ANIM];
    if (pli[PI_STATE] == PS_DEAD) return pl[P_DEADT] < 0.35f ? FF_DEAD : FF_DEAD + 1;
    if (pl[P_HURT] > 0.12f) return FF_HURT;
    if (pli[PI_SPACT] && f == FT_LIGER) return FF_DASH;                                 // Wild Pounce
    if (pli[PI_SPACT] && f == FT_BRILLANTE) return pli[PI_GROUND] ? FF_CATK + 1 : FF_AATK + 1;   // Quake Stomp
    if (pli[PI_SPACT] && f == FT_CAOCAO) return FF_ATK;                                  // winding up the wave
    if (pli[PI_STATE] == PS_SWING) return FF_SWING;
    if (pli[PI_STATE] == PS_CLIMB) return FF_CLIMB + (((int)(pl[P_CLIMBANIM] / 22)) % 2);
    if (pl[P_DASHT] > 0) return FF_DASH;
    bool air = !pli[PI_GROUND];
    if (pl[P_ATK] > 0)
    {
        float el;
        if (pli[PI_ATKTYPE] == W_WHIP)
        {
            el = 0.30f - pl[P_ATK];
            int k = el < 0.06f ? 0 : (el < 0.20f ? 1 : 2);
            if (pli[PI_CROUCH]) return FF_CATK + (k == 0 ? 0 : 1);
            if (air) return FF_AATK + (k == 0 ? 0 : 1);
            return FF_ATK + k;
        }
        if (pli[PI_ATKTYPE] == W_GUN)
        {
            if (pli[PI_CROUCH]) return FF_CATK + 1;
            if (air) return FF_AATK + 1;
            return FF_SHOOT;
        }
        el = 0.30f - pl[P_ATK];
        return FF_THROW + (el < 0.1f ? 0 : 1);
    }
    if (air) return pl[P_VY] < 0 ? FF_JUMP : FF_FALL;
    if (pli[PI_CROUCH]) return fabs(pl[P_VX]) > 0.3f ? FF_CRAWL + ((int)(t * 6)) % 2 : FF_CROUCH;
    if (fabs(pl[P_VX]) > 0.5f) return FF_RUN + ((int)(t * 12)) % 6;
    return FF_IDLE + ((int)(t * 8)) % 6;
}

// one fighter frame with its feet-centre anchor at (footX, footY) on screen; scale is a whole number
void drawFighterFrame(RenderWindow& win, Sprite& spr, Texture& t, int frame, int block, float footX, float footY,
                      float face, int sc)
{
    Vector2u sz = t.getSize();
    int fw = (int)sz.x / FF_COLS, fh = (int)sz.y / (FB_COUNT * FF_ROWS);
    int sx = (frame % FF_COLS) * fw, sy = block * FF_ROWS * fh + (frame / FF_COLS) * fh;
    float x = snapArt(footX) - fw * sc / 2, y = snapArt(footY) - fh * sc;
    if (face >= 0) drawSub(win, spr, t, sx, sy, fw, fh, x, y, (float)sc, (float)sc);
    else drawSub(win, spr, t, sx, sy, fw, fh, x + fw * sc, y, (float)-sc, (float)sc);
}

// ---------------------------------------------------------------- bosses with imported sheets
int bossFrame(int type, int s, float a, float t3, int sub)
{
    if (type == ET_BULL)
    {
        switch (s)
        {
        case 1: return BF_INTRO + ((int)(a * 5)) % 4;
        case 2: return BF_RUN + ((int)(a * 14)) % 8;
        case 3: return BF_LOWER + ((int)(a * 6)) % 2;
        case 4: return BF_CHARGE + ((int)(a * 16)) % 4;
        case 5: return BF_STUN + ((int)(a * 3)) % 2;
        case 6: return BF_HORN;
        case 7: return BF_SWEEP;
        case 8: return BF_TURN + ((int)(a * 8)) % 2;
        case 99: return BF_STUN + 1;
        }
        return BF_IDLE;
    }
    switch (s)
    {
    case 1: return RPF_INTRO + ((int)(a * 6)) % 6;
    case 2: return RPF_WALK + ((int)(a * 10)) % 8;
    case 3: return t3 == 0 ? RPF_CROUCH + ((int)(a * 8)) % 2 : RPF_SLIDE;     // telegraph crouch, then the slide
    case 4: return RPF_MELEE + (t3 == 0 ? 0 : (t3 == 1 ? 1 : 2));              // wind-up, slash, follow-through
    case 5:
        if (sub == 0) return t3 == 0 ? RPF_BOLTS + ((int)(a * 8)) % 3 : RPF_BOLTS + 3;   // charge orb, release
        return t3 == 0 ? RPF_SPIKES + ((int)(a * 6)) % 2 : RPF_SPIKES + 2 + ((int)(a * 6)) % 2;   // raise, slam
    case 6: return RPF_GUARD;
    case 7: return RPF_HURT + ((int)(a * 8)) % 3;
    case 99: return RPF_DEAD + clampi((int)(a * 4), 0, 2);
    }
    return RPF_IDLE + ((int)(a * 4)) % 3;
}

// a boss frame anchored on its hitbox feet (bottom centre); block 1 = white flash
void drawBossFrame(RenderWindow& win, Sprite& spr, Texture& t, int type, int frame, int block, float footX, float footY,
                   int dir)
{
    int cols = type == ET_BULL ? BULL_COLS : REAP_COLS;
    int nfr = type == ET_BULL ? BULL_FRAMES : REAP_FRAMES;
    int sc = type == ET_BULL ? BULL_SC : REAP_SC;
    int rows = (nfr + cols - 1) / cols;
    Vector2u sz = t.getSize();
    int fw = (int)sz.x / cols, fh = (int)sz.y / (2 * rows);
    int sx = (frame % cols) * fw, sy = block * rows * fh + (frame / cols) * fh;
    float x = snapArt(footX) - fw * sc / 2, y = snapArt(footY) - fh * sc;
    if (dir >= 0) drawSub(win, spr, t, sx, sy, fw, fh, x, y, (float)sc, (float)sc);
    else drawSub(win, spr, t, sx, sy, fw, fh, x + fw * sc, y, (float)-sc, (float)sc);
}

// ---------------------------------------------------------------- fighter specials
const char* specialName(int f)
{
    const char* n[5] = { "SHOCK LASH", "WILD POUNCE", "QUAKE STOMP", "SHADOW STEP", "WARLORD'S WAVE" };
    return n[clampi(f, 0, 4)];
}

const char* specialDesc(int f)
{
    const char* d[5] = { "STUNS ALL NEARBY FOES", "INVULNERABLE LOW LEAP-DASH", "SHOCKWAVES LEFT AND RIGHT",
                         "TELEPORT, LEAVE A DECOY", "HOLD, RELEASE A BIG CRESCENT" };
    return d[clampi(f, 0, 4)];
}

// world-space special effects that belong to the player (decoy, pounce trail, crescent charge)
void drawPlayerSpecial(RenderWindow& win, Sprite& spr, Texture tex[], float pl[], int pli[], float gf[], int gi[],
                       float camX, float camY)
{
    int f = gi[GI_FIGHTER];
    float t = gf[G_TIME];
    if (!pli[PI_SPACT]) return;
    float fx0 = pl[P_X] + pl[P_W] / 2 - camX, fy0 = pl[P_Y] + pl[P_H] - camY;
    if (f == FT_MEPISTO)
    {
        // the shadow decoy (translucent violet copy) + a teleport flash at both ends for its first 0.3 s
        float dx = pl[P_SPX] - camX, dy = pl[P_SPY] - camY;
        drawFighterFrame(win, spr, tex[TX_MEPISTO], FF_IDLE + ((int)(t * 8)) % 6, FB_DECOY, dx, dy, pl[P_FACE], 1);
        float age = 2.5f - pl[P_SPT];
        if (age < 0.3f)
        {
            int k = clampi((int)(age / 0.1f), 0, 2);
            drawArt(win, spr, tex[TX_SPECIALS], k * SP_FLASH_S, SP_FLASH_Y, SP_FLASH_S, SP_FLASH_S, dx - 48, dy - 96, ART, ART);
            drawArt(win, spr, tex[TX_SPECIALS], k * SP_FLASH_S, SP_FLASH_Y, SP_FLASH_S, SP_FLASH_S, fx0 - 48, fy0 - 96, ART, ART);
        }
    }
    else if (f == FT_LIGER)
    {
        // claw-streak after-images behind the pounce
        for (int k = 3; k >= 1; k--)
            drawFighterFrame(win, spr, tex[TX_LIGER], FF_DASH, FB_GHOST, fx0 - pl[P_FACE] * 44 * k, fy0, pl[P_FACE], 1);
        float sx = fx0 - pl[P_FACE] * 60, sy = fy0 - 60;
        int fr = 2 + ((int)(t * 20)) % 2;
        if (pl[P_FACE] > 0) drawSub(win, spr, tex[TX_SLASH], fr * SLASH_W, 0, SLASH_W, SLASH_H, snapArt(sx) - SLASH_PX, snapArt(sy) - SLASH_PY, 1, 1);
        else drawSub(win, spr, tex[TX_SLASH], fr * SLASH_W, 0, SLASH_W, SLASH_H, snapArt(sx) + SLASH_PX, snapArt(sy) - SLASH_PY, -1, 1);
    }
    else if (f == FT_CAOCAO)
    {
        // charging the wave: his small crescent gathers at the blade, flickering once fully charged
        bool full = pl[P_SPT] >= 0.4f;
        if (!full || ((int)(t * 16)) % 2)
        {
            float hx = fx0 + pl[P_FACE] * 30, hy = fy0 - 64;
            if (pl[P_FACE] > 0) drawSub(win, spr, tex[TX_SLASH], 0, 3 * SLASH_H, SLASH_W, SLASH_H, snapArt(hx) - SLASH_PX, snapArt(hy) - SLASH_PY, 1, 1);
            else drawSub(win, spr, tex[TX_SLASH], 0, 3 * SLASH_H, SLASH_W, SLASH_H, snapArt(hx) + SLASH_PX, snapArt(hy) - SLASH_PY, -1, 1);
        }
    }
}

// ---------------------------------------------------------------- level objects (objects.png, tools/gen_objects.py)
void drawObjFrame(RenderWindow& win, Sprite& spr, Texture& t, int rowY, int w, int h, int frame, float x, float y)
{
    drawArt(win, spr, t, frame * w, rowY, w, h, x, y, ART, ART);
}

// a chain of links from (x0, y0) to (x1, y1), one link every 5 art px
void drawChain(RenderWindow& win, Sprite& spr, Texture& t, float x0, float y0, float x1, float y1)
{
    float dx = x1 - x0, dy = y1 - y0;
    float len = sqrt(dx * dx + dy * dy);
    int n = (int)(len / 20.0f);
    for (int k = 0; k <= n; k++)
    {
        float u = n > 0 ? (float)k / n : 0;
        drawArt(win, spr, t, 0, OS_CHAIN_Y, OS_CHAIN_W, OS_CHAIN_H, x0 + dx * u - 8, y0 + dy * u - 12, ART, ART);
    }
}

// sprite of w x h art px with its bottom centre on (cx, by)
void drawObjBottom(RenderWindow& win, Sprite& spr, Texture& t, int rowY, int w, int h, int frame, float cx, float by)
{
    drawObjFrame(win, spr, t, rowY, w, h, frame, cx - w * 2, by - h * ART);
}

// Every object is drawn from its AABB (OB_X/Y/W/H) or pivot (OB_PX/PY); camera already subtracted by the caller
void drawObjects(RenderWindow& win, Sprite& spr, Texture tex[], char** lvl, int cols, float ob[][OB_COUNT],
                 int obi[][OBI_COUNT], float gf[], int gi[], float camX, float camY)
{
    Texture& T = tex[TX_OBJECTS];
    float t = gf[G_TIME];
    for (int i = 0; i < gi[GI_NOB] && i < MAX_OB; i++)
    {
        if (!obi[i][OBI_ON]) continue;
        int kind = obi[i][OBI_KIND], st = obi[i][OBI_STATE];
        float x = ob[i][OB_X] - camX, y = ob[i][OB_Y] - camY, w = ob[i][OB_W], h = ob[i][OB_H];
        float px = ob[i][OB_PX] - camX, py = ob[i][OB_PY] - camY;
        if (x + w < -300 || x > SCR_W + 300) continue;
        float cx = x + w / 2, by = y + h;
        int blink = ((int)(t * 10)) % 2;
        switch (kind)
        {
        case LO_JACK:
            drawShadow(win, spr, tex[TX_HORROR], lvl, cols, ob[i][OB_X] + w / 2, ob[i][OB_Y] + h, 56, camX, camY);
            drawObjBottom(win, spr, T, OS_JACK_Y, OS_JACK_W, OS_JACK_H, st == 1 ? 1 : (st == 2 ? 2 : 0), cx, by);
            break;
        case LO_FUSE:
        {
            int f = st == 2 ? 2 : (((int)(t * 6) + i * 5) % 9 == 0 ? 1 : 0);      // idle with an odd spark
            drawObjBottom(win, spr, T, OS_FUSE_Y, OS_FUSE_W, OS_FUSE_H, f, cx, by + 8);   // the box sits 8 px up its cell
            break;
        }
        case LO_CRATE:
        case LO_SLAB:
        case LO_DRUM:
        {
            if (y > SCR_H) break;                              // fallen out of view, waiting to respawn
            int ry = kind == LO_CRATE ? OS_CRATE_Y : (kind == LO_SLAB ? OS_SLAB_Y : OS_DRUM_Y);
            int fw = kind == LO_SLAB ? OS_SLAB_W : 16, fh = kind == LO_SLAB ? OS_SLAB_H : 16;
            int dark = kind == LO_CRATE ? 3 : (kind == LO_SLAB ? 2 : 5);
            int f = 0;
            float jx = 0;
            if (kind == LO_CRATE && st >= 1) f = 1 + ((int)(t * 8)) % 2;      // objects.h jitters OB_X itself
            if (kind == LO_SLAB && st >= 1) f = 1;
            if (kind == LO_DRUM)
            {
                bool right = obi[i][OBI_DIR] >= 0;
                f = (right ? 0 : 2) + ((int)(t * 8)) % 2;
                if (st == 1 && ((int)(t * 20)) % 2) f = 4;                    // 12-frame strobe before it flips
            }
            int n = (int)(w + 0.5f) / CELL;
            if (n < 1) n = 1;
            for (int c = 0; c < n; c++)
            {
                float tx = x + c * CELL + jx - (fw * ART - CELL) / 2;
                for (int k = 3; k >= 1; k--)               // extrusion slices, like the tiles
                    drawObjFrame(win, spr, T, ry, fw, fh, dark, tx + k * ART, y - k * ART);
            }
            for (int c = 0; c < n; c++)
                drawObjFrame(win, spr, T, ry, fw, fh, f, x + c * CELL + jx - (fw * ART - CELL) / 2, y);
            break;
        }
        case LO_BUOY:
            drawObjFrame(win, spr, T, OS_BUOY_Y, OS_BUOY_W, OS_BUOY_H, st == 1 ? 1 : 0, cx - 32, y + h / 2 - 48);
            break;
        case LO_HOOK:
        {
            // pallet top (art row 37 of the hook sprite) rides on the platform AABB top
            float top = y - 37 * ART;
            drawChain(win, spr, T, px, py, cx, top + 4);
            // the steel gantry beam the chain hangs from, so the anchor is always visible
            drawObjFrame(win, spr, T, OS_GANTRY_Y, OS_GANTRY_W, OS_GANTRY_H, 0, px - OS_GANTRY_W * 2, py - OS_GANTRY_H * ART + 4);
            drawObjFrame(win, spr, T, OS_HOOK_Y, OS_HOOK_W, OS_HOOK_H, 0, cx - OS_HOOK_W * 2, top);
            drawShadow(win, spr, tex[TX_HORROR], lvl, cols, ob[i][OB_X] + w / 2, ob[i][OB_Y] + h, w, camX, camY);
            break;
        }
        case LO_BEACON:
            drawShadow(win, spr, tex[TX_HORROR], lvl, cols, ob[i][OB_X] + w / 2, ob[i][OB_Y] + h, 40, camX, camY);
            drawObjBottom(win, spr, T, OS_BEACON_Y, OS_BEACON_W, OS_BEACON_H, st == 1 ? 1 : 0, cx, by);
            break;
        case LO_GEYSER:
        {
            // the plume fills the updraft column (OB_Y .. floor); the base sits on the floor in front of it
            if (st == 1)
                drawObjFrame(win, spr, T, OS_GEYSER_PLUME_Y, OS_GEYSER_PLUME_W, OS_GEYSER_PLUME_H, ((int)(t * 10)) % 2,
                             cx - OS_GEYSER_PLUME_W * 2, y);
            else if (ob[i][OB_T] > 0.7f)
                drawObjFrame(win, spr, T, OS_GEYSER_PLUME_Y, OS_GEYSER_PLUME_W, OS_GEYSER_PLUME_H, 2,
                             cx - OS_GEYSER_PLUME_W * 2, y);
            drawObjBottom(win, spr, T, OS_GEYSER_BASE_Y, OS_GEYSER_BASE_W, OS_GEYSER_BASE_H, 0, cx, by);
            break;
        }
        case LO_WHEEL:
        {
            float a = (float)fmod(ob[i][OB_ANG], PI_F / 2);
            if (a < 0) a += PI_F / 2;
            int f = clampi((int)(a / (PI_F / 16)), 0, 7);           // 8 frames span the 90-degree symmetry (4 thorns)
            drawShadow(win, spr, tex[TX_HORROR], lvl, cols, ob[i][OB_PX], ob[i][OB_PY] + 128, 160, camX, camY);
            drawObjFrame(win, spr, T, OS_WHEEL_Y, OS_WHEEL_W, OS_WHEEL_H, f, px - 128, py - 128);
            break;
        }
        case LO_COIL:
            drawObjFrame(win, spr, T, OS_COIL_Y, OS_COIL_W, OS_COIL_H, st == 1 ? 1 + blink : (st == 2 ? 2 : 0), cx - 32,
                         y + h / 2 - 32);
            break;
        case LO_TERMINAL:
            drawShadow(win, spr, tex[TX_HORROR], lvl, cols, ob[i][OB_X] + w / 2, ob[i][OB_Y] + h, 48, camX, camY);
            drawObjBottom(win, spr, T, OS_TERMINAL_Y, OS_TERMINAL_W, OS_TERMINAL_H, st == 2 ? 1 : 0, cx, by);
            break;
        case LO_GURNEY:
            drawShadow(win, spr, tex[TX_HORROR], lvl, cols, ob[i][OB_X] + w / 2, ob[i][OB_Y] + h, 80, camX, camY);
            drawObjBottom(win, spr, T, OS_GURNEY_Y, OS_GURNEY_W, OS_GURNEY_H, st == 2 ? 2 : (st == 1 ? 1 : 0), cx, by);
            break;
        case LO_CHANDELIER:
        {
            // the brass ring (art row 20 of the sprite) is the platform the player stands on
            float top = y - 20 * ART;
            drawChain(win, spr, T, px, py, cx, top + 4);
            drawObjFrame(win, spr, T, OS_CHANDELIER_Y, OS_CHANDELIER_W, OS_CHANDELIER_H, ((int)(t * 7) + i) % 2,
                         cx - OS_CHANDELIER_W * 2, top);
            for (int sd = -1; sd <= 1; sd += 2)
            {
                float fxx = sd < 0 ? x - 20 : x + w + 20;
                drawArt(win, spr, tex[TX_PROJ], (16 + ((int)(t * 10) + i) % 2) * 16, 0, 16, 16, fxx - 24, y - 44, 3, 3);
            }
            break;
        }
        case LO_LANTERN:
            drawObjFrame(win, spr, T, OS_LANTERN_Y, OS_LANTERN_W, OS_LANTERN_H, st == 1 ? 1 + ((int)(t * 6)) % 2 : 0,
                         cx - OS_LANTERN_W * 2, y + h / 2 - OS_LANTERN_H * 2);
            break;
        }
    }
}

// ---------------------------------------------------------------- dynamic lighting (Hollow Ward)
// The screen is divided into 32x32 cells; each cell's darkness is 1 - sum of
// nearby light sources (flashlight cone, candles, lamps, fire, explosions, the
// Mind's eye, lightning).  Drawn with the pre-baked alpha overlay sheet.
void drawLighting(RenderWindow& win, Sprite& spr, Texture tex[], char** lvl, float pl[], int pli[],
                  float en[][EF_COUNT], int eni[][EI_COUNT], float pr[][RF_COUNT], int pri[][RI_COUNT],
                  float fx[][XF_COUNT], int fxi[][XI_COUNT], float ob[][OB_COUNT], int obi[][OBI_COUNT], float gf[],
                  int gi[], float camX)
{
    int cols = gi[GI_COLS];
    float t = gf[G_TIME];
    float lx[64], ly[64], lr[64], li[64];
    int n = 0;
    int c0 = gi[GI_CAM] * SCOLS;
    for (int r = 0; r < ROWS; r++)
        for (int c = c0 - 2; c < c0 + SCOLS + 2; c++)
        {
            if (c < 0 || c >= cols || n >= 40) continue;
            char ch = lvl[r][c];
            if (ch == 'i')
            {
                lx[n] = c * CELL + 32.0f; ly[n] = r * CELL + 20.0f; lr[n] = 170; li[n] = 0.75f + sin(t * 9 + c) * 0.08f; n++;
            }
            else if (ch == 'u' && lampLit(t, c))
            {
                lx[n] = c * CELL + 32.0f; ly[n] = r * CELL + 52.0f; lr[n] = 340; li[n] = 0.9f; n++;
            }
            else if (ch == 'Q' || ch == 'K')
            {
                lx[n] = c * CELL + 32.0f; ly[n] = r * CELL + 12.0f; lr[n] = 110; li[n] = 0.45f; n++;
            }
        }
    for (int i = 0; i < gi[GI_NOB] && i < MAX_OB && n < 48; i++)
    {
        if (!obi[i][OBI_ON]) continue;
        int k = obi[i][OBI_KIND];
        float ocx = ob[i][OB_X] + ob[i][OB_W] / 2, ocy = ob[i][OB_Y] + ob[i][OB_H] / 2;
        if (k == LO_LANTERN && obi[i][OBI_STATE] == 1)
        {
            lx[n] = ocx; ly[n] = ocy; lr[n] = 192 + sin(t * 5 + i) * 10; li[n] = 1.0f; n++;
        }
        else if (k == LO_LANTERN)
        {
            lx[n] = ocx; ly[n] = ocy; lr[n] = 70; li[n] = 0.35f; n++;           // an unlit lantern still glimmers
        }
        else if (k == LO_CHANDELIER)
        {
            lx[n] = ocx; ly[n] = ob[i][OB_Y] - 30; lr[n] = 230; li[n] = 0.75f + sin(t * 9 + i) * 0.06f; n++;
        }
    }
    for (int i = 0; i < MAX_PR && n < 56; i++)
    {
        if (!pri[i][RI_ON]) continue;
        int ty = pri[i][RI_TYPE];
        if (ty == PT_NADE || ty == PT_TENTACLE || ty == PT_WAVE) continue;
        lx[n] = pr[i][R_X] + pr[i][R_W] / 2; ly[n] = pr[i][R_Y] + pr[i][R_H] / 2;
        lr[n] = ty == PT_BULLET ? 90.0f : 140.0f; li[n] = 0.8f; n++;
    }
    for (int i = 0; i < MAX_FX && n < 62; i++)
    {
        if (!fxi[i][XI_ON]) continue;
        int k = fxi[i][XI_KIND];
        float u = fx[i][X_T] / fx[i][X_LIFE];
        if (k == FX_EXPLO) { lx[n] = fx[i][X_X]; ly[n] = fx[i][X_Y]; lr[n] = 330 * (1 - u * 0.5f); li[n] = 1.2f * (1 - u); n++; }
        if (k == FX_MUZZLE) { lx[n] = fx[i][X_X]; ly[n] = fx[i][X_Y]; lr[n] = 220; li[n] = 1.0f; n++; }
        if (k == FX_MARK) { lx[n] = fx[i][X_X]; ly[n] = fx[i][X_Y]; lr[n] = 120; li[n] = 0.6f; n++; }
    }
    for (int i = 0; i < MAX_EN && n < 64; i++)
        if (eni[i][EI_ON] && eni[i][EI_TYPE] == ET_MIND && eni[i][EI_STATE] != 0)
        {
            lx[n] = en[i][E_X] + en[i][E_W] / 2; ly[n] = en[i][E_Y] + 150; lr[n] = 260; li[n] = 0.55f; n++;
        }
    float amb = (gi[GI_ARENA] ? 0.24f : 0.17f) + clampf(gf[G_LIGHTNING], 0, 1) * 0.85f;
    float pcx = pl[P_X] + pl[P_W] / 2, pcy = pl[P_Y] + 30;
    float face = pl[P_FACE];
    bool alive = pli[PI_STATE] != PS_DEAD;
    float whip = (pli[PI_ATKTYPE] == W_WHIP && pl[P_ATK] > 0) ? 0.5f : 0.0f;
    for (int by = HUD_H; by < SCR_H; by += 32)
        for (int bx = 0; bx < SCR_W; bx += 32)
        {
            float wx = bx + 16 + camX, wy = by + 16.0f;
            float L = amb;
            // the detective's flashlight: soft halo + forward cone
            float dx = wx - pcx, dy = wy - pcy;
            float d2 = dx * dx + dy * dy;
            if (alive)
            {
                if (d2 < 280.0f * 280) { float f = 1 - sqrt(d2) / 280; L += 0.95f * f * f + whip * f; }
                float fwd = dx * face;
                if (fwd > 0 && fwd < 640)
                {
                    float spread = fwd * 0.45f + 40;
                    float side = fabs(dy) / spread;
                    if (side < 1) L += (1 - fwd / 640) * (1 - side) * 1.05f;
                }
            }
            for (int k = 0; k < n; k++)
            {
                float ex = wx - lx[k], ey = wy - ly[k];
                float dd = ex * ex + ey * ey;
                if (dd < lr[k] * lr[k]) { float f = 1 - sqrt(dd) / lr[k]; L += li[k] * f * f; }
            }
            // never fully black: platforms and enemies keep a readable silhouette
            int a = (int)((1.0f - clampf(L, 0, 1)) * 15.0f + 0.5f);
            if (a > 13) a = 13;
            if (a > 0) drawOverlay(win, spr, tex[TX_OVERLAY], OV_BLACK, a, (float)bx, (float)by, 32, 32);
        }
}

// ---------------------------------------------------------------- floating pop-up text
// Pop-ups never overlap: identical messages are shown once (the newest), and
// the rest are stacked upward from the newest.  They fade out over the last 40 %.
void drawPopups(RenderWindow& win, Sprite& spr, Texture tex[], float fx[][XF_COUNT], int fxi[][XI_COUNT], float camX,
                float camY)
{
    Texture& font = tex[TX_FONT];
    Texture& ovl = tex[TX_OVERLAY];
    Texture& hudt = tex[TX_HUD];
    int idx[MAX_FX];
    int n = 0;
    for (int i = 0; i < MAX_FX; i++)
    {
        if (!fxi[i][XI_ON]) continue;
        int k = fxi[i][XI_KIND];
        if (k != FX_NUM && k != FX_MSG) continue;
        if (k == FX_MSG)
        {
            bool newer = false;                      // drop older copies of the same message
            for (int j = 0; j < MAX_FX && !newer; j++)
                if (j != i && fxi[j][XI_ON] && fxi[j][XI_KIND] == FX_MSG && fxi[j][XI_VAL] == fxi[i][XI_VAL] &&
                    (fx[j][X_T] < fx[i][X_T] || (fx[j][X_T] == fx[i][X_T] && j > i)))
                    newer = true;
            if (newer) continue;
        }
        // insertion sort, youngest first
        int p = n;
        while (p > 0 && fx[idx[p - 1]][X_T] > fx[i][X_T]) { idx[p] = idx[p - 1]; p--; }
        idx[p] = i;
        n++;
    }
    float bx0[MAX_FX], by0[MAX_FX], bx1[MAX_FX], by1[MAX_FX];
    for (int q = 0; q < n; q++)
    {
        int i = idx[q];
        char b[24];
        const char* s = b;
        int col;
        if (fxi[i][XI_KIND] == FX_NUM)
        {
            col = fxi[i][XI_COLOR];
            b[0] = '\0';
            if (col == FC_GREEN) strAppend(b, "+");          // coins
            appendInt(b, fxi[i][XI_VAL], 1);
        }
        else { s = msgText(fxi[i][XI_VAL]); col = fxi[i][XI_COLOR]; }
        bool banner = fxi[i][XI_KIND] == FX_MSG && fx[i][X_LIFE] >= 1.5f;     // goal / objective banners
        bool quiet = fxi[i][XI_KIND] == FX_MSG && fxi[i][XI_VAL] == MSG_AREACLEAR;   // small, quiet ribbon
        int sc = banner ? TXT_M : TXT_S;
        int bh = banner ? 40 : 18;
        int w = textW(s, sc);
        float x = (float)floor(fx[i][X_X] - camX - w / 2.0f);
        float y = (float)floor(fx[i][X_Y] - camY);
        if (x + w < 0 || x > SCR_W) continue;        // belongs to another screen: never pin it to the edge
        x = clampf(x, 8, (float)(SCR_W - 8 - w));
        if (y < HUD_H + 12) y = HUD_H + 12;
        if (banner && y < HUD_H + 24) y = HUD_H + 24;
        bool moved = true;
        for (int guard = 0; moved && guard < 24; guard++)
        {
            moved = false;
            for (int o = 0; o < q; o++)
                if (x - 24 < bx1[o] && x + w + 24 > bx0[o] && y < by1[o] && y + bh > by0[o])
                {
                    y = by0[o] - bh - 2;
                    moved = true;
                }
        }
        if (y < HUD_H + 12) continue;                 // no room left below the HUD: drop the oldest
        bx0[q] = x - (banner ? 28 : (quiet ? 18 : 4)); bx1[q] = x + w + (banner ? 28 : (quiet ? 18 : 4));
        by0[q] = y - (banner ? 10 : (quiet ? 6 : 0));
        by1[q] = y + bh - (banner ? 10 : 0) + (quiet ? 6 : 0);
        float u = fx[i][X_T] / fx[i][X_LIFE];
        int fade = u < 0.6f ? 0 : (u < 0.8f ? 1 : 2);
        if (banner)
        {
            // dark ribbon behind the banner so it reads over any background; it fades with the text
            float rx0 = x - 28, rw = w + 56;
            drawOverlay(win, spr, ovl, OV_NAVY, fade == 0 ? 12 : (fade == 1 ? 8 : 4), rx0, y - 10, rw, 40);
            if (fade == 0)
            {
                drawRule(win, spr, hudt, rx0, y - 10, rw);
                drawRule(win, spr, hudt, rx0, y + 28, rw);
            }
        }
        if (quiet)
        {
            float rx0 = x - 18, rw = w + 36;
            drawOverlay(win, spr, ovl, OV_NAVY, fade == 0 ? 10 : (fade == 1 ? 6 : 3), rx0, y - 6, rw, 30);
            if (fade == 0)
            {
                drawRule(win, spr, hudt, rx0, y - 6, rw);
                drawRule(win, spr, hudt, rx0, y + 22, rw);
            }
        }
        drawText(win, spr, font, s, x, y, sc, col + FONT_FADE * fade);
    }
}

// ---------------------------------------------------------------- world
void drawWorld(RenderWindow& win, Sprite& spr, Texture tex[], char** lvl, float** tileT, float pl[], int pli[],
               float en[][EF_COUNT], int eni[][EI_COUNT], float pr[][RF_COUNT], int pri[][RI_COUNT],
               float fx[][XF_COUNT], int fxi[][XI_COUNT], float it[][IF_COUNT], int iti[][II_COUNT],
               float rp[][OF_COUNT], float lf[][LF_COUNT], int lfi[][LI_COUNT], float ob[][OB_COUNT],
               int obi[][OBI_COUNT], float gf[], int gi[])
{
    int cols = gi[GI_COLS];
    int level = gi[GI_LEVEL];
    float t = gf[G_TIME];
    float ox = 0, oy = 0;
    if (gf[G_SHAKE] > 0)
    {
        float m = gf[G_SHAKE] * 22;
        ox = snapArt(randf(-m, m));          // shake in whole art pixels only
        oy = snapArt(randf(-m, m));
    }
    float camX = (float)(gi[GI_CAM] * SCR_W) - ox;
    float camY = -oy;
    float pcx = pl[P_X] + pl[P_W] / 2;
    float rel = pcx - (gi[GI_CAM] * SCR_W + SCR_W / 2.0f);   // player offset inside the screen

    // ---------------- 2.5D parallax: far (static) -> mid -> near
    drawSub(win, spr, tex[layerTex(TX_FAR1, level)], 0, 0, 288, 224, 0, 0, ART, ART);
    drawParallax(win, spr, tex[layerTex(TX_MID1, level)], gi[GI_CAM] * SCR_W * 0.30f + rel * 0.035f + t * (level == 2 ? 3.0f : 0.0f));
    drawParallax(win, spr, tex[layerTex(TX_NEAR1, level)], gi[GI_CAM] * SCR_W * 0.62f + rel * 0.09f);

    int c0 = gi[GI_CAM] * SCOLS;
    int c1 = c0 + SCOLS;
    if (c1 > cols) c1 = cols;
    // ---------------- extruded block depth (back faces of solid tiles), 3 slices of 1 art px
    for (int r = 0; r < ROWS; r++)
        for (int c = c0 - 1; c <= c1; c++)
        {
            if (c < 0 || c >= cols) continue;
            char ch = lvl[r][c];
            bool depth = (isSolidCh(ch) && ch != 'V' && ch != 'Y' && ch != 'L') || isOneWayCh(ch) || ch == 'H';
            if (!depth) continue;
            int id = tileFor(lvl, cols, r, c, level, t, tileT, 0, gi[GI_GATEOPEN]);
            if (id < 0) continue;
            float jx = (ch == '~' && tileT[r][c] > 0) ? randf(-3, 3) : 0;
            for (int k = 3; k >= 1; k--)
                drawArt(win, spr, tex[TX_TILESDARK], (id % 16) * 16, (id / 16) * 16, 16, 16,
                        c * CELL - camX + jx + k * ART, r * CELL - camY - k * ART, ART, ART);
        }
    // ---------------- tiles (front faces)
    for (int r = 0; r < ROWS; r++)
        for (int c = c0 - 1; c <= c1; c++)
        {
            if (c < 0 || c >= cols) continue;
            int id = tileFor(lvl, cols, r, c, level, t, tileT, 0, gi[GI_GATEOPEN]);
            if (id < 0) continue;
            float jx = 0;
            if (lvl[r][c] == '~' && tileT[r][c] > 0) jx = randf(-3, 3);
            drawArt(win, spr, tex[TX_TILES], (id % 16) * 16, (id / 16) * 16, 16, 16, c * CELL - camX + jx, r * CELL - camY, ART, ART);
            if (lvl[r][c] == 'X' && r > 0)
            {
                int top = gi[GI_GATEOPEN] ? T_GATE_T_OPEN : T_GATE_T_LOCK;
                drawArt(win, spr, tex[TX_TILES], (top % 16) * 16, (top / 16) * 16, 16, 16, c * CELL - camX,
                        (r - 1) * CELL - camY, ART, ART);
            }
        }
    // ---------------- laser beams
    for (int c = c0; c < c1; c++)
        for (int r = 0; r < ROWS; r++)
        {
            if (lvl[r][c] != 'L') continue;
            int ls = laserState(t, c);
            if (ls == 0 || (ls == 1 && ((int)(t * 20)) % 2)) continue;
            for (int rb = r + 1; rb < ROWS && !beamBlocker(lvl[rb][c]); rb++)
            {
                int id = T_LASER0 + ((int)(t * 12)) % 2;
                if (ls == 1)
                    drawArt(win, spr, tex[TX_TILES], (id % 16) * 16 + 6, (id / 16) * 16, 4, 16, c * CELL - camX + 24,
                            rb * CELL - camY, ART, ART);
                else
                    drawArt(win, spr, tex[TX_TILES], (id % 16) * 16, (id / 16) * 16, 16, 16, c * CELL - camX,
                            rb * CELL - camY, ART, ART);
            }
        }
    // ---------------- ropes (vines)
    for (int k = 0; k < gi[GI_NROPE]; k++)
    {
        float ax = rp[k][O_AX], ay = rp[k][O_AY], len = rp[k][O_LEN], ang = rp[k][O_ANG];
        if (ax < camX - 300 || ax > camX + SCR_W + 300) continue;
        for (float d = 0; d <= len; d += 10)
        {
            float px = ax + sin(ang) * d, py = ay + cos(ang) * d;
            drawArt(win, spr, tex[TX_TILES], (T_ROPE % 16) * 16 + 6, (T_ROPE / 16) * 16 + ((int)(d / 10) % 3) * 5,
                    4, 4, px - camX - 8, py - camY - 8, ART, ART);
        }
    }
    // ---------------- lifts
    for (int k = 0; k < gi[GI_NLIFT]; k++)
    {
        if (!lfi[k][LI_ON] || lfi[k][LI_AXIS] == 2) continue;     // axis 2: hook / chandelier (drawObjects)
        for (int s = 0; s < 2; s++)
        {
            drawArt(win, spr, tex[TX_TILESDARK], (T_LIFT % 16) * 16, (T_LIFT / 16) * 16, 16, 9,
                    lf[k][L_X] + s * CELL - camX + 2 * ART, lf[k][L_Y] - camY - 2 * ART, ART, ART);
            drawArt(win, spr, tex[TX_TILESDARK], (T_LIFT % 16) * 16, (T_LIFT / 16) * 16, 16, 9,
                    lf[k][L_X] + s * CELL - camX + ART, lf[k][L_Y] - camY - ART, ART, ART);
            drawArt(win, spr, tex[TX_TILES], (T_LIFT % 16) * 16, (T_LIFT / 16) * 16, 16, 9, lf[k][L_X] + s * CELL - camX,
                    lf[k][L_Y] - camY, ART, ART);
        }
    }
    // ---------------- contact shadows (2.5D)
    if (pli[PI_STATE] != PS_DEAD && pli[PI_STATE] != PS_CLIMB)
        drawShadow(win, spr, tex[TX_HORROR], lvl, cols, pcx, pl[P_Y] + pl[P_H], 44, camX, camY);
    for (int i = 0; i < MAX_EN; i++)
        if (eni[i][EI_ON] && castsShadow(eni[i][EI_TYPE]) && !(eni[i][EI_TYPE] == ET_LURKER && eni[i][EI_STATE] == 0))
        {
            float ew = en[i][E_W], ecx = en[i][E_X] + ew / 2, efy = en[i][E_Y] + en[i][E_H];
            if (ew > 120)          // wide bodies (the bull) get a row of contact shadows
                for (int k = -1; k <= 1; k++)
                    drawShadow(win, spr, tex[TX_HORROR], lvl, cols, ecx + k * ew / 3, efy, ew / 2.5f, camX, camY);
            else drawShadow(win, spr, tex[TX_HORROR], lvl, cols, ecx, efy, ew, camX, camY);
        }
    for (int i = 0; i < MAX_IT; i++)
        if (iti[i][II_ON]) drawShadow(win, spr, tex[TX_HORROR], lvl, cols, it[i][I_X] + 32, it[i][I_Y] + 60, 40, camX, camY);
    // ---------------- level objects (behind items, enemies and the player)
    drawObjects(win, spr, tex, lvl, cols, ob, obi, gf, gi, camX, camY);
    // ---------------- items
    for (int i = 0; i < MAX_IT; i++)
    {
        if (!iti[i][II_ON]) continue;
        if (it[i][I_LIFE] > 0 && it[i][I_LIFE] < 2.0f && ((int)(it[i][I_LIFE] * 10)) % 2) continue;
        if (iti[i][II_KIND] == IK_COIN)
        {
            // a spinning coin: big "$" coin for placed coins worth 3+, small for drops; bob + glint
            // dropped coins spin; the big placed coin mostly shows its "$" face and flips now and then
            int spinBig[8] = { 0, 0, 0, 0, 0, 1, 2, 3 };
            int ph8 = ((int)(it[i][I_T] * 9 + i)) % 8;
            int cf = iti[i][II_VAL] >= 3 ? CF_BIG + spinBig[ph8] : CF_SMALL + ph8 % 4;
            float cb = sin(it[i][I_T] * 4 + i) * 6;
            drawArt(win, spr, tex[TX_ITEMS], cf * 16, 0, 16, 16, it[i][I_X] - camX, it[i][I_Y] + cb - camY, ART, ART);
            float ph = (float)fmod(it[i][I_T] + i * 0.37f, 1.4f);
            if (ph < 0.18f)
                drawArt(win, spr, tex[TX_ITEMS], (CF_SPARK + (ph < 0.09f ? 1 : 0)) * 16, 0, 16, 16,
                        it[i][I_X] + 20 - camX, it[i][I_Y] + cb - 22 - camY, ART, ART);
            continue;
        }
        float bob = it[i][I_LIFE] < 0 ? sin(it[i][I_T] * 3) * 5 : 0;
        int fr = ((int)(it[i][I_T] * 4)) % 2;
        drawArt(win, spr, tex[TX_ITEMS], (iti[i][II_KIND] * 2 + fr) * 16, 0, 16, 16, it[i][I_X] - camX,
                it[i][I_Y] + bob - camY, ART, ART);
    }
    // ---------------- enemies
    for (int i = 0; i < MAX_EN; i++)
    {
        if (!eni[i][EI_ON]) continue;
        int type = eni[i][EI_TYPE];
        int tx, fw, fh;
        enemyFrameInfo(type, tx, fw, fh);
        float x = en[i][E_X], y = en[i][E_Y], w = en[i][E_W], h = en[i][E_H];
        if (x + w < camX - 200 || x > camX + SCR_W + 200) continue;
        if (type == ET_BULL || type == ET_REAPER)
        {
            int s = eni[i][EI_STATE];
            int blk = hitFlashOn(en[i][E_FLASH], t) ? 1 : 0;
            if (s == 99 && ((int)(t * 16)) % 4 == 0) blk = 1;
            if (type == ET_BULL && s == 5 && ((int)(t * 60)) % 20 < 2) blk = 1;
            int bt = type == ET_BULL ? TX_BULL : TX_REAPER;
            int dir = eni[i][EI_DIR] >= 0 ? 1 : -1;
            float fxp = x + w / 2 - camX, fyp = y + h - camY;
            if (type == ET_REAPER && s == 3 && en[i][E_T3] == 1)             // after-images behind the slide
                for (int k = 2; k >= 1; k--)
                    drawBossFrame(win, spr, tex[bt], type, RPF_GHOST, 0, fxp - dir * 52 * k, fyp, dir);
            drawBossFrame(win, spr, tex[bt], type, bossFrame(type, s, en[i][E_ANIM], en[i][E_T3], eni[i][EI_SUB]), blk,
                          fxp, fyp, dir);
            if (type == ET_BULL && (s == 6 || s == 7))          // horn slash streaks
                drawBossFrame(win, spr, tex[bt], type, BF_FX + (s == 7 ? 1 : 0), 0, fxp + dir * (w / 2 + 70),
                              fyp - (s == 6 ? 120 : 40), dir);
            continue;
        }
        int fr = enemyFrame(i, en, eni);
        int row = eni[i][EI_DIR] > 0 ? 0 : 1;
        // hit flash: solid white only for the first ~3 frames of a hit
        if (hitFlashOn(en[i][E_FLASH], t)) row += 2;
        // stunned boss: a brief white pulse 3x per second instead of a long white silhouette
        if (type == ET_BOSS && eni[i][EI_STATE] == 6 && ((int)(t * 60)) % 20 < 2) row = (row % 2) + 2;
        if ((type == ET_BOSS || type == ET_MIND) && eni[i][EI_STATE] == 99 && ((int)(t * 16)) % 4 == 0) row = (row % 2) + 2;
        float dx = x + w / 2 - fw * 2;
        float dy = y + h - fh * 4;
        if (type == ET_INSECT || type == ET_DRONE || type == ET_FISH || type == ET_WRAITH || type == ET_MIND)
            dy = y + h / 2 - fh * 2;
        if (type == ET_LURKER && eni[i][EI_STATE] == 0) dy = y;           // hangs from the ceiling
        // ENTERING (area encounters): never a full-opacity pop-in. Flyers fade in from the edge with a motion
        // trail (translucent ghost rows 4/5), shooters dropping onto a station and fish leaping from water leave
        // a short trail, walkers simply walk in from the edge.
        float ent = en[i][E_ENTER];
        if (ent > 0 && type != ET_BOSS && type != ET_MIND)
        {
            bool flyer = type == ET_INSECT || type == ET_DRONE || type == ET_WRAITH;
            bool trail = flyer || type == ET_SHOOTER || type == ET_FISH || !eni[i][EI_GROUND];
            float vx = en[i][E_VX], vy = en[i][E_VY];
            float sp = sqrt(vx * vx + vy * vy);
            if (trail && sp > 0.5f)
            {
                float ux = vx / sp, uy = vy / sp;
                int grow = 4 + (eni[i][EI_DIR] > 0 ? 0 : 1);
                for (int k = 2; k >= 1; k--)
                    drawArt(win, spr, tex[tx], fr * fw, grow * fh, fw, fh, dx - ux * 28 * k - camX, dy - uy * 28 * k - camY,
                            ART, ART);
            }
            if (flyer && ent > 0.3f) row = 4 + (eni[i][EI_DIR] > 0 ? 0 : 1);      // still fading in
        }
        drawArt(win, spr, tex[tx], fr * fw, row * fh, fw, fh, dx - camX, dy - camY, ART, ART);
        if (type == ET_MIND && eni[i][EI_STATE] == 10 + MA_MIRROR)
        {
            int id = T_BARRIER0 + ((int)(t * 8)) % 2;
            for (int k = 0; k < 4; k++)
                drawArt(win, spr, tex[TX_TILES], (id % 16) * 16, (id / 16) * 16, 16, 16,
                        x - 20 + (k % 2) * (w + 40 - 128) - camX, y - 10 + (k / 2) * (h + 20 - 128) - camY, 8, 8);
        }
    }
    // ---------------- stunned enemies: three sparks orbiting above the head
    for (int i = 0; i < MAX_EN; i++)
        if (eni[i][EI_ON] && en[i][E_STUN] > 0)
            drawArt(win, spr, tex[TX_SPECIALS], (((int)(t * 12)) % 4) * SP_STUN_W, SP_STUN_Y, SP_STUN_W, SP_STUN_H,
                    en[i][E_X] + en[i][E_W] / 2 - camX - 32, en[i][E_Y] - camY - 40, ART, ART);
    // ---------------- the player's special (decoy, pounce trail, crescent charge) behind the player
    drawPlayerSpecial(win, spr, tex, pl, pli, gf, gi, camX, camY);
    // ---------------- player
    bool alive = pli[PI_STATE] != PS_DEAD;
    bool hitFlash = alive && pl[P_HURT] > 0.25f;               // 3 white frames when hit ...
    bool blink = alive && !hitFlash && pl[P_INVUL] > 0 && ((int)(pl[P_INVUL] * 20)) % 2;   // ... then blink
    int ftr = gi[GI_FIGHTER];
    if (ftr != FT_QUINN && !blink && !(pli[PI_STATE] == PS_DEAD && pl[P_Y] > ROWS * CELL))
    {
        Texture& ft = tex[fighterTex(ftr)];
        int fr = fighterFrame(pl, pli, ftr);
        float fx0 = pcx - camX, fy0 = pl[P_Y] + pl[P_H] - camY;
        if (pl[P_SHIELD] > 0 && alive && (pl[P_SHIELD] > 1.0f || ((int)(t * 10)) % 2))
            drawFighterFrame(win, spr, ft, fr, FB_RING, fx0, fy0, pl[P_FACE], 1);
        drawFighterFrame(win, spr, ft, fr, hitFlash ? FB_FLASH : FB_NORMAL, fx0, fy0, pl[P_FACE], 1);
        if (pli[PI_ATKTYPE] == W_WHIP && pl[P_ATK] > 0 && alive)
        {
            // the fighter's own melee arc (claw / kick / magic) on the whip's timing and reach
            float el = 0.30f - pl[P_ATK];
            int wf = el < 0.06f ? 0 : el < 0.13f ? 1 : el < 0.21f ? 2 : 3;
            float ox = pcx + pl[P_FACE] * 10 - camX, oy = handY(pl, pli) - camY;
            int sy = (ftr - 1) * SLASH_H;
            if (pl[P_FACE] > 0)
                drawSub(win, spr, tex[TX_SLASH], wf * SLASH_W, sy, SLASH_W, SLASH_H, snapArt(ox) - SLASH_PX,
                        snapArt(oy) - SLASH_PY, 1, 1);
            else
                drawSub(win, spr, tex[TX_SLASH], wf * SLASH_W, sy, SLASH_W, SLASH_H, snapArt(ox) + SLASH_PX,
                        snapArt(oy) - SLASH_PY, -1, 1);
        }
    }
    if (ftr == FT_QUINN && !blink && !(pli[PI_STATE] == PS_DEAD && pl[P_Y] > ROWS * CELL))
    {
        int fr = playerFrame(pl, pli);
        int row = pl[P_FACE] > 0 ? 0 : 1;
        float dx = pl[P_X] + pl[P_W] / 2 - 48, dy = pl[P_Y] + pl[P_H] - 96;
        // health shield: gold aura ring behind the hero (blinks during its last second)
        if (pl[P_SHIELD] > 0 && alive && (pl[P_SHIELD] > 1.0f || ((int)(t * 10)) % 2))
            drawArt(win, spr, tex[TX_PLAYER], fr * 24, (row + 6) * 24, 24, 24, dx - camX, dy - camY, ART, ART);
        if (hitFlash) row += 2;
        drawArt(win, spr, tex[TX_PLAYER], fr * 24, row * 24, 24, 24, dx - camX, dy - camY, ART, ART);
        if (pli[PI_ATKTYPE] == W_WHIP && pl[P_ATK] > 0 && alive)
        {
            float el = 0.30f - pl[P_ATK];
            int wf = el < 0.06f ? 0 : el < 0.13f ? 1 : el < 0.21f ? 2 : 3;
            float hy = handY(pl, pli);
            float wx = pl[P_FACE] > 0 ? pl[P_X] + pl[P_W] - 6 : pl[P_X] + 6 - 176;
            drawArt(win, spr, tex[TX_WHIP], wf * 44, pl[P_FACE] > 0 ? 0 : 8, 44, 8, wx - camX, hy - 16 - camY, ART, ART);
        }
    }
    if (!blink && !(pli[PI_STATE] == PS_DEAD && pl[P_Y] > ROWS * CELL))
    {
        if (pl[P_CHARGE] > 0.25f && alive)
        {
            int k = pli[PI_CHARGED] ? 13 + ((int)(t * 20)) % 2 : 13;
            float sc = pli[PI_CHARGED] ? 3.0f : 2.0f;
            float hx = pl[P_X] + pl[P_W] / 2 + pl[P_FACE] * 26;
            drawArt(win, spr, tex[TX_PROJ], k * 16, 0, 16, 16, hx - 8 * sc - camX, handY(pl, pli) - 8 * sc - camY, sc, sc);
        }
    }
    // ---------------- projectiles
    for (int i = 0; i < MAX_PR; i++)
    {
        if (!pri[i][RI_ON]) continue;
        int type = pri[i][RI_TYPE];
        int a2 = ((int)(pr[i][R_ANIM] * 10)) % 2;
        if (a2 < 0) a2 = -a2;
        float cx = pr[i][R_X] + pr[i][R_W] / 2, cy = pr[i][R_Y] + pr[i][R_H] / 2;
        if (type == PT_SPIKE)
        {
            float an = pr[i][R_ANIM];
            if (an < 0)
            {
                // warning: blade tips flicker out of the ground where the line will erupt
                if (((int)(t * 12)) % 2)
                    drawArt(win, spr, tex[TX_HORROR], 0, RA_SPIKE_Y + 16, 16, 8, cx - 32 - camX,
                            pr[i][R_Y] + pr[i][R_H] - 32 - camY, ART, ART);
                continue;
            }
            int f = an < 0.05f ? 0 : (an < 0.10f ? 1 : 2);
            if (an > 0.6f) f = an < 0.68f ? 1 : 0;        // retract
            drawArt(win, spr, tex[TX_HORROR], f * 16, RA_SPIKE_Y, 16, 24, cx - 32 - camX, pr[i][R_Y] + pr[i][R_H] - 96 - camY,
                    ART, ART);
            continue;
        }
        if (type == PT_CRESCENT)
        {
            int cf = ((int)(pr[i][R_ANIM] * 10)) % 2;
            if (cf < 0) cf = -cf;
            if (pr[i][R_VX] >= 0)
                drawSub(win, spr, tex[TX_SPECIALS], cf * SP_CRES_W, SP_CRES_Y, SP_CRES_W, SP_CRES_H,
                        snapArt(cx - camX) - SP_CRES_W / 2, snapArt(cy - camY) - SP_CRES_H / 2, 1, 1);
            else
                drawSub(win, spr, tex[TX_SPECIALS], cf * SP_CRES_W, SP_CRES_Y, SP_CRES_W, SP_CRES_H,
                        snapArt(cx - camX) + SP_CRES_W / 2, snapArt(cy - camY) - SP_CRES_H / 2, -1, 1);
            continue;
        }
        if (type == PT_BULLET && !pri[i][RI_ENEMY] && gi[GI_FIGHTER] == FT_CAOCAO)
        {
            int wf = ((int)(pr[i][R_ANIM] * 12)) % 2;
            if (wf < 0) wf = -wf;
            float sy0 = (float)(CAO_WAVE_ROW * SLASH_H);
            if (pr[i][R_VX] < 0)            // the source wave already travels left
                drawSub(win, spr, tex[TX_SLASH], wf * SLASH_W, (int)sy0, SLASH_W, SLASH_H, snapArt(cx - camX) - SLASH_W / 2,
                        snapArt(cy - camY) - SLASH_H / 2, 1, 1);
            else
                drawSub(win, spr, tex[TX_SLASH], wf * SLASH_W, (int)sy0, SLASH_W, SLASH_H, snapArt(cx - camX) + SLASH_W / 2,
                        snapArt(cy - camY) - SLASH_H / 2, -1, 1);
            continue;
        }
        if (type == PT_SKULL)
        {
            float sk = 3;
            int sf = RA_SKULL_X + a2 * 16;
            if (pr[i][R_VX] >= 0)
                drawArt(win, spr, tex[TX_HORROR], sf, RA_SKULL_Y, 16, 16, cx - 8 * sk - camX, cy - 8 * sk - camY, sk, sk);
            else
                drawArt(win, spr, tex[TX_HORROR], sf, RA_SKULL_Y, 16, 16, cx + 8 * sk - camX, cy - 8 * sk - camY, -sk, sk);
            continue;
        }
        if (type == PT_TENTACLE)
        {
            float an = pr[i][R_ANIM];
            if (an < 0) continue;                         // still a warning sigil
            int f = an < 0.06f ? 0 : (an < 0.12f ? 1 : 2);
            if (an > 0.6f) f = an < 0.68f ? 1 : 0;        // retract
            drawArt(win, spr, tex[TX_HORROR], f * 16, 0, 16, 56, cx - 32 - camX, pr[i][R_Y] + pr[i][R_H] - 224 - camY, ART, ART);
            continue;
        }
        int k = 0;
        switch (type)
        {
        case PT_BULLET: k = 0; break;
        case PT_NADE: k = 1 + a2; break;
        case PT_BOLT: k = 3 + a2; break;
        case PT_FIRE: k = 5 + a2; break;
        case PT_ORB: k = 7 + a2; break;
        case PT_DSHOT: k = 9 + a2; break;
        case PT_WAVE: k = 11 + a2; break;
        case PT_LASH: k = 13 + a2; break;
        case PT_MISSILE: k = 15; break;
        case PT_SOUL: k = 16 + a2; break;
        }
        int row = pr[i][R_VX] >= 0 ? 0 : 1;
        float sc = 4;
        if (type == PT_NADE || type == PT_DSHOT) sc = 3;
        if (type == PT_WAVE) { sc = 4; cy = pr[i][R_Y] + pr[i][R_H] - 32; }
        drawArt(win, spr, tex[TX_PROJ], k * 16, row * 16, 16, 16, cx - 8 * sc - camX, cy - 8 * sc - camY, sc, sc);
    }
    // ---------------- front tiles (water, gel, foliage)
    for (int r = 0; r < ROWS; r++)
        for (int c = c0; c < c1; c++)
        {
            int id = tileFor(lvl, cols, r, c, level, t, tileT, 1, 0);
            if (id < 0) continue;
            drawArt(win, spr, tex[TX_TILES], (id % 16) * 16, (id / 16) * 16, 16, 16, c * CELL - camX, r * CELL - camY, ART, ART);
        }
    // ---------------- effects
    for (int i = 0; i < MAX_FX; i++)
    {
        if (!fxi[i][XI_ON]) continue;
        int kind = fxi[i][XI_KIND];
        float u = fx[i][X_T] / fx[i][X_LIFE];
        float x = fx[i][X_X] - camX, y = fx[i][X_Y] - camY;
        int base = -1, frames = 1;
        float sc = 3;
        switch (kind)
        {
        case FX_EXPLO:
        {
            int f = clampi((int)(u * 7), 0, 6);
            drawArt(win, spr, tex[TX_FX], f * 32, 0, 32, 32, x - 64, y - 64, ART, ART);
            continue;
        }
        case FX_MARK:
            if (((int)(fx[i][X_T] * 14)) % 2 == 0 || u > 0.6f)
                drawArt(win, spr, tex[TX_HORROR], 48 + (u > 0.5f ? 24 : 0), 0, 24, 8, x - 48, y - 16, ART, ART);
            continue;
        case FX_SPARK: base = 0; frames = 4; sc = 3; break;
        case FX_DUST: base = 4; frames = 4; sc = 3; break;
        case FX_SPLASH: base = 8; frames = 4; sc = 4; break;
        case FX_POOF: base = 12; frames = 5; sc = 4; break;
        case FX_MUZZLE: base = 17; frames = 2; sc = 3; break;
        case FX_DEBRIS:
        {
            int id = fxi[i][XI_VAL] ? T_VINE_FULL : T_CRUMBLE2;
            drawArt(win, spr, tex[TX_TILES], (id % 16) * 16 + 4, (id / 16) * 16 + 4, 4, 4, x - 8, y - 8, ART, ART);
            continue;
        }
        case FX_RING:
        {
            // Quinn's Shock Lash: pre-rendered rings at 4 radii (64..220 px), grown in steps
            int k = clampi((int)(u * 4), 0, 3);
            drawArt(win, spr, tex[TX_SPECIALS], k * SP_RING_S, SP_RING_Y, SP_RING_S, SP_RING_S, x - 224, y - 224, ART, ART);
            continue;
        }
        case FX_QUAKE:
        {
            // Brillante's stomp: a dust wave racing out on both sides along the floor
            float reach = (float)(fxi[i][XI_VAL] > 0 ? fxi[i][XI_VAL] : 192);
            int k = clampi((int)(u * 3), 0, 2);
            float off = 24 + u * reach;
            drawArt(win, spr, tex[TX_SPECIALS], k * SP_QUAKE_W, SP_QUAKE_Y, SP_QUAKE_W, SP_QUAKE_H, x + off - 64, y - 64, ART, ART);
            drawArt(win, spr, tex[TX_SPECIALS], k * SP_QUAKE_W, SP_QUAKE_Y, SP_QUAKE_W, SP_QUAKE_H, x - off + 64, y - 64, -ART, ART);
            continue;
        }
        case FX_NUM:
        case FX_MSG:
            continue;     // drawn above the lighting
        case FX_GHOST:
            // translucent cyan after-image (player.png rows 4/5), short trail only
            if (u < 0.7f && gi[GI_FIGHTER] != FT_QUINN)
                drawFighterFrame(win, spr, tex[fighterTex(gi[GI_FIGHTER])], FF_DASH, FB_GHOST, x + PW_STAND / 2,
                                 y + PH_STAND, (float)fxi[i][XI_FACE], 1);
            else if (u < 0.7f)
                drawArt(win, spr, tex[TX_PLAYER], fxi[i][XI_VAL] * 24, (fxi[i][XI_FACE] > 0 ? 4 : 5) * 24, 24, 24,
                        x + PW_STAND / 2 - 48, y + PH_STAND - 96, ART, ART);
            continue;
        }
        if (base >= 0)
        {
            int k = base + clampi((int)(u * frames), 0, frames - 1);
            int sx = (k % 16) * 32, sy = 32 + (k / 16) * 32;
            if (kind == FX_MUZZLE && fxi[i][XI_FACE] < 0)
                drawArt(win, spr, tex[TX_FX], sx, sy, 32, 32, x + 16 * sc, y - 16 * sc, -sc, sc);
            else drawArt(win, spr, tex[TX_FX], sx, sy, 32, 32, x - 16 * sc, y - 16 * sc, sc, sc);
        }
    }
    // ---------------- drifting ground fog (depth haze)
    if (level == 2 || level == 3 || level == 5)
    {
        float fy = (float)(SCR_H - 232);
        float o = snapArt((float)fmod(t * 22.0f + gi[GI_CAM] * 500.0f, 2304.0f));
        drawSub(win, spr, tex[TX_FOG], 0, 0, 576, 48, -o, fy, ART, ART);
        drawSub(win, spr, tex[TX_FOG], 0, 0, 576, 48, -o + 2304, fy, ART, ART);
    }
    // ---------------- darkness (Hollow Ward)
    if (level == 5)
    {
        drawLighting(win, spr, tex, lvl, pl, pli, en, eni, pr, pri, fx, fxi, ob, obi, gf, gi, camX);
        // faint edge light on every walkable surface so platforms stay readable in the dark
        for (int r = 1; r < ROWS; r++)
            for (int c = c0; c < c1; c++)
                if ((solidAt(lvl, cols, r, c) || oneWayAt(lvl, cols, r, c, true)) && !solidAt(lvl, cols, r - 1, c))
                    drawOverlay(win, spr, tex[TX_OVERLAY], OV_WHITE, 2, snapArt(c * CELL - camX), snapArt(r * CELL - camY),
                                CELL, ART);
    }
    // ---------------- things that glow in the dark (drawn above the darkness)
    for (int r = 0; r < ROWS; r++)
        for (int c = c0; c < c1; c++)
            if (lvl[r][c] == 'e')
            {
                float ph = (float)fmod(t * 0.7f + c * 1.3f + r, 5.0f);
                int f = ph < 4.4f ? 0 : (ph < 4.7f ? 1 : 2);
                drawArt(win, spr, tex[TX_HORROR], 72 + f * 12, 8, 12, 6, c * CELL - camX + 8, r * CELL - camY + 20, ART, ART);
            }
    for (int i = 0; i < MAX_EN; i++)
    {
        if (!eni[i][EI_ON]) continue;
        int type = eni[i][EI_TYPE];
        float x = en[i][E_X], y = en[i][E_Y], w = en[i][E_W], h = en[i][E_H];
        if (type == ET_WRAITH && level == 5 && eni[i][EI_STATE] != 4)
        {
            float ex = x + w / 2 + eni[i][EI_DIR] * 6 - 12, ey = y + h / 2 - 34;
            drawArt(win, spr, tex[TX_HORROR], 72, 8, 12, 6, ex - camX, ey - camY, 2, 2);
        }
        if (type == ET_MIND && eni[i][EI_STATE] != 99)
        {
            // tracking iris: the eye follows the detective
            float ecx = x + w / 2, ecy = y + h / 2 - 144 + 152;
            float ddx = pl[P_X] + pl[P_W] / 2 - ecx, ddy = pl[P_Y] + 40 - ecy;
            float d = sqrt(ddx * ddx + ddy * ddy) + 1;
            float ix = ecx + ddx / d * 12, iy = ecy + ddy / d * 10;
            bool hidden = eni[i][EI_STATE] == 10 + MA_BLINK && eni[i][EI_SUB] == 0;
            if (!hidden)
                drawArt(win, spr, tex[TX_HORROR], 48 + (eni[i][EI_PHASE] >= 1 ? 12 : 0), 8, 12, 12, ix - 24 - camX,
                        iy - 24 - camY, ART, ART);
        }
    }
    // ---------------- floating text above everything in the world
    drawPopups(win, spr, tex, fx, fxi, camX, camY);
    // ---------------- screen tints, lightning, vignette, scare
    if (pl[P_SLOW] > 0) drawOverlay(win, spr, tex[TX_OVERLAY], OV_BLUE, 3, 0, 0, SCR_W, SCR_H);
    if (gf[G_REDFLASH] > 0)
        drawOverlay(win, spr, tex[TX_OVERLAY], OV_RED, clampi((int)(gf[G_REDFLASH] * 14), 1, 7), 0, 0, SCR_W, SCR_H);
    if (gf[G_LIGHTNING] > 0 && level != 5)
        drawOverlay(win, spr, tex[TX_OVERLAY], OV_WHITE, (int)(gf[G_LIGHTNING] * 7), 0, 0, SCR_W, SCR_H);
    drawSub(win, spr, tex[TX_VIGNETTE], 0, 0, 72, 56, 0, 0, 16, 16);
    if (pl[P_HP] < 30 && pli[PI_STATE] != PS_DEAD)
        drawOverlay(win, spr, tex[TX_OVERLAY], OV_RED, ((int)(t * 2.4f)) % 2 ? 2 : 1, 0, 0, SCR_W, SCR_H);
    if (gf[G_SCARE] > 0)
    {
        int s = 7 + clampi((int)((0.45f - gf[G_SCARE]) * 8), 0, 4);      // zooms in whole steps
        drawOverlay(win, spr, tex[TX_OVERLAY], OV_BLACK, 13, 0, 0, SCR_W, SCR_H);
        drawSub(win, spr, tex[TX_HORROR], 128, 0, 64, 64, SCR_W / 2 - 32 * s + snapArt(randf(-8, 8)), SCR_H / 2 - 32 * s,
                (float)s, (float)s);
        drawOverlay(win, spr, tex[TX_OVERLAY], OV_RED, 4, 0, 0, SCR_W, SCR_H);
    }
}

// ---------------------------------------------------------------- HUD
// Five blocks on a 64 px strip, two text rows (y = 10 / 38):
//   vitals | weapons | [ability chips, only when any are active] | score | stage
// The blocks are measured first and then justified across the strip, so the
// spacing is even in every stage and no divider is left without a neighbour.
// area-progress pips in hud.png (tools/gen_ui.py): 8x8 art at (40 + 8k, 80)
enum AreaPip { PIP_X = 40, PIP_Y = 80, PIP_S = 8, PIP_CLEAR = 0, PIP_ACTIVE = 1, PIP_ACTIVE2 = 2, PIP_DORMANT = 3,
               PIP_EMPTY = 4, PIP_BOSS = 5, PIP_CARET = 6, PIP_ARROW = 7, PIP_PITCH = 20 };
enum HudLayout { HUD_ROW1 = 10, HUD_ROW2 = 38, HUD_L = 12, HUD_R = 1140, HUD_VITALS_W = 304, HUD_WPN_W = 276,
                 HUD_SLOT_W = 66, HUD_SLOT_GAP = 4, HUD_CHIP_W = 76, HUD_CHIP_GAP = 6, HUD_SCORE_W = 123,
                 HUD_STAGE_W = 180, HUD_HPBAR_W = 100, MAX_CHIPS = 6 };
enum ChipKind { CH_DASH, CH_ARC, CH_DJ, CH_SHIELD, CH_BOOST, CH_SLOW };

// one ability / power-up chip: 24 px icon, 12 px-tall meter, seconds left for timed power-ups
void drawHudChip(RenderWindow& win, Sprite& spr, Texture tex[], int kind, float x, float y, float pl[], int pli[],
                 float t)
{
    Texture& hud = tex[TX_HUD];
    float frac = 0;
    int col = BC_CYAN, icon = MI_DASH;
    float secs = -1, tmax = 1;
    if (kind == CH_DASH) { icon = MI_DASH; frac = 1.0f - pl[P_DASHCD] / 0.9f; col = pl[P_DASHCD] <= 0 ? BC_CYAN : BC_GRAY; }
    if (kind == CH_ARC) { icon = MI_LASH; frac = pl[P_CHARGE] / 0.6f; col = pli[PI_CHARGED] ? BC_GOLD : BC_CYAN; }
    if (kind == CH_DJ) { icon = MI_DJUMP; frac = pl[P_KIN] / 100.0f; col = pl[P_KIN] >= pl[P_DJCOST] ? BC_GREEN : BC_GRAY; }
    if (kind == CH_SHIELD) { icon = MI_SHIELD; secs = pl[P_SHIELD]; tmax = 4.0f; col = BC_GOLD; }
    if (kind == CH_BOOST) { icon = MI_BOOST; secs = pl[P_BOOST]; tmax = 8.0f; col = BC_ORANGE; }
    if (kind == CH_SLOW) { icon = MI_TIME; secs = pl[P_SLOW]; tmax = 7.0f; col = BC_CYAN; }
    bool timed = secs >= 0;
    if (timed)
    {
        frac = secs / tmax;
        // active power-up: warm backing so it stands out from the always-on abilities
        drawOverlay(win, spr, tex[TX_OVERLAY], OV_GOLD, 3, x - 2, y - 2, HUD_CHIP_W + 2, 28);
    }
    drawSub(win, spr, hud, icon * 12, UI_CHIP_Y, 12, 12, x, y, UI_SC, UI_SC);
    drawMeter(win, spr, hud, x + 26, y + 2, 28, true, frac, col);
    if (kind == CH_DJ && pl[P_DJCOST] > 0) drawMeterMark(win, spr, hud, x + 26, y + 2, 28, true, pl[P_DJCOST] / 100.0f, BC_WHITE);
    if (timed)
    {
        char b[4];
        intToStr((int)secs + 1, b, 1);
        bool low = secs < 1.5f;
        if (!low || ((int)(t * 6)) % 2) drawText(win, spr, tex[TX_FONT], b, x + 66, y + 5, TXT_S, low ? FC_RED : FC_YELLOW);
    }
}

bool isBossType(int type)
{
    return type == ET_BOSS || type == ET_MIND || type == ET_BULL || type == ET_REAPER;
}

const char* bossName(int type)
{
    if (type == ET_MIND) return "THE HOLLOW MIND";
    if (type == ET_BULL) return "EL TORO DE FUEGO";
    if (type == ET_REAPER) return "SKULL REAPER";
    return "IRON WARDEN";
}

void drawHud(RenderWindow& win, Sprite& spr, Texture tex[], float pl[], int pli[], float en[][EF_COUNT],
             int eni[][EI_COUNT], float gf[], int gi[], int rem[], int area[][AR_COUNT], float brain[])
{
    Texture& font = tex[TX_FONT];
    Texture& hud = tex[TX_HUD];
    float t = gf[G_TIME];
    char b[64];
    // ---- which chips are active (fixed order: abilities first, then timed power-ups)
    int chips[MAX_CHIPS];
    int nch = 0;
    if (pli[PI_ABIL]) { chips[nch++] = CH_DASH; chips[nch++] = CH_ARC; }
    if (pli[PI_HASDJ]) chips[nch++] = CH_DJ;
    if (pl[P_SHIELD] > 0) chips[nch++] = CH_SHIELD;
    if (pl[P_BOOST] > 0) chips[nch++] = CH_BOOST;
    if (pl[P_SLOW] > 0 && nch < MAX_CHIPS) chips[nch++] = CH_SLOW;
    int chipCols = (nch + 1) / 2;
    // ---- measure, then justify the blocks across the strip
    int hpw = chipCols >= 3 ? HUD_HPBAR_W - 24 : HUD_HPBAR_W;       // make room when all six chips are up
    int bw[5] = { HUD_VITALS_W - (HUD_HPBAR_W - hpw), HUD_WPN_W, chipCols * HUD_CHIP_W + (chipCols > 0 ? (chipCols - 1) * HUD_CHIP_GAP : 0),
                  HUD_SCORE_W, HUD_STAGE_W };
    int nb = 0, sum = 0;
    for (int k = 0; k < 5; k++) if (bw[k] > 0) { nb++; sum += bw[k]; }
    int gap = (HUD_R - HUD_L - sum) / (nb - 1);
    float bx[5];
    float x = HUD_L;
    for (int k = 0; k < 5; k++)
    {
        bx[k] = x;
        if (bw[k] > 0) x += bw[k] + gap;
    }
    // backing strip (dark gradient + rim + soft shadow onto the world), dividers centred in the gaps
    drawSub(win, spr, hud, UI_STRIP_X, 0, 1, 36, 0, 0, SCR_W, UI_SC);
    for (int k = 0; k < 4; k++)
        if (bw[k] > 0) drawDivider(win, spr, hud, (float)floor((bx[k] + bw[k] + gap / 2.0f) / 2) * 2 - 1, 8);

    // ---- vitals: lives + coins (left column), HP + banked HP (bars)
    float vx = bx[0];
    if (gi[GI_FIGHTER] == FT_QUINN) drawSub(win, spr, hud, UI_LIFE_X, 0, 12, 12, vx, 6, UI_SC, UI_SC);
    else drawSub(win, spr, tex[TX_PORTRAITS], (gi[GI_FIGHTER] - 1) * 28, 0, 28, 28, vx - 2, 3, 1, 1);   // native face crop
    b[0] = '\0';
    strAppend(b, "X");
    appendInt(b, pli[PI_LIVES] < 0 ? 0 : pli[PI_LIVES], 1);
    drawText(win, spr, font, b, vx + 30, HUD_ROW1 + 1, TXT_S, FC_WHITE);
    drawSub(win, spr, hud, UI_COIN_X, UI_CHIP_Y, 12, 12, vx, 34, UI_SC, UI_SC);
    b[0] = '\0';
    appendInt(b, gi[GI_COINS], 1);
    drawText(win, spr, font, b, vx + 30, HUD_ROW2 + 1, TXT_S, FC_YELLOW);
    float hp = pl[P_HP] < 0 ? 0 : pl[P_HP];
    bool low = hp < 30 && pli[PI_STATE] != PS_DEAD;
    float lr = vx + 150, barx = vx + 158;
    drawTextR(win, spr, font, "HP", lr, HUD_ROW1, TXT_S, low ? FC_RED : FC_GRAY);
    drawMeter(win, spr, hud, barx, HUD_ROW1 - 3, hpw, true, hp / fighterMaxHP(gi[GI_FIGHTER]), BC_RED);
    b[0] = '\0';
    appendInt(b, (int)(hp + 0.5f), 1);
    drawText(win, spr, font, b, barx + hpw + 12, HUD_ROW1, TXT_S, low ? FC_RED : FC_WHITE);
    if (pl[P_CARRY] > 0)
    {
        drawTextR(win, spr, font, "BANK", lr, HUD_ROW2, TXT_S, FC_GRAY);
        drawMeter(win, spr, hud, barx, HUD_ROW2 - 3, hpw, true, pl[P_CARRY] / 100.0f, BC_GOLD);
        b[0] = '\0';
        strAppend(b, "+");
        appendInt(b, (int)pl[P_CARRY], 1);
        drawText(win, spr, font, b, barx + hpw + 12, HUD_ROW2, TXT_S, FC_YELLOW);
    }

    // ---- weapon slots
    for (int k = 0; k < 3; k++)
    {
        float sx = bx[1] + k * (HUD_SLOT_W + HUD_SLOT_GAP);
        bool sel = pli[PI_WEAPON] == k;
        int count = k == 1 ? pli[PI_AMMO] : (k == 2 ? pli[PI_NADES] : 1);
        bool empty = count <= 0;
        if (sel) drawOverlay(win, spr, tex[TX_OVERLAY], OV_GOLD, 3, sx + 4, 12, HUD_SLOT_W - 8, 40);
        else drawOverlay(win, spr, tex[TX_OVERLAY], OV_NAVY, 8, sx + 4, 12, HUD_SLOT_W - 8, 40);
        drawFrame(win, spr, hud, sel ? FS_GOLD : FS_SLOT, sx, 8, HUD_SLOT_W, 48);
        drawSub(win, spr, hud, (empty ? UI_GREY_X : 0) + k * 16, 0, 16, 16, sx + 4, 16, UI_SC, UI_SC);
        b[0] = '\0';
        if (k == 0) strAppend(b, "~");
        else appendInt(b, count, 1);
        int col = sel ? FC_YELLOW : FC_WHITE;
        if (empty) col = FC_RED;
        if (k == 1 && pl[P_BOOST] > 0 && !empty) col = FC_ORANGE;
        if (k == 0) drawText(win, spr, font, b, sx + 40, 23, TXT_M, col);    // infinity sign at symbol size
        else drawText(win, spr, font, b, sx + 40, 25, TXT_S, col);
    }

    // ---- SPECIAL slot: the fighter's special icon, cooldown meter, READY glow and key hint
    {
        int ft = gi[GI_FIGHTER];
        float sx = bx[1] + 3 * (HUD_SLOT_W + HUD_SLOT_GAP);
        float cd = pl[P_SPCD] > 0 ? pl[P_SPCD] : 0;
        bool ready = cd <= 0;
        if (ready) drawOverlay(win, spr, tex[TX_OVERLAY], OV_CYAN, ((int)(t * 3)) % 2 ? 4 : 2, sx + 4, 12, HUD_SLOT_W - 8, 40);
        else drawOverlay(win, spr, tex[TX_OVERLAY], OV_NAVY, 8, sx + 4, 12, HUD_SLOT_W - 8, 40);
        drawFrame(win, spr, hud, ready ? FS_MAIN : FS_SLOT, sx, 8, HUD_SLOT_W, 48);
        drawSub(win, spr, hud, clampi(ft, 0, 4) * 12, UI_SPECIAL_Y, 12, 12, sx + 6, 13, UI_SC, UI_SC);
        if (ready) drawText(win, spr, font, "E", sx + 42, 18, TXT_M, FC_CYAN);
        else
        {
            char sb[4];
            intToStr((int)cd + 1, sb, 1);
            drawText(win, spr, font, sb, sx + 40, 18, TXT_S, FC_GRAY);
        }
        drawMeter(win, spr, hud, sx + 6, 39, 46, false, 1.0f - cd / fmaxf(0.1f, fighterSpecialCooldown(ft)), ready ? BC_CYAN : BC_GRAY);
    }
    // ---- ability / power-up chips (2 rows, column-major)
    for (int k = 0; k < nch; k++)
        drawHudChip(win, spr, tex, chips[k], bx[2] + (k / 2) * (HUD_CHIP_W + HUD_CHIP_GAP), k % 2 == 0 ? 6.0f : 34.0f, pl,
                    pli, t);

    // ---- score
    drawText(win, spr, font, "SCORE", bx[3], HUD_ROW1, TXT_S, FC_GRAY);
    b[0] = '\0';
    appendInt(b, gi[GI_SCORE], 7);
    drawText(win, spr, font, b, bx[3], 32, TXT_M, FC_YELLOW);

    // ---- stage, timer, objective
    float sx0 = bx[4], sx1 = bx[4] + HUD_STAGE_W;
    b[0] = '\0';
    if (gi[GI_LEVEL] <= 3) { strAppend(b, "STAGE "); appendInt(b, gi[GI_LEVEL], 1); }
    else strAppend(b, gi[GI_LEVEL] == 4 ? "BONUS" : "FINAL");
    strAppend(b, "-");
    appendInt(b, gi[GI_CAM] + 1, 1);
    drawText(win, spr, font, b, sx0, HUD_ROW1, TXT_S, FC_CYAN);
    b[0] = '\0';
    timeToStr(gf[G_LTIME], b);
    drawTextR(win, spr, font, b, sx1, HUD_ROW1, TXT_S, FC_WHITE);
    int bi = gi[GI_BOSS];
    bool bossUp = gi[GI_ARENA] && bi >= 0 && eni[bi][EI_ON] && isBossType(eni[bi][EI_TYPE]);
    int obj = objectiveState(gi, rem, eni);
    b[0] = '\0';
    int ocol = FC_RED;
    // area encounters: the hostiles still to defeat are the areas' AR_LEFT
    int nAreas = clampi(gi[GI_COLS] / SCOLS, 0, MAX_AREA);              // as planAreas (world.h)
    int left = 0, planned = 0;
    for (int s = 0; s < nAreas; s++) { left += area[s][AR_LEFT]; planned += area[s][AR_TOTAL]; }
    if (planned == 0) left = remainingTotal(rem) + aliveCounted(eni);
    if (obj == OBJ_HOSTILES) { strAppend(b, "HOSTILES "); appendInt(b, left, 1); }
    else if (obj == OBJ_EXIT) { strAppend(b, "EXIT OPEN!"); ocol = FC_GREEN; }
    else if (obj == OBJ_BOSSGO) { strAppend(b, "BOSS AHEAD"); ocol = FC_ORANGE; }
    else if (obj == OBJ_BOSSFIGHT) { strAppend(b, "BOSS FIGHT"); ocol = ((int)(t * 3)) % 2 ? FC_RED : FC_ORANGE; }
    else { strAppend(b, "BOSS DOWN"); ocol = FC_GREEN; }
    drawText(win, spr, font, b, sx0, HUD_ROW2, TXT_S, ocol);

    // ---- area progress: one pip per screen under the stage block, a caret under the current screen
    if (planned > 0 && gi[GI_MODE] == M_PLAY && nAreas > 1)
    {
        int cur = clampi(gi[GI_CAM], 0, nAreas - 1);
        float rowW = (float)(nAreas * PIP_PITCH - (PIP_PITCH - 2 * PIP_S));
        float px0 = (float)floor(sx1 - rowW), py0 = HUD_H + 8;
        drawOverlay(win, spr, tex[TX_OVERLAY], OV_NAVY, 10, px0 - 8, HUD_H + 2, rowW + 16, 40);
        for (int s = 0; s < nAreas; s++)
        {
            int st = area[s][AR_STATE];
            bool arena = s == arenaScreen(gf);
            int pip = PIP_EMPTY;
            if (arena && st != 2 && area[s][AR_TOTAL] == 0) pip = PIP_BOSS;
            else if (st == 2) pip = PIP_CLEAR;
            else if (st == 1) pip = ((int)(t * 2.5f)) % 2 ? PIP_ACTIVE2 : PIP_ACTIVE;     // gentle pulse
            else if (st == 0 && area[s][AR_LEFT] > 0) pip = PIP_DORMANT;
            float x = px0 + s * PIP_PITCH;
            drawSub(win, spr, hud, PIP_X + pip * PIP_S, PIP_Y, PIP_S, PIP_S, x, py0, UI_SC, UI_SC);
            if (s == cur) drawSub(win, spr, hud, PIP_X + PIP_CARET * PIP_S, PIP_Y, PIP_S, PIP_S, x, py0 + 12, UI_SC, UI_SC);
        }
        // on a cleared / empty screen with hostiles left elsewhere: an arrow at the screen edge toward the nearest
        bool here = area[cur][AR_STATE] == 2 || area[cur][AR_STATE] == 3;
        int best = -1;
        for (int s = 0; s < nAreas; s++)
            if ((area[s][AR_STATE] == 0 || area[s][AR_STATE] == 1) && area[s][AR_LEFT] > 0 &&
                (best < 0 || abs(s - cur) < abs(best - cur)))
                best = s;
        if (here && best >= 0 && best != cur)
        {
            int dir = best > cur ? 1 : -1;
            char lb[24];
            lb[0] = '\0';
            appendInt(lb, left, 1);
            strAppend(lb, " LEFT");
            float tw = (float)textW(lb, TXT_S), bob = ((int)(t * 3)) % 2 ? 4.0f : 0.0f;
            float ay = 404, plateW = tw + 56;
            float plateX = dir > 0 ? SCR_W - 12 - plateW : 12;
            drawOverlay(win, spr, tex[TX_OVERLAY], OV_NAVY, 11, plateX, ay - 8, plateW, 36);
            drawRule(win, spr, hud, plateX, ay - 8, plateW);
            drawRule(win, spr, hud, plateX, ay + 26, plateW);
            if (dir > 0)
            {
                drawText(win, spr, font, lb, plateX + 10, ay + 1, TXT_S, FC_YELLOW);
                drawSub(win, spr, hud, PIP_X + PIP_ARROW * PIP_S, PIP_Y, PIP_S, PIP_S, plateX + plateW - 26 + bob, ay, UI_SC, UI_SC);
            }
            else
            {
                drawSub(win, spr, hud, PIP_X + PIP_ARROW * PIP_S, PIP_Y, PIP_S, PIP_S, plateX + 26 - bob, ay, -UI_SC, UI_SC);
                drawText(win, spr, font, lb, plateX + 44, ay + 1, TXT_S, FC_YELLOW);
            }
        }
    }

    // ---- boss bar (framed, name centred, 10 % segments, phase markers) + what the Mind is thinking
    if (gi[GI_MODE] == M_PLAY && bossUp)
    {
        int type = eni[bi][EI_TYPE];
        bool mind = type == ET_MIND;
        float frac = clampf(en[bi][E_HP] / en[bi][E_MAXHP], 0, 1);
        float px = 176, pw = SCR_W - 352;
        float ph = mind ? 96.0f : 76.0f;
        float py = SCR_H - 6 - ph;
        drawBox(win, spr, tex, FS_RED, px, py, pw, ph, 13);
        drawTextC(win, spr, font, bossName(type), SCR_W / 2.0f, py + 12, TXT_M, FC_RED);
        int bwid = (int)pw - 40;
        float bbx = px + 16, bby = py + 40;
        int col = BC_PURPLE;
        if (mind && frac < 0.3f) col = BC_RED;
        if (type == ET_BULL) col = BC_ORANGE;
        drawMeter(win, spr, hud, bbx, bby, bwid, true, frac, col);
        for (int s = 1; s < 10; s++) drawMeterMark(win, spr, hud, bbx, bby, bwid, true, s / 10.0f, -1);
        if (mind)
        {
            drawSub(win, spr, hud, UI_MARK_X, UI_BAR_Y, 3, 10, bbx + 4 + (int)(bwid * 0.6f) / 2 * 2 - 2, bby, UI_SC, UI_SC);
            drawSub(win, spr, hud, UI_MARK_X, UI_BAR_Y, 3, 10, bbx + 4 + (int)(bwid * 0.3f) / 2 * 2 - 2, bby, UI_SC, UI_SC);
        }
        else drawSub(win, spr, hud, UI_MARK_X, UI_BAR_Y, 3, 10, bbx + 4 + (int)(bwid * 0.5f) / 2 * 2 - 2, bby, UI_SC, UI_SC);
        if (mind)
        {
            b[0] = '\0';
            strAppend(b, "THINKING: ");
            strAppend(b, gi[GI_THINK] >= 0 ? mindActName(gi[GI_THINK]) : "...");
            drawText(win, spr, font, b, bbx + 4, bby + 30, TXT_S, FC_CYAN);
            b[0] = '\0';
            strAppend(b, "GEN ");
            appendInt(b, (int)brain[BR_GEN], 1);
            strAppend(b, " ` LAST REWARD ");
            float dl = brain[BR_DELTA];
            if (dl > 0) strAppend(b, "+");
            appendInt(b, (int)(dl * 100), 1);
            drawTextR(win, spr, font, b, bbx + 4 + bwid, bby + 30, TXT_S, dl > 0 ? FC_RED : FC_GREEN);
        }
    }
}

#endif
