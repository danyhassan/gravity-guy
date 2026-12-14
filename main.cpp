#include "raylib.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace std;

namespace {
constexpr int SCREEN_W = 1280;
constexpr int SCREEN_H = 720;
constexpr float FLOOR_Y = 640.0f;
constexpr float CEILING_H = 64.0f;
constexpr float PLAYER_SPEED = 360.0f;
constexpr float GRAVITY = 2100.0f;
constexpr float PLAYER_W = 38.0f;
constexpr float PLAYER_H = 54.0f;
constexpr float CHUNK_W = 880.0f;
constexpr float BOSS_SURVIVE_SECONDS = 120.0f;

enum class Screen { Title, Playing, Paused, Settings, Shop, Leaderboard, HighScores, Story, GameOver };
enum class Mode { Runner, Solo, CoOp, Boss };

struct Runner {
    Rectangle body{};
    float vy = 0.0f;
    int gravity = 1;
    bool grounded = false;
    bool alive = true;
    bool controlled = true;
    float animation = 0.0f;
    float flipVerticalScale = 1.0f;
    float flipStartScale = 1.0f;
    float flipTargetScale = 1.0f;
    float flipTimer = 1.0f;
    float runSpeed = PLAYER_SPEED;
    Color tint = Color{177, 63, 73, 255};
    string name;
};

struct ScoreEntry {
    int distance = 0;
    string name;
};

struct Projectile {
    Vector2 position{};
    Vector2 velocity{};
    float radius = 9.0f;
};

struct Drone {
    Rectangle body{};
    float baseY = 0.0f;
    float phase = 0.0f;
    float bobSpeed = 1.0f;
    bool riftWisp = false;
};

struct Particle {
    Vector2 position{};
    Vector2 velocity{};
    float life = 0.0f;
    float maxLife = 0.0f;
    Color color = WHITE;
    float size = 3.0f;
};

struct Splatter {
    Vector2 position{};
    Vector2 velocity{};
    float scale = 1.0f;
    float rotation = 0.0f;
    float spin = 0.0f;
    float life = 0.0f;
    float maxLife = 0.0f;
    Color color = RED;
    int spriteIndex = 0;
};

const Color SKINS[] = {
    Color{255, 182, 71, 255}, Color{85, 194, 228, 255},
    Color{255, 112, 104, 255}, Color{153, 128, 236, 255},
    Color{86, 210, 151, 255}
};
const int SKIN_COSTS[] = {0, 100, 220, 380, 600};
const char* SKIN_NAMES[] = {"SOLAR", "CYBER", "NEON", "NOVA", "MINT"};
const Color DEEP_NAVY{12, 20, 35, 255};
const Color NAVY_SURFACE{25, 36, 50, 255};
const Color DARK_RED{78, 43, 43, 255};
const Color MUTED_RED{198, 87, 63, 255};
const Color PALE_ROSE{249, 237, 211, 255};
const Color DARK_BLUE{31, 53, 76, 255};
const Color BRIGHT_BLUE{93, 164, 190, 255};
const Color BRIGHT_RED{238, 117, 77, 255};
const Color SPRITE_GOLD{242, 177, 73, 255};
const Color PALE_GOLD{250, 220, 155, 255};

Screen screen = Screen::Title;
Screen settingsReturnScreen = Screen::Title;
Mode mode = Mode::Runner;
vector<Runner> players(4);
vector<Rectangle> platforms;
vector<Projectile> projectiles;
vector<Drone> drones;
vector<Particle> particles;
vector<Splatter> bloodSplatters;
vector<ScoreEntry> leaderboards[3];
float cameraX = 0.0f;
float nextChunkX = 1000.0f;
float gameTime = 0.0f;
float bossFireTimer = 1.2f;
float bossRotation = 0.0f;
float bossFrenzyTimer = 0.0f;
float deathSequenceTimer = 0.0f;
float speedSetting = 1.0f;
int difficulty = 0;
int backgroundStyle = 0;
int skinIndex = 0;
int skinSelection = 0;
unsigned int ownedSkins = 1;
int settingsSelection = 0;
int streak = 0;
int bestStreak = 0;
int totalXp = 0;
int roundDistance = 0;
int lastRoundXp = 0;
int roundBonusXp = 0;
int lastScore = 0;
int runNumber = 0;
bool darkMode = true;
bool soundEnabled = true;
vector<bool> flipPressed(4, false);
bool newRecord = false;
bool deathSequenceActive = false;
bool cheatInvincible = false;
bool cheatBoost = false;
bool partyMode = false;
string cheatBuffer;
string secretMessage;
float secretMessageTimer = 0.0f;
string playerName = "Runner";
int coopPlayerCount = 2;
float canvasScale = 1.0f;
float canvasOffsetX = 0.0f;
float canvasOffsetY = 0.0f;
string leaderboardNames[3] = {"EASY", "MEDIUM", "HARD"};
Sound musicSound{};
Sound flipSound{};
Sound hitSound{};
Sound scoreSound{};
Sound deathSound{};
bool audioReady = false;
Font uiFont{};
bool customUiFontLoaded = false;
vector<Texture2D> bloodSprites;
enum SpriteAssetIndex {
    SpritePlanetLarge,
    SpritePlanetDistant,
    SpriteFallingFlame,
    SpriteRunnerSheet,
    SpriteRiftWarden,
    SpriteDroneSheet,
    SpriteTerrainTiles,
    SpriteAssetCount
};
Texture2D spriteTextures[SpriteAssetCount]{};
const char* const spriteAssetPaths[SpriteAssetCount] = {
    "assets\\sprites\\planet_large.png",
    "assets\\sprites\\planet_distant_sheet.png",
    "assets\\sprites\\falling_flame.png",
    "assets\\sprites\\runner_sheet.png",
    "assets\\sprites\\rift_warden.png",
    "assets\\sprites\\drone_sheet.png",
    "assets\\sprites\\terrain_tiles.png"
};
const int spriteAssetWidths[SpriteAssetCount] = {1024, 256, 64, 384, 256, 128, 256};
const int spriteAssetHeights[SpriteAssetCount] = {512, 128, 64, 64, 256, 64, 64};
bool helpPopupOpen = false;

void LoadSpriteAsset(SpriteAssetIndex asset) {
    Texture2D texture = LoadTexture(spriteAssetPaths[asset]);
    if (texture.id == 0) {
        TraceLog(LOG_WARNING, "Could not load sprite: %s", spriteAssetPaths[asset]);
        return;
    }
    if (texture.width != spriteAssetWidths[asset] ||
        texture.height != spriteAssetHeights[asset]) {
        TraceLog(LOG_WARNING, "Sprite %s is %dx%d; expected %dx%d.",
                 spriteAssetPaths[asset], texture.width, texture.height,
                 spriteAssetWidths[asset], spriteAssetHeights[asset]);
        UnloadTexture(texture);
        return;
    }
    SetTextureFilter(texture, TEXTURE_FILTER_POINT);
    spriteTextures[asset] = texture;
}

void LoadPlanetSprites() {
    LoadSpriteAsset(SpritePlanetLarge);
    LoadSpriteAsset(SpritePlanetDistant);
}

void UnloadSpriteAssets() {
    for (Texture2D& texture : spriteTextures)
        if (texture.id != 0) UnloadTexture(texture);
}

bool DrawFrame(SpriteAssetIndex asset, int frameIndex, int frameCount,
               Rectangle destination, Vector2 origin, float rotation, Color tint,
               bool flipVertical = false) {
    const Texture2D& texture = spriteTextures[asset];
    if (texture.id == 0 || frameCount <= 0 || texture.width % frameCount != 0) return false;
    const int frameWidth = texture.width / frameCount;
    frameIndex = ((frameIndex % frameCount) + frameCount) % frameCount;
    Rectangle source = {static_cast<float>(frameIndex * frameWidth),
                        flipVertical ? static_cast<float>(texture.height) : 0.0f,
                        static_cast<float>(frameWidth),
                        flipVertical ? -static_cast<float>(texture.height)
                                     : static_cast<float>(texture.height)};
    DrawTexturePro(texture, source, destination, origin, rotation, tint);
    return true;
}

Font UiFont() {
    return IsFontValid(uiFont) ? uiFont : GetFontDefault();
}

void DrawGameText(const char* text, int x, int y, int size, Color color) {
    DrawTextEx(UiFont(), text, {static_cast<float>(x), static_cast<float>(y)},
               static_cast<float>(size), 0.7f, color);
}

#define DrawText DrawGameText

void DrawBoldText(const char* text, int x, int y, int size, Color color) {
    DrawText(text, x, y, size, color);
    DrawText(text, x + 1, y, size, color);
    DrawText(text, x, y + 1, size, color);
    DrawText(text, x + 1, y + 1, size, color);
}

void DrawEmphasizedText(const char* text, int x, int y, int size, Color color) {
    Color outline = darkMode ? Color{10, 22, 25, 255} : Color{245, 236, 216, 255};
    for (int offsetY = -1; offsetY <= 1; ++offsetY) {
        for (int offsetX = -1; offsetX <= 1; ++offsetX) {
            if (offsetX == 0 && offsetY == 0) continue;
            DrawText(text, x + offsetX, y + offsetY, size, outline);
        }
    }
    DrawBoldText(text, x, y, size, color);
}

const char* DifficultyName() {
    static const char* names[] = {"EASY", "MEDIUM", "HARD"};
    return names[difficulty];
}

void UpdateCanvasViewport() {
    float scaleX = static_cast<float>(GetScreenWidth()) / SCREEN_W;
    float scaleY = static_cast<float>(GetScreenHeight()) / SCREEN_H;
    canvasScale = min(scaleX, scaleY);
    canvasOffsetX = (GetScreenWidth() - SCREEN_W * canvasScale) * 0.5f;
    canvasOffsetY = (GetScreenHeight() - SCREEN_H * canvasScale) * 0.5f;
}

Vector2 CanvasMouse() {
    Vector2 mouse = GetMousePosition();
    return {(mouse.x - canvasOffsetX) / canvasScale, (mouse.y - canvasOffsetY) / canvasScale};
}

bool MouseClicked(Rectangle bounds) {
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
           CheckCollisionPointRec(CanvasMouse(), bounds);
}

void BeginVirtualCanvas() {
    Camera2D canvas{{canvasOffsetX, canvasOffsetY}, {0.0f, 0.0f}, 0.0f, canvasScale};
    BeginMode2D(canvas);
}

Color AccentColor() {
    static const Color darkColors[] = {
        BRIGHT_BLUE, BRIGHT_RED, PALE_GOLD
    };
    static const Color lightColors[] = {
        Color{47, 112, 96, 255}, Color{164, 83, 65, 255}, Color{140, 103, 47, 255}
    };
    return darkMode ? darkColors[difficulty] : lightColors[difficulty];
}

float BossX() {
    float approach = min(600.0f, gameTime * 5.0f);
    return players[0].body.x + 920.0f - approach;
}

void PlayCue(Sound sound) {
    if (audioReady && soundEnabled && sound.frameCount > 0) PlaySound(sound);
}

Wave MakeTone(float seconds, float frequency, float volume, bool melody) {
    const unsigned int rate = 22050;
    const unsigned int count = static_cast<unsigned int>(seconds * rate);
    float* samples = static_cast<float*>(MemAlloc(count * sizeof(float)));
    for (unsigned int i = 0; i < count; ++i) {
        float t = static_cast<float>(i) / rate;
        float note = frequency;
        if (melody) {
            const int beat = static_cast<int>(t * 2.0f) % 8;
            static const float scale[] = {1.0f, 1.25f, 1.5f, 1.25f, 1.12f, 1.5f, 1.68f, 1.5f};
            note *= scale[beat];
        }
        float envelope = melody ? 0.6f + 0.4f * sinf(t * 3.14159f) : 1.0f - t / seconds;
        samples[i] = volume * envelope *
            (sinf(2.0f * PI * note * t) + 0.22f * sinf(4.0f * PI * note * t));
    }
    Wave wave{count, rate, 32, 1, samples};
    return wave;
}

Sound CreateTone(float seconds, float frequency, float volume, bool melody) {
    Wave wave = MakeTone(seconds, frequency, volume, melody);
    Sound sound = LoadSoundFromWave(wave);
    UnloadWave(wave);
    return sound;
}

Sound CreateSpaceMusic() {
    const unsigned int rate = 22050;
    const float beatLength = 60.0f / 128.0f;
    const float barLength = beatLength * 4.0f;
    const float eighthLength = beatLength * 0.5f;
    const float duration = barLength * 8.0f;
    const unsigned int count = static_cast<unsigned int>(duration * rate);
    float* samples = static_cast<float*>(MemAlloc(count * sizeof(float)));
    static const float roots[] = {65.4f, 49.0f, 55.0f, 43.7f, 65.4f, 73.4f, 49.0f, 55.0f};
    static const float arpeggios[][8] = {
        {1.0f, 1.5f, 1.25f, 1.5f, 2.0f, 1.5f, 1.25f, 1.68f},
        {1.5f, 1.25f, 1.5f, 2.0f, 1.5f, 1.25f, 1.0f, 1.5f},
        {1.0f, 1.25f, 1.5f, 1.68f, 2.0f, 1.68f, 1.5f, 1.25f},
        {1.5f, 2.0f, 1.68f, 1.5f, 1.25f, 1.5f, 2.0f, 1.68f}
    };
    static const float theme[] = {
        2.0f, 1.5f, 1.68f, 1.5f, 1.25f, 1.5f, 2.0f, 1.68f,
        1.5f, 1.68f, 2.0f, 1.5f, 1.25f, 1.5f, 1.68f, 2.0f
    };
    float rootPhases[8] = {};
    for (int bar = 1; bar < 8; ++bar)
        rootPhases[bar] = rootPhases[bar - 1] + roots[bar - 1] * barLength;
    unsigned int noiseState = 0x4B1D5A73U;
    for (unsigned int i = 0; i < count; ++i) {
        float time = static_cast<float>(i) / rate;
        int bar = static_cast<int>(time / barLength) % 8;
        float root = roots[bar];
        float barTime = fmodf(time, barLength);
        float chordPhase = rootPhases[bar] + root * barTime;
        int step = static_cast<int>(barTime / eighthLength);
        float noteAge = fmodf(barTime, eighthLength);
        float noteAttack = min(1.0f, noteAge / 0.025f);
        float noteEnvelope = noteAttack * expf(-max(0.0f, noteAge - 0.025f) * 3.2f);
        float melodyFrequency = root * 4.0f * arpeggios[bar % 4][step];
        float melody = (sinf(2.0f * PI * melodyFrequency * noteAge) +
                        0.3f * sinf(4.0f * PI * melodyFrequency * noteAge) +
                        0.1f * sinf(6.0f * PI * melodyFrequency * noteAge)) * noteEnvelope;
        int beatInBar = static_cast<int>(barTime / beatLength);
        float themeAge = fmodf(barTime, beatLength);
        int themeStep = (bar * 4 + beatInBar) % 16;
        float themeEnvelope = min(1.0f, themeAge / 0.035f) * expf(-themeAge * 1.15f);
        float themeFrequency = root * 4.0f * theme[themeStep];
        float themeNote = (sinf(2.0f * PI * themeFrequency * themeAge) +
                           0.28f * sinf(4.0f * PI * themeFrequency * themeAge) +
                           0.1f * sinf(6.0f * PI * themeFrequency * themeAge)) * themeEnvelope;
        float pad = sinf(2.0f * PI * chordPhase * 2.0f) * 0.42f +
                    sinf(2.0f * PI * chordPhase * 2.5f) * 0.34f +
                    sinf(2.0f * PI * chordPhase * 3.0f) * 0.24f;
        float padSwell = 0.82f + 0.18f * sinf(2.0f * PI * time * 0.11f);
        float shimmerPhase = 2.0f * PI * chordPhase * 6.0f +
                             sinf(2.0f * PI * time * 0.17f) * 0.7f;
        float shimmer = sinf(shimmerPhase) * (0.5f + 0.5f * sinf(2.0f * PI * time * 0.09f));
        float beatPhase = fmodf(barTime, beatLength);
        float kick = 0.0f;
        if (beatInBar == 0 || beatInBar == 2) {
            float kickEnvelope = expf(-beatPhase * 17.0f);
            kick = sinf(2.0f * PI * (72.0f - min(beatPhase, 0.12f) * 230.0f) * beatPhase) *
                   kickEnvelope;
        }
        float snare = 0.0f;
        if (beatInBar == 1 || beatInBar == 3) {
            noiseState = noiseState * 1664525U + 1013904223U;
            float noise = static_cast<float>((noiseState >> 8) & 0xFFFFU) / 32767.5f - 1.0f;
            snare = noise * expf(-beatPhase * 32.0f);
        }
        noiseState = noiseState * 1664525U + 1013904223U;
        float hatNoise = static_cast<float>((noiseState >> 8) & 0xFFFFU) / 32767.5f - 1.0f;
        float hiHat = hatNoise * expf(-noteAge * 58.0f);
        float edgeFade = min(1.0f, min(time / 0.025f, (duration - time) / 0.025f));
        edgeFade = edgeFade * edgeFade * (3.0f - 2.0f * edgeFade);
        samples[i] = edgeFade * (pad * padSwell * 0.1f + melody * 0.16f +
                                 themeNote * 0.1f + sinf(2.0f * PI * chordPhase) * 0.12f +
                                 kick * 0.2f + snare * 0.045f + hiHat * 0.018f +
                                 shimmer * 0.035f);
    }
    Wave wave{count, rate, 32, 1, samples};
    Sound sound = LoadSoundFromWave(wave);
    UnloadWave(wave);
    return sound;
}

Sound CreateDeathSound() {
    const unsigned int rate = 22050;
    const float duration = 1.45f;
    const unsigned int count = static_cast<unsigned int>(duration * rate);
    float* samples = static_cast<float*>(MemAlloc(count * sizeof(float)));
    float phase = 0.0f;
    for (unsigned int i = 0; i < count; ++i) {
        float time = static_cast<float>(i) / rate;
        float progress = time / duration;
        float frequency = 520.0f * powf(0.11f, progress);
        phase += 2.0f * PI * frequency / rate;
        float envelope = (1.0f - progress) * expf(-time * 1.3f);
        samples[i] = 0.32f * envelope *
                     (sinf(phase) + 0.28f * sinf(phase * 1.5f) +
                      0.12f * sinf(phase * 2.0f));
    }
    Wave wave{count, rate, 32, 1, samples};
    Sound sound = LoadSoundFromWave(wave);
    UnloadWave(wave);
    return sound;
}

void UpdateMusic() {
    if (!audioReady || musicSound.frameCount == 0) return;
    if (!soundEnabled) {
        if (IsSoundPlaying(musicSound)) StopSound(musicSound);
        return;
    }

    float volume = screen == Screen::Title ? 0.82f :
                   screen == Screen::Playing ? 0.16f :
                   screen == Screen::Paused ? 0.3f :
                   screen == Screen::GameOver ? 0.42f : 0.56f;
    SetSoundVolume(musicSound, volume);
    if (!IsSoundPlaying(musicSound)) PlaySound(musicSound);
}

void LoadSave() {
    FILE* file = fopen("gravity_guy_save.dat", "r");
    if (!file) return;
    fscanf(file, "%d %d %d %d", &totalXp, &skinIndex, &bestStreak, &runNumber);
    int savedOwnedSkins = 1;
    if (fscanf(file, "%d", &savedOwnedSkins) == 1)
        ownedSkins = static_cast<unsigned int>(savedOwnedSkins) | 1U;
    char name[64];
    int score = 0;
    char entryName[64];
    while (fscanf(file, "%63s %d %63s", name, &score, entryName) == 3) {
        for (char* c = entryName; *c; ++c) if (*c == '_') *c = ' ';
        for (int i = 0; i < 3; ++i) {
            if (strcmp(name, leaderboardNames[i].c_str()) == 0) {
                leaderboards[i].push_back({score, entryName});
                break;
            }
        }
    }
    fclose(file);
    skinIndex = std::clamp(skinIndex, 0, 4);
    if ((ownedSkins & (1U << skinIndex)) == 0) skinIndex = 0;
    skinSelection = skinIndex;
    totalXp = max(0, totalXp);
    bestStreak = max(0, bestStreak);
    for (auto& board : leaderboards) {
        sort(board.begin(), board.end(), [](const ScoreEntry& a, const ScoreEntry& b) {
            return a.distance > b.distance;
        });
        if (board.size() > 10) board.resize(10);
    }
}

void SaveGame() {
    FILE* file = fopen("gravity_guy_save.dat", "w");
    if (!file) {
        TraceLog(LOG_WARNING, "Could not save Gravity Guy progress.");
        return;
    }
    fprintf(file, "%d %d %d %d %u\n", totalXp, skinIndex, bestStreak, runNumber, ownedSkins);
    for (int i = 0; i < 3; ++i) {
        for (const ScoreEntry& score : leaderboards[i]) {
            string saveName = score.name;
            for (char& c : saveName) if (c == ' ') c = '_';
            fprintf(file, "%s %d %s\n", leaderboardNames[i].c_str(),
                    score.distance, saveName.c_str());
        }
    }
    fclose(file);
}

void AddParticle(Vector2 position, Color color, int count = 8) {
    for (int i = 0; i < count; ++i) {
        float angle = static_cast<float>(GetRandomValue(0, 359)) * DEG2RAD;
        float speed = static_cast<float>(GetRandomValue(55, 240));
        float life = static_cast<float>(GetRandomValue(25, 70)) / 100.0f;
        particles.push_back({position, {cosf(angle) * speed, sinf(angle) * speed},
                             life, life, color, 3.0f});
    }
}

void AddBloodSplatters(Vector2 center) {
    static const Color reds[] = {
        Color{117, 29, 42, 235}, Color{158, 41, 52, 220}, Color{76, 17, 29, 220}
    };
    for (int i = 0; i < 24; ++i) {
        float angle = static_cast<float>(GetRandomValue(0, 359)) * DEG2RAD;
        float distance = static_cast<float>(GetRandomValue(i < 6 ? 0 : 28,
                                                            i < 6 ? 42 : 150));
        float speed = static_cast<float>(GetRandomValue(i < 6 ? 18 : 55,
                                                         i < 6 ? 88 : 205));
        float life = static_cast<float>(GetRandomValue(75, 145)) / 100.0f;
        float scale = i < 6
            ? static_cast<float>(GetRandomValue(26, 42)) / 100.0f
            : static_cast<float>(GetRandomValue(8, 21)) / 100.0f;
        int spriteIndex = bloodSprites.empty()
            ? 0
            : GetRandomValue(0, static_cast<int>(bloodSprites.size()) - 1);
        bloodSplatters.push_back({
            {center.x + cosf(angle) * distance, center.y + sinf(angle) * distance},
            {cosf(angle) * speed, sinf(angle) * speed - 35.0f},
            scale,
            static_cast<float>(GetRandomValue(0, 359)),
            static_cast<float>(GetRandomValue(-120, 120)),
            life,
            life,
            reds[i % 3],
            spriteIndex
        });
    }
}

void UpdateParticles(float dt) {
    for (Particle& p : particles) {
        p.position.x += p.velocity.x * dt;
        p.position.y += p.velocity.y * dt;
        p.velocity.y += 170.0f * dt;
        p.life -= dt;
    }
    particles.erase(remove_if(particles.begin(), particles.end(), [](const Particle& p) {
        return p.life <= 0.0f;
    }), particles.end());
}

void UpdateBloodSplatters(float dt) {
    for (Splatter& splatter : bloodSplatters) {
        splatter.position.x += splatter.velocity.x * dt;
        splatter.position.y += splatter.velocity.y * dt;
        splatter.velocity.x *= max(0.0f, 1.0f - dt * 1.8f);
        splatter.velocity.y += 230.0f * dt;
        splatter.rotation += splatter.spin * dt;
        splatter.life -= dt;
    }
    bloodSplatters.erase(remove_if(bloodSplatters.begin(), bloodSplatters.end(),
        [](const Splatter& splatter) { return splatter.life <= 0.0f; }), bloodSplatters.end());
}

void BeginDeathSequence(int runnerIndex) {
    if (deathSequenceActive) return;
    deathSequenceActive = true;
    deathSequenceTimer = 1.15f;
    Runner& runner = players[runnerIndex];
    Vector2 worldCenter = {runner.body.x + runner.body.width * 0.5f,
                           runner.body.y + runner.body.height * 0.5f};
    AddBloodSplatters({worldCenter.x - cameraX, worldCenter.y});
    PlayCue(hitSound);
    PlayCue(deathSound);
}

Runner MakePlayer(float x, Color tint, const string& name) {
    Runner player;
    player.body = {x, FLOOR_Y - PLAYER_H, PLAYER_W, PLAYER_H};
    player.gravity = 1;
    player.grounded = true;
    player.tint = tint;
    player.name = name;
    return player;
}

void ResetLevel() {
    platforms.clear();
    projectiles.clear();
    drones.clear();
    particles.clear();
    bloodSplatters.clear();
    deathSequenceActive = false;
    deathSequenceTimer = 0.0f;
    bossRotation = 0.0f;
    bossFrenzyTimer = 0.0f;
    cheatInvincible = false;
    cheatBoost = false;
    partyMode = false;
    cheatBuffer.clear();
    secretMessageTimer = 0.0f;
    helpPopupOpen = false;
    platforms.push_back({-600.0f, FLOOR_Y, 1800.0f, 100.0f});
    platforms.push_back({-600.0f, 0.0f, 1800.0f, CEILING_H});
    players[0] = MakePlayer(100.0f, SKINS[skinIndex], playerName);
    static const Color coopColors[] = {
        BRIGHT_BLUE, Color{175, 69, 79, 255}, Color{97, 112, 140, 255}
    };
    for (int i = 1; i < static_cast<int>(players.size()); ++i) {
        players[i] = MakePlayer(mode == Mode::CoOp ? 100.0f + i * 65.0f : -150.0f,
                                coopColors[(i - 1) % 3], TextFormat("Player %d", i + 1));
    }
    if (mode == Mode::Runner) players[1].controlled = false;
    cameraX = 0.0f;
    nextChunkX = 1200.0f;
    gameTime = 0.0f;
    bossFireTimer = 1.2f;
    roundDistance = 0;
    fill(flipPressed.begin(), flipPressed.end(), false);
    screen = Screen::Playing;
    ++runNumber;
}

void AddChunk(float x) {
    int type = GetRandomValue(0, 5);
    float obstacleChance = mode == Mode::CoOp ? 0.95f :
                           difficulty == 0 ? 0.42f : difficulty == 1 ? 0.68f : 0.97f;
    int chunkNumber = static_cast<int>(x / CHUNK_W);
    bool floorGap = mode == Mode::CoOp ? (chunkNumber % 4 == 1 || type == 3)
        : difficulty == 0 ? false
        : GetRandomValue(0, 100) < (difficulty == 1 ? 26 : 50);
    bool ceilingGap = mode == Mode::CoOp ? (chunkNumber % 4 == 3 || type == 4)
        : difficulty < 2 ? false : GetRandomValue(0, 100) < 42;
    if (floorGap && ceilingGap) floorGap = false;
    float gapWidth = difficulty == 0 ? 220.0f : difficulty == 1 ? 265.0f : 310.0f;
    if (floorGap) {
        platforms.push_back({x, FLOOR_Y, 340.0f, 100.0f});
        platforms.push_back({x + 340.0f + gapWidth, FLOOR_Y,
                             CHUNK_W - 340.0f - gapWidth, 100.0f});
    } else platforms.push_back({x, FLOOR_Y, CHUNK_W, 100.0f});
    if (ceilingGap) {
        platforms.push_back({x, 0.0f, 310.0f, CEILING_H});
        platforms.push_back({x + 310.0f + gapWidth, 0.0f,
                             CHUNK_W - 310.0f - gapWidth, CEILING_H});
    } else platforms.push_back({x, 0.0f, CHUNK_W, CEILING_H});

    if (static_cast<float>(GetRandomValue(0, 100)) / 100.0f < obstacleChance) {
        static const float widths[] = {50.0f, 62.0f, 74.0f};
        static const float heights[] = {82.0f, 101.0f, 120.0f};
        int size = GetRandomValue(0, 2);
        float growth = min(0.32f, max(0.0f, static_cast<float>(chunkNumber - 1) * 0.012f));
        float width = widths[size] * (1.0f + growth);
        float height = heights[size] * (1.0f + growth);
        if (GetRandomValue(0, 1) == 0)
            platforms.push_back({x + 640.0f, FLOOR_Y - height, width, height});
        else
            platforms.push_back({x + 640.0f, CEILING_H, width, height});
    }
    if (difficulty == 2 && (type == 5 || type == 4)) {
        const float wispX[] = {x + 260.0f, x + 460.0f};
        const float wispY[] = {294.0f, 386.0f};
        for (int i = 0; i < 2; ++i) {
            float phase = static_cast<float>(GetRandomValue(0, 628)) / 100.0f;
            drones.push_back({{wispX[i], wispY[i], 32.0f, 32.0f},
                              wispY[i], phase, 2.6f, true});
        }
    }

    float droneChance = difficulty == 0 ? 0.04f : difficulty == 1 ? 0.24f : 0.82f;
    if (static_cast<float>(GetRandomValue(0, 100)) / 100.0f < droneChance) {
        float baseY = static_cast<float>(GetRandomValue(205, 440));
        float speed = difficulty == 2 ? 3.2f : 2.2f;
        drones.push_back({{x + 360.0f, baseY, 48.0f, 30.0f}, baseY,
                          static_cast<float>(GetRandomValue(0, 628)) / 100.0f, speed});
        if (difficulty == 2 && GetRandomValue(0, 100) < 50) {
            float secondY = static_cast<float>(GetRandomValue(205, 440));
            drones.push_back({{x + 760.0f, secondY, 48.0f, 30.0f},
                              secondY, static_cast<float>(GetRandomValue(0, 628)) / 100.0f, speed});
        }
    }
}

void TrimLevel(float minX) {
    platforms.erase(remove_if(platforms.begin(), platforms.end(), [minX](const Rectangle& p) {
        return p.x + p.width < minX;
    }), platforms.end());
    drones.erase(remove_if(drones.begin(), drones.end(), [minX](const Drone& drone) {
        return drone.body.x + drone.body.width < minX;
    }), drones.end());
}

void StepRunner(Runner& player, int index, float dt) {
    const bool request = flipPressed[index];
    flipPressed[index] = false;
    if (request && player.grounded) {
        player.gravity *= -1;
        player.flipStartScale = player.flipVerticalScale;
        player.flipTargetScale = player.gravity > 0 ? 1.0f : -1.0f;
        player.flipTimer = 0.0f;
        player.vy = 1200.0f * static_cast<float>(player.gravity);
        player.grounded = false;
        AddParticle({player.body.x + player.body.width * 0.5f,
                     player.gravity > 0 ? player.body.y + player.body.height : player.body.y},
                    player.tint, 5);
        PlayCue(flipSound);
    }
    if (player.flipTimer < 1.0f) {
        player.flipTimer = min(1.0f, player.flipTimer + dt / 0.12f);
        float progress = player.flipTimer * player.flipTimer *
                         (3.0f - 2.0f * player.flipTimer);
        player.flipVerticalScale = player.flipStartScale +
                                   (player.flipTargetScale - player.flipStartScale) * progress;
    }
    player.vy += GRAVITY * static_cast<float>(player.gravity) * dt;
    float progressionSpeed = min(2.0f, 1.0f + static_cast<float>(roundDistance) / 2500.0f);
    float totalSpeed = min(3.0f, speedSetting * progressionSpeed);
    float boost = player.controlled && cheatBoost ? 1.35f : 1.0f;
    player.body.x += player.runSpeed * totalSpeed * boost * dt;
    player.body.y += player.vy * dt;
    player.grounded = false;
    for (const Rectangle& platform : platforms) {
        if (!CheckCollisionRecs(player.body, platform)) continue;
        if (platform.y != FLOOR_Y && platform.y != 0.0f &&
            (!player.controlled || !cheatInvincible)) player.alive = false;
        if (player.vy > 0.0f) player.body.y = platform.y - player.body.height;
        else player.body.y = platform.y + platform.height;
        player.vy = 0.0f;
        player.grounded = true;
    }
    player.animation += dt * (player.grounded ? 13.0f : 4.0f);
    if (player.body.y > SCREEN_H + 100.0f || player.body.y + player.body.height < -100.0f) {
        if (player.controlled && cheatInvincible) {
            player.body.y = player.gravity > 0 ? FLOOR_Y - player.body.height : CEILING_H;
            player.vy = 0.0f;
            player.grounded = true;
        } else player.alive = false;
    }
    for (const Rectangle& platform : platforms) {
        if (platform.y != FLOOR_Y && platform.y != 0.0f &&
            CheckCollisionRecs(player.body, platform) &&
            (!player.controlled || !cheatInvincible))
            player.alive = false;
    }
}

void StepDrones(float dt) {
    for (Drone& drone : drones) {
        drone.phase += dt * drone.bobSpeed;
        drone.body.y = drone.baseY + sinf(drone.phase) * 78.0f;
        int runnerCount = mode == Mode::CoOp ? coopPlayerCount :
                          mode == Mode::Runner ? 2 : 1;
        for (int i = 0; i < runnerCount; ++i) {
            Runner& runner = players[i];
            if (runner.alive && CheckCollisionRecs(runner.body, drone.body) &&
                (!runner.controlled || !cheatInvincible))
                runner.alive = false;
        }
    }
}

void StepRival(float dt) {
    Runner& rival = players[1];
    Runner& human = players[0];
    if (!rival.alive) return;
    float desiredX = human.body.x - (difficulty == 0 ? 250.0f : difficulty == 1 ? 190.0f : 145.0f);
    rival.body.x += std::clamp(desiredX - rival.body.x, -PLAYER_SPEED * 0.7f * dt,
                               PLAYER_SPEED * 0.7f * dt);
    rival.runSpeed = PLAYER_SPEED * (difficulty == 0 ? 0.94f : difficulty == 1 ? 1.0f : 1.06f);
    if (rival.grounded) {
        bool obstacleAhead = false;
        float lookAheadX = rival.body.x + 185.0f;
        for (const Rectangle& p : platforms) {
            bool ahead = p.x < lookAheadX && p.x + p.width > rival.body.x + 45.0f;
            bool hazard = p.y != FLOOR_Y && p.y != 0.0f;
            bool blocksLane = rival.gravity > 0 ? p.y >= FLOOR_Y - 170.0f : p.y <= 240.0f;
            if (ahead && hazard && blocksLane) obstacleAhead = true;
        }
        for (const Drone& drone : drones) {
            bool ahead = drone.body.x < lookAheadX &&
                         drone.body.x + drone.body.width > rival.body.x + 45.0f;
            bool inLane = rival.gravity > 0 ? drone.body.y > 390.0f : drone.body.y < 270.0f;
            if (ahead && inLane) obstacleAhead = true;
        }
        bool currentSurfaceAhead = false;
        bool oppositeSurfaceAhead = false;
        for (const Rectangle& p : platforms) {
            if (p.x <= lookAheadX && p.x + p.width > lookAheadX) {
                if (p.y == (rival.gravity > 0 ? FLOOR_Y : 0.0f)) currentSurfaceAhead = true;
                if (p.y == (rival.gravity > 0 ? 0.0f : FLOOR_Y)) oppositeSurfaceAhead = true;
            }
        }
        bool losingGround = !currentSurfaceAhead;
        if ((obstacleAhead || losingGround) && oppositeSurfaceAhead) flipPressed[1] = true;
    }
    StepRunner(rival, 1, dt);
}

void FireBossShot() {
    Vector2 target = {players[0].body.x + players[0].body.width * 0.5f,
                      players[0].body.y + players[0].body.height * 0.5f};
    Vector2 origin = {BossX() - 38.0f, 310.0f + sinf(gameTime * 1.8f) * 90.0f};
    Vector2 direction = {target.x - origin.x, target.y - origin.y};
    float length = sqrtf(direction.x * direction.x + direction.y * direction.y);
    if (length < 1.0f) length = 1.0f;
    float shotSpeed = 390.0f + difficulty * 60.0f;
    projectiles.push_back({origin, {direction.x / length * shotSpeed,
                                   direction.y / length * shotSpeed}, 10.0f});
}

void StepBoss(float dt) {
    bossRotation = fmodf(bossRotation + dt * (2.1f + difficulty * 0.9f) *
                         (bossFrenzyTimer > 0.0f ? 2.8f : 1.0f), 2.0f * PI);
    if (bossFrenzyTimer > 0.0f) bossFrenzyTimer -= dt;
    bossFireTimer -= dt;
    if (bossFireTimer <= 0.0f) {
        FireBossShot();
        float baseDelay = difficulty == 2 ? 0.8f : difficulty == 1 ? 1.05f : 1.3f;
        bossFireTimer = bossFrenzyTimer > 0.0f ? baseDelay * 0.58f : baseDelay;
        if (GetRandomValue(0, 100) < 35) {
            Vector2 origin = {BossX() - 38.0f,
                              300.0f + static_cast<float>(GetRandomValue(-160, 160))};
            projectiles.push_back({origin, {-420.0f, static_cast<float>(GetRandomValue(-50, 50))},
                                   8.0f});
        }
    }
    for (Projectile& p : projectiles) {
        p.position.x += p.velocity.x * dt;
        p.position.y += p.velocity.y * dt;
        Rectangle shot = {p.position.x - p.radius, p.position.y - p.radius,
                          p.radius * 2.0f, p.radius * 2.0f};
        if (CheckCollisionRecs(players[0].body, shot) && !cheatInvincible)
            players[0].alive = false;
    }
    projectiles.erase(remove_if(projectiles.begin(), projectiles.end(), [](const Projectile& p) {
        return p.position.x < cameraX - 100.0f;
    }), projectiles.end());
    if (BossX() - players[0].body.x < 70.0f && !cheatInvincible)
        players[0].alive = false;
}

Vector2 RotateBossPoint(Vector2 center, float localX, float localY) {
    float c = cosf(bossRotation);
    float s = sinf(bossRotation);
    return {center.x + localX * c - localY * s,
            center.y + localX * s + localY * c};
}

void DrawBossArmorTriangle(Vector2 a, Vector2 b, Vector2 c, Color fill, Color trim) {
    Color outline = Color{8, 17, 34, 255};
    DrawTriangle(a, b, c, fill);
    DrawLineEx(a, b, 5.0f, outline);
    DrawLineEx(b, c, 5.0f, outline);
    DrawLineEx(c, a, 5.0f, outline);
    DrawLineEx(a, b, 1.8f, trim);
    DrawLineEx(b, c, 1.8f, trim);
    DrawLineEx(c, a, 1.8f, trim);
}


void DrawVectorRiftWarden(Vector2 center);

void DrawRiftWarden(Vector2 center) {
#ifdef USE_VECTOR_ART
    DrawVectorRiftWarden(center);
#else
    Rectangle destination = {center.x - 82.0f, center.y - 82.0f, 164.0f, 164.0f};
    if (!DrawFrame(SpriteRiftWarden, 0, 1, destination,
                   {82.0f, 82.0f}, 0.0f, WHITE))
        DrawVectorRiftWarden(center);
#endif
}

void DrawVectorRiftWarden(Vector2 center) {
    Color outline = Color{8, 17, 34, 255};
    Color cyan = Color{75, 235, 248, 255};
    Color gold = Color{255, 202, 91, 255};
    DrawCircleV(center, 82.0f, Fade(Color{255, 106, 65, 255}, 0.2f));
    DrawCircleV(center, 70.0f, Fade(cyan, 0.16f));
    DrawCircleLines(static_cast<int>(center.x), static_cast<int>(center.y), 78.0f, outline);
    DrawCircleLines(static_cast<int>(center.x), static_cast<int>(center.y), 75.0f, gold);
    DrawCircleLines(static_cast<int>(center.x), static_cast<int>(center.y), 72.0f, RAYWHITE);

    for (int i = 0; i < 6; ++i) {
        float angle = bossRotation + i * PI / 3.0f;
        Vector2 mote = {center.x + cosf(angle) * 62.0f,
                        center.y + sinf(angle) * 62.0f};
        DrawLineEx(center, mote, 3.5f, outline);
        DrawLineEx(center, mote, 1.7f, Fade(cyan, 0.95f));
        DrawPoly(mote, 4, 8.0f, angle * RAD2DEG, i % 2 == 0 ? gold : RAYWHITE);
        DrawPolyLines(mote, 4, 8.0f, angle * RAD2DEG, outline);
    }

    DrawCircleV(center, 58.0f, outline);
    DrawBossArmorTriangle(RotateBossPoint(center, -12.0f, -9.0f),
                          RotateBossPoint(center, 8.0f, -58.0f),
                          RotateBossPoint(center, 29.0f, -14.0f),
                          Color{255, 123, 66, 255}, gold);
    DrawBossArmorTriangle(RotateBossPoint(center, 8.0f, -58.0f),
                          RotateBossPoint(center, 53.0f, -35.0f),
                          RotateBossPoint(center, 29.0f, -14.0f),
                          Color{64, 209, 235, 255}, RAYWHITE);
    DrawBossArmorTriangle(RotateBossPoint(center, -12.0f, 9.0f),
                          RotateBossPoint(center, 8.0f, 58.0f),
                          RotateBossPoint(center, 29.0f, 14.0f),
                          Color{255, 123, 66, 255}, gold);
    DrawBossArmorTriangle(RotateBossPoint(center, 8.0f, 58.0f),
                          RotateBossPoint(center, 53.0f, 35.0f),
                          RotateBossPoint(center, 29.0f, 14.0f),
                          Color{255, 187, 69, 255}, RAYWHITE);
    DrawBossArmorTriangle(RotateBossPoint(center, 22.0f, -14.0f),
                          RotateBossPoint(center, 57.0f, -27.0f),
                          RotateBossPoint(center, 43.0f, -5.0f),
                          Color{255, 218, 112, 255}, outline);
    DrawBossArmorTriangle(RotateBossPoint(center, 22.0f, 14.0f),
                          RotateBossPoint(center, 57.0f, 27.0f),
                          RotateBossPoint(center, 43.0f, 5.0f),
                          Color{255, 218, 112, 255}, outline);

    Vector2 core = RotateBossPoint(center, -3.0f, 0.0f);
    DrawCircleV(core, 30.0f, outline);
    DrawCircleLines(static_cast<int>(core.x), static_cast<int>(core.y), 29.0f, RAYWHITE);
    DrawPoly(core, 8, 24.0f, bossRotation * RAD2DEG, cyan);
    DrawPoly(core, 6, 17.0f, -bossRotation * RAD2DEG, gold);
    DrawPoly(core, 4, 10.0f, bossRotation * RAD2DEG, Color{255, 87, 67, 255});
    DrawCircleV(core, 4.0f, RAYWHITE);
    Vector2 crest = RotateBossPoint(center, -39.0f, 0.0f);
    DrawPoly(crest, 4, 15.0f, 45.0f + bossRotation * RAD2DEG, gold);
    DrawPolyLines(crest, 4, 15.0f, 45.0f + bossRotation * RAD2DEG, outline);
    DrawCircleV(crest, 5.0f, RAYWHITE);
}

void RegisterRound() {
    lastScore = roundDistance;
    lastRoundXp = max(1, roundDistance / 14);
    roundBonusXp = streak * 8;
    totalXp += lastRoundXp + roundBonusXp;
    streak = roundDistance > 600 ? streak + 1 : 0;
    bestStreak = max(bestStreak, streak);
    newRecord = false;
    if (mode != Mode::Boss) {
        auto& board = leaderboards[difficulty];
        int previousBest = board.empty() ? -1 : board.front().distance;
        board.push_back({roundDistance, playerName});
        sort(board.begin(), board.end(), [](const ScoreEntry& a, const ScoreEntry& b) {
            return a.distance > b.distance;
        });
        if (board.size() > 10) board.resize(10);
        newRecord = roundDistance > previousBest;
    }
    SaveGame();
    if (mode == Mode::Boss && gameTime >= BOSS_SURVIVE_SECONDS) PlayCue(scoreSound);
    screen = Screen::GameOver;
}

void UpdateDeathSequence(float dt) {
    UpdateParticles(dt);
    deathSequenceTimer -= dt;
    if (deathSequenceTimer <= 0.0f) {
        deathSequenceActive = false;
        RegisterRound();
    }
}

bool EndsWith(const string& value, const char* suffix) {
    size_t length = strlen(suffix);
    return value.size() >= length &&
           value.compare(value.size() - length, length, suffix) == 0;
}

void SetSecretMessage(const char* message) {
    secretMessage = message;
    secretMessageTimer = 3.2f;
}

void ProcessSecretCharacter(int character) {
    if (!isalpha(static_cast<unsigned char>(character))) return;
    cheatBuffer.push_back(static_cast<char>(toupper(static_cast<unsigned char>(character))));
    if (cheatBuffer.size() > 12) cheatBuffer.erase(0, cheatBuffer.size() - 12);

    if (EndsWith(cheatBuffer, "RIFT")) {
        cheatInvincible = !cheatInvincible;
        SetSecretMessage(cheatInvincible ? "RIFT SHIELD: ON" : "RIFT SHIELD: OFF");
        cheatBuffer.clear();
    } else if (EndsWith(cheatBuffer, "BOOST")) {
        cheatBoost = !cheatBoost;
        SetSecretMessage(cheatBoost ? "RIFT BOOST: ON" : "RIFT BOOST: OFF");
        cheatBuffer.clear();
    } else if (EndsWith(cheatBuffer, "PARTY")) {
        partyMode = !partyMode;
        AddParticle({players[0].body.x + 18.0f, players[0].body.y + 24.0f},
                    ColorFromHSV(static_cast<float>(GetRandomValue(0, 359)), 0.85f, 1.0f), 24);
        SetSecretMessage(partyMode ? "NOVA PARTY MODE!" : "PARTY MODE OFF");
        cheatBuffer.clear();
    } else if (EndsWith(cheatBuffer, "JAUDAT")) {
        bossFrenzyTimer = 8.0f;
        SetSecretMessage("SIR JAUDAT: STAR SURGE!");
        cheatBuffer.clear();
    }
}

void ReadSecretInput() {
    int character = GetCharPressed();
    while (character > 0) {
        ProcessSecretCharacter(character);
        character = GetCharPressed();
    }
}

void DrawSecretMessage() {
    if (secretMessageTimer <= 0.0f) return;
    float alpha = min(1.0f, secretMessageTimer);
    Rectangle plate = {390.0f, 120.0f, 500.0f, 38.0f};
    DrawRectangleRec(plate, Fade(DEEP_NAVY, alpha * 0.96f));
    DrawText(secretMessage.c_str(), 410, 130, 18, Fade(PALE_ROSE, alpha));
}

void DrawVectorPlanetRingArc(Vector2 center, float radiusX, float radiusY, Color color,
                       float thickness, float alpha) {
    Vector2 previous = {center.x + radiusX, center.y};
    for (int segment = 1; segment <= 120; ++segment) {
        float angle = PI * segment / 120.0f;
        Vector2 point = {center.x + cosf(angle) * radiusX,
                         center.y + sinf(angle) * radiusY};
        DrawLineEx(previous, point, thickness, Fade(color, alpha));
        previous = point;
    }
}

void DrawVectorZoomedPlanet(Vector2 center, float radius, Color surface, Color highlight,
                      Color shadow, Color darkBand, Color lightBand, Color ringColor,
                      float phase) {
    int centerX = static_cast<int>(center.x);
    int centerY = static_cast<int>(center.y);
    float ringCenterY = center.y + radius * 0.12f;
    DrawEllipse(centerX, static_cast<int>(ringCenterY),
                radius * 1.72f, radius * 0.34f, Fade(shadow, 0.68f));
    DrawEllipse(centerX, static_cast<int>(ringCenterY),
                radius * 1.6f, radius * 0.28f, Fade(ringColor, 0.58f));
    DrawEllipse(centerX, static_cast<int>(ringCenterY),
                radius * 1.48f, radius * 0.21f, Fade(highlight, 0.3f));
    DrawCircleGradient(center, radius, highlight, surface);
    for (int band = -4; band <= 4; ++band) {
        float offset = radius * band * 0.17f +
                       sinf(phase + band * 0.8f) * radius * 0.006f;
        float thickness = radius * (band % 2 == 0 ? 0.075f : 0.05f);
        float edge = fabsf(offset) + thickness;
        float width = sqrtf(max(0.0f, radius * radius - edge * edge));
        Color color = band % 2 == 0 ? darkBand : lightBand;
        DrawEllipse(centerX, centerY + static_cast<int>(offset), width, thickness,
                    Fade(color, band % 2 == 0 ? 0.25f : 0.18f));
    }

    DrawEllipse(static_cast<int>(center.x + radius * 0.36f),
                static_cast<int>(center.y + radius * 0.02f),
                radius * 0.58f, radius * 0.92f, Fade(shadow, 0.12f));
    DrawEllipse(static_cast<int>(center.x + radius * 0.41f),
                static_cast<int>(center.y + radius * 0.02f),
                radius * 0.43f, radius * 0.86f, Fade(shadow, 0.12f));
    float stormX = center.x + radius * (0.3f + sinf(phase * 0.6f) * 0.035f);
    float stormY = center.y - radius * 0.19f;
    DrawEllipse(static_cast<int>(stormX), static_cast<int>(stormY),
                radius * 0.15f, radius * 0.065f, Fade(DARK_RED, 0.52f));
    DrawEllipse(static_cast<int>(stormX - radius * 0.015f),
                static_cast<int>(stormY - radius * 0.006f),
                radius * 0.115f, radius * 0.038f, Fade(BRIGHT_RED, 0.46f));
    DrawEllipse(static_cast<int>(stormX - radius * 0.035f),
                static_cast<int>(stormY + radius * 0.008f),
                radius * 0.055f, radius * 0.012f, Fade(highlight, 0.36f));
    for (int cloud = 0; cloud < 4; ++cloud) {
        float angle = phase + cloud * 1.73f;
        float cloudX = center.x + cosf(angle) * radius * (0.42f + cloud * 0.035f);
        float cloudY = center.y + sinf(angle) * radius * 0.48f;
        DrawEllipse(static_cast<int>(cloudX), static_cast<int>(cloudY),
                    radius * 0.09f, radius * 0.024f, Fade(highlight, 0.18f));
    }
    DrawCircleLines(centerX, centerY, radius, Fade(lightBand, 0.36f));
    DrawVectorPlanetRingArc({center.x, ringCenterY}, radius * 1.6f, radius * 0.28f,
                      shadow, radius * 0.13f, 0.68f);
    DrawVectorPlanetRingArc({center.x, ringCenterY}, radius * 1.6f, radius * 0.28f,
                      ringColor, radius * 0.075f, 0.72f);
    DrawVectorPlanetRingArc({center.x, ringCenterY}, radius * 1.6f, radius * 0.28f,
                      highlight, radius * 0.018f, 0.48f);
}

void DrawVectorDistantPlanet(Vector2 center, float radius, Color surface, Color highlight,
                       Color shadow, Color bandColor, float alpha) {
    int centerX = static_cast<int>(center.x);
    int centerY = static_cast<int>(center.y);
    DrawCircleGradient(center, radius, Fade(highlight, alpha), Fade(surface, alpha));
    for (int band = -1; band <= 1; ++band) {
        float offset = radius * band * 0.38f;
        float thickness = radius * 0.19f;
        float width = sqrtf(max(0.0f, radius * radius -
                                (fabsf(offset) + thickness) * (fabsf(offset) + thickness)));
        DrawEllipse(centerX, centerY + static_cast<int>(offset), width, thickness,
                    Fade(bandColor, alpha * 0.2f));
    }
    DrawEllipse(static_cast<int>(center.x + radius * 0.32f), centerY,
                radius * 0.5f, radius * 0.86f, Fade(shadow, alpha * 0.2f));
    DrawCircleLines(centerX, centerY, radius, Fade(highlight, alpha * 0.35f));
}


void DrawZoomedPlanet(Vector2 center, float radius, Color surface, Color highlight,
                      Color shadow, Color darkBand, Color lightBand, Color ringColor,
                      float phase) {
#ifdef USE_VECTOR_ART
    DrawVectorZoomedPlanet(center, radius, surface, highlight, shadow,
                           darkBand, lightBand, ringColor, phase);
#else
    const float width = radius * 3.6f;
    const float height = radius * 1.8f;
    Rectangle destination = {center.x - width * 0.5f, center.y - height * 0.5f,
                             width, height};
    if (!DrawFrame(SpritePlanetLarge, 0, 1, destination,
                   {width * 0.5f, height * 0.5f}, phase * RAD2DEG, WHITE))
        DrawVectorZoomedPlanet(center, radius, surface, highlight, shadow,
                               darkBand, lightBand, ringColor, phase);
#endif
}

void DrawDistantPlanet(Vector2 center, float radius, Color surface, Color highlight,
                       Color shadow, Color bandColor, float alpha) {
#ifdef USE_VECTOR_ART
    DrawVectorDistantPlanet(center, radius, surface, highlight, shadow, bandColor, alpha);
#else
    const float diameter = radius * 2.0f;
    Rectangle destination = {center.x - radius, center.y - radius, diameter, diameter};
    const int frame = radius > 40.0f ? 0 : 1;
    if (!DrawFrame(SpritePlanetDistant, frame, 2, destination,
                   {radius, radius}, 0.0f, Fade(WHITE, alpha)))
        DrawVectorDistantPlanet(center, radius, surface, highlight, shadow, bandColor, alpha);
#endif
}

void DrawVectorFallingFlames(float time) {
    const float fallCycle = SCREEN_H + 180.0f;
    for (int i = 0; i < 4; ++i) {
        float speed = 48.0f + static_cast<float>((i * 23) % 40);
        float travel = time * speed + static_cast<float>((i * 207) % 900);
        unsigned int cycle = static_cast<unsigned int>(floorf(travel / fallCycle));
        float fall = fmodf(travel, fallCycle);
        float y = fall - 90.0f;
        unsigned int flameSeed = (static_cast<unsigned int>(i) + 1U) * 0x9E3779B9U ^
                                 (cycle + 1U) * 0x85EBCA6BU;
        flameSeed ^= flameSeed >> 16;
        flameSeed *= 0x7FEB352DU;
        flameSeed ^= flameSeed >> 15;
        unsigned int sizeSeed = flameSeed * 1664525U + 1013904223U;
        float sizeVariation = static_cast<float>((sizeSeed >> 8) % 1000U) / 1000.0f;
        float size = 5.0f + sizeVariation * 4.0f;
        float slantMagnitude = 0.55f + static_cast<float>((flameSeed >> 4) % 46U) * 0.01f;
        float slant = (flameSeed & 1U) == 0U ? slantMagnitude : -slantMagnitude;
        float x = fmodf(static_cast<float>(i * 173 + 47) -
                        cameraX * (0.035f + (i % 3) * 0.012f) +
                        sinf(time * 0.18f + i) * 8.0f + slant * fall,
                        static_cast<float>(SCREEN_W));
        if (x < 0.0f) x += SCREEN_W;
        float tailLength = size * (2.1f + static_cast<float>((sizeSeed >> 20) % 111U) * 0.01f);
        float directionLength = sqrtf(1.0f + slant * slant);
        Vector2 direction = {slant / directionLength, 1.0f / directionLength};
        Vector2 normal = {-direction.y, direction.x};
        Vector2 head = {x, y};
        Vector2 tail = {x - direction.x * tailLength, y - direction.y * tailLength};
        float flicker = 0.82f + 0.18f * sinf(time * 10.0f + i * 2.7f + cycle);
        float flareWidth = size * (0.42f + 0.08f * flicker);
        Vector2 flameBase = {head.x - direction.x * size * 0.14f,
                             head.y - direction.y * size * 0.14f};
        Vector2 flameTip = {tail.x - direction.x * size * 0.22f,
                            tail.y - direction.y * size * 0.22f};

        DrawTriangle(flameTip,
                     {flameBase.x + normal.x * flareWidth,
                      flameBase.y + normal.y * flareWidth},
                     {flameBase.x - normal.x * flareWidth,
                      flameBase.y - normal.y * flareWidth},
                     Fade(Color{205, 48, 28, 255}, 0.78f));

        Vector2 innerTip = {head.x - direction.x * tailLength * 0.68f,
                            head.y - direction.y * tailLength * 0.68f};
        float innerWidth = size * (0.24f + 0.035f * flicker);
        DrawTriangle(innerTip,
                     {flameBase.x + normal.x * innerWidth,
                      flameBase.y + normal.y * innerWidth},
                     {flameBase.x - normal.x * innerWidth,
                      flameBase.y - normal.y * innerWidth},
                     Fade(Color{255, 107, 31, 255}, 0.9f));

        Vector2 hotTip = {head.x - direction.x * tailLength * 0.38f,
                          head.y - direction.y * tailLength * 0.38f};
        float hotWidth = size * (0.1f + 0.02f * flicker);
        DrawTriangle(hotTip,
                     {head.x + normal.x * hotWidth, head.y + normal.y * hotWidth},
                     {head.x - normal.x * hotWidth, head.y - normal.y * hotWidth},
                     Fade(Color{255, 211, 76, 255}, 0.94f));

        float tongueOffset = sinf(time * 13.0f + i * 4.1f + cycle) * size * 0.2f;
        Vector2 tongueTip = {
            head.x - direction.x * tailLength * 0.8f + normal.x * tongueOffset,
            head.y - direction.y * tailLength * 0.8f + normal.y * tongueOffset
        };
        Vector2 tongueBase = {
            head.x - direction.x * tailLength * 0.34f + normal.x * size * 0.23f,
            head.y - direction.y * tailLength * 0.34f + normal.y * size * 0.23f
        };
        DrawTriangle(tongueTip, tongueBase,
                     {flameBase.x - normal.x * size * 0.08f,
                      flameBase.y - normal.y * size * 0.08f},
                     Fade(Color{255, 126, 37, 255}, 0.72f));
    }
}


void DrawFallingFlames(float time) {
#ifdef USE_VECTOR_ART
    DrawVectorFallingFlames(time);
#else
    if (spriteTextures[SpriteFallingFlame].id == 0) {
        DrawVectorFallingFlames(time);
        return;
    }
    const float fallCycle = SCREEN_H + 180.0f;
    for (int i = 0; i < 4; ++i) {
        float speed = 48.0f + static_cast<float>((i * 23) % 40);
        float travel = time * speed + static_cast<float>((i * 207) % 900);
        float fall = fmodf(travel, fallCycle);
        float y = fall - 90.0f;
        unsigned int cycle = static_cast<unsigned int>(floorf(travel / fallCycle));
        unsigned int flameSeed = (static_cast<unsigned int>(i) + 1U) * 0x9E3779B9U ^
                                 (cycle + 1U) * 0x85EBCA6BU;
        flameSeed ^= flameSeed >> 16;
        flameSeed *= 0x7FEB352DU;
        flameSeed ^= flameSeed >> 15;
        unsigned int sizeSeed = flameSeed * 1664525U + 1013904223U;
        float sizeVariation = static_cast<float>((sizeSeed >> 8) % 1000U) / 1000.0f;
        float size = 5.0f + sizeVariation * 4.0f;
        float slantMagnitude = 0.55f + static_cast<float>((flameSeed >> 4) % 46U) * 0.01f;
        float slant = (flameSeed & 1U) == 0U ? slantMagnitude : -slantMagnitude;
        float x = fmodf(static_cast<float>(i * 173 + 47) -
                        cameraX * (0.035f + (i % 3) * 0.012f) +
                        sinf(time * 0.18f + i) * 8.0f + slant * fall,
                        static_cast<float>(SCREEN_W));
        if (x < 0.0f) x += SCREEN_W;
        float height = size * 3.6f;
        float width = size * 1.7f;
        Rectangle destination = {x - width * 0.5f, y - height * 0.5f, width, height};
        float rotation = atanf(slant) * RAD2DEG;
        float flicker = 0.82f + 0.18f * sinf(time * 10.0f + i * 2.7f + cycle);
        DrawFrame(SpriteFallingFlame, 0, 1, destination,
                  {width * 0.5f, height * 0.5f}, rotation, Fade(WHITE, flicker));
    }
#endif
}

void LoadFlameSprites() {
    LoadSpriteAsset(SpriteFallingFlame);
}

void DrawBackdrop() {
    Color top = darkMode ? Color{13, 21, 36, 255} : Color{231, 226, 214, 255};
    Color bottom = darkMode ? Color{39, 31, 42, 255} : Color{190, 197, 197, 255};
    if (backgroundStyle == 1) {
        top = darkMode ? Color{28, 22, 39, 255} : Color{241, 206, 177, 255};
        bottom = darkMode ? Color{76, 38, 43, 255} : Color{225, 214, 192, 255};
    } else if (backgroundStyle == 2) {
        top = darkMode ? Color{12, 32, 50, 255} : Color{190, 220, 221, 255};
        bottom = darkMode ? Color{25, 60, 66, 255} : Color{211, 224, 205, 255};
    }
    DrawRectangleGradientV(0, 0, SCREEN_W, SCREEN_H, top, bottom);
    float time = static_cast<float>(GetTime());
    for (int i = 0; i < 90; ++i) {
        float x = fmodf(static_cast<float>(i * 197 + 31) - cameraX * (0.08f + (i % 3) * 0.035f),
                        static_cast<float>(SCREEN_W));
        if (x < 0.0f) x += SCREEN_W;
        float y = static_cast<float>((i * 97) % SCREEN_H);
        float pulse = 0.55f + 0.45f * sinf(time * 2.2f + i);
        Color star = darkMode ? Color{255, 231, 170, static_cast<unsigned char>(95 + pulse * 130)}
                              : Color{35, 91, 91, static_cast<unsigned char>(45 + pulse * 75)};
        DrawCircleV({x, y}, (i % 5 == 0) ? 2.0f : 1.0f, star);
    }
    DrawFallingFlames(time);
    const float planetPeriods[] = {104.0f, 142.0f};
    const float planetRadii[] = {48.0f, 34.0f};
    const float planetY[] = {196.0f, 425.0f};
    const Color planetSurfaces[] = {
        Color{67, 103, 140, 255}, Color{112, 121, 82, 255}
    };
    const Color planetHighlights[] = {
        Color{150, 187, 211, 255}, Color{184, 176, 125, 255}
    };
    const Color planetShadows[] = {
        Color{28, 43, 69, 255}, Color{49, 56, 42, 255}
    };
    const Color planetBands[] = {
        Color{100, 133, 166, 255}, Color{148, 139, 94, 255}
    };
    for (int i = 0; i < 2; ++i) {
        float period = planetPeriods[i];
        float cycle = fmodf(time + period * 0.25f, period);
        float fadeIn = std::clamp(cycle / 9.0f, 0.0f, 1.0f);
        float fadeOut = std::clamp((period - cycle) / 9.0f, 0.0f, 1.0f);
        fadeIn = fadeIn * fadeIn * (3.0f - 2.0f * fadeIn);
        fadeOut = fadeOut * fadeOut * (3.0f - 2.0f * fadeOut);
        float alpha = min(fadeIn, fadeOut);
        if (alpha <= 0.01f) continue;

        float radius = planetRadii[i];
        float travel = cycle / period;
        float x = -radius + travel * (SCREEN_W + radius * 2.0f) - cameraX * 0.002f;
        float y = planetY[i] + sinf(time * 0.025f + i * 2.0f) * 9.0f;
        DrawDistantPlanet({x, y}, radius, planetSurfaces[i], planetHighlights[i],
                          planetShadows[i], planetBands[i], alpha);
    }

    float planetRadius = 265.0f;
    float planetX = 120.0f + sinf(time * 0.02f) * 9.0f;
    DrawZoomedPlanet({planetX, 565.0f + cosf(time * 0.022f) * 4.0f},
                     planetRadius, Color{190, 112, 62, 255},
                     Color{255, 222, 164, 255}, Color{64, 43, 48, 255},
                     Color{133, 69, 49, 255}, Color{232, 174, 104, 255},
                     Color{210, 169, 117, 255}, time * 0.035f);
    for (int i = 0; i < 10; ++i) {
        float x = static_cast<float>(i * 180) - fmodf(cameraX * 0.19f, 180.0f);
        Color ridge = darkMode
            ? Fade(i % 2 == 0 ? DARK_RED : DARK_BLUE, 0.28f)
            : Fade(i % 2 == 0 ? DARK_RED : DARK_BLUE, 0.12f);
        DrawTriangle({x, 620.0f}, {x + 105.0f, 390.0f + (i % 3) * 38.0f},
                     {x + 240.0f, 620.0f}, ridge);
    }
}

void DrawVectorRunner(const Runner& player) {
    float x = player.body.x;
    float y = player.body.y;
    Color runnerColor = player.tint;
    if (partyMode)
        runnerColor = ColorFromHSV(fmodf(static_cast<float>(GetTime()) * 130.0f + x, 360.0f),
                                   0.82f, 1.0f);
    float verticalScale = player.flipVerticalScale;
    float verticalScaleMagnitude = fabsf(verticalScale);
    float bounce = player.grounded ? sinf(player.animation) * 2.2f : 0.0f;
    float legSwing = player.grounded ? sinf(player.animation * 1.35f) * 7.0f : 2.0f;
    float spriteCenterY = y + PLAYER_H * 0.5f + bounce;
    if (player.controlled && cheatInvincible) {
        DrawEllipseLines(static_cast<int>(x + PLAYER_W * 0.5f),
                         static_cast<int>(spriteCenterY), 30.0f, 42.0f,
                         Fade(Color{75, 235, 248, 255}, 0.9f));
        DrawEllipseLines(static_cast<int>(x + PLAYER_W * 0.5f),
                         static_cast<int>(spriteCenterY), 34.0f, 46.0f,
                         Fade(Color{75, 235, 248, 255}, 0.5f));
    }
    auto point = [&](float localX, float localPositionY) {
        float offsetY = localPositionY - PLAYER_H * 0.5f;
        return Vector2{x + localX, spriteCenterY + offsetY * verticalScale};
    };
    auto localRect = [&](float left, float top, float width, float height, Color color) {
        float rectCenterY = spriteCenterY + (top + height * 0.5f - PLAYER_H * 0.5f) * verticalScale;
        Rectangle rect = {x + left, rectCenterY - height * verticalScaleMagnitude * 0.5f,
                          width, height * verticalScaleMagnitude};
        DrawRectangleRec(rect, color);
    };
    auto line = [&](Vector2 start, Vector2 end, float thickness, Color color) {
        DrawLineEx(start, end, max(0.75f, thickness * verticalScaleMagnitude), color);
    };
    float shadowY = player.gravity > 0 ? y + PLAYER_H + 5.0f : y - 5.0f;
    DrawEllipse(static_cast<int>(x + 19), static_cast<int>(shadowY),
                24.0f, 6.0f, Fade(BLACK, 0.27f));
    DrawTriangle(point(-9.0f, 27.0f), point(-25.0f, 23.0f + bounce * 0.25f),
                 point(-8.0f, 32.0f), Fade(runnerColor, 0.42f));
    DrawTriangle(point(-7.0f, 27.0f), point(-20.0f, 27.0f + bounce * 0.25f),
                 point(-7.0f, 31.0f), Fade(SPRITE_GOLD, 0.82f));

    localRect(1.0f, 23.0f, 12.0f, 19.0f, DEEP_NAVY);
    localRect(3.0f, 25.0f, 8.0f, 14.0f, NAVY_SURFACE);
    localRect(1.0f, 29.0f, 3.0f, 7.0f, Color{112, 82, 28, 255});
    localRect(8.0f, 20.0f, 23.0f, 25.0f, DEEP_NAVY);
    localRect(10.0f, 22.0f, 19.0f, 21.0f, runnerColor);
    localRect(10.0f, 38.0f, 19.0f, 5.0f, Color{34, 54, 82, 255});
    line(point(8.0f, 20.0f), point(31.0f, 20.0f), 2.0f, Color{4, 10, 24, 255});
    line(point(31.0f, 20.0f), point(31.0f, 45.0f), 2.0f, Color{4, 10, 24, 255});
    line(point(31.0f, 45.0f), point(8.0f, 45.0f), 2.0f, Color{4, 10, 24, 255});
    line(point(8.0f, 45.0f), point(8.0f, 20.0f), 2.0f, Color{4, 10, 24, 255});
    line(point(11.0f, 24.0f), point(29.0f, 24.0f), 2.0f, Fade(PALE_GOLD, 0.82f));
    line(point(11.0f, 41.0f), point(29.0f, 41.0f), 2.0f,
         Fade(Color{18, 30, 52, 255}, 0.8f));

    line(point(10.0f, 28.0f), point(3.0f, 36.0f), 7.0f, Color{19, 31, 53, 255});
    line(point(10.0f, 28.0f), point(3.0f, 35.0f), 4.0f, runnerColor);
    DrawCircleV(point(3.0f, 35.0f), 3.0f * verticalScaleMagnitude, SPRITE_GOLD);
    line(point(29.0f, 29.0f), point(34.0f, 36.0f), 7.0f, Color{19, 31, 53, 255});
    line(point(29.0f, 29.0f), point(34.0f, 35.0f), 4.0f, runnerColor);
    DrawCircleV(point(34.0f, 35.0f), 3.0f * verticalScaleMagnitude, SPRITE_GOLD);

    Vector2 rearHip = point(13.0f, 42.0f);
    Vector2 rearKnee = point(10.0f - legSwing, 47.0f);
    Vector2 rearBoot = point(8.0f - legSwing, 52.0f);
    Vector2 frontHip = point(27.0f, 42.0f);
    Vector2 frontKnee = point(29.0f + legSwing, 47.0f);
    Vector2 frontBoot = point(31.0f + legSwing, 52.0f);
    line(rearHip, rearKnee, 8.0f, Color{17, 28, 49, 255});
    line(rearKnee, rearBoot, 7.0f, Color{17, 28, 49, 255});
    line(frontHip, frontKnee, 8.0f, Color{17, 28, 49, 255});
    line(frontKnee, frontBoot, 7.0f, Color{17, 28, 49, 255});
    line(rearHip, rearKnee, 4.0f, Color{225, 237, 255, 255});
    line(rearKnee, rearBoot, 4.0f, runnerColor);
    line(frontHip, frontKnee, 4.0f, Color{225, 237, 255, 255});
    line(frontKnee, frontBoot, 4.0f, runnerColor);
    DrawCircleV(rearKnee, 3.2f * verticalScaleMagnitude, SPRITE_GOLD);
    DrawCircleV(frontKnee, 3.2f * verticalScaleMagnitude, SPRITE_GOLD);
    localRect(2.0f - legSwing, 49.0f, 13.0f, 6.0f, DEEP_NAVY);
    localRect(25.0f + legSwing, 49.0f, 13.0f, 6.0f, DEEP_NAVY);
    localRect(5.0f - legSwing, 50.0f, 8.0f, 2.0f, SPRITE_GOLD);
    localRect(28.0f + legSwing, 50.0f, 8.0f, 2.0f, SPRITE_GOLD);

    DrawCircleV(point(19.0f, 32.0f), 7.0f * verticalScaleMagnitude, Color{14, 25, 45, 255});
    DrawPoly(point(19.0f, 32.0f), 6, 5.0f * verticalScaleMagnitude, 30.0f, SPRITE_GOLD);
    DrawCircleV(point(19.0f, 32.0f), 2.0f * verticalScaleMagnitude, PALE_GOLD);
    DrawCircleV(point(12.0f, 27.0f), 2.2f * verticalScaleMagnitude, PALE_GOLD);
    DrawCircleV(point(27.0f, 27.0f), 2.2f * verticalScaleMagnitude, PALE_GOLD);

    DrawCircleV(point(20.0f, 12.0f), 16.0f * verticalScaleMagnitude, Color{15, 26, 47, 255});
    DrawCircleV(point(20.0f, 12.0f), 13.5f * verticalScaleMagnitude, runnerColor);
    DrawCircleV(point(17.0f, 8.0f), 7.0f * verticalScaleMagnitude, Fade(WHITE, 0.27f));
    line(point(11.0f, 3.0f), point(18.0f, 1.0f), 2.0f, Fade(WHITE, 0.88f));
    Vector2 eyeCenter = point(26.0f, 13.0f);
    Vector2 eyeHighlight = point(27.0f, 12.0f);
    DrawEllipse(static_cast<int>(eyeCenter.x), static_cast<int>(eyeCenter.y),
                7.5f, 5.5f * verticalScaleMagnitude, Color{12, 24, 45, 255});
    DrawEllipse(static_cast<int>(eyeHighlight.x), static_cast<int>(eyeHighlight.y),
                4.2f, 2.4f * verticalScaleMagnitude, PALE_GOLD);
    DrawCircleV(point(29.0f, 11.0f), 1.0f * verticalScaleMagnitude, WHITE);
    line(point(10.0f, 16.0f), point(17.0f, 18.0f), 2.0f, PALE_GOLD);
}

float SnapToRenderPixel(float value) {
    return roundf(value * canvasScale) / canvasScale;
}


void DrawRunner(const Runner& player) {
#ifdef USE_VECTOR_ART
    DrawVectorRunner(player);
#else
    const float x = player.body.x;
    const float centerY = player.body.y + player.body.height * 0.5f;
    Color tint = player.tint;
    if (partyMode)
        tint = ColorFromHSV(fmodf(static_cast<float>(GetTime()) * 130.0f + x, 360.0f),
                            0.82f, 1.0f);
    if (player.controlled && cheatInvincible) {
        DrawEllipseLines(static_cast<int>(x + player.body.width * 0.5f),
                         static_cast<int>(centerY), player.body.width * 0.8f,
                         player.body.height * 0.78f, Fade(Color{75, 235, 248, 255}, 0.9f));
        DrawEllipseLines(static_cast<int>(x + player.body.width * 0.5f),
                         static_cast<int>(centerY), player.body.width * 0.92f,
                         player.body.height * 0.86f, Fade(Color{75, 235, 248, 255}, 0.5f));
    }
    const int frame = player.grounded
        ? static_cast<int>(fabsf(player.animation * 1.35f)) % 4
        : (player.flipTimer < 1.0f ? 4 : 5);
    const float height = max(1.0f, player.body.height * fabsf(player.flipVerticalScale));
    Rectangle destination = {x, centerY - height * 0.5f, player.body.width, height};
    if (!DrawFrame(SpriteRunnerSheet, frame, 6, destination,
                   {player.body.width * 0.5f, height * 0.5f}, 0.0f, tint,
                   player.flipVerticalScale < 0.0f))
        DrawVectorRunner(player);
#endif
}

void LoadRunnerSprites() {
    LoadSpriteAsset(SpriteRunnerSheet);
}

void LoadBossSprites() {
    LoadSpriteAsset(SpriteRiftWarden);
}

void LoadDroneSprites() {
    LoadSpriteAsset(SpriteDroneSheet);
}

void LoadTerrainSprites() {
    LoadSpriteAsset(SpriteTerrainTiles);
}


void DrawVectorTerrainPiece(Rectangle bounds);

void DrawTerrainPiece(Rectangle bounds) {
#ifdef USE_VECTOR_ART
    DrawVectorTerrainPiece(bounds);
#else
    const bool ceilingSide = bounds.y <= FLOOR_Y * 0.5f;
    constexpr float tileSize = 64.0f;
    for (float y = bounds.y; y < bounds.y + bounds.height; y += tileSize) {
        const float height = min(tileSize, bounds.y + bounds.height - y);
        for (float x = bounds.x; x < bounds.x + bounds.width; x += tileSize) {
            const float width = min(tileSize, bounds.x + bounds.width - x);
            Rectangle destination = {x, y, width, height};
            if (!DrawFrame(SpriteTerrainTiles, 0, 4, destination,
                           {width * 0.5f, height * 0.5f}, 0.0f, WHITE,
                           ceilingSide))
                DrawVectorTerrainPiece(bounds);
            else
                continue;
            return;
        }
    }
#endif
}

void DrawVectorTerrainPiece(Rectangle bounds) {
    bool floorSide = bounds.y > FLOOR_Y * 0.5f;
    Color stone = darkMode ? Color{57, 68, 80, 255} : Color{105, 117, 122, 255};
    Color shade = darkMode ? Color{35, 44, 56, 255} : Color{78, 89, 94, 255};
    Color edge = darkMode ? Color{105, 119, 130, 255} : Color{151, 160, 162, 255};
    Rectangle slab = {bounds.x, bounds.y, bounds.width, bounds.height};
    DrawRectangleRec(slab, stone);
    DrawRectangleLinesEx(slab, 2.0f, shade);
    float lipY = floorSide ? bounds.y : bounds.y + bounds.height - 7.0f;
    DrawRectangle(static_cast<int>(bounds.x), static_cast<int>(lipY),
                  static_cast<int>(bounds.width), 7, edge);
    DrawRectangle(static_cast<int>(bounds.x), static_cast<int>(lipY + (floorSide ? 7.0f : -2.0f)),
                  static_cast<int>(bounds.width), 2, Fade(RAYWHITE, 0.34f));

    float seamY = floorSide ? bounds.y + 32.0f : bounds.y + bounds.height - 35.0f;
    for (float tileX = bounds.x + 82.0f; tileX < bounds.x + bounds.width; tileX += 82.0f) {
        DrawRectangle(static_cast<int>(tileX), static_cast<int>(bounds.y + 9.0f),
                      2, static_cast<int>(max(2.0f, bounds.height - 18.0f)), shade);
        DrawRectangle(static_cast<int>(tileX + 4.0f), static_cast<int>(seamY),
                      19, 2, Fade(edge, 0.52f));
    }
}

void DrawWorld() {
    float renderCameraX = SnapToRenderPixel(cameraX);
    BeginMode2D({{300.0f, 0.0f}, {renderCameraX + 300.0f, 0.0f}, 0.0f, 1.0f});
    for (const Rectangle& p : platforms) {
        float left = SnapToRenderPixel(p.x);
        float right = SnapToRenderPixel(p.x + p.width);
        float top = SnapToRenderPixel(p.y);
        float bottom = SnapToRenderPixel(p.y + p.height);
        float width = max(1.0f, right - left);
        float height = max(1.0f, bottom - top);
        DrawTerrainPiece({left, top, width, height});
    }
    for (const Drone& drone : drones) {
        if (!DrawFrame(SpriteDroneSheet, drone.riftWisp ? 1 : 0, 2, drone.body,
                       {drone.body.width * 0.5f, drone.body.height * 0.5f},
                       0.0f, WHITE)) {
        if (drone.riftWisp) {
            Vector2 center = {drone.body.x + drone.body.width * 0.5f,
                              drone.body.y + drone.body.height * 0.5f};
            float orbitAngle = drone.phase * 1.8f;
            Vector2 mote = {center.x + cosf(orbitAngle) * 19.0f,
                            center.y + sinf(orbitAngle) * 19.0f};
            DrawCircleV(center, 26.0f, Fade(BRIGHT_BLUE, 0.2f));
            DrawCircleLines(static_cast<int>(center.x), static_cast<int>(center.y),
                            19.0f, Fade(PALE_GOLD, 0.8f));
            DrawLineEx(center, mote, 2.0f, Fade(PALE_GOLD, 0.8f));
            DrawPoly(mote, 4, 5.0f, orbitAngle * RAD2DEG, PALE_ROSE);
            DrawCircleV(center, 12.0f, DARK_BLUE);
            DrawCircleV(center, 9.0f, BRIGHT_BLUE);
            DrawPoly(center, 4, 6.0f, -orbitAngle * RAD2DEG, PALE_GOLD);
            DrawCircleV(center, 2.5f, RAYWHITE);
        } else {
            Vector2 center = {drone.body.x + drone.body.width * 0.5f,
                              drone.body.y + drone.body.height * 0.5f};
            Color droneGlow = Color{102, 222, 235, 255};
            Color droneHull = Color{18, 30, 47, 255};
            Color droneTrim = Color{255, 183, 82, 255};
            DrawCircleV(center, 28.0f, Fade(droneGlow, 0.24f));
            DrawTriangle({drone.body.x + 2.0f, center.y},
                         {drone.body.x + 17.0f, drone.body.y + 3.0f},
                         {drone.body.x + 17.0f, drone.body.y + 27.0f},
                         droneTrim);
            DrawTriangle({drone.body.x + 46.0f, center.y},
                         {drone.body.x + 31.0f, drone.body.y + 3.0f},
                         {drone.body.x + 31.0f, drone.body.y + 27.0f},
                         droneTrim);
            DrawLineEx({drone.body.x + 4.0f, center.y},
                       {drone.body.x + 16.0f, drone.body.y + 5.0f}, 2.0f, RAYWHITE);
            DrawLineEx({drone.body.x + 4.0f, center.y},
                       {drone.body.x + 16.0f, drone.body.y + 25.0f}, 2.0f, RAYWHITE);
            DrawPoly(center, 6, 16.0f, drone.phase * 18.0f, droneHull);
            DrawPolyLines(center, 6, 16.0f, drone.phase * 18.0f, droneGlow);
            DrawCircleV(center, 8.0f, BRIGHT_BLUE);
            DrawCircleV(center, 4.0f, droneTrim);
            DrawCircleV(center, 2.0f, RAYWHITE);
            DrawLineEx({drone.body.x + 19.0f, center.y},
                       {drone.body.x + 29.0f, center.y}, 2.0f, PALE_ROSE);
        }
    
        }
    }
    if (players[0].alive) DrawRunner(players[0]);
    if (mode == Mode::CoOp) {
        for (int i = 1; i < coopPlayerCount; ++i)
            if (players[i].alive) DrawRunner(players[i]);
    }
    if (mode == Mode::Runner && players[1].alive) {
        Runner rival = players[1];
        rival.tint = Color{147, 44, 58, 255};
        DrawRunner(rival);
        DrawText("RIVAL", static_cast<int>(rival.body.x - 6), static_cast<int>(rival.body.y - 20),
                 13, PALE_ROSE);
    }
    if (mode == Mode::Boss) {
        float x = BossX();
        float y = 310.0f + sinf(gameTime * 1.8f) * 90.0f;
        DrawRiftWarden({x, y});
        Color bossLabelColor = darkMode ? PALE_ROSE : Color{30, 36, 54, 255};
        DrawEmphasizedText("SIR JAUDAT", static_cast<int>(x - 65.0f),
                           static_cast<int>(y - 83.0f), 18, bossLabelColor);
        if (bossFrenzyTimer > 0.0f)
            DrawEmphasizedText("RIFT SURGE!", static_cast<int>(x - 49.0f),
                               static_cast<int>(y + 53.0f), 16,
                               darkMode ? PALE_GOLD : Color{30, 36, 54, 255});
        for (const Projectile& p : projectiles) {
            Vector2 trail = {p.position.x - p.velocity.x * 0.035f,
                             p.position.y - p.velocity.y * 0.035f};
            DrawLineEx(trail, p.position, p.radius * 1.6f,
                       Fade(Color{255, 38, 43, 255}, 0.5f));
            DrawCircleV(p.position, p.radius + 7.0f, Fade(Color{255, 38, 43, 255}, 0.3f));
            DrawCircleV(p.position, p.radius, Color{222, 29, 43, 255});
            DrawCircleV({p.position.x - p.radius * 0.22f,
                         p.position.y - p.radius * 0.25f},
                        p.radius * 0.48f, Color{255, 93, 70, 255});
            DrawCircleV({p.position.x - p.radius * 0.28f,
                         p.position.y - p.radius * 0.32f},
                        p.radius * 0.2f, RAYWHITE);
        }
    }
    for (const Particle& p : particles) {
        float alpha = p.maxLife > 0.0f ? p.life / p.maxLife : 0.0f;
        DrawCircleV(p.position, p.size * (0.45f + alpha * 0.55f), Fade(p.color, alpha));
    }
    EndMode2D();
}

void DrawBloodOverlay() {
    if (deathSequenceActive)
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H,
                      Fade(Color{135, 8, 24, 255}, 0.07f * deathSequenceTimer / 1.15f));
    if (bloodSprites.empty()) return;
    for (const Splatter& splatter : bloodSplatters) {
        if (splatter.spriteIndex < 0 ||
            splatter.spriteIndex >= static_cast<int>(bloodSprites.size())) continue;
        const Texture2D& sprite = bloodSprites[splatter.spriteIndex];
        float alpha = std::clamp(splatter.life / splatter.maxLife, 0.0f, 1.0f);
        float width = sprite.width * splatter.scale;
        float height = sprite.height * splatter.scale;
        DrawTexturePro(sprite,
                       {0.0f, 0.0f, static_cast<float>(sprite.width),
                        static_cast<float>(sprite.height)},
                       {splatter.position.x, splatter.position.y, width, height},
                       {width * 0.5f, height * 0.5f}, splatter.rotation,
                       Fade(splatter.color, alpha));
    }
}

