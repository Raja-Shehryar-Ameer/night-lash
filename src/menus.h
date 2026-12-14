// ============================================================================
//  menus.h  -  save file, game-flow state machine, menus and full screens
// ============================================================================
#ifndef NL_MENUS_H
#define NL_MENUS_H
#include "render.h"

// ---------------------------------------------------------------- save file
void defaultScores(char names[][4], int scores[])
{
    const char* dn[5] = { "ACE", "VIC", "RUN", "GEL", "BOT" };
    int ds[5] = { 20000, 15000, 10000, 6000, 3000 };
    for (int i = 0; i < 5; i++)
    {
        strCopy(names[i], dn[i]);
        scores[i] = ds[i];
    }
}

// coins placed on each stage's map ('$' cells are worth 3), for the level-select cards
void scanMapCoins(int gi[])
{
    for (int lv = 1; lv <= NUM_LEVELS; lv++)
    {
        char path[48];
        strCopy(path, "Data/Levels/level");
        appendInt(path, lv, 1);
        strAppend(path, ".txt");
        int n = 0;
        ifstream f(path);
        char ch;
        while (f >> ch) if (ch == '$') n++;          // >> skips whitespace; every map cell is non-blank
        f.close();
        gi[GI_MAPCOIN1 + lv - 1] = n * 3;
    }
}

void loadSave(int gi[], char names[][4], int scores[])
{
    defaultScores(names, scores);
    scanMapCoins(gi);
    gi[GI_BOSSSEEN] = 0;
    for (int k = 0; k < NUM_LEVELS; k++) gi[GI_BEST1 + k] = 0;
    gi[GI_UNLOCK] = 1;
    gi[GI_DIFF] = D_NORMAL;
    gi[GI_MUSVOL] = 50;
    gi[GI_SFXVOL] = 80;
    gi[GI_COINS] = 0;
    gi[GI_OWNED] = 1;
    gi[GI_FIGHTER] = FT_QUINN;
    gi[GI_RUNLV] = 0;
    gi[GI_RUNSCORE] = 0;
    gi[GI_CONTS] = 0;
    ifstream in("Data/save.txt");
    if (!in) return;
    int unlock, diff, mv, sv;
    if (in >> unlock >> diff >> mv >> sv)
    {
        gi[GI_UNLOCK] = clampi(unlock, 1, NUM_LEVELS);
        gi[GI_DIFF] = clampi(diff, 0, 2);
        gi[GI_MUSVOL] = clampi(mv, 0, 100);
        gi[GI_SFXVOL] = clampi(sv, 0, 100);
        for (int i = 0; i < 5; i++)
        {
            char nm[16];
            int sc;
            if (!(in >> nm >> sc)) break;
            for (int k = 0; k < 3; k++) names[i][k] = (nm[k] >= 'A' && nm[k] <= 'Z') ? nm[k] : 'A';
            names[i][3] = '\0';
            scores[i] = sc < 0 ? 0 : sc;
        }
        // optional fighter line (saves written before the shop existed simply do not have it)
        char tag[16];
        int coins, owned, fighter;
        if (in >> tag >> coins >> owned >> fighter && tag[0] == 'F' && tag[1] == '\0')
        {
            gi[GI_COINS] = clampi(coins, 0, 999999);
            gi[GI_OWNED] = (owned & ((1 << FT_COUNT) - 1)) | 1;
            gi[GI_FIGHTER] = clampi(fighter, 0, FT_COUNT - 1);
            if (!(gi[GI_OWNED] & (1 << gi[GI_FIGHTER]))) gi[GI_FIGHTER] = FT_QUINN;
        }
        // optional stage-record line: bosses reached (bit per stage) + best clear time per stage (s, 0 = none)
        char tag2[16];
        int seen, bt[NUM_LEVELS];
        if (in >> tag2 >> seen >> bt[0] >> bt[1] >> bt[2] >> bt[3] >> bt[4] && tag2[0] == 'R' && tag2[1] == '\0')
        {
            gi[GI_BOSSSEEN] = seen & 0x3e;
            for (int k = 0; k < NUM_LEVELS; k++) gi[GI_BEST1 + k] = clampi(bt[k], 0, 35999);
            // optional run line (CONTINUE): stage, score when it began, continues used, run from stage 1, deaths
            char tag3[16];
            int rl, rs, rc, rf, rd;
            if (in >> tag3 >> rl >> rs >> rc >> rf >> rd && tag3[0] == 'C' && tag3[1] == '\0' && rl >= 1 && rl <= NUM_LEVELS)
            {
                gi[GI_RUNLV] = rl;
                gi[GI_RUNSCORE] = clampi(rs, 0, 99999999);
                gi[GI_CONTS] = clampi(rc, 0, 999);
                gi[GI_FROML1] = rf ? 1 : 0;
                gi[GI_RUNDEATHS] = clampi(rd, 0, 9999);
            }
        }
    }
    in.close();
}

void writeSave(int gi[], char names[][4], int scores[])
{
    ofstream out("Data/save.txt");
    if (!out) return;
    out << gi[GI_UNLOCK] << " " << gi[GI_DIFF] << " " << gi[GI_MUSVOL] << " " << gi[GI_SFXVOL] << "\n";
    for (int i = 0; i < 5; i++) out << names[i] << " " << scores[i] << "\n";
    out << "F " << gi[GI_COINS] << " " << (gi[GI_OWNED] | 1) << " " << gi[GI_FIGHTER] << "\n";
    out << "R " << gi[GI_BOSSSEEN];
    for (int k = 0; k < NUM_LEVELS; k++) out << " " << gi[GI_BEST1 + k];
    out << "\n";
    if (gi[GI_RUNLV] >= 1)
        out << "C " << gi[GI_RUNLV] << " " << gi[GI_RUNSCORE] << " " << gi[GI_CONTS] << " " << gi[GI_FROML1] << " "
            << gi[GI_RUNDEATHS] << "\n";
    out.close();
}

int scoreRank(int score, int scores[])
{
    for (int i = 0; i < 5; i++) if (score > scores[i]) return i;
    return -1;
}

void insertScore(int slot, const char* nm, int score, char names[][4], int scores[])
{
    for (int i = 4; i > slot; i--)
    {
        strCopy(names[i], names[i - 1]);
        scores[i] = scores[i - 1];
    }
    strCopy(names[slot], nm);
    scores[slot] = score;
}

// ---------------------------------------------------------------- fighters / shop
int fighterPrice(int f)
{
    if (f == FT_LIGER) return PRICE_LIGER;
    if (f == FT_BRILLANTE) return PRICE_BRILLANTE;
    if (f == FT_MEPISTO) return PRICE_MEPISTO;
    if (f == FT_CAOCAO) return PRICE_CAOCAO;
    return 0;
}

bool fighterOwned(int gi[], int f)
{
    return f == FT_QUINN || (gi[GI_OWNED] & (1 << f)) != 0;
}

const char* fighterName(int f)
{
    if (f == FT_LIGER) return "LIGER";
    if (f == FT_BRILLANTE) return "BRILLANTE";
    if (f == FT_MEPISTO) return "MEPISTO";
    if (f == FT_CAOCAO) return "CAO CAO";
    return "QUINN HART";
}

// ---------------------------------------------------------------- CONTINUE (run record)
// GI_RUNLV = stage of the run in progress (0 = none), GI_RUNSCORE = the score when that stage began,
// GI_CONTS = continues used this run.  Saved as the optional "C" line in save.txt.
bool hasRun(int gi[])
{
    return gi[GI_RUNLV] >= 1 && gi[GI_RUNLV] <= NUM_LEVELS;
}

// the title shows CONTINUE while a run is saved, or once any stage beyond the first is unlocked
int titleOff(int gi[])
{
    return hasRun(gi) || gi[GI_UNLOCK] > 1 ? 1 : 0;
}

// the stage CONTINUE goes to: the saved run's stage, else the furthest unlocked stage (a new run there)
int continueTarget(int gi[])
{
    return hasRun(gi) ? gi[GI_RUNLV] : clampi(gi[GI_UNLOCK], 1, NUM_LEVELS);
}

// the run is over (victory / ending / quit from game over): forget it, so it can never be continued
// or scored twice
void endRun(int gi[], char names[][4], int scores[])
{
    gi[GI_RUNLV] = 0;
    gi[GI_RUNSCORE] = 0;
    writeSave(gi, names, scores);
}

void stageLabel(int lv, char* out)
{
    out[0] = '\0';
    if (lv == 4) strAppend(out, "BONUS STAGE");
    else if (lv == 5) strAppend(out, "FINAL STAGE");
    else { strAppend(out, "STAGE "); appendInt(out, lv, 1); }
}

// ---------------------------------------------------------------- menu helpers
// up/down with auto-repeat while held (0.38 s delay, then every 0.09 s)
int menuNav(const int keys[], const int prev[], int sel, int count, float gf[], int gi[], int sfxQ[])
{
    int dir = 0;
    if (pressed(keys, prev, K_UP)) { dir = -1; gf[G_REPEAT] = 0; }
    else if (pressed(keys, prev, K_DOWN)) { dir = 1; gf[G_REPEAT] = 0; }
    else if (keys[K_UP] || keys[K_DOWN])
    {
        gf[G_REPEAT] += DT;
        if (gf[G_REPEAT] > 0.38f) { gf[G_REPEAT] = 0.29f; dir = keys[K_UP] ? -1 : 1; }
    }
    else gf[G_REPEAT] = 0;
    if (dir != 0)
    {
        sel = (sel + count + dir) % count;
        pushSfx(gi, sfxQ, S_MENU);
    }
    return sel;
}

bool confirmed(const int keys[], const int prev[])
{
    return pressed(keys, prev, K_CONFIRM) || pressed(keys, prev, K_ATTACK);
}

void setMode(int gi[], float gf[], int mode)
{
    gi[GI_MODE] = mode;
    gi[GI_SEL] = 0;
    gi[GI_STEP] = 0;
    gf[G_MODET] = 0;
    gf[G_FADE] = 1.0f;
}

// ---------------------------------------------------------------- game flow (one fixed step)
void startFromMenu(int level, char**& lvl, float**& tileT, float pl[], int pli[], float en[][EF_COUNT],
                   int eni[][EI_COUNT], float pr[][RF_COUNT], int pri[][RI_COUNT], float fx[][XF_COUNT],
                   int fxi[][XI_COUNT], float it[][IF_COUNT], int iti[][II_COUNT], float rp[][OF_COUNT],
                   float lf[][LF_COUNT], int lfi[][LI_COUNT], float ob[][OB_COUNT], int obi[][OBI_COUNT], int area[][AR_COUNT], float st[][2], float gf[], int gi[], int rem[],
                   int order[], bool fresh, float brain[])
{
    brainDecayTelemetry(brain);
    brain[BR_W_ON] = 0;
    brain[BR_MEMN] = 0;
    gi[GI_COINS0] = gi[GI_COINS];
    if (fresh) gi[GI_CONTS] = 0;                 // a new run (NEW GAME / level select)
    if (startLevel(level, lvl, tileT, pl, pli, en, eni, pr, pri, fx, fxi, it, iti, rp, lf, lfi, ob, obi, area, st, gf, gi, rem,
                   order, fresh))
    {
        gi[GI_RUNLV] = level;                    // the run record: this stage, from this score
        gi[GI_RUNSCORE] = gi[GI_SCORE];
        setMode(gi, gf, M_INTRO);
    }
    else
        setMode(gi, gf, M_TITLE);
}

// a fight with the Mind that ends without the player winning still teaches it
void abandonFight(int gi[], float brain[])
{
    if (gi[GI_LEVEL] == 5 && gi[GI_ARENA] && !gi[GI_FIGHTDONE])
    {
        brainEndFight(brain, false);
        gi[GI_FIGHTDONE] = 1;
    }
}

