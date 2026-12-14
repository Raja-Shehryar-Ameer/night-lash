// ============================================================================
//  brain.h  -  the learning AI of THE HOLLOW MIND (final boss)
//
//  * Telemetry: while you play ANY level the brain records how you play
//    (weapon mix, time airborne, jump rate, preferred range, dashes, deaths).
//  * Q-learning: in the fight every decision is scored by what happened next
//    (damage dealt to you minus damage it took).  Q[state][action] is updated
//    online, so it adapts mid-fight.
//      state  = distance(3) x you-airborne(2) x your-weapon(3) x its-phase(3) = 54
//      action = spit, lunge, tentacles, rain, blink, summon, mirror, slam  = 8
//  * Dream training (Dyna-Q): after each level clear and after every fight it
//    rehearses offline against a model of YOU built from the telemetry plus
//    a replay of the real fight, then saves itself to Data/brain.txt.
//    Every fight increases its generation; exploration shrinks as it matures.
//  * Decisions are a cheap table lookup + softmax, so they are instant.
// ============================================================================
#ifndef NL_BRAIN_H
#define NL_BRAIN_H
#include "core.h"

void brainReset(float brain[])
{
    for (int i = 0; i < BR_SIZE; i++) brain[i] = 0;
}

bool loadBrain(float brain[])
{
    brainReset(brain);
    ifstream in("Data/brain.txt");
    if (!in) return false;
    char tag[16];
    int ver = 0, n = 0;
    // n == BR_SAVE_END - 1: a brain saved before TL_SPECIAL existed (the last telemetry slot); migrate it
    if (!(in >> tag >> ver >> n) || ver != 1 || (n != BR_SAVE_END && n != BR_SAVE_END - 1)) { brainReset(brain); return false; }
    for (int i = 0; i < n; i++)
    {
        float v;
        if (!(in >> v)) { brainReset(brain); return false; }
        if (v != v || v > 1e9f || v < -1e9f) v = 0;      // reject corrupt values
        int at = (n == BR_SAVE_END - 1 && i >= BR_TEL + TL_SPECIAL) ? i + 1 : i;
        brain[at] = v;
    }
    in.close();
    return true;
}

void saveBrain(float brain[])
{
    ofstream out("Data/brain.txt");
    if (!out) return;
    out << "NLBRAIN 1 " << (int)BR_SAVE_END << "\n";
    for (int i = 0; i < BR_SAVE_END; i++)
    {
        out << brain[i] << ((i + 1) % 16 == 0 ? "\n" : " ");
    }
    out << "\n";
    out.close();
}

float tel(float brain[], int k) { return brain[BR_TEL + k]; }

// player-profile features in 0..1
void brainFeatures(float brain[], float& fAir, float& fWhip, float& fGun, float& fNade, float& fFar, float& fJump)
{
    float t = tel(brain, TL_TIME) + 1.0f;
    fAir = clampf(tel(brain, TL_AIRT) / t * 2.0f, 0, 1);
    float uses = tel(brain, TL_WHIP) + tel(brain, TL_GUN) + tel(brain, TL_NADE) + 1.0f;
    fWhip = tel(brain, TL_WHIP) / uses;
    fGun = tel(brain, TL_GUN) / uses;
    fNade = tel(brain, TL_NADE) / uses;
    float dn = tel(brain, TL_DISTN);
    fFar = dn > 0 ? clampf((tel(brain, TL_DISTSUM) / dn - 120.0f) / 480.0f, 0, 1) : 0.5f;
    fJump = clampf(tel(brain, TL_JUMPS) / t / 1.2f, 0, 1);
}

int stateDist(int s) { return s / 18; }
int stateAir(int s) { return (s / 9) % 2; }
int stateWeapon(int s) { return (s / 3) % 3; }
int statePhase(int s) { return s % 3; }

int brainState(float dist, bool playerAir, int weapon, int phase)
{
    int d = dist < 220 ? 0 : (dist < 480 ? 1 : 2);
    return d * 18 + (playerAir ? 1 : 0) * 9 + clampi(weapon, 0, 2) * 3 + clampi(phase, 0, 2);
}

// how much this player leans on fighter specials (uses per minute / 6, in 0..1)
float brainSpecialRate(float brain[])
{
    float minutes = tel(brain, TL_TIME) / 60.0f + 1.0f;
    return clampf(tel(brain, TL_SPECIAL) / minutes / 6.0f, 0, 1);
}