void DrawPanel(Rectangle rect) {
    DrawRectangle(static_cast<int>(rect.x + 5.0f), static_cast<int>(rect.y + 7.0f),
                  static_cast<int>(rect.width), static_cast<int>(rect.height),
                  Fade(BLACK, 0.24f));
    DrawRectangleRec(rect, darkMode ? Color{15, 25, 41, 248} : Color{249, 248, 243, 250});
    DrawRectangleLinesEx(rect, 1.5f, Fade(AccentColor(), 0.72f));
    DrawRectangle(static_cast<int>(rect.x + 20.0f), static_cast<int>(rect.y + 1.0f),
                  static_cast<int>(rect.width - 40.0f), 2,
                  Fade(AccentColor(), 0.82f));
}

void DrawCard(Rectangle rect, bool selected = false) {
    Color fill = darkMode ? Color{26, 38, 55, 246} : Color{255, 255, 255, 245};
    Color border = selected ? AccentColor()
                            : (darkMode ? Color{67, 82, 102, 255}
                                        : Color{204, 211, 210, 255});
    DrawRectangleRec(rect, fill);
    DrawRectangleLinesEx(rect, selected ? 2.0f : 1.0f, border);
}

void DrawCentered(const char* text, int y, int size, Color color) {
    float width = MeasureTextEx(UiFont(), text, static_cast<float>(size), 0.7f).x;
    DrawText(text, static_cast<int>((SCREEN_W - width) * 0.5f), y, size, color);
}

