// ============================================================================
//  level.h  -  level grid (dynamic char**), tile semantics, loading, markers
// ============================================================================
#ifndef NL_LEVEL_H
#define NL_LEVEL_H
#include "core.h"

bool isSolidCh(char c)
{
    return c == '#' || c == '|' || c == '<' || c == '>' || c == 'r' || c == 'b' || c == 'g' ||
           c == 'c' || c == 'E' || c == 'V' || c == 'L' || c == 'Y' ||
           c == '@' || c == '{' || c == '}';          // object cells: cinder-crate, slag drum (objects.h)
}

bool isOneWayCh(char c) { return c == '=' || c == '~' || c == '`'; }    // '`' = slate slab (objects.h)

// cells owned by a level object: never a spawn floor (they move / fall / flip)
bool isObjectCell(char c) { return c == '@' || c == '`' || c == '{' || c == '}'; }
bool isLadderCh(char c) { return c == 'H'; }
bool isWaterCh(char c) { return c == 'W'; }

char cellAt(char** lvl, int cols, int r, int c)
{
    if (c < 0 || c >= cols) return '#';      // level edges are walls
    if (r < 0 || r >= ROWS) return '.';      // open sky / bottomless pit
    return lvl[r][c];
}

bool solidAt(char** lvl, int cols, int r, int c)
{
    return isSolidCh(cellAt(lvl, cols, r, c));
}

bool ladderTopAt(char** lvl, int cols, int r, int c)
{
    return cellAt(lvl, cols, r, c) == 'H' && cellAt(lvl, cols, r - 1, c) != 'H';
}

// one-way support: girders, crumbling girders, ladder tops
bool oneWayAt(char** lvl, int cols, int r, int c, bool ladderTops)
{
    char ch = cellAt(lvl, cols, r, c);
    if (isOneWayCh(ch)) return true;
    if (ladderTops && ladderTopAt(lvl, cols, r, c)) return true;
    return false;
}

bool beamBlocker(char c)   // stops laser beams
{
    return isSolidCh(c) || isOneWayCh(c);
}

// ----------------------------------------------------------------------------
//  Allocation
// ----------------------------------------------------------------------------
void freeLevel(char**& lvl, float**& tileT)
{
    if (lvl != 0)
    {
        for (int i = 0; i < ROWS; i++) delete[] lvl[i];
        delete[] lvl;
        lvl = 0;
    }
    if (tileT != 0)
    {
        for (int i = 0; i < ROWS; i++) delete[] tileT[i];
        delete[] tileT;
        tileT = 0;
    }
}

// Reads Data/Levels/levelN.txt (14 lines). Returns column count (0 on failure).
int readLevelFile(int level, char**& lvl, float**& tileT)
{
    char path[64];
    strCopy(path, "Data/Levels/level");
    appendInt(path, level, 1);
    strAppend(path, ".txt");

    ifstream in(path);
    if (!in)
    {
        cout << "ERROR: cannot open " << path << endl;
        return 0;
    }
    char lines[ROWS][512];
    int widths[ROWS];
    int maxW = 0;
    for (int r = 0; r < ROWS; r++)
    {
        lines[r][0] = '\0';
        widths[r] = 0;
        if (in.getline(lines[r], 512))
        {
            int n = strLen(lines[r]);
            while (n > 0 && (lines[r][n - 1] == '\r' || lines[r][n - 1] == ' ')) { lines[r][n - 1] = '\0'; n--; }
            widths[r] = n;
            if (n > maxW) maxW = n;
        }
    }
    in.close();
    if (maxW < SCOLS) return 0;
    // width rounded up to a whole number of screens
    int cols = ((maxW + SCOLS - 1) / SCOLS) * SCOLS;

    lvl = new char*[ROWS];
    tileT = new float*[ROWS];
    for (int r = 0; r < ROWS; r++)
    {
        lvl[r] = new char[cols];
        tileT[r] = new float[cols];
        for (int c = 0; c < cols; c++)
        {
            lvl[r][c] = c < widths[r] ? lines[r][c] : '.';
            tileT[r][c] = 0.0f;
        }
    }
    return cols;
}

