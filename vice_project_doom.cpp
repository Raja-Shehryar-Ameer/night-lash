// ============================================================================
//  NIGHT LASH  -  a flip-screen action platformer
//  CS-1002 Programming Fundamentals project (SFML 2.6)
//
//  Build (Ubuntu, from this folder):
//      g++ -c vice_project_doom.cpp
//      g++ vice_project_doom.o -o vice-project-doom -lsfml-graphics -lsfml-audio -lsfml-window -lsfml-system
//      ./vice-project-doom
//
//  Rules followed: no global variables (every value lives inside main() and
//  is passed to functions), only the allowed SFML objects/functions, arrays +
//  functions + pointers only (no classes/structs/STL).
// ============================================================================
#include "src/menus.h"

void readInput(int keys[])
{
    keys[K_LEFT] = Keyboard::isKeyPressed(Keyboard::Left) || Keyboard::isKeyPressed(Keyboard::A);
    keys[K_RIGHT] = Keyboard::isKeyPressed(Keyboard::Right) || Keyboard::isKeyPressed(Keyboard::D);
    keys[K_UP] = Keyboard::isKeyPressed(Keyboard::Up) || Keyboard::isKeyPressed(Keyboard::W);
    keys[K_DOWN] = Keyboard::isKeyPressed(Keyboard::Down) || Keyboard::isKeyPressed(Keyboard::S);
    keys[K_JUMP] = Keyboard::isKeyPressed(Keyboard::Space) || Keyboard::isKeyPressed(Keyboard::K);
    keys[K_ATTACK] = Keyboard::isKeyPressed(Keyboard::J) || Keyboard::isKeyPressed(Keyboard::Z) ||
                     Keyboard::isKeyPressed(Keyboard::LControl);
    keys[K_SWITCH] = Keyboard::isKeyPressed(Keyboard::Q) || Keyboard::isKeyPressed(Keyboard::Tab);
    keys[K_W1] = Keyboard::isKeyPressed(Keyboard::Num1);
    keys[K_W2] = Keyboard::isKeyPressed(Keyboard::Num2);
    keys[K_W3] = Keyboard::isKeyPressed(Keyboard::Num3);
    keys[K_DASH] = Keyboard::isKeyPressed(Keyboard::L) || Keyboard::isKeyPressed(Keyboard::LShift) ||
                   Keyboard::isKeyPressed(Keyboard::RShift);
    keys[K_PAUSE] = Keyboard::isKeyPressed(Keyboard::P) || Keyboard::isKeyPressed(Keyboard::Enter);
    keys[K_BACK] = Keyboard::isKeyPressed(Keyboard::Escape) || Keyboard::isKeyPressed(Keyboard::BackSpace);
    keys[K_CONFIRM] = Keyboard::isKeyPressed(Keyboard::Enter) || Keyboard::isKeyPressed(Keyboard::Space);
    keys[K_SPECIAL] = Keyboard::isKeyPressed(Keyboard::E) || Keyboard::isKeyPressed(Keyboard::X);   // fighter special
}

bool loadTextures(Texture tex[])
{
    const char* files[TX_COUNT] = {
        "Data/Sprites/player.png", "Data/Sprites/whip.png", "Data/Sprites/crawler.png", "Data/Sprites/jumper.png",
        "Data/Sprites/insect.png", "Data/Sprites/leopard.png", "Data/Sprites/shooter.png", "Data/Sprites/warrior.png",
        "Data/Sprites/fish.png", "Data/Sprites/drone.png", "Data/Sprites/slime.png", "Data/Sprites/boss.png",
        "Data/Sprites/lurker.png", "Data/Sprites/wraith.png", "Data/Sprites/mind.png",
        "Data/Sprites/tiles.png", "Data/Sprites/tiles_dark.png", "Data/Sprites/items.png", "Data/Sprites/proj.png",
        "Data/Sprites/fx.png", "Data/Sprites/font.png", "Data/Sprites/hud.png", "Data/Sprites/overlay.png",
        "Data/Sprites/logo.png", "Data/Sprites/horror.png", "Data/Sprites/vignette.png", "Data/Sprites/fog.png",
        "Data/Backgrounds/bg_title.png",
        "Data/Backgrounds/far1.png", "Data/Backgrounds/far2.png", "Data/Backgrounds/far3.png", "Data/Backgrounds/far4.png",
        "Data/Backgrounds/far5.png", "Data/Backgrounds/mid1.png", "Data/Backgrounds/mid2.png", "Data/Backgrounds/mid3.png",
        "Data/Backgrounds/mid4.png", "Data/Backgrounds/mid5.png", "Data/Backgrounds/near1.png", "Data/Backgrounds/near2.png",
        "Data/Backgrounds/near3.png", "Data/Backgrounds/near4.png", "Data/Backgrounds/near5.png",
        "Data/Sprites/liger.png", "Data/Sprites/brillante.png", "Data/Sprites/mepisto.png", "Data/Sprites/bull.png",
        "Data/Sprites/reaper.png", "Data/Sprites/slash.png",
        "Data/Sprites/portraits.png", "Data/Sprites/caocao.png", "Data/Sprites/objects.png",
        "Data/Sprites/specials.png" };
    bool ok = true;
    for (int i = 0; i < TX_COUNT; i++)
        if (!tex[i].loadFromFile(files[i]))
        {
            cout << "ERROR: missing texture " << files[i] << endl;
            ok = false;
        }
    return ok;
}