void DrawBoldCentered(const char* text, int y, int size, Color color) {
    float width = MeasureTextEx(UiFont(), text, static_cast<float>(size), 0.7f).x;
    DrawBoldText(text, static_cast<int>((SCREEN_W - width) * 0.5f), y, size, color);
}

Rectangle HelpButtonBounds();

void DrawHelpButton() {
    Rectangle bounds = HelpButtonBounds();
    bool hovered = CheckCollisionPointRec(CanvasMouse(), bounds);
    DrawRectangleRec(bounds, hovered ? Fade(AccentColor(), 0.92f)
                                     : Fade(darkMode ? DEEP_NAVY : WHITE, 0.94f));
    DrawRectangleLinesEx(bounds, 1.5f, AccentColor());
    DrawBoldText("?  INSTRUCTIONS", static_cast<int>(bounds.x + 9.0f),
                 static_cast<int>(bounds.y + 14.0f), 11,
                 hovered ? (darkMode ? DEEP_NAVY : RAYWHITE)
                         : (darkMode ? RAYWHITE : Color{24, 37, 61, 255}));
}

void DrawHelpPopup() {
    if (!helpPopupOpen) return;
    Rectangle popup = {730.0f, 377.0f, 532.0f, 266.0f};
    DrawPanel(popup);
    DrawText("HOW TO PLAY", 750, 392, 19, darkMode ? RAYWHITE : Color{24, 37, 61, 255});
    DrawRectangle(750, 422, 218, 1, Fade(AccentColor(), 0.7f));
    DrawRectangle(986, 422, 246, 1, Fade(AccentColor(), 0.7f));
    DrawText("KEYBOARD", 750, 430, 12, AccentColor());
    DrawText("SPACE / CLICK   Flip gravity (P1)", 750, 450, 12,
             darkMode ? Color{218, 228, 249, 255} : Color{43, 58, 81, 255});
    DrawText("W / LEFT CTRL   Player 2 (co-op)", 750, 469, 12,
             darkMode ? Color{218, 228, 249, 255} : Color{43, 58, 81, 255});
    DrawText("I / KEYPAD 8    Players 3 / 4", 750, 488, 12,
             darkMode ? Color{218, 228, 249, 255} : Color{43, 58, 81, 255});
    DrawText("LEFT / RIGHT   Choose mode", 750, 507, 12,
             darkMode ? Color{218, 228, 249, 255} : Color{43, 58, 81, 255});
    DrawText("UP / DOWN      Choose difficulty", 750, 526, 12,
             darkMode ? Color{218, 228, 249, 255} : Color{43, 58, 81, 255});
    DrawText("ENTER  Start / resume    ESC  Pause", 750, 545, 12,
             darkMode ? Color{218, 228, 249, 255} : Color{43, 58, 81, 255});
    DrawText("CO-OP  + / -   Add or remove runners", 750, 564, 12,
             darkMode ? Color{218, 228, 249, 255} : Color{43, 58, 81, 255});
    DrawText("R: Restart     Q: Main menu (paused)", 750, 583, 12,
             darkMode ? Color{218, 228, 249, 255} : Color{43, 58, 81, 255});

    DrawText("RULES & MENUS", 986, 430, 12, AccentColor());
    DrawText("Flip between floor and ceiling; avoid", 986, 450, 12,
             darkMode ? Color{218, 228, 249, 255} : Color{43, 58, 81, 255});
    DrawText("gaps, terrain, drones and your rival.", 986, 469, 12,
             darkMode ? Color{218, 228, 249, 255} : Color{43, 58, 81, 255});
    DrawText("Sir Jaudat: survive for 120 seconds.", 986, 488, 12,
             darkMode ? Color{218, 228, 249, 255} : Color{43, 58, 81, 255});
    DrawText("F1 Settings   F2 Records   F3 Skins", 986, 517, 12,
             darkMode ? Color{218, 228, 249, 255} : Color{43, 58, 81, 255});
    DrawText("F4 Profile    F5 Story     F6 Help", 986, 536, 12,
             darkMode ? Color{218, 228, 249, 255} : Color{43, 58, 81, 255});
    DrawText("F11 Fullscreen    M Sound    Mouse: click", 986, 555, 12,
             darkMode ? Color{218, 228, 249, 255} : Color{43, 58, 81, 255});
    DrawText("Secrets: RIFT, BOOST, PARTY, JAUDAT", 986, 574, 12, AccentColor());
}