// Converts marker characters into entities, leaving the grid with terrain only.
void parseMarkers(char** lvl, int cols, float pl[], float rp[][OF_COUNT], float lf[][LF_COUNT],
                  int lfi[][LI_COUNT], float ob[][OB_COUNT], int obi[][OBI_COUNT], int area[][AR_COUNT], float st[][2], float it[][IF_COUNT], int iti[][II_COUNT],
                  float gf[], int gi[])
{
    (void)ob;
    (void)obi;
    (void)area;
    gi[GI_NROPE] = 0;
    gi[GI_NST] = 0;                 // GI_NLIFT is reset by startLevel (object platforms take lift slots first)
    gi[GI_BOSS] = -1;
    gf[G_BOSSX] = -1;
    pl[P_SPAWNX] = 2 * CELL;
    pl[P_SPAWNY] = 11 * CELL;
    for (int i = 0; i < MAX_IT; i++) iti[i][II_ON] = 0;
    int nItems = 0;

    for (int r = 0; r < ROWS; r++)
    {
        for (int c = 0; c < cols; c++)
        {
            char ch = lvl[r][c];
            float cx = c * CELL + CELL / 2.0f;
            float bottom = (r + 1) * CELL;
            if (ch == 'P')
            {
                pl[P_SPAWNX] = cx;
                pl[P_SPAWNY] = bottom;
                lvl[r][c] = '.';
            }
            else if (ch == 's')
            {
                if (gi[GI_NST] < MAX_ST)
                {
                    st[gi[GI_NST]][0] = cx;
                    st[gi[GI_NST]][1] = bottom;
                    gi[GI_NST]++;
                }
                lvl[r][c] = '.';
            }
            else if (ch == 'Z')
            {
                gf[G_BOSSX] = cx;
                gf[G_BOSSY] = bottom;
                lvl[r][c] = '.';
            }
            else if (ch == 'R')
            {
                int len = 0;
                while (r + 1 + len < ROWS && lvl[r + 1 + len][c] == '!') len++;
                if (gi[GI_NROPE] < MAX_RP && len > 0)
                {
                    int k = gi[GI_NROPE];
                    rp[k][O_AX] = cx;
                    rp[k][O_AY] = (r + 1) * CELL - 10;
                    rp[k][O_LEN] = len * CELL + 10;
                    rp[k][O_ANG] = 0;
                    rp[k][O_OMG] = 0.004f * (k % 2 ? 1 : -1);
                    gi[GI_NROPE]++;
                }
            }
            else if (ch == '!')
            {
                lvl[r][c] = '.';
            }
            else if (ch == '_' || ch == '+')
            {
                if (gi[GI_NLIFT] < MAX_LF)
                {
                    int k = gi[GI_NLIFT];
                    lfi[k][LI_ON] = 1;
                    lf[k][L_X] = c * CELL;
                    lf[k][L_Y] = r * CELL;
                    lf[k][L_DX] = 0;
                    lf[k][L_DY] = 0;
                    if (ch == '_')
                    {
                        lfi[k][LI_AXIS] = 0;
                        int cl = c, cr = c;
                        while (cl > 0 && lvl[r][cl] != ':') cl--;
                        while (cr < cols - 1 && lvl[r][cr] != ':') cr++;
                        lf[k][L_MIN] = (cl + 1) * CELL;
                        lf[k][L_MAX] = cr * CELL - LIFT_W;
                        lf[k][L_V] = 2.2f;
                    }
                    else
                    {
                        lfi[k][LI_AXIS] = 1;
                        int ru = r, rd = r;
                        while (ru > 0 && lvl[ru][c] != ':') ru--;
                        while (rd < ROWS - 1 && lvl[rd][c] != ':') rd++;
                        lf[k][L_MIN] = (ru + 1) * CELL;
                        lf[k][L_MAX] = (rd - 1) * CELL;
                        if (lf[k][L_MAX] < lf[k][L_MIN]) lf[k][L_MAX] = lf[k][L_MIN];
                        lf[k][L_V] = -1.8f;
                    }
                    if (lf[k][L_MAX] < lf[k][L_MIN]) lf[k][L_MAX] = lf[k][L_MIN];
                    gi[GI_NLIFT]++;
                }
                lvl[r][c] = '.';
            }
            else if (ch == 'A' || ch == 'N' || ch == 'T' || ch == 'D' || ch == 'h' || ch == '$')
            {
                if (nItems < MAX_IT)
                {
                    iti[nItems][II_ON] = 1;
                    iti[nItems][II_KIND] = ch == 'A' ? IK_AMMO : ch == 'N' ? IK_NADE : ch == 'T' ? IK_TIME :
                                           ch == 'D' ? IK_DJUMP : ch == '$' ? IK_COIN : IK_HEALTH;
                    iti[nItems][II_VAL] = ch == '$' ? 3 : 0;     // a placed coin is worth 3
                    it[nItems][I_X] = c * CELL + 16;
                    it[nItems][I_Y] = bottom - 48;
                    it[nItems][I_VY] = 0;
                    it[nItems][I_T] = randf(0, 3);
                    it[nItems][I_LIFE] = -1;     // permanent
                    nItems++;
                }
                lvl[r][c] = '.';
            }
        }
    }
}