// best clear time per stage (whole seconds, rounded up) for the level-select cards
void recordClear(float gf[], int gi[])
{
    int lv = clampi(gi[GI_LEVEL], 1, NUM_LEVELS);
    int t = (int)(gf[G_LTIME] + 0.999f);
    if (t < 1) t = 1;
    int& best = gi[GI_BEST1 + lv - 1];
    if (best <= 0 || t < best) best = t;
    if (lv >= 2) gi[GI_BOSSSEEN] |= 1 << lv;
}

// clearing a stage unlocks the next one in level select (3 -> bonus, bonus -> final as before)
void applyClearUnlocks(int gi[])
{
    if (gi[GI_UNLOCK] < gi[GI_LEVEL] + 1) gi[GI_UNLOCK] = clampi(gi[GI_LEVEL] + 1, 1, NUM_LEVELS);
    if (gi[GI_LEVEL] == 3 && gi[GI_UNLOCK] < 4) gi[GI_UNLOCK] = 4;
    if (gi[GI_LEVEL] == 4 && gi[GI_UNLOCK] < 5) gi[GI_UNLOCK] = 5;
}

void goToHighScoreOrTitle(int gi[], float gf[], int scores[], char nameBuf[])
{
    int slot = scoreRank(gi[GI_SCORE], scores);
    if (slot >= 0 && gi[GI_SCORE] > 0)
    {
        setMode(gi, gf, M_NAME);
        gi[GI_NAMESLOT] = slot;
        gi[GI_NAMEPOS] = 0;
        nameBuf[0] = nameBuf[1] = nameBuf[2] = 'A';
        nameBuf[3] = '\0';
    }
    else setMode(gi, gf, M_SCORES);
}

// restart the run's stage: 3 fresh lives, the stage's loadout and full HP, the score it began with, coins kept
void continueRun(int level, int score, char**& lvl, float**& tileT, float pl[], int pli[], float en[][EF_COUNT],
                 int eni[][EI_COUNT], float pr[][RF_COUNT], int pri[][RI_COUNT], float fx[][XF_COUNT], int fxi[][XI_COUNT],
                 float it[][IF_COUNT], int iti[][II_COUNT], float rp[][OF_COUNT], float lf[][LF_COUNT], int lfi[][LI_COUNT],
                 float ob[][OB_COUNT], int obi[][OBI_COUNT], int area[][AR_COUNT], float st[][2], float gf[], int gi[], int rem[], int order[],
                 float brain[])
{
    gi[GI_SCORE] = score;
    pli[PI_LIVES] = 3;
    pl[P_CARRY] = 0;
    startFromMenu(level, lvl, tileT, pl, pli, en, eni, pr, pri, fx, fxi, it, iti, rp, lf, lfi, ob, obi, area, st, gf, gi, rem, order,
                  false, brain);
}

void updateFlowModes(const int keys[], const int prev[], float pl[], int pli[], float en[][EF_COUNT],
                     int eni[][EI_COUNT], float pr[][RF_COUNT], int pri[][RI_COUNT], float fx[][XF_COUNT],
                     int fxi[][XI_COUNT], float it[][IF_COUNT], int iti[][II_COUNT], float rp[][OF_COUNT],
                     float lf[][LF_COUNT], int lfi[][LI_COUNT], float ob[][OB_COUNT], int obi[][OBI_COUNT], int area[][AR_COUNT], float st[][2], float gf[], int gi[], int sfxQ[],
                     char**& lvl, float**& tileT, int rem[], int order[], char names[][4], int scores[],
                     char nameBuf[], float brain[])
{
    int mode = gi[GI_MODE];
    gf[G_MODET] += DT;
    if (gf[G_FADE] > 0) gf[G_FADE] -= DT * 3.0f;
    if (gf[G_NOTICE] > 0) gf[G_NOTICE] -= DT;
    bool ok = confirmed(keys, prev) && gf[G_MODET] > 0.15f;
    bool back = pressed(keys, prev, K_BACK);

    switch (mode)
    {
    case M_TITLE:
    {
        gf[G_TIME] += DT;
        int off = titleOff(gi);                  // CONTINUE row first while a run is saved
        gi[GI_SEL] = menuNav(keys, prev, gi[GI_SEL], 7 + off, gf, gi, sfxQ);
        if (back)
        {
            // first Esc moves to QUIT, a second Esc (or Enter) confirms
            if (gi[GI_SEL] != 6 + off) { gi[GI_SEL] = 6 + off; pushSfx(gi, sfxQ, S_MENU); }
            else gi[GI_MODE] = M_QUIT;
        }
        else if (ok && off && gi[GI_SEL] == 0)
        {
            pushSfx(gi, sfxQ, S_SELECT);
            if (hasRun(gi))
                continueRun(gi[GI_RUNLV], gi[GI_RUNSCORE], lvl, tileT, pl, pli, en, eni, pr, pri, fx, fxi, it, iti, rp, lf, lfi,
                            ob, obi, area, st, gf, gi, rem, order, brain);
            else
            {
                int lv = continueTarget(gi);         // no run in progress: a new run from the furthest stage
                gi[GI_FROML1] = lv == 1 ? 1 : 0;
                startFromMenu(lv, lvl, tileT, pl, pli, en, eni, pr, pri, fx, fxi, it, iti, rp, lf, lfi, ob, obi, area, st, gf, gi,
                              rem, order, true, brain);
            }
        }
        else if (ok)
        {
            pushSfx(gi, sfxQ, S_SELECT);
            int s = gi[GI_SEL] - off;
            if (s == 0)
            {
                gi[GI_RUNLV] = 0;                // NEW GAME forgets the saved run
                gi[GI_FROML1] = 1;
                startFromMenu(1, lvl, tileT, pl, pli, en, eni, pr, pri, fx, fxi, it, iti, rp, lf, lfi, ob, obi, area, st, gf, gi,
                              rem, order, true, brain);
            }
            else if (s == 1) { setMode(gi, gf, M_CHARS); gi[GI_SEL] = gi[GI_FIGHTER]; }
            else if (s == 2) setMode(gi, gf, M_SELECT);
            else if (s == 3) { gi[GI_PREVMODE] = M_TITLE; setMode(gi, gf, M_OPTIONS); }
            else if (s == 4) { gi[GI_PREVMODE] = M_TITLE; setMode(gi, gf, M_CONTROLS); }
            else if (s == 5) setMode(gi, gf, M_SCORES);
            else gi[GI_MODE] = M_QUIT;
        }
        break;
    }
    case M_SELECT:
    {
        gf[G_TIME] += DT;
        gi[GI_SEL] = menuNav(keys, prev, gi[GI_SEL], NUM_LEVELS + 1, gf, gi, sfxQ);
        if (back) { setMode(gi, gf, M_TITLE); gi[GI_SEL] = 2 + titleOff(gi); }
        else if (ok)
        {
            int s = gi[GI_SEL];
            if (s == NUM_LEVELS) { setMode(gi, gf, M_TITLE); gi[GI_SEL] = 2 + titleOff(gi); }
            else if (s + 1 <= gi[GI_UNLOCK])
            {
                pushSfx(gi, sfxQ, S_SELECT);
                gi[GI_FROML1] = s == 0 ? 1 : 0;
                startFromMenu(s + 1, lvl, tileT, pl, pli, en, eni, pr, pri, fx, fxi, it, iti, rp, lf, lfi, ob, obi, area, st, gf, gi,
                              rem, order, true, brain);
            }
            else pushSfx(gi, sfxQ, S_CLICK);
        }
        break;
    }
    case M_OPTIONS:
    {
        gf[G_TIME] += DT;
        gi[GI_SEL] = menuNav(keys, prev, gi[GI_SEL], 5, gf, gi, sfxQ);
        int dirx = (pressed(keys, prev, K_RIGHT) ? 1 : 0) - (pressed(keys, prev, K_LEFT) ? 1 : 0);
        int s = gi[GI_SEL];
        if (dirx != 0)
        {
            if (s == 0 && gi[GI_PREVMODE] == M_TITLE) gi[GI_DIFF] = clampi(gi[GI_DIFF] + dirx, 0, 2);
            if (s == 1) gi[GI_MUSVOL] = clampi(gi[GI_MUSVOL] + dirx * 10, 0, 100);
            if (s == 2) gi[GI_SFXVOL] = clampi(gi[GI_SFXVOL] + dirx * 10, 0, 100);
            if (s <= 2) pushSfx(gi, sfxQ, S_MENU);
        }
        if (ok && s == 3)
        {
            if (gi[GI_PREVMODE] == M_TITLE)
            {
                brainReset(brain);
                saveBrain(brain);
                gf[G_NOTICE] = 2.0f;
                pushSfx(gi, sfxQ, S_SCREAM);
            }
            else pushSfx(gi, sfxQ, S_CLICK);
        }
        if (back || (ok && s == 4))
        {
            writeSave(gi, names, scores);
            int pm = gi[GI_PREVMODE];
            setMode(gi, gf, pm);
            gi[GI_SEL] = pm == M_TITLE ? 3 + titleOff(gi) : 2;
        }
        break;
    }
    case M_CONTROLS:
    {
        gf[G_TIME] += DT;
        if (back || ok)
        {
            int pm = gi[GI_PREVMODE];
            setMode(gi, gf, pm);
            gi[GI_SEL] = pm == M_TITLE ? 4 + titleOff(gi) : 3;
        }
        break;
    }
    case M_SCORES:
    {
        gf[G_TIME] += DT;
        if (back || ok) { setMode(gi, gf, M_TITLE); gi[GI_SEL] = 5 + titleOff(gi); }
        break;
    }
    case M_CHARS:
    {
        // LEFT/RIGHT (or UP/DOWN) browse, ENTER selects an owned fighter or asks to buy, ESC backs out.
        // GI_STEP = 1 while the "BUY ... ?" confirmation is open.
        gf[G_TIME] += DT;
        int f = gi[GI_SEL];
        if (gi[GI_STEP] == 0)
        {
            int dirx = (pressed(keys, prev, K_RIGHT) || pressed(keys, prev, K_DOWN) ? 1 : 0) -
                       (pressed(keys, prev, K_LEFT) || pressed(keys, prev, K_UP) ? 1 : 0);
            if (dirx != 0)
            {
                gi[GI_SEL] = (f + FT_COUNT + dirx) % FT_COUNT;
                gf[G_NOTICE] = 0;
                pushSfx(gi, sfxQ, S_MENU);
            }
            else if (back) { setMode(gi, gf, M_TITLE); gi[GI_SEL] = 1 + titleOff(gi); }
            else if (ok)
            {
                if (fighterOwned(gi, f))
                {
                    gi[GI_FIGHTER] = f;
                    writeSave(gi, names, scores);
                    pushSfx(gi, sfxQ, S_SELECT);
                }
                else if (gi[GI_COINS] >= fighterPrice(f)) { gi[GI_STEP] = 1; pushSfx(gi, sfxQ, S_MENU); }
                else { gf[G_NOTICE] = 1.6f; pushSfx(gi, sfxQ, S_CLICK); }
            }
        }
        else
        {
            if (back) { gi[GI_STEP] = 0; pushSfx(gi, sfxQ, S_MENU); }
            else if (ok && gi[GI_COINS] >= fighterPrice(f))
            {
                gi[GI_COINS] -= fighterPrice(f);
                gi[GI_OWNED] |= (1 << f);
                gi[GI_FIGHTER] = f;
                gi[GI_STEP] = 0;
                writeSave(gi, names, scores);
                pushSfx(gi, sfxQ, S_POWER);
            }
        }
        break;
    }
    case M_INTRO:
    {
        gf[G_TIME] += DT;
        if ((ok && gf[G_MODET] > 0.6f) || gf[G_MODET] > (gi[GI_LEVEL] == 5 ? 7.0f : 4.5f))
        {
            gi[GI_MODE] = M_PLAY;
            gf[G_FADE] = 1.0f;
            writeSave(gi, names, scores);       // the run record survives closing the window mid-stage
        }
        break;
    }
    case M_PLAY:
    {
        if (gf[G_MODET] > 0.2f && (pressed(keys, prev, K_PAUSE) || back || !gi[GI_FOCUS]))
        {
            pushSfx(gi, sfxQ, S_PAUSE);
            gi[GI_MODE] = M_PAUSE;
            gi[GI_SEL] = 0;
            gf[G_MODET] = 0;
            break;
        }
        int res = stepGame(keys, prev, pl, pli, en, eni, pr, pri, fx, fxi, it, iti, rp, lf, lfi, ob, obi, area, st, gf, gi, sfxQ,
                           lvl, tileT, rem, order, brain);
        if (gi[GI_ARENA]) gi[GI_BOSSSEEN] |= 1 << gi[GI_LEVEL];     // the level-select card now names the boss
        if (res == 1)
        {
            awardLevelBonuses(gf, gi);
            recordClear(gf, gi);
            applyClearUnlocks(gi);
            gi[GI_RUNLV] = gi[GI_LEVEL] == 5 ? 0 : (gi[GI_LEVEL] == 3 ? 4 : gi[GI_LEVEL] + 1);
            gi[GI_RUNSCORE] = gi[GI_SCORE];
            if (gi[GI_LEVEL] != 5) brainLevelClear(brain);   // it studies every run you finish
            writeSave(gi, names, scores);
            pushSfx(gi, sfxQ, gi[GI_LEVEL] >= 4 ? S_VICTORY : S_CLEAR);
            setMode(gi, gf, M_CLEAR);
            gf[G_TALLY] = 0;
        }
        else if (res == 2)
        {
            abandonFight(gi, brain);
            writeSave(gi, names, scores);           // keep the coins earned this run
            pushSfx(gi, sfxQ, S_GAMEOVER);
            setMode(gi, gf, M_GAMEOVER);
        }
        break;
    }
    case M_PAUSE:
    {
        gi[GI_SEL] = menuNav(keys, prev, gi[GI_SEL], 5, gf, gi, sfxQ);
        // Enter belongs to the menu here (it is also the pause key in play): only P / Esc resume
        bool resumeKey = (pressed(keys, prev, K_PAUSE) && !keys[K_CONFIRM]) || back;
        if (resumeKey && gf[G_MODET] > 0.2f)
        {
            pushSfx(gi, sfxQ, S_PAUSE);
            gi[GI_MODE] = M_PLAY;
            gf[G_MODET] = 0.3f;
            break;
        }
        if (ok)
        {
            int s = gi[GI_SEL];
            pushSfx(gi, sfxQ, S_SELECT);
            if (s == 0) { gi[GI_MODE] = M_PLAY; gf[G_MODET] = 0.3f; }
            else if (s == 1)
            {
                abandonFight(gi, brain);
                gi[GI_SCORE] = gi[GI_SCORE0];
                gi[GI_RUNDEATHS]++;            // a restart counts as a death for the no-death bonus
                startFromMenu(gi[GI_LEVEL], lvl, tileT, pl, pli, en, eni, pr, pri, fx, fxi, it, iti, rp, lf, lfi, ob, obi, area, st,
                              gf, gi, rem, order, false, brain);
            }
            else if (s == 2) { gi[GI_PREVMODE] = M_PAUSE; setMode(gi, gf, M_OPTIONS); }
            else if (s == 3) { gi[GI_PREVMODE] = M_PAUSE; setMode(gi, gf, M_CONTROLS); }
            else { abandonFight(gi, brain); writeSave(gi, names, scores); setMode(gi, gf, M_TITLE); }
        }
        break;
    }
    case M_CLEAR:
    {
        gf[G_TIME] += DT;
        gf[G_TALLY] += DT;
        if (ok && gf[G_TALLY] < 2.2f) gf[G_TALLY] = 2.2f;
        else if (ok)
        {
            pushSfx(gi, sfxQ, S_SELECT);
            int lv = gi[GI_LEVEL];
            if (lv < 3 || lv == 4)
                startFromMenu(lv + 1, lvl, tileT, pl, pli, en, eni, pr, pri, fx, fxi, it, iti, rp, lf, lfi, ob, obi, area, st, gf, gi,
                              rem, order, false, brain);
            else if (lv == 3) setMode(gi, gf, M_VICTORY);
            else setMode(gi, gf, M_ENDING);
        }
        break;
    }
    case M_VICTORY:
    {
        gf[G_TIME] += DT;
        gi[GI_SEL] = menuNav(keys, prev, gi[GI_SEL], 2, gf, gi, sfxQ);
        if (ok && gf[G_MODET] > 1.0f)
        {
            pushSfx(gi, sfxQ, S_SELECT);
            if (gi[GI_SEL] == 0)
                startFromMenu(4, lvl, tileT, pl, pli, en, eni, pr, pri, fx, fxi, it, iti, rp, lf, lfi, ob, obi, area, st, gf, gi, rem,
                              order, false, brain);
            else { endRun(gi, names, scores); goToHighScoreOrTitle(gi, gf, scores, nameBuf); }
        }
        break;
    }
    case M_ENDING:
    {
        gf[G_TIME] += DT;
        if (ok && gf[G_MODET] > 1.2f) { endRun(gi, names, scores); goToHighScoreOrTitle(gi, gf, scores, nameBuf); }
        break;
    }
    case M_GAMEOVER:
    {
        // CONTINUE FROM STAGE n (default) restarts the same stage; QUIT TO TITLE ends the run (initials once)
        gf[G_TIME] += DT;
        gi[GI_SEL] = menuNav(keys, prev, gi[GI_SEL], 2, gf, gi, sfxQ);
        if (ok && gf[G_MODET] > 1.2f)
        {
            pushSfx(gi, sfxQ, S_SELECT);
            if (gi[GI_SEL] == 0)
            {
                gi[GI_CONTS]++;
                continueRun(gi[GI_LEVEL], gi[GI_SCORE0], lvl, tileT, pl, pli, en, eni, pr, pri, fx, fxi, it, iti, rp, lf, lfi,
                            ob, obi, area, st, gf, gi, rem, order, brain);
            }
            else { endRun(gi, names, scores); goToHighScoreOrTitle(gi, gf, scores, nameBuf); }
        }
        break;
    }
    case M_NAME:
    {
        gf[G_TIME] += DT;
        int p = gi[GI_NAMEPOS];
        if (pressed(keys, prev, K_UP)) { nameBuf[p] = nameBuf[p] == 'Z' ? 'A' : (char)(nameBuf[p] + 1); pushSfx(gi, sfxQ, S_MENU); }
        if (pressed(keys, prev, K_DOWN)) { nameBuf[p] = nameBuf[p] == 'A' ? 'Z' : (char)(nameBuf[p] - 1); pushSfx(gi, sfxQ, S_MENU); }
        if ((pressed(keys, prev, K_LEFT) || back) && p > 0) { gi[GI_NAMEPOS]--; pushSfx(gi, sfxQ, S_MENU); }
        if ((pressed(keys, prev, K_RIGHT) || ok) && gf[G_MODET] > 0.3f)
        {
            pushSfx(gi, sfxQ, S_SELECT);
            if (p < 2) gi[GI_NAMEPOS]++;
            else if (ok)
            {
                insertScore(gi[GI_NAMESLOT], nameBuf, gi[GI_SCORE], names, scores);
                writeSave(gi, names, scores);
                setMode(gi, gf, M_SCORES);
            }
        }
        break;
    }
    }
}