void DrawHud() {
    DrawRectangle(18, 18, 432, 83, Fade(darkMode ? BLACK : WHITE, 0.78f));
    DrawText(TextFormat("%s  /  %s", DifficultyName(), mode == Mode::Boss ? "BOSS" :
                        mode == Mode::CoOp ? "CO-OP" :
                        mode == Mode::Solo ? "SOLO" : "RIVAL RUN"), 34, 28, 16, AccentColor());
    DrawText(TextFormat("%d m", roundDistance), 34, 53, 26, darkMode ? RAYWHITE : Color{21, 33, 54, 255});
    DrawText(TextFormat("XP %d    STREAK x%d", totalXp, streak), 180, 59, 15,
             darkMode ? Color{203, 219, 255, 255} : Color{40, 58, 84, 255});
    if (mode == Mode::Boss) {
        float progress = std::clamp(gameTime / BOSS_SURVIVE_SECONDS, 0.0f, 1.0f);
        DrawRectangle(850, 19, 327, 64, DEEP_NAVY);
        DrawRectangleLinesEx({850.0f, 19.0f, 327.0f, 64.0f}, 2.0f,
                             BRIGHT_RED);
        DrawBoldText("SIR JAUDAT TRIAL", 864, 27, 19, PALE_ROSE);
        DrawRectangle(860, 60, 300, 14, Fade(BLACK, 0.35f));
        DrawRectangle(860, 60, static_cast<int>(300.0f * progress), 14, BRIGHT_RED);
        DrawText(TextFormat("%d / 120 sec", static_cast<int>(gameTime)), 1168, 56, 16,
                 Color{255, 255, 255, 255});
    }
    DrawText("SPACE: FLIP     ESC: PAUSE", 20, 681, 16,
             darkMode ? Color{217, 229, 255, 255} : Color{35, 56, 84, 255});
    if (cheatInvincible || cheatBoost)
        DrawText(TextFormat("%s%s", cheatInvincible ? "RIFT SHIELD " : "",
                            cheatBoost ? "BOOST" : ""), 480, 30, 17,
                 PALE_ROSE);
    if (mode == Mode::CoOp)
        DrawText(TextFormat("CO-OP %dP | P1 SPACE  P2 W  P3 I  P4 KP8", coopPlayerCount),
                 430, 681, 14, Color{172, 181, 197, 255});
}