// Spawn order + quotas per level (exactly as the specification lists them)
void setupSpawner(int level, int rem[], int order[], int gi[])
{
    for (int i = 0; i < ET_COUNT; i++) rem[i] = 0;
    int n = 0;
    if (level == 1)
    {
        order[n++] = ET_CRAWLER; rem[ET_CRAWLER] = 4;
        order[n++] = ET_JUMPER;  rem[ET_JUMPER] = 5;
        order[n++] = ET_INSECT;  rem[ET_INSECT] = 6;
        gi[GI_MAXALIVE] = 2;          // stage 1 is the tutorial: at most two at once on Normal
    }
    else if (level == 2)
    {
        order[n++] = ET_LEOPARD; rem[ET_LEOPARD] = 10;
        order[n++] = ET_SHOOTER; rem[ET_SHOOTER] = 4;
        order[n++] = ET_WARRIOR; rem[ET_WARRIOR] = 8;
        gi[GI_MAXALIVE] = 4;
    }
    else if (level == 3)
    {
        order[n++] = ET_FISH;    rem[ET_FISH] = 10;
        order[n++] = ET_WARRIOR; rem[ET_WARRIOR] = 8;
        order[n++] = ET_LEOPARD; rem[ET_LEOPARD] = 10;
        order[n++] = ET_INSECT;  rem[ET_INSECT] = 7;
        order[n++] = ET_JUMPER;  rem[ET_JUMPER] = 5;
        gi[GI_MAXALIVE] = 5;
    }
    else if (level == 4)
    {
        order[n++] = ET_DRONE;   rem[ET_DRONE] = 6;
        order[n++] = ET_SLIME;   rem[ET_SLIME] = 6;
        gi[GI_MAXALIVE] = 3;
    }
    else
    {
        order[n++] = ET_CRAWLER; rem[ET_CRAWLER] = 4;
        order[n++] = ET_LURKER;  rem[ET_LURKER] = 6;
        order[n++] = ET_WRAITH;  rem[ET_WRAITH] = 8;
        gi[GI_MAXALIVE] = 3;
    }
    if (gi[GI_DIFF] == D_CASUAL) gi[GI_MAXALIVE]--;
    if (gi[GI_DIFF] == D_HARD) gi[GI_MAXALIVE]++;
    if (gi[GI_MAXALIVE] < 1) gi[GI_MAXALIVE] = 1;
    gi[GI_ORDERN] = n;
}

int remainingTotal(int rem[])
{
    int s = 0;
    for (int i = 0; i < ET_COUNT; i++) s += rem[i];
    return s;
}

// ----------------------------------------------------------------------------
//  Tile -> sprite index (theme aware).  Returns -1 for "draw nothing".
//  layer 0 = behind actors, 1 = in front of actors
// ----------------------------------------------------------------------------
bool lampLit(float t, int c);