void loadSounds(SoundBuffer buf[])
{
    const char* names[S_COUNT] = { "whip", "shoot", "click", "throw", "explode", "jump", "djump", "hurt", "ehit",
                                   "edie", "pickup", "health", "power", "crumble", "splash", "bolt", "fireball",
                                   "menu", "select", "pause", "check", "gate", "dash", "charged", "lash", "roar",
                                   "block", "vinecut", "grab", "zap", "growl", "clear", "gameover", "victory",
                                   "heart", "whisper", "scream", "thunder", "shriek", "creak", "soul",
                                   "tentacle", "blink", "coin" };
    for (int i = 0; i < S_COUNT; i++)
    {
        char path[64];
        strCopy(path, "Data/Audio/");
        strAppend(path, names[i]);
        strAppend(path, ".wav");
        if (!buf[i].loadFromFile(path)) cout << "ERROR: missing sound " << path << endl;
    }
}

// streamed music tracks (Ogg Vorbis, seamless loops; sources in CREDITS.md)
const char* musicFile(int track)
{
    const char* files[MU_COUNT] = { "Data/Audio/mus_title.ogg", "Data/Audio/mus_level1.ogg", "Data/Audio/mus_level2.ogg",
                                    "Data/Audio/mus_level3.ogg", "Data/Audio/mus_bonus.ogg", "Data/Audio/mus_boss.ogg",
                                    "Data/Audio/mus_ward.ogg", "Data/Audio/mus_mind.ogg" };
    return files[clampi(track, 0, MU_COUNT - 1)];
}

// switches the streamed music track only when it changes
void playMusic(Music& music, int& current, int track, int volume)
{
    if (track == current) return;
    music.stop();
    current = track;
    if (track == MU_NONE) return;
    if (music.openFromFile(musicFile(track)))
    {
        music.setLoop(true);
        music.setVolume((float)volume);
        music.play();
    }
}

int musicForMode(int gi[])
{
    int m = gi[GI_MODE];
    if (m == M_CLEAR || m == M_GAMEOVER || m == M_VICTORY) return MU_NONE;
    if (m == M_INTRO || m == M_PLAY || m == M_PAUSE ||
        ((m == M_OPTIONS || m == M_CONTROLS) && gi[GI_PREVMODE] == M_PAUSE))
    {
        int lv = gi[GI_LEVEL];
        if ((lv == 2 || lv == 3 || lv == 4) && gi[GI_ARENA] && !gi[GI_BOSSDEAD]) return MU_BOSS;   // boss arenas
        if (lv == 5) return (gi[GI_ARENA] && !gi[GI_BOSSDEAD]) ? MU_MIND : MU_WARD;
        return lv == 1 ? MU_L1 : lv == 2 ? MU_L2 : lv == 3 ? MU_L3 : MU_BONUS;
    }
    return MU_TITLE;
}