// knowledge distilled from telemetry: which attack should work against THIS player
float brainPrior(float brain[], int s, int a)
{
    float fAir, fWhip, fGun, fNade, fFar, fJump;
    brainFeatures(brain, fAir, fWhip, fGun, fNade, fFar, fJump);
    float fSpec = brainSpecialRate(brain);
    int d = stateDist(s), air = stateAir(s), w = stateWeapon(s), ph = statePhase(s);
    float p = 0;
    switch (a)
    {
    case MA_SPIT:   p = 0.25f + (d == 2 ? 0.5f : 0) + 0.3f * fFar + 0.3f * fSpec; break;   // specials: keep away
    case MA_LUNGE:  p = 0.2f + (d <= 1 ? 0.5f : 0) + (air ? 0 : 0.3f) - 0.3f * fSpec; break;
    case MA_TENT:   p = 0.1f + (air ? 0 : 0.7f) + 0.4f * (1 - fAir); break;
    case MA_RAIN:   p = 0.1f + (air ? 0.7f : 0) + 0.5f * fAir + 0.3f * fJump; break;
    case MA_BLINK:  p = 0.15f + (d == 2 ? 0.5f : 0) + 0.4f * fGun; break;
    case MA_SUMMON: p = 0.2f + 0.25f * fWhip + (ph >= 1 ? 0.2f : -0.2f); break;
    case MA_MIRROR: p = 0.05f + (w == W_GUN ? 0.9f : 0) + 0.7f * fGun; break;
    case MA_WAVE:   p = 0.15f + (air ? 0 : 0.5f) + (d == 1 ? 0.2f : 0) + 0.2f * fNade; break;
    }
    return p * 0.6f;
}

float& brainQ(float brain[], int s, int a) { return brain[BR_Q + s * MA_COUNT + a]; }

float brainMaxQ(float brain[], int s)
{
    float m = brainQ(brain, s, 0);
    for (int a = 1; a < MA_COUNT; a++) if (brainQ(brain, s, a) > m) m = brainQ(brain, s, a);
    return m;
}

void brainUpdate(float brain[], int s, int a, float r, int s2, float alpha)
{
    float& q = brainQ(brain, s, a);
    q += alpha * (r + 0.5f * brainMaxQ(brain, s2) - q);
    q = clampf(q, -3, 3);
}

// fast runtime decision: Q + prior, anti-repetition, softmax whose temperature
// falls as the brain matures (generation) and as the fight gets desperate (phase)
int brainChoose(float brain[], int s, int wraithsAlive, bool mirrorUseful)
{
    float gen = brain[BR_GEN];
    float T = 0.45f / (1.0f + 0.4f * gen) + 0.08f;
    if (statePhase(s) == 2) T *= 0.6f;
    float score[MA_COUNT];
    float best = -1e9f;
    for (int a = 0; a < MA_COUNT; a++)
    {
        score[a] = brainQ(brain, s, a) + brainPrior(brain, s, a) + randf(-0.04f, 0.04f);
        if ((int)brain[BR_LAST1] == a) score[a] -= 0.45f;
        if ((int)brain[BR_LAST1] == a && (int)brain[BR_LAST2] == a) score[a] -= 1.0f;
        if (a == MA_SUMMON && wraithsAlive >= 2) score[a] -= 5.0f;
        if (a == MA_MIRROR && !mirrorUseful) score[a] -= 0.3f;
        if (score[a] > best) best = score[a];
    }
    float w[MA_COUNT];
    float sum = 0;
    for (int a = 0; a < MA_COUNT; a++)
    {
        w[a] = (float)exp((score[a] - best) / T);
        sum += w[a];
    }
    float pick = randf(0, sum);
    int chosen = MA_COUNT - 1;
    for (int a = 0; a < MA_COUNT; a++)
    {
        pick -= w[a];
        if (pick <= 0) { chosen = a; break; }
    }
    brain[BR_LAST2] = brain[BR_LAST1];
    brain[BR_LAST1] = (float)chosen;
    return chosen;
}