// ---------------------------------------------------------------- full-screen drawing
// Every screen is built from the same few pieces: a big title (TXT_L), one framed
// panel (drawBox), list rows with a highlight bar + cursor, and a footer strip with
// the key hints, so title / options / select / controls / scores / pause / game
// over / name entry / stage cards / clear / victory all look like one system.
enum MenuLayout { MENU_PITCH = 46, MENU_BAR_H = 36, FOOT_H = 60 };

void drawTitleBg(RenderWindow& win, Sprite& spr, Texture tex[])
{
    drawSub(win, spr, tex[TX_BGT], 0, 0, 288, 224, 0, 0, ART, ART);
}

// sub-screens push the city backdrop back so the panels read cleanly
void drawMenuBg(RenderWindow& win, Sprite& spr, Texture tex[])
{
    drawTitleBg(win, spr, tex);
    drawOverlay(win, spr, tex[TX_OVERLAY], OV_NAVY, 7, 0, 0, SCR_W, SCR_H);
}

void drawLogo(RenderWindow& win, Sprite& spr, Texture tex[], float cx, float y, int scale)
{
    Vector2u sz = tex[TX_LOGO].getSize();
    drawSub(win, spr, tex[TX_LOGO], 0, 0, (int)sz.x, (int)sz.y, (float)floor(cx - sz.x * scale / 2.0f), y, (float)scale,
            (float)scale);
}

// big screen title with a short rule underneath
void drawScreenTitle(RenderWindow& win, Sprite& spr, Texture tex[], const char* s, float y, int color)
{
    float cx = SCR_W / 2.0f;
    drawTextC(win, spr, tex[TX_FONT], s, cx, y, TXT_L, color);
    float w = (float)textW(s, TXT_L) + 64;
    drawRule(win, spr, tex[TX_HUD], (float)floor(cx - w / 2), y + 46, w);
}

// dark band across the bottom of the screen with one or two centred hint lines
void drawFooter(RenderWindow& win, Sprite& spr, Texture tex[], const char* line1, const char* line2)
{
    float y = SCR_H - FOOT_H;
    drawOverlay(win, spr, tex[TX_OVERLAY], OV_NAVY, 13, 0, y, SCR_W, FOOT_H);
    drawRule(win, spr, tex[TX_HUD], 0, y, SCR_W);
    if (line2 == 0 || line2[0] == '\0') drawTextC(win, spr, tex[TX_FONT], line1, SCR_W / 2.0f, y + 23, TXT_S, FC_GRAY);
    else
    {
        drawTextC(win, spr, tex[TX_FONT], line1, SCR_W / 2.0f, y + 12, TXT_S, FC_GRAY);
        drawTextC(win, spr, tex[TX_FONT], line2, SCR_W / 2.0f, y + 36, TXT_S, FC_GRAY + FONT_FADE);
    }
}

// narrow translucent band behind a single line of text (keeps it off busy art)
void drawRibbon(RenderWindow& win, Sprite& spr, Texture tex[], const char* s, float y, int color)
{
    float w = (float)textW(s, TXT_S) + 64;
    float x = (float)floor(SCR_W / 2.0f - w / 2);
    drawOverlay(win, spr, tex[TX_OVERLAY], OV_NAVY, 12, x, y, w, 30);
    drawRule(win, spr, tex[TX_HUD], x, y, w);
    drawRule(win, spr, tex[TX_HUD], x, y + 28, w);
    drawTextC(win, spr, tex[TX_FONT], s, SCR_W / 2.0f, y + 8, TXT_S, color);
}

// one list row: highlight bar + bobbing cursor when selected; text centred or left-aligned
void drawMenuRow(RenderWindow& win, Sprite& spr, Texture tex[], const char* s, bool sel, float px, float pw, float y,
                 int scale, bool centred, float t, int color)
{
    Texture& font = tex[TX_FONT];
    int th = 7 * scale;
    float ty = y + (MENU_BAR_H - th) / 2;
    if (sel) drawHighlight(win, spr, tex[TX_HUD], 0, px + 8, y, pw - 16);
    int col = sel ? FC_YELLOW : color;
    float tx = centred ? (float)floor(px + pw / 2 - textW(s, scale) / 2.0f) : px + 52;
    drawText(win, spr, font, s, tx, ty, scale, col);
    if (sel)
    {
        int bob = ((int)(t * 4)) % 2 ? scale : 0;
        float ax = centred ? tx - 10 * scale - bob : px + 22 - bob;
        drawText(win, spr, font, "&", ax, ty, scale, FC_CYAN);
    }
}