int tileFor(char** lvl, int cols, int r, int c, int level, float t, float** tileT, int layer,
            int gateOpen)
{
    char ch = lvl[r][c];
    char up = cellAt(lvl, cols, r - 1, c);
    int anim4 = ((int)(t * 8)) % 4;
    int anim2 = ((int)(t * 4)) % 2;
    if (layer == 1)
    {
        if (ch == 'W') return (up == 'W' ? T_WATER0 + anim2 : T_WATER_TOP0 + anim4);
        if (ch == 'G') return T_GEL0 + anim2;
        if (ch == 'l') return T_LEAVES;
        return -1;
    }
    switch (ch)
    {
    case '#':
        if (level == 1) return up == '#' ? T_STEEL : T_STEEL_TOP;
        if (level == 2) return up == '#' ? T_DECK : T_DECK_TOP;
        if (level == 3)
        {
            if (up != '#') return T_ROCK_TOP;
            if (cellAt(lvl, cols, r - 2, c) == '#') return T_DIRT;
            return T_ROCK;
        }
        if (level == 5) return up == '#' ? T_WARD : T_WARD_TOP;
        return up == '#' ? T_LAB : T_LAB_TOP;
    case '=':
    {
        if (level == 2) return T_MESH;
        if (level == 3) return T_LEDGE;
        if (level == 4) return T_CATWALK;
        if (level == 5) return T_PLANK;
        bool l = isOneWayCh(cellAt(lvl, cols, r, c - 1));
        bool rr = isOneWayCh(cellAt(lvl, cols, r, c + 1));
        if (!l && rr) return T_GIRDER_L;
        if (l && !rr) return T_GIRDER_R;
        return T_GIRDER;
    }
    case '|':
        if (level == 2) return T_PIER;
        if (level == 3) return T_ROCK;
        if (level == 4) return T_LAB;
        if (level == 5) return T_IRON;
        return T_COLUMN;
    case '~':
    {
        float tt = tileT[r][c];
        if (tt <= 0) return T_CRUMBLE0;
        if (tt < 0.25f) return T_CRUMBLE1;
        return T_CRUMBLE2;
    }
    case 'H': return up == 'H' ? T_LADDER : T_LADDER_TOP;
    case '<': return T_BELT0 + (3 - anim4);
    case '>': return T_BELT0 + anim4;
    case 'r': return (up == 'r' || up == 'b' || up == 'g') ? T_CONT_R : T_CONT_R_TOP;
    case 'b': return (up == 'r' || up == 'b' || up == 'g') ? T_CONT_B : T_CONT_B_TOP;
    case 'g': return (up == 'r' || up == 'b' || up == 'g') ? T_CONT_G : T_CONT_G_TOP;
    case 'c': return T_CRATE;
    case 'f': return T_FENCE;
    case 't': return T_TRUSS;
    case 'p': return T_PIPE;
    case 'w': return T_WINDOW;
    case 'k': return T_BEAM_BG;
    case 'n': return level == 5 ? T_COBWEB : T_MESH_PANEL;
    case 'i': return T_CANDLE0 + anim2;
    case 'u': return lampLit(t, c) ? T_LAMP0 : T_LAMP1;
    case 'j': return T_CHAIN;
    case 'q': return T_GRAVE;
    case 'x': return T_BLOOD;
    case 'F': return T_FALL0 + anim4;
    case 'V': return T_VINE_FULL;
    case 'v':
    {
        float tt = tileT[r][c];              // regrow countdown
        if (tt > 1.5f) return -1;
        if (tt > 1.0f) return T_VINE_G0;
        if (tt > 0.5f) return T_VINE_G0 + 1;
        return T_VINE_G0 + 2;
    }
    case 'R': return T_BRANCH;
    case '^': return T_SPIKES;
    case 'E':
    {
        float ph = fmod(t + c * 0.18f, 3.2f);
        if (ph < 1.6f) return T_ELEC_OFF;
        if (ph < 2.0f) return ((int)(t * 16)) % 2 ? T_ELEC_ON0 : T_ELEC_OFF;   // warning flicker
        return T_ELEC_ON0 + anim2;
    }
    case 'L':
    {
        float ph = fmod(t + c * 0.37f, 3.6f);
        return ph < 1.6f ? T_LASER_EMIT : T_LASER_EMIT_OFF;
    }
    case 'X': return gateOpen ? T_GATE_B_OPEN : T_GATE_B_LOCK;
    case 'K': return T_CHECK_OFF;
    case 'Q': return T_CHECK_ON0 + anim2;
    case 'Y': return T_BARRIER0 + anim2;
    default: return -1;
    }
}

// hanging lamps flicker; each lamp has its own rhythm
bool lampLit(float t, int c)
{
    float ph = fmod(t * (1.3f + (c % 5) * 0.17f) + c * 2.31f, 7.0f);
    if (ph > 6.55f && ph < 6.7f) return false;
    if (ph > 6.78f && ph < 6.86f) return false;
    return true;
}

// laser state for emitter column: 0 off, 1 warning, 2 lethal
int laserState(float t, int c)
{
    float ph = fmod(t + c * 0.37f, 3.6f);
    if (ph < 1.6f) return 2;
    if (ph > 3.1f) return 1;
    return 0;
}

int elecState(float t, int c)
{
    float ph = fmod(t + c * 0.18f, 3.2f);
    if (ph < 1.6f) return 0;
    if (ph < 2.0f) return 1;
    return 2;
}

#endif