// close the previous decision window: reward = damage you took - damage it took
void brainCloseWindow(float brain[], int s2, float playerHP, float bossHP)
{
    if (brain[BR_W_ON] < 0.5f) return;
    int s = (int)brain[BR_W_S], a = (int)brain[BR_W_A];
    float dealt = brain[BR_W_PHP] - playerHP;
    float taken = brain[BR_W_BHP] - bossHP;
    if (dealt < 0) dealt = 0;
    if (taken < 0) taken = 0;
    float r = dealt / 25.0f - taken / 60.0f - 0.05f;
    brainUpdate(brain, s, a, r, s2, 0.35f);
    brain[BR_ATT + a] += 1;
    if (dealt > 0) { brain[BR_HIT + a] += 1; brain[BR_TEL + TL_HITS] += 1; }
    int m = (int)brain[BR_MEMN];
    if (m < BS_MEM)
    {
        brain[BR_MEM + m * 4 + 0] = (float)s;
        brain[BR_MEM + m * 4 + 1] = (float)a;
        brain[BR_MEM + m * 4 + 2] = r;
        brain[BR_MEM + m * 4 + 3] = (float)s2;
        brain[BR_MEMN] = (float)(m + 1);
    }
    brain[BR_DELTA] = r;
    brain[BR_W_ON] = 0;
}

void brainOpenWindow(float brain[], int s, int a, float playerHP, float bossHP)
{
    brain[BR_W_ON] = 1;
    brain[BR_W_S] = (float)s;
    brain[BR_W_A] = (float)a;
    brain[BR_W_PHP] = playerHP;
    brain[BR_W_BHP] = bossHP;
}

// risk the model assigns to an action given the player's habits (counter-attacks)
float brainCounterRisk(int s, int a)
{
    int w = stateWeapon(s), d = stateDist(s);
    float risk = 0;
    if (w == W_GUN && (a == MA_SPIT || a == MA_SUMMON || a == MA_TENT || a == MA_RAIN || a == MA_WAVE)) risk += 0.25f;
    if (w == W_WHIP && d == 0 && (a == MA_SPIT || a == MA_SUMMON || a == MA_MIRROR)) risk += 0.35f;
    if (w == W_NADE && a == MA_LUNGE) risk += 0.2f;
    if (w != W_GUN && a == MA_MIRROR) risk += 0.3f;
    return risk;
}

// Dyna-Q "dreaming": rehearse against the learned player model + replay memory
void brainDream(float brain[], int iters)
{
    int memN = (int)brain[BR_MEMN];
    for (int pass = 0; pass < 2 && memN > 0; pass++)
        for (int m = 0; m < memN; m++)
            brainUpdate(brain, (int)brain[BR_MEM + m * 4], (int)brain[BR_MEM + m * 4 + 1],
                        brain[BR_MEM + m * 4 + 2], (int)brain[BR_MEM + m * 4 + 3], 0.2f);
    for (int i = 0; i < iters; i++)
    {
        int s;
        if (memN > 0 && rand() % 2) s = (int)brain[BR_MEM + (rand() % memN) * 4];
        else s = rand() % BS_STATES;
        int a = rand() % MA_COUNT;
        float prior = clampf(brainPrior(brain, s, a) / 0.9f, 0.05f, 0.95f);
        float p = (brain[BR_HIT + a] + 2.0f * prior) / (brain[BR_ATT + a] + 4.0f);
        float r = (randf(0, 1) < p ? 1.0f : 0.0f) - brainCounterRisk(s, a) - 0.05f;
        // the player moves: distance / airborne change, weapon + phase persist
        int s2 = brainState(randf(0, 700), rand() % 2 == 0, stateWeapon(s), statePhase(s));
        brainUpdate(brain, s, a, r, s2, 0.12f);
    }
    brain[BR_TEL + TL_DREAMS] += (float)iters;
}

// called whenever a fight with the Mind ends (either side wins)
void brainEndFight(float brain[], bool playerWon)
{
    brainDream(brain, 1500);
    brain[BR_GEN] += 1;
    brain[BR_TEL + TL_FIGHTS] += 1;
    if (playerWon) brain[BR_TEL + TL_PWINS] += 1;
    brain[BR_MEMN] = 0;
    brain[BR_W_ON] = 0;
    saveBrain(brain);
}

// called on every level clear: it studies the run you just played
void brainLevelClear(float brain[])
{
    brain[BR_TEL + TL_CLEARS] += 1;
    brainDream(brain, 400);
    saveBrain(brain);
}

// older habits fade so it tracks how you play NOW
void brainDecayTelemetry(float brain[])
{
    int keep[6] = { TL_DEATHS, TL_CLEARS, TL_FIGHTS, TL_PWINS, TL_HITS, TL_DREAMS };
    for (int k = 0; k < TEL_COUNT; k++)
    {
        bool skip = false;
        for (int j = 0; j < 6; j++) if (keep[j] == k) skip = true;
        if (!skip) brain[BR_TEL + k] *= 0.85f;
    }
}