void DrawTitle() {
    DrawPanel({218.0f, 72.0f, 844.0f, 578.0f});
    DrawBoldCentered("GRAVITY GUY", 105, 54, darkMode ? PALE_ROSE : Color{31, 57, 55, 255});
    DrawBoldCentered("FLIP. DODGE. OUTRUN THE RIFT.", 161, 17, AccentColor());
    DrawCard({255.0f, 194.0f, 460.0f, 356.0f});
    DrawCard({735.0f, 194.0f, 290.0f, 356.0f});

    Color text = darkMode ? Color{224, 232, 241, 255} : Color{43, 58, 81, 255};
    DrawBoldText("RUNNER", 280, 211, 13, text);
    DrawRectangleRec({280.0f, 236.0f, 410.0f, 42.0f},
                     Fade(AccentColor(), darkMode ? 0.18f : 0.14f));
    DrawRectangleLinesEx({280.0f, 236.0f, 410.0f, 42.0f}, 1.0f,
                         Fade(AccentColor(), 0.7f));
    DrawText(playerName.c_str(), 296, 246, 21, darkMode ? PALE_ROSE : Color{31, 57, 55, 255});
    DrawBoldText("GAME MODE", 280, 294, 13, text);
    const char* modeName = mode == Mode::Runner ? "RIVAL RUN" :
                           mode == Mode::Solo ? "SOLO RUN  (NO RIVAL)" :
                           mode == Mode::CoOp ? TextFormat("LOCAL CO-OP  (%d PLAYERS)",
                                                          coopPlayerCount) :
                           "SIR JAUDAT";
    Color modeColor = mode == Mode::Boss
        ? (darkMode ? PALE_ROSE : Color{117, 70, 50, 255}) : AccentColor();
    DrawRectangleRec({280.0f, 315.0f, 410.0f, 46.0f}, darkMode ? NAVY_SURFACE : WHITE);
    DrawRectangleLinesEx({280.0f, 315.0f, 410.0f, 46.0f}, 1.0f,
                         Fade(AccentColor(), 0.7f));
    DrawBoldText(TextFormat("<   %s   >", modeName), 294, 328,
                 mode == Mode::Boss ? 16 : 18, modeColor);
    DrawBoldText("DIFFICULTY", 280, 378, 13, text);
    DrawRectangleRec({280.0f, 400.0f, 410.0f, 38.0f}, darkMode ? NAVY_SURFACE : WHITE);
    DrawRectangleLinesEx({280.0f, 400.0f, 410.0f, 38.0f}, 1.0f,
                         Fade(AccentColor(), 0.7f));
    DrawBoldText(TextFormat("<   %s   >", DifficultyName()), 294, 409, 17, AccentColor());
    DrawRectangleRec({280.0f, 462.0f, 410.0f, 50.0f}, AccentColor());
    DrawBoldText("START RUN", 298, 477, 20, darkMode ? DEEP_NAVY : RAYWHITE);
    DrawText("ENTER", 620, 480, 13, darkMode ? DEEP_NAVY : RAYWHITE);

    DrawText("QUICK ACCESS", 758, 211, 13, AccentColor());
    DrawText(TextFormat("XP  %d", totalXp), 758, 235, 16, text);
    DrawText(TextFormat("BEST STREAK  x%d", bestStreak), 758, 256, 13,
             darkMode ? Color{181, 198, 219, 255} : Color{67, 83, 99, 255});
    DrawCircle(773, 286, 8.0f, SKINS[skinIndex]);
    DrawText(TextFormat("EQUIPPED  %s", SKIN_NAMES[skinIndex]), 790, 279, 12, text);
    const char* actions[] = {"SETTINGS", "LEADERBOARDS", "SKIN STUDIO", "STORY", "PROFILE"};
    for (int i = 0; i < 5; ++i) {
        int y = 302 + i * 43;
        DrawCard({758.0f, static_cast<float>(y), 244.0f, 36.0f},
                 CheckCollisionPointRec(CanvasMouse(), {758.0f, static_cast<float>(y),
                                                        244.0f, 36.0f}));
        DrawText(actions[i], 772, y + 10, 13, text);
        DrawText(">", 978, y + 9, 15, AccentColor());
    }
    DrawCentered("TYPE TO EDIT NAME    ARROWS: SELECT    F6 / ? : HELP", 588, 13,
                 darkMode ? Color{181, 198, 219, 255} : Color{67, 83, 99, 255});
}