// a framed menu: panel sized to its content, rows centred
void drawMenuPanel(RenderWindow& win, Sprite& spr, Texture tex[], const char* items[], int n, int sel, float y, float w,
                   float t)
{
    float px = (float)floor(SCR_W / 2.0f - w / 2);
    float h = 16 + n * MENU_PITCH - (MENU_PITCH - MENU_BAR_H) + 16;
    drawBox(win, spr, tex, FS_MAIN, px, y, w, h, 13);
    for (int i = 0; i < n; i++)
        drawMenuRow(win, spr, tex, items[i], i == sel, px, w, y + 16 + i * MENU_PITCH, TXT_M, true, t, FC_WHITE);
}

// animated idle preview of a fighter, feet at (footX, footY). big = 1 card size, 2 detail size
// (Quinn's 24 px art at x4 / x8, the imported fighters at their native x1 / x2)
void drawFighterPreview(RenderWindow& win, Sprite& spr, Texture tex[], int f, float footX, float footY, int big, float t)
{
    if (f == FT_QUINN)
    {
        int sc = 4 * big;
        int fr = FR_IDLE + ((int)(t * 1.5f)) % 2;
        drawSub(win, spr, tex[TX_PLAYER], fr * 24, 0, 24, 24, (float)floor(footX) - 12 * sc, (float)floor(footY) - 24 * sc,
                (float)sc, (float)sc);
        return;
    }
    drawFighterFrame(win, spr, tex[fighterTex(f)], FF_IDLE + ((int)(t * 8)) % 6, FB_NORMAL, footX, footY, 1, big);
}

// coin counter badge, right-aligned at rx
void drawCoinBadge(RenderWindow& win, Sprite& spr, Texture tex[], int coins, float rx, float y)
{
    char b[16];
    intToStr(coins, b, 1);
    float w = 24 + 8 + textW(b, TXT_M) + 32;
    drawBox(win, spr, tex, FS_SLOT, rx - w, y, w, 48, 13);
    drawSub(win, spr, tex[TX_HUD], UI_COIN_X, UI_CHIP_Y, 12, 12, rx - w + 16, y + 12, UI_SC, UI_SC);
    drawText(win, spr, tex[TX_FONT], b, rx - w + 48, y + 14, TXT_M, FC_YELLOW);
}

// strips "BONUS: " / "FINAL: " from a level name
const char* shortLevelName(int lv)
{
    const char* s = levelName(lv);
    for (int i = 0; s[i] != '\0'; i++)
        if (s[i] == ':' && s[i + 1] == ' ') return s + i + 2;
    return s;
}

// a mini parallax view of a level (far + mid + near crops at x2) used by level select
void drawLevelPreview(RenderWindow& win, Sprite& spr, Texture tex[], int lv, float x, float y)
{
    drawSub(win, spr, tex[layerTex(TX_FAR1, lv)], 36, 74, 208, 120, x, y, UI_SC, UI_SC);
    drawSub(win, spr, tex[layerTex(TX_MID1, lv)], 36, 74, 208, 120, x, y, UI_SC, UI_SC);
    drawSub(win, spr, tex[layerTex(TX_NEAR1, lv)], 36, 74, 208, 120, x, y, UI_SC, UI_SC);
}

// ---------------------------------------------------------------- level objects in the UI
// the three signature objects of a stage, in LEVEL_OBJECTS.md order
int stageObject(int lv, int k)
{
    return clampi((clampi(lv, 1, 5) - 1) * 3 + clampi(k, 0, 2), 0, LO_COUNT - 1);
}

const char* objectName(int kind)
{
    const char* n[15] = { "JACK-PAD", "FUSE BOX", "CINDER CRATE", "BUOY", "CRANE HOOK", "BEACON", "MIST GEYSER",
                          "SLATE SLAB", "BRIAR WHEEL", "PLASMA COIL", "SLAG DRUM", "TERMINAL", "GURNEY",
                          "CHANDELIER", "WISP LANTERN" };
    return n[clampi(kind, 0, 14)];
}

const char* objectHint(int kind)
{
    const char* h[15] = { "STEP ON: BIG LAUNCH", "BREAK IT: STUN + COIN", "SHAKES, FALLS, RETURNS",
                          "BOUNCES YOU AWAY", "RIDE THE PALLET", "CHECKPOINT", "UPDRAFT LIFTS YOU",
                          "CRUMBLES UNDERFOOT", "THORN TIPS HURT", "PRIMED: HARD LAUNCH", "BELT FLIPS: WATCH",
                          "HACK: COINS + SHIELD", "2 BOUNCES, THEN BREAKS", "STAND ON THE BRASS",
                          "CHECKPOINT + LIGHT" };
    return h[clampi(kind, 0, 14)];
}

const char* stageObjectLine(int lv)
{
    const char* l[5] = { "JACK-PADS ` FUSE BOXES ` CRATES", "BUOYS ` CRANE HOOKS ` BEACONS",
                         "GEYSERS ` SLABS ` BRIAR WHEELS", "COILS ` SLAG DRUMS ` TERMINALS",
                         "GURNEYS ` CHANDELIERS ` LANTERNS" };
    return l[clampi(lv, 1, 5) - 1];
}

// an object's representative frame standing on (footX, footY): x2 like the rest of the UI, x1 when x2
// would be taller than 64 px (beacon, hook, wheel)
void drawObjIcon(RenderWindow& win, Sprite& spr, Texture tex[], int kind, float footX, float footY)
{
    int rows[15] = { OS_JACK_Y, OS_FUSE_Y, OS_CRATE_Y, OS_BUOY_Y, OS_HOOK_Y, OS_BEACON_Y, OS_GEYSER_BASE_Y, OS_SLAB_Y,
                     OS_WHEEL_Y, OS_COIL_Y, OS_DRUM_Y, OS_TERMINAL_Y, OS_GURNEY_Y, OS_CHANDELIER_Y, OS_LANTERN_Y };
    int ws[15] = { OS_JACK_W, OS_FUSE_W, 16, OS_BUOY_W, OS_HOOK_W, OS_BEACON_W, OS_GEYSER_BASE_W, OS_SLAB_W,
                   OS_WHEEL_W, OS_COIL_W, 16, OS_TERMINAL_W, OS_GURNEY_W, OS_CHANDELIER_W, OS_LANTERN_W };
    int hs[15] = { OS_JACK_H, OS_FUSE_H, 16, OS_BUOY_H, OS_HOOK_H, OS_BEACON_H, OS_GEYSER_BASE_H, OS_SLAB_H,
                   OS_WHEEL_H, OS_COIL_H, 16, OS_TERMINAL_H, OS_GURNEY_H, OS_CHANDELIER_H, OS_LANTERN_H };
    int fr[15] = { 0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 1 };        // lit beacon / primed coil / lit lantern
    int k = clampi(kind, 0, 14);
    int sc = hs[k] * 2 <= 64 ? 2 : 1;
    drawSub(win, spr, tex[TX_OBJECTS], fr[k] * ws[k], rows[k], ws[k], hs[k], (float)floor(footX) - ws[k] * sc / 2,
            (float)floor(footY) - hs[k] * sc, (float)sc, (float)sc);
}

// ---------------------------------------------------------------- stage-facing UI pieces
// the boss waiting at the end of a stage (-1: stage 1 ends at the exit gate)
int stageBossType(int lv)
{
    if (lv == 2) return ET_BULL;
    if (lv == 3) return ET_REAPER;
    if (lv == 4) return ET_BOSS;
    if (lv == 5) return ET_MIND;
    return -1;
}

bool stageCleared(int gi[], int lv)
{
    return gi[GI_BEST1 + lv - 1] > 0 || (lv < 5 && lv < gi[GI_UNLOCK]);
}

bool bossReached(int gi[], int lv)
{
    return (gi[GI_BOSSSEEN] & (1 << lv)) != 0 || gi[GI_BEST1 + lv - 1] > 0;
}

// one row of the stage's own ground tiles at x2 along the bottom of a preview
void drawStageFloor(RenderWindow& win, Sprite& spr, Texture tex[], int lv, float x, float y, int w)
{
    int ids[5] = { T_STEEL_TOP, T_DECK_TOP, T_ROCK_TOP, T_LAB_TOP, T_WARD_TOP };
    int id = ids[clampi(lv, 1, 5) - 1];
    for (int k = 0; k * 32 < w; k++)
        drawSub(win, spr, tex[TX_TILES], (id % 16) * 16, (id / 16) * 16, 16, 16, x + k * 32, y, UI_SC, UI_SC);
}

// the stage boss standing on (footX, footY), facing left, sized for a preview card
void drawBossPreview(RenderWindow& win, Sprite& spr, Texture tex[], int type, float footX, float footY, float t)
{
    if (type == ET_BULL || type == ET_REAPER)
    {
        Texture& bt = tex[type == ET_BULL ? TX_BULL : TX_REAPER];
        int cols = type == ET_BULL ? BULL_COLS : REAP_COLS;
        int nfr = type == ET_BULL ? BULL_FRAMES : REAP_FRAMES;
        int rows = (nfr + cols - 1) / cols;
        Vector2u sz = bt.getSize();
        int fw = (int)sz.x / cols, fh = (int)sz.y / (2 * rows);
        int fr = type == ET_BULL ? BF_IDLE : RPF_IDLE + ((int)(t * 4)) % 3;
        drawSub(win, spr, bt, (fr % cols) * fw, (fr / cols) * fh, fw, fh, (float)floor(footX) + fw / 2,
                (float)floor(footY) - fh, -1, 1);
        return;
    }
    int tx, fw, fh;
    enemyFrameInfo(type, tx, fw, fh);
    drawSub(win, spr, tex[tx], 0, fh, fw, fh, (float)floor(footX) - fw, (float)floor(footY) - fh * 2, UI_SC, UI_SC);
}

// the stage's hostile quota as enemy icons (x2) with counts, centred on cx
void drawQuotaRow(RenderWindow& win, Sprite& spr, Texture tex[], int lv, int diff, float cx, float baseY)
{
    int rem[ET_COUNT], order[MAX_ORDER], g[GI_COUNT];
    for (int k = 0; k < GI_COUNT; k++) g[k] = 0;
    g[GI_DIFF] = diff;
    setupSpawner(lv, rem, order, g);
    int n = g[GI_ORDERN];
    float wsum = 0;
    for (int k = 0; k < n; k++)
    {
        int tx, fw, fh;
        enemyFrameInfo(order[k], tx, fw, fh);
        char b[8];
        b[0] = 'X';
        intToStr(rem[order[k]], b + 1, 1);
        wsum += fw * 2 + 6 + textW(b, TXT_S) + 28;
    }
    float x = (float)floor(cx - (wsum - 28) / 2);
    for (int k = 0; k < n; k++)
    {
        int tx, fw, fh;
        enemyFrameInfo(order[k], tx, fw, fh);
        drawSub(win, spr, tex[tx], 0, 0, fw, fh, x, baseY - fh * 2, UI_SC, UI_SC);
        char b[8];
        b[0] = 'X';
        intToStr(rem[order[k]], b + 1, 1);
        drawText(win, spr, tex[TX_FONT], b, x + fw * 2 + 6, baseY - 16, TXT_S, FC_WHITE);
        x += fw * 2 + 6 + textW(b, TXT_S) + 28;
    }
}

void secondsToStr(int s, char* out)
{
    out[0] = '\0';
    if (s <= 0) { strCopy(out, "--:--"); return; }
    timeToStr((float)s, out);
}