// telemetry sampling, once per gameplay step
void brainObserve(float brain[], float pl[], int pli[], float en[][EF_COUNT], int eni[][EI_COUNT])
{
    bool dead = pli[PI_STATE] == PS_DEAD;
    if (dead && brain[BR_PREVDEAD] < 0.5f) brain[BR_TEL + TL_DEATHS] += 1;
    brain[BR_PREVDEAD] = dead ? 1.0f : 0.0f;
    if (dead) return;
    brain[BR_TEL + TL_TIME] += DT;
    bool ground = pli[PI_GROUND] != 0 || pli[PI_STATE] == PS_CLIMB;
    if (!ground) brain[BR_TEL + TL_AIRT] += DT;
    if (pli[PI_CROUCH]) brain[BR_TEL + TL_CROUCHT] += DT;
    if (pl[P_ATK] > brain[BR_PREVATK] + 0.05f)
    {
        if (pli[PI_ATKTYPE] == W_WHIP) brain[BR_TEL + TL_WHIP] += 1;
        else if (pli[PI_ATKTYPE] == W_GUN) brain[BR_TEL + TL_GUN] += 1;
        else brain[BR_TEL + TL_NADE] += 1;
    }
    brain[BR_PREVATK] = pl[P_ATK];
    if (brain[BR_PREVG] > 0.5f && !ground && pl[P_VY] < -8) brain[BR_TEL + TL_JUMPS] += 1;
    brain[BR_PREVG] = ground ? 1.0f : 0.0f;
    if (pl[P_DASHT] > 0.17f) brain[BR_TEL + TL_DASH] += 1;
    if (pl[P_SPCD] > brain[BR_PREVSP] + 0.5f) brain[BR_TEL + TL_SPECIAL] += 1;      // a special was just used
    brain[BR_PREVSP] = pl[P_SPCD];
    // preferred engagement range: distance to the nearest hostile while one is near
    float pcx = pl[P_X] + pl[P_W] / 2, pcy = pl[P_Y] + pl[P_H] / 2;
    float best = 1e9f;
    for (int i = 0; i < MAX_EN; i++)
    {
        if (!eni[i][EI_ON]) continue;
        float dx = en[i][E_X] + en[i][E_W] / 2 - pcx, dy = en[i][E_Y] + en[i][E_H] / 2 - pcy;
        float d = sqrt(dx * dx + dy * dy);
        if (d < best) best = d;
    }
    if (best < 900)
    {
        brain[BR_TEL + TL_DISTSUM] += best;
        brain[BR_TEL + TL_DISTN] += 1;
    }
}

const char* mindActName(int a)
{
    switch (a)
    {
    case MA_SPIT: return "SOUL SPIT";
    case MA_LUNGE: return "LUNGE";
    case MA_TENT: return "TENTACLES";
    case MA_RAIN: return "SOUL RAIN";
    case MA_BLINK: return "BLINK STRIKE";
    case MA_SUMMON: return "SUMMON WRAITHS";
    case MA_MIRROR: return "MIRROR SHELL";
    case MA_WAVE: return "SLAM";
    }
    return "...";
}

// three short lines describing what it has learned about you
void brainProfile(float brain[], char l1[], char l2[], char l3[])
{
    float fAir, fWhip, fGun, fNade, fFar, fJump;
    brainFeatures(brain, fAir, fWhip, fGun, fNade, fFar, fJump);
    l1[0] = l2[0] = l3[0] = '\0';
    if (tel(brain, TL_TIME) < 5)
    {
        strCopy(l1, "IT HAS NOT STUDIED YOU YET.");
        strCopy(l2, "IT WILL LEARN FROM EVERY MOVE.");
        return;
    }
    if (fGun > fWhip && fGun > fNade) strCopy(l1, "YOU LEAN ON THE MAGNUM.");
    else if (fNade > fWhip) strCopy(l1, "YOU LOVE YOUR GRENADES.");
    else strCopy(l1, "YOU TRUST THE WHIP.");
    if (fAir > 0.45f || fJump > 0.5f) strCopy(l2, "YOU FIGHT FROM THE AIR.");
    else strCopy(l2, "YOU STAY ON THE GROUND.");
    strCopy(l3, fFar > 0.5f ? "YOU KEEP YOUR DISTANCE." : "YOU FIGHT UP CLOSE.");
}

#endif