void DrawFullscreenButton() {
    Rectangle bounds = {1081.0f, 18.0f, 181.0f, 34.0f};
    bool hovered = CheckCollisionPointRec(CanvasMouse(), bounds);
    DrawRectangleRec(bounds, hovered ? Fade(AccentColor(), 0.62f) : Fade(BLACK, 0.72f));
    DrawRectangleLinesEx(bounds, 2.0f, AccentColor());
    DrawText(IsWindowFullscreen() ? "F11 WINDOWED" : "F11 FULLSCREEN",
             1093, 27, 14, darkMode ? RAYWHITE : Color{24, 37, 61, 255});
}

Rectangle SoundToggleBounds() {
    return {1081.0f, 91.0f, 181.0f, 34.0f};
}

Rectangle HelpButtonBounds() {
    return {1144.0f, 652.0f, 118.0f, 44.0f};
}

void DrawSoundToggle() {
    Rectangle bounds = SoundToggleBounds();
    bool hovered = CheckCollisionPointRec(CanvasMouse(), bounds);
    DrawRectangleRec(bounds, hovered ? Fade(AccentColor(), 0.62f) : Fade(BLACK, 0.78f));
    DrawRectangleLinesEx(bounds, 2.0f, soundEnabled ? AccentColor() : MUTED_RED);
    DrawBoldText(soundEnabled ? "SOUND ON  |  MUTE" : "SOUND MUTED  |  UNMUTE",
                 1091, 100, 13, darkMode ? RAYWHITE : Color{24, 37, 61, 255});
}