void drawScreens(RenderWindow& win, Sprite& spr, Texture tex[], float pl[], int pli[], float gf[], int gi[],
                 char names[][4], int scores[], char nameBuf[], float brain[])
{
    Texture& font = tex[TX_FONT];
    Texture& hud = tex[TX_HUD];
    int mode = gi[GI_MODE];
    float t = gf[G_TIME];
    float cx = SCR_W / 2.0f;
    char b[96];
    if (mode == M_TITLE)
    {
        drawTitleBg(win, spr, tex);
        drawLogo(win, spr, tex, cx, 40, 3);
        drawRibbon(win, spr, tex, "A DETECTIVE STORY", 280, FC_CYAN);
        char cont[40];
        cont[0] = '\0';
        strAppend(cont, "CONTINUE - ");
        stageLabel(continueTarget(gi), cont + 11);
        const char* items[8] = { cont, "NEW GAME", "CHARACTERS", "LEVEL SELECT", "OPTIONS", "CONTROLS", "HIGH SCORES", "QUIT" };
        if (titleOff(gi)) drawMenuPanel(win, spr, tex, items, 8, gi[GI_SEL], 308, 480, t);    // ends at y 698
        else
        {
            items[1] = "START GAME";
            drawMenuPanel(win, spr, tex, items + 1, 7, gi[GI_SEL], 330, 440, t);
        }
        drawCoinBadge(win, spr, tex, gi[GI_COINS], SCR_W - 24, 24);
        b[0] = '\0';
        strAppend(b, "DIFFICULTY: ");
        strAppend(b, diffName(gi[GI_DIFF]));
        if (brain[BR_GEN] > 0) { strAppend(b, "  `  THE MIND: GEN "); appendInt(b, (int)brain[BR_GEN], 1); }
        strAppend(b, "  `  ");
        strAppend(b, fighterName(gi[GI_FIGHTER]));
        drawRibbon(win, spr, tex, b, titleOff(gi) ? 716 : 692, FC_WHITE);
        drawFooter(win, spr, tex, "ARROWS/WASD MOVE  `  ENTER/J SELECT  `  ESC QUIT",
                   "CS-1002 PROGRAMMING FUNDAMENTALS  `  FALL 2026");
    }
    else if (mode == M_CHARS)
    {
        drawMenuBg(win, spr, tex);
        drawScreenTitle(win, spr, tex, "CHARACTERS", 36, FC_YELLOW);
        drawCoinBadge(win, spr, tex, gi[GI_COINS], SCR_W - 24, 24);
        int sel = gi[GI_SEL];
        // ---- the roster: one card per fighter with an animated idle preview (Cao Cao: premium WARLORD card)
        float cg = 12, ch = 214, cy = 112;
        float cw = (float)(((1028 - (FT_COUNT - 1) * (int)cg) / FT_COUNT) / 2 * 2);
        float cx0 = (float)floor((SCR_W - (FT_COUNT * cw + (FT_COUNT - 1) * cg)) / 2);
        for (int f = 0; f < FT_COUNT; f++)
        {
            float x = cx0 + f * (cw + cg);
            bool on = f == sel;
            bool owned = fighterOwned(gi, f);
            bool premium = f == FT_CAOCAO;
            drawOverlay(win, spr, tex[TX_OVERLAY], OV_NAVY, 13, x + 4, cy + 4, cw - 8, ch - 8);
            if (premium) drawOverlay(win, spr, tex[TX_OVERLAY], OV_RED, 2, x + 4, cy + 4, cw - 8, ch - 8);
            if (on) drawOverlay(win, spr, tex[TX_OVERLAY], OV_GOLD, 2, x + 4, cy + 4, cw - 8, ch - 8);
            drawFighterPreview(win, spr, tex, f, x + cw / 2 - (premium ? 24 : 0), cy + 148, 1, t);
            if (!owned) drawOverlay(win, spr, tex[TX_OVERLAY], OV_NAVY, 9, x + 4, cy + 4, cw - 8, 146);
            drawFrame(win, spr, hud, on ? FS_GOLD : (premium ? FS_RED : FS_MAIN), x, cy, cw, ch);
            drawSub(win, spr, hud, f * 12, UI_SPECIAL_Y, 12, 12, x + 12, cy + 12, UI_SC, UI_SC);
            if (premium) drawText(win, spr, font, "WARLORD", x + 44, cy + 17, TXT_S, FC_ORANGE);
            drawTextC(win, spr, font, fighterName(f), x + cw / 2, cy + 158, TXT_S, on ? FC_YELLOW : (owned ? FC_WHITE : FC_GRAY));
            b[0] = '\0';
            if (gi[GI_FIGHTER] == f) drawTextC(win, spr, font, "IN USE", x + cw / 2, cy + 186, TXT_S, FC_GREEN);
            else if (owned) drawTextC(win, spr, font, "OWNED", x + cw / 2, cy + 186, TXT_S, FC_CYAN);
            else
            {
                appendInt(b, fighterPrice(f), 1);
                float w = 24 + 6 + textW(b, TXT_S);
                float lx = (float)floor(x + cw / 2 - w / 2);
                drawSub(win, spr, hud, UI_COIN_X, UI_CHIP_Y, 12, 12, lx, cy + 181, UI_SC, UI_SC);
                drawText(win, spr, font, b, lx + 30, cy + 186, TXT_S, gi[GI_COINS] >= fighterPrice(f) ? FC_YELLOW : FC_RED);
                drawSub(win, spr, hud, UI_LOCK_X, UI_MINI_Y, 8, 10, x + cw - 36, cy + 14, UI_SC, UI_SC);
            }
        }
        // ---- detail panel: big preview, blurb, live stat bars, what ENTER will do
        float px = cx0, py = 344, pw = FT_COUNT * cw + (FT_COUNT - 1) * cg, ph = 432;
        drawBox(win, spr, tex, FS_MAIN, px, py, pw, ph, 13);
        drawOverlay(win, spr, tex[TX_OVERLAY], OV_BLACK, 6, px + 24, py + 24, 360, ph - 48);
        drawFrame(win, spr, hud, FS_SLOT, px + 20, py + 20, 368, ph - 40);
        drawFighterPreview(win, spr, tex, sel, px + (sel == FT_CAOCAO ? 132 : 204), py + ph - 52, 2, t);   // his sword reaches right
        bool owned = fighterOwned(gi, sel);
        float rx = px + 420;
        drawText(win, spr, font, fighterName(sel), rx, py + 30, TXT_L, FC_YELLOW);
        const char* l1 = "THE DETECTIVE. LASER WHIP.";
        const char* l2 = "BALANCED IN EVERY WAY.";
        if (sel == FT_LIGER) { l1 = "FAST, JUMPS HIGHER."; l2 = "CYAN CLAW SLASH, LIGHTER BODY."; }
        if (sel == FT_BRILLANTE) { l1 = "GOLDEN KICKS HIT HARDER."; l2 = "TOUGH HIDE, SHORTER REACH."; }
        if (sel == FT_MEPISTO) { l1 = "VIOLET MAGIC ARC."; l2 = "+5 ROUNDS, CHEAP DOUBLE JUMPS."; }
        if (sel == FT_CAOCAO) { l1 = "WARLORD. LONG BLUE BLADE."; l2 = "SWORD-WAVE SHOTS, 110 HP."; }
        drawText(win, spr, font, l1, rx, py + 84, TXT_S, FC_CYAN);
        drawText(win, spr, font, l2, rx, py + 106, TXT_S, FC_CYAN);
        drawSub(win, spr, hud, clampi(sel, 0, 4) * 12, UI_SPECIAL_Y, 12, 12, rx, py + 134, UI_SC, UI_SC);
        b[0] = '\0';
        strAppend(b, "SPECIAL (E): ");
        strAppend(b, specialName(sel));
        drawText(win, spr, font, b, rx + 32, py + 136, TXT_S, FC_YELLOW);
        drawText(win, spr, font, specialDesc(sel), rx + 32, py + 160, TXT_S, FC_GRAY);
        const char* sn[4] = { "SPEED", "JUMP", "POWER", "TOUGH" };
        float sv[4] = { fighterRun(sel) / 1.2f, (float)fabs(fighterJumpV(sel)) / 18.0f, fighterMelee(sel) / 1.5f,
                        fighterMaxHP(sel) / fighterArmor(sel) / 120.0f };
        for (int k = 0; k < 4; k++)
        {
            float y = py + 196 + k * 32.0f;
            drawText(win, spr, font, sn[k], rx, y + 3, TXT_S, FC_GRAY);
            drawMeter(win, spr, hud, rx + 100, y, 300, true, sv[k], k == 2 ? BC_ORANGE : (k == 3 ? BC_GOLD : BC_CYAN));
        }
        drawRule(win, spr, hud, rx, py + 330, pw - 444);
        b[0] = '\0';
        int acol = FC_WHITE;
        if (gi[GI_FIGHTER] == sel) { strAppend(b, "IN USE"); acol = FC_GREEN; }
        else if (owned) { strAppend(b, "ENTER: PLAY AS "); strAppend(b, fighterName(sel)); }
        else if (gi[GI_COINS] >= fighterPrice(sel))
        {
            strAppend(b, "ENTER: BUY FOR ");
            appendInt(b, fighterPrice(sel), 1);
            strAppend(b, " COINS");
            acol = FC_YELLOW;
        }
        else
        {
            strAppend(b, "NEED ");
            appendInt(b, fighterPrice(sel) - gi[GI_COINS], 1);
            strAppend(b, " MORE COINS");
            acol = FC_RED;
        }
        if (!(gf[G_NOTICE] > 0 && ((int)(t * 8)) % 2)) drawText(win, spr, font, b, rx, py + 352, TXT_S, acol);
        drawText(win, spr, font, "COINS: DEFEAT ENEMIES, CLEAR STAGES", rx, py + 384, TXT_S, FC_GRAY + FONT_FADE);
        if (gi[GI_STEP] == 1)
        {
            // purchase confirmation
            drawOverlay(win, spr, tex[TX_OVERLAY], OV_BLACK, 9, 0, 0, SCR_W, SCR_H);
            float bw = 560, bh = 200, bx = (float)floor(cx - bw / 2), by = 330;
            drawBox(win, spr, tex, FS_GOLD, bx, by, bw, bh, 14);
            b[0] = '\0';
            strAppend(b, "BUY ");
            strAppend(b, fighterName(sel));
            strAppend(b, "?");
            drawTextC(win, spr, font, b, cx, by + 30, TXT_M, FC_YELLOW);
            b[0] = '\0';
            strAppend(b, "COST ");
            appendInt(b, fighterPrice(sel), 1);
            strAppend(b, "  `  YOU HAVE ");
            appendInt(b, gi[GI_COINS], 1);
            drawTextC(win, spr, font, b, cx, by + 86, TXT_S, FC_WHITE);
            drawRule(win, spr, hud, bx + 40, by + 120, bw - 80);
            drawTextC(win, spr, font, "ENTER YES  `  ESC NO", cx, by + 144, TXT_S, FC_CYAN);
        }
        drawFooter(win, spr, tex, "LEFT/RIGHT CHOOSE  `  ENTER SELECT / BUY  `  ESC BACK", "");
    }
    else if (mode == M_SELECT)
    {
        drawMenuBg(win, spr, tex);
        drawScreenTitle(win, spr, tex, "LEVEL SELECT", 56, FC_YELLOW);
        // one panel: stage list on the left, the stage card on the right, split by a rule
        float px = 72, py = 150, pw = 508, ph = 514;
        drawBox(win, spr, tex, FS_MAIN, px, py, SCR_W - 2 * px, ph, 13);
        drawSub(win, spr, hud, UI_DIV_X, UI_HL_Y + 12, 1, 1, px + pw + 4, py + 20, UI_SC, ph - 40);
        const char* tags[5] = { "1", "2", "3", "B", "F" };
        for (int i = 0; i <= NUM_LEVELS; i++)
        {
            float y = py + 22 + i * 74.0f;
            bool sel = gi[GI_SEL] == i;
            if (i == NUM_LEVELS)
            {
                drawMenuRow(win, spr, tex, "BACK", sel, px, pw, y, TXT_M, true, t, FC_WHITE);
                continue;
            }
            bool locked = i + 1 > gi[GI_UNLOCK];
            if (sel) drawHighlight(win, spr, hud, 0, px + 8, y, pw - 16);
            drawOverlay(win, spr, tex[TX_OVERLAY], OV_NAVY, 10, px + 20, y - 2, 40, 40);
            drawFrame(win, spr, hud, sel ? FS_GOLD : FS_SLOT, px + 16, y - 6, 48, 48);
            drawTextC(win, spr, font, tags[i], px + 40, y + 8, TXT_M, locked ? FC_GRAY : (i == 4 ? FC_RED : FC_CYAN));
            const char* nm = locked ? "LOCKED" : shortLevelName(i + 1);
            drawText(win, spr, font, nm, px + 80, y + 11, TXT_S, sel ? FC_YELLOW : (locked ? FC_GRAY : FC_WHITE));
            if (locked) drawSub(win, spr, hud, UI_LOCK_X, UI_MINI_Y, 8, 10, px + pw - 48, y + 8, UI_SC, UI_SC);
            else if (stageCleared(gi, i + 1)) drawSub(win, spr, hud, UI_STAR_X, UI_MINI_Y, 10, 10, px + pw - 50, y + 8, UI_SC, UI_SC);
        }
        // ---- the stage card: its own parallax + ground, its boss once reached, records and loot
        float qx = 596, qw = SCR_W - 72 - qx;
        int s = gi[GI_SEL];
        float ix = (float)floor(qx + (qw - 416) / 2), iy = py + 22;              // 416 x 240 preview
        if (s < NUM_LEVELS)
        {
            int lv = s + 1;
            bool locked = lv > gi[GI_UNLOCK];
            int boss = stageBossType(lv);
            drawLevelPreview(win, spr, tex, lv, ix, iy);
            drawStageFloor(win, spr, tex, lv, ix, iy + 208, 416);
            if (!locked) for (int k = 0; k < 3; k++) drawObjIcon(win, spr, tex, stageObject(lv, k), ix + 40 + k * 64, iy + 208);
            if (!locked && boss >= 0 && bossReached(gi, lv)) drawBossPreview(win, spr, tex, boss, ix + 290, iy + 208, t);
            if (locked)
            {
                drawOverlay(win, spr, tex[TX_OVERLAY], OV_NAVY, 13, ix, iy, 416, 240);
                drawSub(win, spr, hud, UI_LOCK_X, UI_MINI_Y, 8, 10, ix + 208 - 24, iy + 120 - 30, 6, 6);
            }
            drawFrame(win, spr, hud, FS_SLOT, ix - 4, iy - 4, 424, 248);
            float ty = iy + 258;
            b[0] = '\0';
            if (lv <= 3) { strAppend(b, "STAGE "); appendInt(b, lv, 1); }
            else strAppend(b, lv == 4 ? "BONUS STAGE" : "FINAL STAGE");
            drawText(win, spr, font, b, ix, ty, TXT_S, lv == 5 ? FC_RED : FC_CYAN);
            drawText(win, spr, font, locked ? "? ? ?" : shortLevelName(lv), ix, ty + 26, TXT_S, FC_WHITE);
            drawRule(win, spr, hud, ix, ty + 52, 416);
            const char* lab[4] = { "BOSS", "BEST", "COINS", "QUOTA" };
            for (int k = 0; k < 4; k++) drawText(win, spr, font, lab[k], ix, ty + 66 + k * 28.0f, TXT_S, FC_GRAY);
            drawText(win, spr, font, locked ? "OBJECTS: ? ? ?" : stageObjectLine(lv), ix, ty + 178, TXT_S, FC_CYAN);
            float vx = ix + 104;
            // boss
            if (boss < 0) drawText(win, spr, font, "NONE - REACH THE EXIT", vx, ty + 66, TXT_S, FC_WHITE);
            else if (!locked && bossReached(gi, lv)) drawText(win, spr, font, bossName(boss), vx, ty + 66, TXT_S, FC_RED);
            else drawText(win, spr, font, "? ? ?", vx, ty + 66, TXT_S, FC_RED);
            // best clear time + star
            char tb[16];
            secondsToStr(gi[GI_BEST1 + lv - 1], tb);
            bool clr = stageCleared(gi, lv);
            drawText(win, spr, font, tb, vx, ty + 94, TXT_S, clr ? FC_YELLOW : FC_GRAY);
            if (clr) drawSub(win, spr, hud, UI_STAR_X, UI_MINI_Y, 10, 10, vx + textW(tb, TXT_S) + 12, ty + 91, UI_SC, UI_SC);
            // coins on the map
            drawSub(win, spr, hud, UI_COIN_X, UI_CHIP_Y, 12, 12, vx, ty + 117, UI_SC, UI_SC);
            b[0] = '\0';
            appendInt(b, gi[GI_MAPCOIN1 + lv - 1], 1);
            strAppend(b, " ON THE MAP");
            drawText(win, spr, font, b, vx + 30, ty + 122, TXT_S, FC_YELLOW);
            // hostile quota
            int rq[ET_COUNT], oq[MAX_ORDER], gq[GI_COUNT];
            for (int k = 0; k < GI_COUNT; k++) gq[k] = 0;
            setupSpawner(lv, rq, oq, gq);
            b[0] = '\0';
            appendInt(b, remainingTotal(rq), 1);
            strAppend(b, " HOSTILES");
            if (locked) { b[0] = '\0'; strAppend(b, lv == 4 ? "BEAT STAGE 3 TO UNLOCK" : "CLEAR THE STAGE BEFORE"); }
            drawText(win, spr, font, b, vx, ty + 150, TXT_S, locked ? FC_GRAY : FC_WHITE);
        }
        else
        {
            drawOverlay(win, spr, tex[TX_OVERLAY], OV_BLACK, 8, ix, iy, 416, 240);
            drawFrame(win, spr, hud, FS_SLOT, ix - 4, iy - 4, 424, 248);
            drawTextC(win, spr, font, "RETURN TO THE TITLE", qx + qw / 2, iy + 113, TXT_S, FC_GRAY);
        }
        drawFooter(win, spr, tex, "UP/DOWN CHOOSE  `  ENTER PLAY  `  ESC BACK", "");
    }
    else if (mode == M_OPTIONS)
    {
        drawMenuBg(win, spr, tex);
        drawScreenTitle(win, spr, tex, "OPTIONS", 96, FC_YELLOW);
        float px = 176, py = 200, pw = SCR_W - 352;
        bool fromPause = gi[GI_PREVMODE] != M_TITLE;
        float ph = 16 + 5 * 60 - 28 + 16 + 56;
        drawBox(win, spr, tex, FS_MAIN, px, py, pw, ph, 13);
        const char* labels[5] = { "DIFFICULTY", "MUSIC VOLUME", "SFX VOLUME", "RESET AI BRAIN", "BACK" };
        for (int i = 0; i < 5; i++)
        {
            float y = py + 16 + i * 60.0f;
            bool sel = gi[GI_SEL] == i;
            bool disabled = (i == 0 || i == 3) && fromPause;
            drawMenuRow(win, spr, tex, labels[i], sel, px, pw, y, TXT_M, false, t, disabled ? FC_GRAY : FC_WHITE);
            float rx = px + pw - 40;
            float ty = y + 7;
            int vcol = disabled ? FC_GRAY : (sel ? FC_YELLOW : FC_WHITE);
            b[0] = '\0';
            if (i == 0) { strAppend(b, "{ "); strAppend(b, diffName(gi[GI_DIFF])); strAppend(b, " }"); }
            if (i == 1 || i == 2)
            {
                int v = i == 1 ? gi[GI_MUSVOL] : gi[GI_SFXVOL];
                strAppend(b, "{ ");
                appendInt(b, v, 1);
                strAppend(b, " }");
                drawMeter(win, spr, hud, rx - textW("{ 100 }", TXT_M) - 196, y + 8, 160, true, v / 100.0f,
                          sel ? BC_GOLD : BC_CYAN);
            }
            if (i == 3) { strAppend(b, "GEN "); appendInt(b, (int)brain[BR_GEN], 1); }
            if (b[0] != '\0') drawTextR(win, spr, font, b, rx, ty, TXT_M, vcol);
            if (disabled) drawSub(win, spr, hud, UI_LOCK_X, UI_MINI_Y, 8, 10, rx - textW(b, TXT_M) - 32, y + 8, UI_SC, UI_SC);
        }
        float ny = py + ph - 44;
        drawRule(win, spr, hud, px + 24, ny - 12, pw - 48);
        if (gf[G_NOTICE] > 0) drawTextC(win, spr, font, "THE MIND FORGETS EVERYTHING ABOUT YOU...", cx, ny + 4, TXT_S, FC_RED);
        else if (fromPause) drawTextC(win, spr, font, "DIFFICULTY AND AI RESET: TITLE MENU ONLY", cx, ny + 4, TXT_S, FC_GRAY);
        else if (gi[GI_SEL] == 3) drawTextC(win, spr, font, "ENTER WIPES WHAT THE HOLLOW MIND HAS LEARNED", cx, ny + 4, TXT_S, FC_GRAY);
        else drawTextC(win, spr, font, "SETTINGS ARE SAVED WHEN YOU LEAVE THIS SCREEN", cx, ny + 4, TXT_S, FC_GRAY);
        drawFooter(win, spr, tex, "UP/DOWN SELECT  `  LEFT/RIGHT CHANGE  `  ENTER CONFIRM  `  ESC BACK", "");
    }
    else if (mode == M_CONTROLS)
    {
        drawMenuBg(win, spr, tex);
        drawScreenTitle(win, spr, tex, "CONTROLS", 40, FC_YELLOW);
        const char* rows[13][2] = {
            { "MOVE", "LEFT/RIGHT  OR  A/D" },
            { "JUMP", "SPACE / K  (UP/W AWAY FROM LADDERS)" },
            { "DUCK / CRAWL", "DOWN / S  (HOLD + MOVE)" },
            { "DROP THROUGH", "DOWN + JUMP ON A PLATFORM" },
            { "CLIMB LADDER", "UP / DOWN ON A LADDER" },
            { "SWING VINE", "JUMP INTO IT, UP/DOWN CLIMB, JUMP OFF" },
            { "ATTACK", "J / Z / LEFT CTRL" },
            { "SWITCH WEAPON", "Q / TAB  OR  1 2 3" },
            { "DOUBLE JUMP", "JUMP IN MID-AIR (POWER-UP)" },
            { "PHASE DASH *", "L / SHIFT" },
            { "ARC LASH *", "HOLD ATTACK WITH WHIP, RELEASE" },
            { "SPECIAL", "E / X  -  FIGHTER SPECIAL (SEE CHARACTERS)" },
            { "PAUSE / RESUME", "P / ENTER / ESC  (ENTER SELECTS IN MENUS)" } };
        float px = 80, py = 118, pw = SCR_W - 160;
        float ph = 64 + 13 * 40 + 56;
        drawBox(win, spr, tex, FS_MAIN, px, py, pw, ph, 13);
        float c1 = px + 44, c2 = px + 350;
        drawText(win, spr, font, "ACTION", c1, py + 24, TXT_S, FC_GRAY);
        drawText(win, spr, font, "KEYS", c2, py + 24, TXT_S, FC_GRAY);
        drawRule(win, spr, hud, px + 24, py + 50, pw - 48);
        for (int i = 0; i < 13; i++)
        {
            float y = py + 60 + i * 40.0f;
            if (i % 2 == 0) drawHighlight(win, spr, hud, 2, px + 16, y + 2, pw - 32);
            drawText(win, spr, font, rows[i][0], c1, y + 11, TXT_S, FC_CYAN);
            drawText(win, spr, font, rows[i][1], c2, y + 11, TXT_S, FC_WHITE);
        }
        drawRule(win, spr, hud, px + 24, py + ph - 50, pw - 48);
        drawText(win, spr, font, "* PHASE DASH AND ARC LASH WORK IN THE BONUS AND FINAL STAGES", c1, py + ph - 34, TXT_S, FC_GRAY);
        drawFooter(win, spr, tex, "ENTER / ESC  BACK", "");
    }
    else if (mode == M_SCORES)
    {
        drawMenuBg(win, spr, tex);
        drawScreenTitle(win, spr, tex, "HIGH SCORES", 96, FC_YELLOW);
        float pw = 560, px = (float)floor(cx - pw / 2), py = 200;
        float ph = 64 + 5 * 60 + 12;
        drawBox(win, spr, tex, FS_MAIN, px, py, pw, ph, 13);
        float cR = px + 48, cN = px + 190, cS = px + pw - 48;
        drawText(win, spr, font, "RANK", cR, py + 24, TXT_S, FC_GRAY);
        drawText(win, spr, font, "NAME", cN, py + 24, TXT_S, FC_GRAY);
        drawTextR(win, spr, font, "SCORE", cS, py + 24, TXT_S, FC_GRAY);
        drawRule(win, spr, hud, px + 24, py + 50, pw - 48);
        const char* rk[5] = { "1ST", "2ND", "3RD", "4TH", "5TH" };
        for (int i = 0; i < 5; i++)
        {
            float y = py + 62 + i * 60.0f;
            if (i == 0) drawHighlight(win, spr, hud, 0, px + 8, y + 4, pw - 16);
            int col = i == 0 ? FC_YELLOW : (i < 3 ? FC_WHITE : FC_GRAY);
            drawText(win, spr, font, rk[i], cR, y + 10, TXT_M, i == 0 ? FC_YELLOW : FC_CYAN);
            drawText(win, spr, font, names[i], cN, y + 10, TXT_M, col);
            b[0] = '\0';
            appendInt(b, scores[i], 7);
            drawTextR(win, spr, font, b, cS, y + 10, TXT_M, col);
            if (i == 0) drawSub(win, spr, hud, UI_STAR_X, UI_MINI_Y, 10, 10, cN - 40, y + 10, UI_SC, UI_SC);
        }
        drawFooter(win, spr, tex, "ENTER / ESC  BACK", "");
    }
    else if (mode == M_INTRO)
    {
        drawOverlay(win, spr, tex[TX_OVERLAY], OV_BLACK, 15, 0, 0, SCR_W, SCR_H);
        int lv = gi[GI_LEVEL];
        int boss = stageBossType(lv);
        float pw = 880, px = (float)floor(cx - pw / 2);
        float ph = 500 + (lv == 5 ? 150 : 0) + 136 + 20;
        float py = (float)floor((SCR_H - FOOT_H - ph) / 2);
        drawBox(win, spr, tex, lv == 5 ? FS_RED : FS_MAIN, px, py, pw, ph, 10);
        b[0] = '\0';
        if (lv <= 3) { strAppend(b, "STAGE "); appendInt(b, lv, 1); }
        else strAppend(b, lv == 4 ? "BONUS STAGE" : "FINAL STAGE");
        drawTextC(win, spr, font, b, cx, py + 36, TXT_L, lv == 5 ? FC_RED : FC_YELLOW);
        drawTextC(win, spr, font, shortLevelName(lv), cx, py + 96, TXT_M, FC_WHITE);
        drawRule(win, spr, hud, px + 60, py + 138, pw - 120);
        const char* hint1 = "";
        const char* hint2 = "";
        if (lv == 1) { hint1 = "CRUMBLING GIRDERS DON'T WAIT. KEEP MOVING."; hint2 = "DEFEAT EVERY HOSTILE TO OPEN THE EXIT GATE."; }
        if (lv == 2) { hint1 = "WARRIOR SHIELDS STOP BULLETS - USE THE WHIP."; hint2 = "JUMP OVER THE SHOOTERS' LOW BOLTS."; }
        if (lv == 3) { hint1 = "WHIP THE THORN VINES. THEY GROW BACK!"; hint2 = "JUMP INTO HANGING VINES TO SWING ACROSS."; }
        if (lv == 4) { hint1 = "NEW: PHASE DASH (L/SHIFT) ` ARC LASH (HOLD ATTACK)"; hint2 = "BEWARE LIVE FLOORS, LASERS AND ACID GEL."; }
        if (lv == 5) { hint1 = "THE LIGHTS ARE OUT. YOUR FLASHLIGHT IS ALL YOU HAVE."; hint2 = "WRAITHS PHASE THROUGH WALLS. LOOK UP FOR LURKERS."; }
        drawTextC(win, spr, font, hint1, cx, py + 158, TXT_S, FC_CYAN);
        drawTextC(win, spr, font, hint2, cx, py + 184, TXT_S, FC_CYAN);
        // hostile quota as icons, then the boss tease
        drawTextC(win, spr, font, "HOSTILE QUOTA", cx, py + 222, TXT_S, FC_GRAY);
        drawQuotaRow(win, spr, tex, lv, gi[GI_DIFF], cx, py + 302);
        b[0] = '\0';
        int bcol = FC_RED;
        if (boss < 0) { strAppend(b, "THEN REACH THE EXIT GATE"); bcol = FC_GREEN; }
        else
        {
            strAppend(b, "THEN THE BOSS AWAITS: ");
            strAppend(b, bossReached(gi, lv) ? bossName(boss) : "? ? ?");
        }
        drawTextC(win, spr, font, b, cx, py + 312, TXT_S, bcol);
        drawTextC(win, spr, font, "CLEAR EVERY AREA - CLEARED AREAS STAY CLEAR", cx, py + 336, TXT_S, FC_GRAY);
        // the stage's three signature objects, with a one-line hint each
        drawRule(win, spr, hud, px + 60, py + 360, pw - 120);
        drawTextC(win, spr, font, "NEW HAZARDS", cx, py + 374, TXT_S, FC_ORANGE);
        for (int k = 0; k < 3; k++)
        {
            float colx = px + 40 + k * ((pw - 80) / 3) + (pw - 80) / 6;
            int kind = stageObject(lv, k);
            drawObjIcon(win, spr, tex, kind, colx, py + 462);
            drawTextC(win, spr, font, objectName(kind), colx, py + 470, TXT_S, FC_YELLOW);
            drawTextC(win, spr, font, objectHint(kind), colx, py + 494, TXT_S, FC_GRAY);
        }
        float sy = py + 520;
        if (lv == 5)
        {
            char l1[48], l2[48], l3[48];
            brainProfile(brain, l1, l2, l3);
            b[0] = '\0';
            strAppend(b, "THE HOLLOW MIND HAS STUDIED YOU  (GENERATION ");
            appendInt(b, (int)brain[BR_GEN], 1);
            strAppend(b, ")");
            drawOverlay(win, spr, tex[TX_OVERLAY], OV_RED, 2, px + 40, sy, pw - 80, 132);
            drawTextC(win, spr, font, b, cx, sy + 16, TXT_S, FC_RED);
            drawTextC(win, spr, font, l1, cx, sy + 50, TXT_S, FC_WHITE);
            drawTextC(win, spr, font, l2, cx, sy + 76, TXT_S, FC_WHITE);
            drawTextC(win, spr, font, l3, cx, sy + 102, TXT_S, FC_WHITE);
            sy += 150;
        }
        // the selected fighter
        drawRule(win, spr, hud, px + 60, sy, pw - 120);
        drawOverlay(win, spr, tex[TX_OVERLAY], OV_BLACK, 5, px + 40, sy + 14, 140, 108);
        drawFrame(win, spr, hud, FS_SLOT, px + 36, sy + 10, 148, 116);
        drawFighterPreview(win, spr, tex, gi[GI_FIGHTER], px + (gi[GI_FIGHTER] == FT_CAOCAO ? 92 : 110), sy + 118, 1, t);
        drawText(win, spr, font, "PLAYING AS", px + 212, sy + 22, TXT_S, FC_GRAY);
        drawText(win, spr, font, fighterName(gi[GI_FIGHTER]), px + 212, sy + 42, TXT_M, FC_YELLOW);
        drawSub(win, spr, hud, clampi(gi[GI_FIGHTER], 0, 4) * 12, UI_SPECIAL_Y, 12, 12, px + 212, sy + 70, UI_SC, UI_SC);
        b[0] = '\0';
        strAppend(b, "SPECIAL: ");
        strAppend(b, specialName(gi[GI_FIGHTER]));
        drawText(win, spr, font, b, px + 244, sy + 75, TXT_S, FC_CYAN);
        drawText(win, spr, font, specialDesc(gi[GI_FIGHTER]), px + 532, sy + 75, TXT_S, FC_GRAY);
        b[0] = '\0';
        strAppend(b, "LIVES X");
        appendInt(b, pli[PI_LIVES], 1);
        strAppend(b, "  `  SCORE ");
        appendInt(b, gi[GI_SCORE], 7);
        strAppend(b, "  `  ");
        strAppend(b, diffName(gi[GI_DIFF]));
        drawText(win, spr, font, b, px + 212, sy + 100, TXT_S, FC_WHITE);
        drawFooter(win, spr, tex, ((int)(t * 2)) % 2 ? "PRESS ENTER" : "", "");
    }
    else if (mode == M_PAUSE)
    {
        drawOverlay(win, spr, tex[TX_OVERLAY], OV_BLACK, 10, 0, 0, SCR_W, SCR_H);
        drawScreenTitle(win, spr, tex, "PAUSED", 196, FC_YELLOW);
        const char* items[5] = { "RESUME", "RESTART STAGE", "OPTIONS", "CONTROLS", "QUIT TO TITLE" };
        drawMenuPanel(win, spr, tex, items, 5, gi[GI_SEL], 290, 440, gf[G_MODET]);
        b[0] = '\0';
        strAppend(b, shortLevelName(gi[GI_LEVEL]));
        strAppend(b, "  `  ");
        timeToStr(gf[G_LTIME], b + strLen(b));
        drawRibbon(win, spr, tex, b, 562, FC_WHITE);
        drawFooter(win, spr, tex, "UP/DOWN SELECT  `  ENTER CONFIRM  `  P / ESC RESUME", "");
    }
    else if (mode == M_CLEAR)
    {
        drawOverlay(win, spr, tex[TX_OVERLAY], OV_BLACK, 12, 0, 0, SCR_W, SCR_H);
        int lv = gi[GI_LEVEL];
        int boss = stageBossType(lv);
        drawScreenTitle(win, spr, tex, lv == 4 ? "FOUNDRY DESTROYED!" : (lv == 5 ? "THE MIND IS SILENCED" : "STAGE CLEAR!"), 64,
                        FC_YELLOW);
        drawTextC(win, spr, font, shortLevelName(lv), cx, 136, TXT_S, FC_WHITE);
        // score breakdown: kills, boss, clear bonus, speed (stage 1), no-death (stage 3)
        int bossPts = 0;
        if (boss >= 0 && gi[GI_BOSSDEAD])
        {
            float w0, h0, hp0, c0;
            enemyStats(boss, w0, h0, hp0, bossPts, c0);
            if (bossPts > gi[GI_BONUS4]) bossPts = gi[GI_BONUS4];
        }
        const char* labels[5] = { "HOSTILES DEFEATED", "BOSS DEFEATED", "STAGE CLEAR BONUS", "SPEED BONUS", "NO-DEATH RUN BONUS" };
        int vals[5] = { gi[GI_BONUS4] - bossPts, bossPts, gi[GI_BONUS1], gi[GI_BONUS2], gi[GI_BONUS3] };
        bool show[5] = { true, boss >= 0, true, lv == 1, lv == 3 };
        int nrows = 0;
        for (int i = 0; i < 5; i++) if (show[i]) nrows++;
        float pw = 800, px = (float)floor(cx - pw / 2), py = 176;
        float ph = 24 + nrows * 52.0f + 70 + 34 + 34 + (lv == 1 ? 30 : 0) + (lv != 5 ? 30 : 0) + 12;
        drawBox(win, spr, tex, FS_MAIN, px, py, pw, ph, 13);
        float tl = gf[G_TALLY];
        int row = 0;
        for (int i = 0; i < 5; i++)
        {
            if (!show[i]) continue;
            if (tl < 0.35f + row * 0.35f) break;
            float y = py + 24 + row * 52.0f;
            if (row % 2 == 0) drawHighlight(win, spr, hud, 2, px + 16, y - 6, pw - 32);
            drawText(win, spr, font, labels[i], px + 40, y + 2, TXT_M, FC_CYAN);
            b[0] = '\0';
            appendInt(b, vals[i], 1);
            drawTextR(win, spr, font, b, px + pw - 40, y + 2, TXT_M, vals[i] > 0 ? FC_WHITE : FC_GRAY);
            row++;
        }
        float ty = py + 24 + nrows * 52.0f;
        if (tl > 2.0f)
        {
            drawRule(win, spr, hud, px + 24, ty - 12, pw - 48);
            drawText(win, spr, font, "TOTAL SCORE", px + 40, ty + 6, TXT_M, FC_YELLOW);
            b[0] = '\0';
            appendInt(b, gi[GI_SCORE], 7);
            drawTextR(win, spr, font, b, px + pw - 40, ty + 6, TXT_M, FC_YELLOW);
        }
        float iy2 = ty + 58;
        if (tl > 1.2f)
        {
            // time (and best) + coins earned this stage and the wallet total
            char tb[16];
            b[0] = '\0';
            strAppend(b, "TIME ");
            timeToStr(gf[G_LTIME], b + 5);
            strAppend(b, "  `  BEST ");
            secondsToStr(gi[GI_BEST1 + lv - 1], tb);
            strAppend(b, tb);
            strAppend(b, "  `  CONTINUES ");
            appendInt(b, gi[GI_CONTS], 1);
            drawTextC(win, spr, font, b, cx, iy2, TXT_S, FC_WHITE);
            b[0] = '\0';
            strAppend(b, "+");
            appendInt(b, gi[GI_COINS] - gi[GI_COINS0] > 0 ? gi[GI_COINS] - gi[GI_COINS0] : 0, 1);
            strAppend(b, " COINS THIS STAGE  `  WALLET ");
            appendInt(b, gi[GI_COINS], 1);
            float w = 30 + textW(b, TXT_S);
            float lx = (float)floor(cx - w / 2);
            drawSub(win, spr, hud, UI_COIN_X, UI_CHIP_Y, 12, 12, lx, iy2 + 29, UI_SC, UI_SC);
            drawText(win, spr, font, b, lx + 30, iy2 + 34, TXT_S, FC_YELLOW);
        }
        iy2 += 68;
        if (lv == 1 && tl > 1.5f)
        {
            drawTextC(win, spr, font, "SPEED BONUS: UNDER 1:00 / 0:45 / 0:30 = 500 / 1000 / 1200", cx, iy2, TXT_S, FC_GRAY);
            iy2 += 30;
        }
        if (lv != 5 && tl > 1.8f)
            drawTextC(win, spr, font, "...SOMETHING IN THE DARK WATCHED HOW YOU DID THAT.", cx, iy2, TXT_S, FC_RED);
        drawFooter(win, spr, tex, tl > 2.2f ? "PRESS ENTER TO CONTINUE" : "", "");
    }
    else if (mode == M_VICTORY)
    {
        drawMenuBg(win, spr, tex);
        float pw = 880, px = (float)floor(cx - pw / 2), py = 96, ph = 560;
        drawBox(win, spr, tex, FS_MAIN, px, py, pw, ph, 13);
        drawTextC(win, spr, font, "CASE CLOSED... ALMOST.", cx, py + 36, TXT_L, FC_YELLOW);
        drawRule(win, spr, hud, px + 60, py + 90, pw - 120);
        const char* story[6] = { "THE GEL SUPPLY LINES ARE CUT AND THE JUNGLE", "LAB IS ASHES. BUT ONE TRAIL STILL GLOWS:",
                                 "A FOUNDRY THAT ISN'T ON ANY CITY MAP...", "...AND BEYOND IT, AN ASYLUM THAT WATCHES BACK.",
                                 "THE BONUS STAGE IS NOW UNLOCKED.", "NEW ABILITIES: PHASE DASH AND ARC LASH." };
        for (int i = 0; i < 6; i++)
            drawTextC(win, spr, font, story[i], cx, py + 120 + i * 34.0f + (i >= 4 ? 20 : 0), TXT_S, i >= 4 ? FC_CYAN : FC_WHITE);
        b[0] = '\0';
        strAppend(b, "SCORE ");
        appendInt(b, gi[GI_SCORE], 7);
        strAppend(b, "  `  CONTINUES ");
        appendInt(b, gi[GI_CONTS], 1);
        drawTextC(win, spr, font, b, cx, py + 370, TXT_M, FC_YELLOW);
        drawRule(win, spr, hud, px + 60, py + 418, pw - 120);
        const char* items[2] = { "ENTER THE FOUNDRY", "FINISH HERE" };
        for (int i = 0; i < 2; i++)
            drawMenuRow(win, spr, tex, items[i], gi[GI_SEL] == i, px + 160, pw - 320, py + 446 + i * MENU_PITCH, TXT_M,
                        true, t, FC_WHITE);
        drawFooter(win, spr, tex, "UP/DOWN SELECT  `  ENTER CONFIRM", "");
    }
    else if (mode == M_ENDING)
    {
        drawMenuBg(win, spr, tex);
        float pw = 880, px = (float)floor(cx - pw / 2), py = 96, ph = 600;
        drawBox(win, spr, tex, FS_MAIN, px, py, pw, ph, 13);
        drawLogo(win, spr, tex, cx, py + 16, 2);
        drawRule(win, spr, hud, px + 60, py + 210, pw - 120);
        const char* story[4] = { "THE HOLLOW MIND GOES DARK - FOR NOW.", "IT REMEMBERS EVERYTHING YOU DID TONIGHT.",
                                 "NEXT TIME, IT WILL BE READY.", "THANK YOU FOR PLAYING!" };
        for (int i = 0; i < 4; i++)
            drawTextC(win, spr, font, story[i], cx, py + 250 + i * 40.0f + (i == 3 ? 24 : 0), TXT_S,
                      i == 3 ? FC_YELLOW : (i == 2 ? FC_RED : FC_WHITE));
        drawRule(win, spr, hud, px + 60, py + 450, pw - 120);
        b[0] = '\0';
        strAppend(b, "FINAL SCORE ");
        appendInt(b, gi[GI_SCORE], 7);
        strAppend(b, "  `  CONTINUES ");
        appendInt(b, gi[GI_CONTS], 1);
        drawTextC(win, spr, font, b, cx, py + 486, TXT_M, FC_YELLOW);
        b[0] = '\0';
        strAppend(b, "THE MIND  `  GENERATION ");
        appendInt(b, (int)brain[BR_GEN], 1);
        drawTextC(win, spr, font, b, cx, py + 540, TXT_S, FC_GRAY);
        drawFooter(win, spr, tex, gf[G_MODET] > 1.2f ? "PRESS ENTER" : "", "");
    }
    else if (mode == M_GAMEOVER)
    {
        drawOverlay(win, spr, tex[TX_OVERLAY], OV_BLACK, 13, 0, 0, SCR_W, SCR_H);
        drawScreenTitle(win, spr, tex, "GAME OVER", 220, FC_RED);
        bool mindLine = gi[GI_LEVEL] == 5 && gi[GI_ARENA];
        float pw = 640, px = (float)floor(cx - pw / 2), py = 300, ph = (mindLine ? 196.0f : 156.0f) + 120;
        drawBox(win, spr, tex, FS_RED, px, py, pw, ph, 13);
        b[0] = '\0';
        strAppend(b, "SCORE ");
        appendInt(b, gi[GI_SCORE], 7);
        drawTextC(win, spr, font, b, cx, py + 32, TXT_M, FC_YELLOW);
        drawRule(win, spr, hud, px + 40, py + 76, pw - 80);
        b[0] = '\0';
        strAppend(b, "REACHED ");
        strAppend(b, shortLevelName(gi[GI_LEVEL]));
        drawTextC(win, spr, font, b, cx, py + 100, TXT_S, FC_WHITE);
        if (mindLine) drawTextC(win, spr, font, "THE MIND LEARNED FROM YOUR DEFEAT.", cx, py + 140, TXT_S, FC_RED);
        float my = py + (mindLine ? 186.0f : 146.0f);
        char go[48];
        go[0] = '\0';
        strAppend(go, "CONTINUE FROM ");
        stageLabel(gi[GI_LEVEL], go + 14);
        const char* gitems[2] = { go, "QUIT TO TITLE" };
        for (int i = 0; i < 2; i++)
            drawMenuRow(win, spr, tex, gitems[i], gi[GI_SEL] == i, px + 60, pw - 120, my + i * MENU_PITCH, TXT_M, true, t,
                        FC_WHITE);
        drawFooter(win, spr, tex, gf[G_MODET] > 1.2f ? "UP/DOWN SELECT  `  ENTER CONFIRM" : "",
                   "CONTINUE: 3 LIVES, STAGE-START SCORE, COINS KEPT");
    }
    else if (mode == M_NAME)
    {
        drawMenuBg(win, spr, tex);
        drawScreenTitle(win, spr, tex, "NEW HIGH SCORE!", 96, FC_YELLOW);
        float pw = 600, px = (float)floor(cx - pw / 2), py = 196, ph = 380;
        drawBox(win, spr, tex, FS_MAIN, px, py, pw, ph, 13);
        b[0] = '\0';
        strAppend(b, "RANK ");
        appendInt(b, gi[GI_NAMESLOT] + 1, 1);
        strAppend(b, "  `  ");
        appendInt(b, gi[GI_SCORE], 7);
        drawTextC(win, spr, font, b, cx, py + 32, TXT_M, FC_WHITE);
        drawRule(win, spr, hud, px + 40, py + 78, pw - 80);
        drawTextC(win, spr, font, "ENTER YOUR INITIALS", cx, py + 100, TXT_S, FC_CYAN);
        for (int k = 0; k < 3; k++)
        {
            char one[2] = { nameBuf[k], '\0' };
            float bx = cx - 162 + k * 116;
            float by = py + 170;
            bool sel = gi[GI_NAMEPOS] == k;
            drawOverlay(win, spr, tex[TX_OVERLAY], OV_NAVY, 15, bx + 4, by + 4, 92, 104);
            if (sel) drawOverlay(win, spr, tex[TX_OVERLAY], OV_GOLD, 3, bx + 4, by + 4, 92, 104);
            drawFrame(win, spr, hud, sel ? FS_GOLD : FS_SLOT, bx, by, 100, 112);
            drawTextC(win, spr, font, one, bx + 50, by + 38, TXT_L, sel ? FC_YELLOW : FC_WHITE);
            if (sel)
            {
                char up[2] = { '^', '\0' };
                char dn[2] = { (char)127, '\0' };
                drawTextC(win, spr, font, up, bx + 50, by - 34, TXT_M, FC_CYAN);
                drawTextC(win, spr, font, dn, bx + 50, by + 122, TXT_M, FC_CYAN);
            }
        }
        drawFooter(win, spr, tex, "UP/DOWN LETTER  `  LEFT/RIGHT MOVE  `  ENTER OK", "");
    }
    (void)pl;
}

#endif