#ifndef NIGHTLASH_NO_MAIN
int main()
{
    srand((unsigned int)time(0));
    RenderWindow window(VideoMode(SCR_W, SCR_H), "NIGHT LASH", Style::Titlebar | Style::Close);
    window.setFramerateLimit(60);

    // ---------------------------------------------------------------- assets
    Texture tex[TX_COUNT];
    loadTextures(tex);
    Sprite spr;
    SoundBuffer sbuf[S_COUNT];
    loadSounds(sbuf);
    Sound voices[MAX_VOICES];
    int nextVoice = 0;
    Music music;
    int curMusic = MU_NONE;

    // ---------------------------------------------------------------- game state (all local)
    float pl[PF_COUNT] = { 0 };
    int pli[PI_COUNT] = { 0 };
    float en[MAX_EN][EF_COUNT] = { { 0 } };
    int eni[MAX_EN][EI_COUNT] = { { 0 } };
    float pr[MAX_PR][RF_COUNT] = { { 0 } };
    int pri[MAX_PR][RI_COUNT] = { { 0 } };
    float fx[MAX_FX][XF_COUNT] = { { 0 } };
    int fxi[MAX_FX][XI_COUNT] = { { 0 } };
    float it[MAX_IT][IF_COUNT] = { { 0 } };
    int iti[MAX_IT][II_COUNT] = { { 0 } };
    float rp[MAX_RP][OF_COUNT] = { { 0 } };
    float lf[MAX_LF][LF_COUNT] = { { 0 } };
    int lfi[MAX_LF][LI_COUNT] = { { 0 } };
    float ob[MAX_OB][OB_COUNT] = { { 0 } };
    int obi[MAX_OB][OBI_COUNT] = { { 0 } };
    int area[MAX_AREA][AR_COUNT] = { { 0 } };
    float st[MAX_ST][2] = { { 0 } };
    float gf[GF_COUNT] = { 0 };
    int gi[GI_COUNT] = { 0 };
    int rem[ET_COUNT] = { 0 };
    int order[MAX_ORDER] = { 0 };
    int sfxQ[MAX_SFXQ] = { 0 };
    int keys[K_COUNT] = { 0 };
    int prev[K_COUNT] = { 0 };
    char names[5][4];
    int scores[5];
    char nameBuf[4] = { 'A', 'A', 'A', '\0' };
    char** lvl = 0;
    float** tileT = 0;
    float* brain = new float[BR_SIZE];      // the Hollow Mind's learning brain (heap, freed at exit)

    loadSave(gi, names, scores);
    loadBrain(brain);
    gi[GI_MODE] = M_TITLE;
    gi[GI_FOCUS] = 1;
    gi[GI_LEVEL] = 1;
    gf[G_FADE] = 1.0f;
    pli[PI_LIVES] = 3;

    Clock clock;
    float acc = 0;
    Event ev;
    while (window.isOpen())
    {
        while (window.pollEvent(ev))
        {
            if (ev.type == Event::Closed) window.close();
            if (ev.type == Event::LostFocus) gi[GI_FOCUS] = 0;
            if (ev.type == Event::GainedFocus) gi[GI_FOCUS] = 1;
        }
        if (gi[GI_FOCUS]) readInput(keys);
        else for (int k = 0; k < K_COUNT; k++) keys[k] = 0;

        acc += clock.restart().asSeconds();
        if (acc > 0.1f) acc = 0.1f;                  // avoid a spiral after a stall
        int steps = 0;
        while (acc >= DT && steps < 5)
        {
            updateFlowModes(keys, prev, pl, pli, en, eni, pr, pri, fx, fxi, it, iti, rp, lf, lfi, ob, obi, area, st, gf, gi, sfxQ,
                            lvl, tileT, rem, order, names, scores, nameBuf, brain);
            for (int k = 0; k < K_COUNT; k++) prev[k] = keys[k];   // edges only fire once
            acc -= DT;
            steps++;
            if (gi[GI_MODE] == M_QUIT) break;
        }
        if (gi[GI_MODE] == M_QUIT) { window.close(); break; }

        // ---------------------------------------------------------- audio
        for (int k = 0; k < gi[GI_SFXN]; k++)
        {
            voices[nextVoice].setBuffer(sbuf[sfxQ[k]]);
            voices[nextVoice].setVolume((float)gi[GI_SFXVOL]);
            voices[nextVoice].play();
            nextVoice = (nextVoice + 1) % MAX_VOICES;
        }
        gi[GI_SFXN] = 0;
        int want = musicForMode(gi);
        playMusic(music, curMusic, want, gi[GI_MUSVOL]);
        music.setVolume((float)gi[GI_MUSVOL] * (gi[GI_MODE] == M_PAUSE ? 0.35f : 1.0f));   // duck while paused

        // ---------------------------------------------------------- render
        window.clear(Color(8, 6, 16));
        int m = gi[GI_MODE];
        bool inGame = m == M_PLAY || m == M_PAUSE || m == M_CLEAR || m == M_GAMEOVER ||
                      ((m == M_OPTIONS || m == M_CONTROLS) && gi[GI_PREVMODE] == M_PAUSE);
        if (inGame && lvl != 0)
        {
            drawWorld(window, spr, tex, lvl, tileT, pl, pli, en, eni, pr, pri, fx, fxi, it, iti, rp, lf, lfi, ob, obi, gf, gi);
            drawHud(window, spr, tex, pl, pli, en, eni, gf, gi, rem, area, brain);
        }
        if (m != M_PLAY) drawScreens(window, spr, tex, pl, pli, gf, gi, names, scores, nameBuf, brain);
        if (gf[G_FADE] > 0) drawOverlay(window, spr, tex[TX_OVERLAY], OV_BLACK, (int)(gf[G_FADE] * 15), 0, 0, SCR_W, SCR_H);
        window.display();
    }

    music.stop();
    freeLevel(lvl, tileT);
    delete[] brain;
    return 0;
}
#endif