void DrawMenuBackground() {
    DrawCircle(170, 160, 42.0f, Fade(BRIGHT_BLUE, 0.12f));
    DrawCircle(1110, 500, 94.0f, Fade(DARK_RED, 0.16f));
}

void DrawSettings() {
    DrawMenuBackground();
    DrawPanel({250.0f, 78.0f, 780.0f, 570.0f});
    DrawCentered("SETTINGS", 105, 36, darkMode ? RAYWHITE : Color{24, 37, 61, 255});
    const char* labels[] = {"MANUAL SPEED", "DIFFICULTY", "SCENERY", "PLAYER SKIN",
                            "COLOR THEME", "SOUND", "RESTART RUN", "BACK / RESUME"};
    Color text = darkMode ? Color{218, 228, 249, 255} : Color{43, 58, 81, 255};
    for (int i = 0; i < 6; ++i) {
        int x = 285 + (i % 2) * 380;
        int y = 174 + (i / 2) * 82;
        Rectangle bounds = {static_cast<float>(x), static_cast<float>(y), 360.0f, 68.0f};
        bool selected = i == settingsSelection;
        DrawCard(bounds, selected);
        Color row = selected ? AccentColor() : text;
        DrawText(labels[i], x + 16, y + 10, 12, darkMode ? GRAY : DARKGRAY);
        string value;
        if (i == 0) value = TextFormat("%.1fx", speedSetting);
        if (i == 1) value = DifficultyName();
        if (i == 2) value = backgroundStyle == 0 ? "STARS" : backgroundStyle == 1 ? "SUNSET" : "AURORA";
        if (i == 3) value = SKIN_NAMES[skinIndex];
        if (i == 4) value = darkMode ? "DARK" : "LIGHT";
        if (i == 5) value = soundEnabled ? "ON" : "OFF";
        DrawText(TextFormat("<  %s  >", value.c_str()), x + 16, y + 34, 16, row);
    }
    for (int i = 6; i < 8; ++i) {
        int x = i == 6 ? 285 : 665;
        Rectangle bounds = {static_cast<float>(x), 438.0f, 360.0f, 58.0f};
        DrawCard(bounds, i == settingsSelection);
        const char* action = i == 6 ? "RESTART RUN" :
            (settingsReturnScreen == Screen::Paused ? "RESUME" : "BACK TO TITLE");
        DrawText(action, x + 16, 458, 15, i == settingsSelection ? AccentColor() : text);
    }
    DrawCentered("UP / DOWN: SELECT    LEFT / RIGHT: CHANGE    ENTER: CONFIRM    ESC: BACK",
                 565, 13, text);
}

void DrawShop() {
    DrawMenuBackground();
    DrawPanel({310.0f, 94.0f, 660.0f, 525.0f});
    DrawCentered("SKIN STUDIO", 120, 38, darkMode ? RAYWHITE : Color{24, 37, 61, 255});
    DrawCentered(TextFormat("XP WALLET: %d", totalXp), 171, 20, AccentColor());
    for (int i = 0; i < 5; ++i) {
        int x = 390 + i * 101;
        bool selected = i == skinSelection;
        DrawCircle(x + 32, 273, selected ? 33.0f : 27.0f, SKINS[i]);
        DrawCircle(x + 40, 266, 5.0f, WHITE);
        DrawText(SKIN_NAMES[i], x, 323, 13, darkMode ? RAYWHITE : Color{24, 37, 61, 255});
        bool owned = (ownedSkins & (1U << i)) != 0;
        DrawText(owned ? "OWNED" : TextFormat("%d XP", SKIN_COSTS[i]), x - 3, 346, 13,
                 owned ? (darkMode ? PALE_ROSE : Color{119, 42, 51, 255})
                       : (darkMode ? Color{184, 164, 167, 255} : Color{91, 56, 61, 255}));
        if (selected) DrawRectangleLines(x - 8, 230, 80, 140, AccentColor());
    }
    DrawCentered("LEFT / RIGHT: SELECT     ENTER: BUY OR EQUIP     ESC: BACK", 520, 16,
                 darkMode ? Color{218, 228, 249, 255} : Color{43, 58, 81, 255});
    DrawCentered("Earn XP by running farther. All owned skins are saved.", 558, 15, AccentColor());
}

void DrawLeaderboard() {
    DrawMenuBackground();
    DrawPanel({300.0f, 76.0f, 680.0f, 572.0f});
    DrawCentered("RIFT RECORDS", 100, 38, darkMode ? RAYWHITE : Color{24, 37, 61, 255});
    DrawCentered(DifficultyName(), 152, 21, AccentColor());
    DrawText("<", 430, 150, 25, AccentColor());
    DrawText(">", 840, 150, 25, AccentColor());
    Color columnText = darkMode ? GRAY : DARKGRAY;
    DrawText("RANK", 392, 206, 16, columnText);
    DrawText("RUNNER", 510, 206, 16, columnText);
    DrawText("DISTANCE", 790, 206, 16, columnText);
    auto& board = leaderboards[difficulty];
    for (int i = 0; i < 10; ++i) {
        int y = 243 + i * 34;
        if (i < static_cast<int>(board.size())) {
            DrawText(TextFormat("%02d", i + 1), 400, y, 19,
                     i == 0 ? (darkMode ? PALE_ROSE : Color{119, 42, 51, 255})
                            : (darkMode ? LIGHTGRAY : DARKGRAY));
            DrawText(board[i].name.c_str(), 510, y, 19, darkMode ? RAYWHITE : DARKGRAY);
            DrawText(TextFormat("%d m", board[i].distance), 790, y, 19, AccentColor());
        } else {
            DrawText(TextFormat("%02d   ---", i + 1), 400, y, 18, Fade(GRAY, 0.65f));
        }
    }
    DrawCentered("LEFT / RIGHT: CHANGE LEVEL     ESC: BACK", 595, 15,
                 darkMode ? Color{218, 228, 249, 255} : Color{43, 58, 81, 255});
}

void DrawHighScores() {
    DrawMenuBackground();
    DrawPanel({300.0f, 95.0f, 680.0f, 530.0f});
    DrawCentered("RUNNER PROFILE", 124, 38, darkMode ? RAYWHITE : Color{24, 37, 61, 255});
    DrawCentered(TextFormat("TOTAL XP: %d       BEST STREAK: x%d", totalXp, bestStreak),
                 183, 21, AccentColor());
    DrawText("LEVEL", 402, 249, 16, GRAY);
    DrawText("PERSONAL BEST", 625, 249, 16, GRAY);
    for (int i = 0; i < 3; ++i) {
        int best = leaderboards[i].empty() ? 0 : leaderboards[i].front().distance;
        DrawText(leaderboardNames[i].c_str(), 410, 294 + i * 58, 22,
                 darkMode ? RAYWHITE : Color{24, 37, 61, 255});
        DrawText(TextFormat("%d m", best), 660, 294 + i * 58, 22, AccentColor());
    }
    DrawCentered(TextFormat("RUNS STARTED: %d      EQUIPPED: %s", runNumber, SKIN_NAMES[skinIndex]),
                 508, 18, darkMode ? Color{203, 221, 255, 255} : Color{43, 58, 81, 255});
    DrawCentered("ESC: BACK    F2: LEVEL LEADERBOARDS", 570, 15,
                 darkMode ? Color{218, 228, 249, 255} : Color{43, 58, 81, 255});
}

void DrawStory() {
    DrawMenuBackground();
    DrawPanel({290.0f, 95.0f, 700.0f, 520.0f});
    DrawCentered("THE RIFT RUNNER", 124, 37, darkMode ? RAYWHITE : Color{24, 37, 61, 255});
    const char* lines[] = {
        "The sky split open above the last city.",
        "Gravity began to drift between the floor and the stars.",
        "You are a courier carrying the only map through the Rift.",
        "A rival follows your trail. Deep in the Rift, a radiant",
        "guardian drifts between the stars and tests every runner.",
        "",
        "Flip gravity to dodge hazards, outrun the rival, and keep",
        "the map alive. Every run writes a new piece of the story."
    };
    for (int i = 0; i < 8; ++i)
        DrawCentered(lines[i], 220 + i * 39, 19, darkMode ? Color{218, 228, 249, 255}
                                                         : Color{43, 58, 81, 255});
    DrawCentered("PRESS ENTER OR ESC TO CONTINUE", 548, 17, AccentColor());
}

void DrawPause() {
    DrawRectangle(0, 0, SCREEN_W, SCREEN_H, Fade(BLACK, 0.63f));
    DrawPanel({400.0f, 170.0f, 480.0f, 390.0f});
    DrawCentered("PAUSED", 205, 40, darkMode ? RAYWHITE : Color{24, 37, 61, 255});
    DrawCentered("ESC / ENTER   RESUME", 286, 21, AccentColor());
    Color text = darkMode ? RAYWHITE : Color{24, 37, 61, 255};
    DrawCentered("F1   SETTINGS", 338, 19, text);
    DrawCentered("R   RESTART ROUND", 382, 19, text);
    DrawCentered("Q   QUIT TO TITLE", 426, 19, text);
    DrawCentered("The Rift can wait.", 493, 16,
                 darkMode ? Color{167, 193, 229, 255} : Color{57, 75, 101, 255});
}

void DrawGameOver() {
    DrawMenuBackground();
    DrawPanel({220.0f, 80.0f, 840.0f, 570.0f});
    Color panelText = darkMode ? RAYWHITE : Color{24, 37, 61, 255};
    DrawCentered(mode == Mode::Boss && gameTime >= BOSS_SURVIVE_SECONDS
                 ? "RIFT RESTORED!" : "RUN COMPLETE", 107, 39,
                 mode == Mode::Boss && gameTime >= BOSS_SURVIVE_SECONDS
                 ? (darkMode ? PALE_GOLD : Color{39, 112, 96, 255})
                 : (darkMode ? Color{205, 106, 115, 255} : Color{137, 38, 49, 255}));
    DrawCard({255.0f, 172.0f, 365.0f, 236.0f});
    DrawCard({635.0f, 172.0f, 390.0f, 236.0f});
    DrawText("DISTANCE", 279, 193, 13, darkMode ? GRAY : DARKGRAY);
    DrawText(TextFormat("%d m", lastScore), 279, 215, 37, panelText);
    DrawRectangle(279, 267, 317, 1, Fade(AccentColor(), 0.6f));
    DrawText("XP EARNED", 279, 282, 12, darkMode ? GRAY : DARKGRAY);
    DrawText(TextFormat("+%d", lastRoundXp + roundBonusXp), 279, 301, 22, AccentColor());
    DrawText(TextFormat("RUN %d   +   STREAK %d", lastRoundXp, roundBonusXp),
             350, 307, 12, darkMode ? Color{202, 221, 255, 255} : Color{42, 65, 94, 255});
    DrawText(TextFormat("STREAK  x%d    /    BEST  x%d", streak, bestStreak),
             279, 369, 14, panelText);

    DrawText("RUN SUMMARY", 659, 193, 13, darkMode ? GRAY : DARKGRAY);
    if (mode == Mode::Boss) {
        DrawText(TextFormat("SURVIVED  %d SEC", static_cast<int>(gameTime)),
                 659, 219, 21, darkMode ? PALE_ROSE : Color{119, 42, 51, 255});
    } else {
        DrawText(TextFormat("%s  /  %s", DifficultyName(),
                            mode == Mode::CoOp ? "CO-OP" :
                            mode == Mode::Solo ? "SOLO" : "RIVAL RUN"),
                 659, 219, 19, AccentColor());
    }
    DrawText(newRecord ? "NEW PERSONAL RECORD" : "RUN SAVED TO RECORDS",
             659, 252, 13, newRecord ? AccentColor()
                                     : (darkMode ? Color{171, 183, 197, 255}
                                                 : Color{37, 61, 84, 255}));
    DrawRectangle(659, 280, 342, 1, Fade(AccentColor(), 0.6f));
    DrawText("RUNNER NAME", 659, 294, 12, darkMode ? GRAY : DARKGRAY);
    DrawRectangleRec({659.0f, 316.0f, 342.0f, 39.0f},
                     Fade(AccentColor(), darkMode ? 0.18f : 0.12f));
    DrawRectangleLinesEx({659.0f, 316.0f, 342.0f, 39.0f}, 1.0f,
                         Fade(AccentColor(), 0.6f));
    DrawText(TextFormat("%s  (TYPE TO EDIT)", playerName.c_str()), 673, 328, 14, panelText);

    DrawRectangleRec({255.0f, 431.0f, 770.0f, 48.0f}, AccentColor());
    DrawBoldText("RUN AGAIN", 278, 445, 18, darkMode ? DEEP_NAVY : RAYWHITE);
    DrawText("ENTER", 951, 447, 13, darkMode ? DEEP_NAVY : RAYWHITE);
    const char* actions[] = {"LEADERBOARDS", "PROFILE", "MAIN MENU"};
    for (int i = 0; i < 3; ++i) {
        int x = 255 + i * 262;
        DrawCard({static_cast<float>(x), 492.0f, 246.0f, 40.0f});
        DrawText(actions[i], x + 17, 505, 13, panelText);
        DrawText(">", x + 218, 503, 15, AccentColor());
    }
    DrawCentered("ESC: MAIN MENU    F1: SETTINGS", 568, 13,
                 darkMode ? Color{181, 198, 219, 255} : Color{67, 83, 99, 255});
}

void PushCharacter(int key) {
    if (key >= 32 && key <= 125 && playerName.size() < 12)
        playerName.push_back(static_cast<char>(key));
}

void ReadPlayerName() {
    int c = GetCharPressed();
    while (c > 0) {
        PushCharacter(c);
        c = GetCharPressed();
    }
    if (IsKeyPressed(KEY_BACKSPACE) && !playerName.empty()) playerName.pop_back();
}

void CycleMode(int direction) {
    int value = static_cast<int>(mode);
    value = (value + 4 + direction) % 4;
    mode = static_cast<Mode>(value);
}

void AdjustCoopPlayers(int direction) {
    coopPlayerCount = std::clamp(coopPlayerCount + direction, 2, 4);
}

void ChangeSetting(int direction) {
    switch (settingsSelection) {
        case 0: speedSetting = std::clamp(speedSetting + direction * 0.1f, 0.6f, 1.8f); break;
        case 1: difficulty = (difficulty + 3 + direction) % 3; break;
        case 2: backgroundStyle = (backgroundStyle + 3 + direction) % 3; break;
        case 3: {
            int candidate = (skinIndex + 5 + direction) % 5;
            if (ownedSkins & (1U << candidate)) {
                skinIndex = candidate;
                players[0].tint = SKINS[skinIndex];
            }
            break;
        }
        case 4: darkMode = !darkMode; break;
        case 5: soundEnabled = !soundEnabled; break;
        default: break;
    }
}

void EquipOrBuySkin(int index) {
    skinSelection = index;
    if (ownedSkins & (1U << skinSelection)) {
        skinIndex = skinSelection;
        SaveGame();
        PlayCue(scoreSound);
    } else if (totalXp >= SKIN_COSTS[skinSelection]) {
        totalXp -= SKIN_COSTS[skinSelection];
        ownedSkins |= 1U << skinSelection;
        skinIndex = skinSelection;
        SaveGame();
        PlayCue(scoreSound);
    }
}

void HandleTitleInput() {
    ReadPlayerName();
    if (MouseClicked({280.0f, 315.0f, 410.0f, 46.0f})) {
        float mouseX = CanvasMouse().x;
        if (mode == Mode::CoOp && mouseX < 335.0f) AdjustCoopPlayers(-1);
        else if (mode == Mode::CoOp && mouseX > 635.0f) AdjustCoopPlayers(1);
        else CycleMode(1);
    }
    if (MouseClicked({280.0f, 400.0f, 410.0f, 38.0f}))
        difficulty = (difficulty + (CanvasMouse().x < 485.0f ? 2 : 1)) % 3;
    if (MouseClicked({280.0f, 462.0f, 410.0f, 50.0f})) {
        if (playerName.empty()) playerName = "Runner";
        ResetLevel();
    }
    if (MouseClicked({758.0f, 302.0f, 244.0f, 36.0f})) {
        settingsReturnScreen = Screen::Title;
        settingsSelection = 0;
        screen = Screen::Settings;
    }
    if (MouseClicked({758.0f, 345.0f, 244.0f, 36.0f})) screen = Screen::Leaderboard;
    if (MouseClicked({758.0f, 388.0f, 244.0f, 36.0f})) {
        skinSelection = skinIndex;
        screen = Screen::Shop;
    }
    if (MouseClicked({758.0f, 431.0f, 244.0f, 36.0f})) screen = Screen::Story;
    if (MouseClicked({758.0f, 474.0f, 244.0f, 36.0f})) screen = Screen::HighScores;
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_RIGHT)) {
        CycleMode(IsKeyPressed(KEY_RIGHT) ? 1 : -1);
    }
    if (IsKeyPressed(KEY_UP)) difficulty = (difficulty + 2) % 3;
    if (IsKeyPressed(KEY_DOWN)) difficulty = (difficulty + 1) % 3;
    if (mode == Mode::CoOp && (IsKeyPressed(KEY_KP_ADD) || IsKeyPressed(KEY_EQUAL)))
        AdjustCoopPlayers(1);
    if (mode == Mode::CoOp && (IsKeyPressed(KEY_KP_SUBTRACT) || IsKeyPressed(KEY_MINUS)))
        AdjustCoopPlayers(-1);
    if (IsKeyPressed(KEY_F1)) {
        settingsReturnScreen = Screen::Title;
        settingsSelection = 0;
        screen = Screen::Settings;
    }
    if (IsKeyPressed(KEY_F2)) screen = Screen::Leaderboard;
    if (IsKeyPressed(KEY_F3)) {
        skinSelection = skinIndex;
        screen = Screen::Shop;
    }
    if (IsKeyPressed(KEY_F4)) screen = Screen::HighScores;
    if (IsKeyPressed(KEY_F5)) screen = Screen::Story;
    if (IsKeyPressed(KEY_ENTER)) {
        if (playerName.empty()) playerName = "Runner";
        ResetLevel();
    }
}

void HandleSettingsInput() {
    for (int i = 0; i < 6; ++i) {
        Rectangle row = {285.0f + (i % 2) * 380.0f,
                         174.0f + (i / 2) * 82.0f, 360.0f, 68.0f};
        if (MouseClicked(row)) {
            settingsSelection = i;
            if (CanvasMouse().x >= row.x + 210.0f)
                ChangeSetting(CanvasMouse().x >= row.x + 285.0f ? 1 : -1);
            SaveGame();
            return;
        }
    }
    for (int i = 6; i < 8; ++i) {
        Rectangle action = {i == 6 ? 285.0f : 665.0f, 438.0f, 360.0f, 58.0f};
        if (MouseClicked(action)) {
            settingsSelection = i;
            if (i == 6) ResetLevel();
            else
                screen = settingsReturnScreen == Screen::Paused ? Screen::Playing : Screen::Title;
            if (screen == Screen::Settings) SaveGame();
            return;
        }
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        screen = settingsReturnScreen;
        return;
    }
    if (IsKeyPressed(KEY_UP)) settingsSelection = (settingsSelection + 7) % 8;
    if (IsKeyPressed(KEY_DOWN)) settingsSelection = (settingsSelection + 1) % 8;
    bool left = IsKeyPressed(KEY_LEFT);
    bool right = IsKeyPressed(KEY_RIGHT);
    if (left || right) {
        ChangeSetting(right ? 1 : -1);
        SaveGame();
    }
    if (IsKeyPressed(KEY_ENTER)) {
        if (settingsSelection == 6) ResetLevel();
        if (settingsSelection == 7)
            screen = settingsReturnScreen == Screen::Paused ? Screen::Playing : Screen::Title;
    }
}

void UpdateGame(float dt) {
    if (IsKeyPressed(KEY_ESCAPE)) { screen = Screen::Paused; return; }
    ReadSecretInput();
    bool mouseFlip = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    flipPressed[0] = IsKeyPressed(KEY_SPACE) || mouseFlip;
    if (mode == Mode::CoOp) {
        if (coopPlayerCount > 1)
            flipPressed[1] = IsKeyPressed(KEY_W) || IsKeyPressed(KEY_LEFT_CONTROL);
        if (coopPlayerCount > 2) flipPressed[2] = IsKeyPressed(KEY_I);
        if (coopPlayerCount > 3) flipPressed[3] = IsKeyPressed(KEY_KP_8);
    }
    gameTime += dt;
    while (nextChunkX < players[0].body.x + SCREEN_W + CHUNK_W) {
        AddChunk(nextChunkX);
        nextChunkX += CHUNK_W;
    }
    StepDrones(dt);
    StepRunner(players[0], 0, dt);
    if (mode == Mode::Runner) StepRival(dt);
    else if (mode == Mode::CoOp) {
        for (int i = 1; i < coopPlayerCount; ++i) StepRunner(players[i], i, dt);
    }
    else if (mode == Mode::Boss) StepBoss(dt);

    cameraX = players[0].body.x - 300.0f;
    roundDistance = max(0, static_cast<int>((players[0].body.x - 100.0f) / 10.0f));
    TrimLevel(cameraX - 800.0f);
    UpdateParticles(dt);
    if (mode == Mode::Runner && players[1].alive && !cheatInvincible &&
        CheckCollisionRecs(players[0].body, players[1].body))
        players[0].alive = false;
    if (mode == Mode::CoOp) {
        for (int i = 0; i < coopPlayerCount; ++i) {
            if (!players[i].alive) {
                if (players[0].alive) BeginDeathSequence(i);
                players[0].alive = false;
                break;
            }
        }
    }
    if (mode == Mode::Boss && gameTime >= BOSS_SURVIVE_SECONDS) {
        if (players[0].alive) {
            RegisterRound();
            return;
        }
    }
    if (cheatInvincible) {
        players[0].alive = true;
        deathSequenceActive = false;
        deathSequenceTimer = 0.0f;
    }
    if (!players[0].alive && !deathSequenceActive) {
        int runnerIndex = 0;
        if (mode == Mode::CoOp) {
            for (int i = 0; i < coopPlayerCount; ++i) {
                if (!players[i].alive) {
                    runnerIndex = i;
                    break;
                }
            }
        }
        BeginDeathSequence(runnerIndex);
    }
}
}

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(SCREEN_W, SCREEN_H, "Gravity Guy - Rift Runner");
    SetWindowMinSize(960, 540);
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    uiFont = LoadFontEx("C:\\Windows\\Fonts\\segoeui.ttf", 48, nullptr, 0);
    if (IsFontValid(uiFont)) customUiFontLoaded = true;
    else {
        uiFont = LoadFontEx("C:\\Windows\\Fonts\\arial.ttf", 48, nullptr, 0);
        customUiFontLoaded = IsFontValid(uiFont);
    }
    if (!customUiFontLoaded) uiFont = GetFontDefault();
    const char* bloodSpritePaths[] = {
        "assets\\blood\\splat00.png",
        "assets\\blood\\splat07.png",
        "assets\\blood\\splat14.png",
        "assets\\blood\\splat21.png",
        "assets\\blood\\splat28.png"
    };
    for (const char* path : bloodSpritePaths) {
        Texture2D sprite = LoadTexture(path);
        if (sprite.id == 0) {
            TraceLog(LOG_WARNING, "Could not load blood sprite: %s", path);
            continue;
        }
        SetTextureFilter(sprite, TEXTURE_FILTER_BILINEAR);
        bloodSprites.push_back(sprite);
    }
    LoadPlanetSprites();
    LoadFlameSprites();
    LoadRunnerSprites();
    LoadBossSprites();
    LoadDroneSprites();
    LoadTerrainSprites();
    SetRandomSeed(static_cast<unsigned int>(GetTime() * 1000.0));
    InitAudioDevice();
    if (IsAudioDeviceReady()) {
        audioReady = true;
        musicSound = CreateSpaceMusic();
        flipSound = CreateTone(0.13f, 680.0f, 0.15f, false);
        hitSound = CreateTone(0.45f, 110.0f, 0.18f, false);
        scoreSound = CreateTone(0.28f, 880.0f, 0.10f, false);
        deathSound = CreateDeathSound();
    }
    LoadSave();

    while (!WindowShouldClose()) {
        UpdateCanvasViewport();
        float dt = std::clamp(GetFrameTime(), 0.0f, 0.04f);
        UpdateBloodSplatters(dt);
        secretMessageTimer = max(0.0f, secretMessageTimer - dt);
        if (IsKeyPressed(KEY_F11) ||
            (screen != Screen::Playing && MouseClicked({1081.0f, 18.0f, 181.0f, 34.0f}))) {
            ToggleFullscreen();
            UpdateCanvasViewport();
        }
        if (MouseClicked(SoundToggleBounds())) soundEnabled = !soundEnabled;
        if (screen != Screen::Playing && MouseClicked(HelpButtonBounds()))
            helpPopupOpen = !helpPopupOpen;
        if (screen != Screen::Playing && IsKeyPressed(KEY_F6))
            helpPopupOpen = !helpPopupOpen;
        if ((screen == Screen::Playing || screen == Screen::Paused) &&
            IsKeyPressed(KEY_M))
            soundEnabled = !soundEnabled;
        if (screen == Screen::Title) HandleTitleInput();
        else if (screen == Screen::Settings) HandleSettingsInput();
        else if (screen == Screen::Playing) {
            if (deathSequenceActive) UpdateDeathSequence(dt);
            else UpdateGame(dt);
        }
        else if (screen == Screen::Paused) {
            if (MouseClicked({430.0f, 270.0f, 420.0f, 42.0f})) screen = Screen::Playing;
            if (MouseClicked({430.0f, 324.0f, 420.0f, 42.0f})) {
                settingsReturnScreen = Screen::Paused;
                settingsSelection = 0;
                screen = Screen::Settings;
            }
            if (MouseClicked({430.0f, 370.0f, 420.0f, 42.0f})) ResetLevel();
            if (MouseClicked({430.0f, 416.0f, 420.0f, 42.0f})) screen = Screen::Title;
            if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER)) screen = Screen::Playing;
            if (IsKeyPressed(KEY_F1)) {
                settingsReturnScreen = Screen::Paused;
                settingsSelection = 0;
                screen = Screen::Settings;
            }
            if (IsKeyPressed(KEY_R)) ResetLevel();
            if (IsKeyPressed(KEY_Q)) screen = Screen::Title;
        } else if (screen == Screen::Shop) {
            for (int i = 0; i < 5; ++i) {
                Rectangle card = {382.0f + i * 101.0f, 230.0f, 80.0f, 140.0f};
                if (MouseClicked(card)) EquipOrBuySkin(i);
            }
            if (IsKeyPressed(KEY_ESCAPE)) screen = Screen::Title;
            if (IsKeyPressed(KEY_LEFT)) skinSelection = (skinSelection + 4) % 5;
            if (IsKeyPressed(KEY_RIGHT)) skinSelection = (skinSelection + 1) % 5;
            if (IsKeyPressed(KEY_ENTER)) EquipOrBuySkin(skinSelection);
        } else if (screen == Screen::Leaderboard) {
            if (MouseClicked({410.0f, 136.0f, 80.0f, 50.0f})) difficulty = (difficulty + 2) % 3;
            if (MouseClicked({820.0f, 136.0f, 80.0f, 50.0f})) difficulty = (difficulty + 1) % 3;
            if (IsKeyPressed(KEY_ESCAPE)) screen = Screen::Title;
            if (IsKeyPressed(KEY_LEFT)) difficulty = (difficulty + 2) % 3;
            if (IsKeyPressed(KEY_RIGHT)) difficulty = (difficulty + 1) % 3;
        } else if (screen == Screen::HighScores) {
            if (MouseClicked({380.0f, 552.0f, 520.0f, 40.0f})) screen = Screen::Leaderboard;
            if (IsKeyPressed(KEY_ESCAPE)) screen = Screen::Title;
            if (IsKeyPressed(KEY_F2)) screen = Screen::Leaderboard;
        } else if (screen == Screen::Story) {
            if (MouseClicked({400.0f, 535.0f, 480.0f, 40.0f})) screen = Screen::Title;
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_ESCAPE)) screen = Screen::Title;
        } else if (screen == Screen::GameOver) {
            ReadPlayerName();
            if (playerName.empty()) playerName = "Runner";
            if (MouseClicked({255.0f, 431.0f, 770.0f, 48.0f})) ResetLevel();
            if (MouseClicked({255.0f, 492.0f, 246.0f, 40.0f})) screen = Screen::Leaderboard;
            if (MouseClicked({517.0f, 492.0f, 246.0f, 40.0f})) screen = Screen::HighScores;
            if (MouseClicked({779.0f, 492.0f, 246.0f, 40.0f})) screen = Screen::Title;
            if (IsKeyPressed(KEY_ENTER)) ResetLevel();
            if (IsKeyPressed(KEY_F2)) screen = Screen::Leaderboard;
            if (IsKeyPressed(KEY_F4)) screen = Screen::HighScores;
            if (IsKeyPressed(KEY_F1)) {
                settingsReturnScreen = Screen::Title;
                settingsSelection = 0;
                screen = Screen::Settings;
            }
            if (IsKeyPressed(KEY_ESCAPE)) screen = Screen::Title;
        }

        UpdateMusic();
        BeginDrawing();
        ClearBackground(BLACK);
        BeginVirtualCanvas();
        DrawBackdrop();
        if (screen == Screen::Playing || screen == Screen::Paused) {
            DrawWorld();
            DrawHud();
            DrawSecretMessage();
            if (deathSequenceActive) DrawBloodOverlay();
            if (screen == Screen::Paused) DrawPause();
        } else if (screen == Screen::Title) DrawTitle();
        else if (screen == Screen::Settings) DrawSettings();
        else if (screen == Screen::Shop) DrawShop();
        else if (screen == Screen::Leaderboard) DrawLeaderboard();
        else if (screen == Screen::HighScores) DrawHighScores();
        else if (screen == Screen::Story) DrawStory();
        else if (screen == Screen::GameOver) DrawGameOver();
        if (screen != Screen::Playing) {
            DrawHelpPopup();
            DrawHelpButton();
        }
        DrawSoundToggle();
        if (screen != Screen::Playing) DrawFullscreenButton();
        EndMode2D();
        EndDrawing();
    }

    SaveGame();
    if (audioReady) {
        if (musicSound.frameCount > 0) StopSound(musicSound);
        if (flipSound.frameCount > 0) StopSound(flipSound);
        if (hitSound.frameCount > 0) StopSound(hitSound);
        if (scoreSound.frameCount > 0) StopSound(scoreSound);
        if (deathSound.frameCount > 0) StopSound(deathSound);
        UnloadSound(musicSound);
        UnloadSound(flipSound);
        UnloadSound(hitSound);
        UnloadSound(scoreSound);
        UnloadSound(deathSound);
        CloseAudioDevice();
    }
    if (customUiFontLoaded) UnloadFont(uiFont);
    for (Texture2D sprite : bloodSprites) UnloadTexture(sprite);
    UnloadSpriteAssets();
    CloseWindow();
    return 0;
}
