#include <SDL.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace {

constexpr int WINDOW_WIDTH = 1000;
constexpr int WINDOW_HEIGHT = 560;
constexpr float GROUND_Y = 440.0f;

constexpr float PLAYER_SIZE = 38.0f;
constexpr float BASE_SCROLL_SPEED = 365.0f;
constexpr float FLARE_SCROLL_SPEED = 550.0f;
constexpr float GRAVITY = 2350.0f;
constexpr float JUMP_VELOCITY = -760.0f;
constexpr float FLARE_JUMP_VELOCITY = -940.0f;
constexpr float FLARE_DURATION = 1.6f;

constexpr const char* SKIN_CONFIG_FILE = "cube_skin.cfg";

enum class ScreenState {
    Menu,
    Playing,
    Customize,
    FullGdInfo
};

enum class ObstacleType {
    Spike,
    Block,
    FlarePad
};

struct Obstacle {
    ObstacleType type;
    float x;
    float y;
    float w;
    float h;
    bool triggered = false;
};

struct Coin {
    float x;
    float y;
    float r = 13.0f;
    bool collected = false;
};

struct Particle {
    float x;
    float y;
    float vx;
    float vy;
    float life;
    float maxLife;
    SDL_Color color;
};

struct Player {
    float x = 160.0f;
    float y = GROUND_Y - PLAYER_SIZE;
    float vy = 0.0f;
    float angle = 0.0f;
    bool onGround = true;
    float flareTimer = 0.0f;
};

struct Button {
    SDL_FRect rect;
    SDL_Color fill;
    SDL_Color hoverFill;
    SDL_Color border;
};

const std::vector<SDL_Color> PALETTE = {
    {34, 211, 238, 255},  // 0: Cyan
    {255, 130, 30, 255},  // 1: Flare Orange
    {52, 211, 153, 255},  // 2: Emerald
    {168, 85, 247, 255},  // 3: Purple
    {244, 63, 94, 255},   // 4: Rose
    {250, 204, 21, 255}   // 5: Gold
};

struct SkinConfig {
    int fillIdx = 0;
    int borderIdx = 5;
};

void saveSkin(const SkinConfig& skin) {
    std::ofstream out(SKIN_CONFIG_FILE);
    if (out.is_open()) {
        out << skin.fillIdx << " " << skin.borderIdx << "\n";
    }
}

SkinConfig loadSkin() {
    SkinConfig skin;
    std::ifstream in(SKIN_CONFIG_FILE);
    int f = skin.fillIdx;
    int b = skin.borderIdx;
    if (in.is_open() && (in >> f >> b)) {
        skin.fillIdx = std::clamp(f, 0, static_cast<int>(PALETTE.size()) - 1);
        skin.borderIdx = std::clamp(b, 0, static_cast<int>(PALETTE.size()) - 1);
    }
    return skin;
}

bool pointInRect(float px, float py, const SDL_FRect& r) {
    return px >= r.x && px <= r.x + r.w && py >= r.y && py <= r.y + r.h;
}

bool intersects(float ax, float ay, float aw, float ah,
                float bx, float by, float bw, float bh) {
    return ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}

void buildLevel(int levelIndex, std::vector<Obstacle>& outObstacles,
                std::vector<Coin>& outCoins, float& outEndX) {
    outObstacles.clear();
    outCoins.clear();

    auto addSpike = [&](float posX) {
        outObstacles.push_back({ObstacleType::Spike, posX, GROUND_Y - 34.0f, 32.0f, 34.0f});
    };
    auto addBlock = [&](float posX, float h = 44.0f) {
        outObstacles.push_back({ObstacleType::Block, posX, GROUND_Y - h, 46.0f, h});
    };
    auto addFlare = [&](float posX) {
        outObstacles.push_back({ObstacleType::FlarePad, posX, GROUND_Y - 14.0f, 44.0f, 14.0f});
    };

    if (levelIndex == 1) {
        // Level 1: Neon Pulse
        float x = 520.0f;
        addSpike(x);          x += 260.0f;
        addSpike(x);          x += 250.0f;
        addBlock(x, 44.0f);   x += 230.0f;
        addFlare(x);          x += 240.0f;
        addSpike(x);          x += 170.0f;
        addBlock(x, 64.0f);   x += 260.0f;
        addSpike(x);
        addSpike(x + 42.0f);  x += 290.0f;
        addFlare(x);          x += 220.0f;
        addBlock(x, 44.0f);
        addBlock(x + 150.0f, 84.0f);
        x += 360.0f;
        addSpike(x);          x += 220.0f;
        addSpike(x);          x += 240.0f;
        addBlock(x, 54.0f);   x += 280.0f;

        outEndX = x + 260.0f;
        outCoins = {
            {786.0f,  GROUND_Y - 96.0f},
            {1510.0f, GROUND_Y - 145.0f},
            {2380.0f, GROUND_Y - 115.0f}
        };
    } else {
        // Level 2: Flare Overdrive
        float x = 480.0f;
        addFlare(x);          x += 210.0f;
        addSpike(x);
        addSpike(x + 40.0f);  x += 250.0f;
        addBlock(x, 54.0f);
        addBlock(x + 130.0f, 94.0f);
        x += 310.0f;
        addSpike(x);          x += 190.0f;
        addFlare(x);          x += 210.0f;
        addSpike(x);
        addSpike(x + 42.0f);  x += 240.0f;
        addBlock(x, 64.0f);   x += 230.0f;
        addFlare(x);          x += 200.0f;
        addSpike(x);
        addSpike(x + 42.0f);
        addSpike(x + 84.0f);  x += 290.0f;
        addBlock(x, 48.0f);
        addBlock(x + 140.0f, 96.0f);
        x += 320.0f;
        addSpike(x);          x += 210.0f;
        addFlare(x);          x += 240.0f;

        outEndX = x + 280.0f;
        outCoins = {
            {710.0f,  GROUND_Y - 125.0f},
            {1420.0f, GROUND_Y - 150.0f},
            {2310.0f, GROUND_Y - 140.0f}
        };
    }
}

void spawnParticles(std::vector<Particle>& particles, float x, float y,
                    int count, SDL_Color color, float speedScale = 1.0f) {
    for (int i = 0; i < count; ++i) {
        float t = static_cast<float>(i) / std::max(1, count);
        float ang = t * 6.2831853f + (i % 3) * 0.4f;
        float spd = (80.0f + (i * 37) % 190) * speedScale;
        particles.push_back({
            x, y,
            std::cos(ang) * spd,
            std::sin(ang) * spd - 60.0f,
            0.45f, 0.45f,
            color
        });
    }
}

void drawFilledRect(SDL_Renderer* r, float x, float y, float w, float h, SDL_Color c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
    SDL_FRect rect{x, y, w, h};
    SDL_RenderFillRectF(r, &rect);
}

void drawButton(SDL_Renderer* r, const Button& btn, float mx, float my) {
    bool hovered = pointInRect(mx, my, btn.rect);
    SDL_Color fill = hovered ? btn.hoverFill : btn.fill;
    drawFilledRect(r, btn.rect.x, btn.rect.y, btn.rect.w, btn.rect.h, fill);

    SDL_SetRenderDrawColor(r, btn.border.r, btn.border.g, btn.border.b, btn.border.a);
    SDL_RenderDrawRectF(r, &btn.rect);
}

void drawSpike(SDL_Renderer* r, float x, float y, float w, float h, SDL_Color fill, SDL_Color border) {
    SDL_FPoint pts[4] = {
        {x + w * 0.5f, y},
        {x + w, y + h},
        {x, y + h},
        {x + w * 0.5f, y}
    };
    SDL_Vertex verts[3] = {
        {{pts[0].x, pts[0].y}, fill, {0, 0}},
        {{pts[1].x, pts[1].y}, fill, {0, 0}},
        {{pts[2].x, pts[2].y}, fill, {0, 0}}
    };
    SDL_RenderGeometry(r, nullptr, verts, 3, nullptr, 0);

    SDL_SetRenderDrawColor(r, border.r, border.g, border.b, border.a);
    SDL_RenderDrawLinesF(r, pts, 4);
}

void drawRotatedCube(SDL_Renderer* r, float cx, float cy, float size, float angleDeg,
                     SDL_Color fill, SDL_Color accent) {
    float rad = angleDeg * 0.0174532925f;
    float cosA = std::cos(rad);
    float sinA = std::sin(rad);
    float half = size * 0.5f;

    SDL_FPoint local[4] = {
        {-half, -half},
        { half, -half},
        { half,  half},
        {-half,  half}
    };

    SDL_FPoint world[5];
    for (int i = 0; i < 4; ++i) {
        world[i].x = cx + local[i].x * cosA - local[i].y * sinA;
        world[i].y = cy + local[i].x * sinA + local[i].y * cosA;
    }
    world[4] = world[0];

    SDL_Vertex tri[6] = {
        {{world[0].x, world[0].y}, fill, {0, 0}},
        {{world[1].x, world[1].y}, fill, {0, 0}},
        {{world[2].x, world[2].y}, fill, {0, 0}},
        {{world[0].x, world[0].y}, fill, {0, 0}},
        {{world[2].x, world[2].y}, fill, {0, 0}},
        {{world[3].x, world[3].y}, fill, {0, 0}}
    };
    SDL_RenderGeometry(r, nullptr, tri, 6, nullptr, 0);

    SDL_SetRenderDrawColor(r, accent.r, accent.g, accent.b, accent.a);
    SDL_RenderDrawLinesF(r, world, 5);
}

} // namespace

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::cerr << "SDL_Init error: " << SDL_GetError() << "\n";
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "Geometry Dash Flare",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        WINDOW_WIDTH,
        WINDOW_HEIGHT,
        SDL_WINDOW_SHOWN
    );
    if (!window) {
        std::cerr << "SDL_CreateWindow error: " << SDL_GetError() << "\n";
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(
        window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );
    if (!renderer) {
        std::cerr << "SDL_CreateRenderer error: " << SDL_GetError() << "\n";
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    ScreenState screen = ScreenState::Menu;
    int selectedLevel = 1;
    SkinConfig skin = loadSkin();

    float levelEndX = 0.0f;
    std::vector<Obstacle> obstacles;
    std::vector<Coin> coins;
    std::vector<Particle> particles;
    Player player;

    float worldScroll = 0.0f;
    int collectedCoins = 0;
    bool jumpHeld = false;
    bool gameOver = false;
    bool levelWon = false;

    // Кнопки главного меню
    Button btnPlay{
        {340.0f, 150.0f, 320.0f, 54.0f},
        {22, 78, 99, 255}, {34, 118, 148, 255}, {34, 211, 238, 255}
    };
    Button btnCustomize{
        {340.0f, 220.0f, 320.0f, 54.0f},
        {45, 36, 99, 255}, {67, 56, 145, 255}, {168, 85, 247, 255}
    };
    Button btnLevelToggle{
        {340.0f, 290.0f, 320.0f, 54.0f},
        {30, 41, 59, 255}, {51, 65, 85, 255}, {148, 163, 184, 255}
    };
    Button btnFullGdOnly{
        {340.0f, 360.0f, 320.0f, 54.0f},
        {124, 45, 18, 255}, {154, 52, 18, 255}, {255, 130, 30, 255}
    };
    Button btnBack{
        {360.0f, 440.0f, 280.0f, 48.0f},
        {30, 41, 59, 255}, {51, 65, 85, 255}, {226, 232, 240, 255}
    };

    // Свотчи цветов (верхний ряд: заливка куба, нижний ряд: рамка/акцент)
    std::vector<SDL_FRect> fillSwatches;
    std::vector<SDL_FRect> borderSwatches;
    for (size_t i = 0; i < PALETTE.size(); ++i) {
        float x = 260.0f + static_cast<float>(i) * 84.0f;
        fillSwatches.push_back({x, 195.0f, 60.0f, 60.0f});
        borderSwatches.push_back({x, 305.0f, 60.0f, 60.0f});
    }

    auto resetGame = [&]() {
        buildLevel(selectedLevel, obstacles, coins, levelEndX);
        particles.clear();
        player = Player{};
        worldScroll = 0.0f;
        collectedCoins = 0;
        gameOver = false;
        levelWon = false;
    };

    auto startLevel = [&](int lvl) {
        selectedLevel = lvl;
        resetGame();
        screen = ScreenState::Playing;
    };

    auto tryJump = [&]() {
        if (screen != ScreenState::Playing) return;
        if (gameOver || levelWon) {
            resetGame();
            return;
        }
        if (player.onGround) {
            bool flared = player.flareTimer > 0.0f;
            player.vy = flared ? FLARE_JUMP_VELOCITY : JUMP_VELOCITY;
            player.onGround = false;
            spawnParticles(
                particles,
                player.x + PLAYER_SIZE * 0.5f,
                player.y + PLAYER_SIZE,
                10,
                flared ? SDL_Color{255, 130, 30, 255} : PALETTE[skin.fillIdx],
                0.7f
            );
        }
    };

    resetGame();

    Uint64 lastCounter = SDL_GetPerformanceCounter();
    const double freq = static_cast<double>(SDL_GetPerformanceFrequency());
    bool running = true;

    while (running) {
        Uint64 nowCounter = SDL_GetPerformanceCounter();
        float dt = static_cast<float>((nowCounter - lastCounter) / freq);
        lastCounter = nowCounter;
        dt = std::min(dt, 0.05f);

        int mouseX = 0;
        int mouseY = 0;
        SDL_GetMouseState(&mouseX, &mouseY);
        float mx = static_cast<float>(mouseX);
        float my = static_cast<float>(mouseY);

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            } else if (event.type == SDL_KEYDOWN && !event.key.repeat) {
                SDL_Keycode key = event.key.keysym.sym;

                if (key == SDLK_ESCAPE) {
                    if (screen == ScreenState::Playing) {
                        screen = ScreenState::Menu;
                        jumpHeld = false;
                    } else if (screen == ScreenState::Customize || screen == ScreenState::FullGdInfo) {
                        screen = ScreenState::Menu;
                    } else {
                        running = false;
                    }
                } else if (screen == ScreenState::Menu) {
                    if (key == SDLK_RETURN || key == SDLK_SPACE) {
                        startLevel(selectedLevel);
                    } else if (key == SDLK_1 || key == SDLK_2 || key == SDLK_l) {
                        selectedLevel = (selectedLevel == 1) ? 2 : 1;
                    }
                } else if (screen == ScreenState::Customize) {
                    if (key >= SDLK_1 && key <= SDLK_6) {
                        skin.fillIdx = key - SDLK_1;
                        saveSkin(skin);
                    } else if (key == SDLK_c) {
                        skin.borderIdx = (skin.borderIdx + 1) % static_cast<int>(PALETTE.size());
                        saveSkin(skin);
                    } else if (key == SDLK_RETURN || key == SDLK_SPACE) {
                        startLevel(selectedLevel);
                    }
                } else if (screen == ScreenState::Playing) {
                    if (key == SDLK_SPACE || key == SDLK_UP || key == SDLK_w) {
                        jumpHeld = true;
                        tryJump();
                    } else if (key == SDLK_r) {
                        resetGame();
                    }
                }
            } else if (event.type == SDL_KEYUP) {
                SDL_Keycode key = event.key.keysym.sym;
                if (key == SDLK_SPACE || key == SDLK_UP || key == SDLK_w) {
                    jumpHeld = false;
                }
            } else if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
                float cx = static_cast<float>(event.button.x);
                float cy = static_cast<float>(event.button.y);

                if (screen == ScreenState::Menu) {
                    if (pointInRect(cx, cy, btnPlay.rect)) {
                        startLevel(selectedLevel);
                    } else if (pointInRect(cx, cy, btnCustomize.rect)) {
                        screen = ScreenState::Customize;
                    } else if (pointInRect(cx, cy, btnLevelToggle.rect)) {
                        selectedLevel = (selectedLevel == 1) ? 2 : 1;
                    } else if (pointInRect(cx, cy, btnFullGdOnly.rect)) {
                        screen = ScreenState::FullGdInfo;
                    }
                } else if (screen == ScreenState::Customize) {
                    for (size_t i = 0; i < fillSwatches.size(); ++i) {
                        if (pointInRect(cx, cy, fillSwatches[i])) {
                            skin.fillIdx = static_cast<int>(i);
                            saveSkin(skin);
                        }
                        if (pointInRect(cx, cy, borderSwatches[i])) {
                            skin.borderIdx = static_cast<int>(i);
                            saveSkin(skin);
                        }
                    }
                    if (pointInRect(cx, cy, btnBack.rect)) {
                        screen = ScreenState::Menu;
                    }
                } else if (screen == ScreenState::FullGdInfo) {
                    if (pointInRect(cx, cy, btnBack.rect)) {
                        screen = ScreenState::Menu;
                    }
                } else if (screen == ScreenState::Playing) {
                    jumpHeld = true;
                    tryJump();
                }
            } else if (event.type == SDL_MOUSEBUTTONUP && event.button.button == SDL_BUTTON_LEFT) {
                jumpHeld = false;
            }
        }

        if (screen == ScreenState::Playing && !gameOver && !levelWon) {
            if (player.flareTimer > 0.0f) {
                player.flareTimer = std::max(0.0f, player.flareTimer - dt);
            }

            float speed = (player.flareTimer > 0.0f) ? FLARE_SCROLL_SPEED : BASE_SCROLL_SPEED;
            worldScroll += speed * dt;

            if (jumpHeld && player.onGround) {
                tryJump();
            }

            float prevBottom = player.y + PLAYER_SIZE;
            player.vy += GRAVITY * dt;
            player.y += player.vy * dt;
            player.onGround = false;

            if (player.y + PLAYER_SIZE >= GROUND_Y) {
                player.y = GROUND_Y - PLAYER_SIZE;
                player.vy = 0.0f;
                player.onGround = true;
                player.angle = std::round(player.angle / 90.0f) * 90.0f;
            } else {
                float rotSpeed = (player.flareTimer > 0.0f) ? 620.0f : 430.0f;
                player.angle += rotSpeed * dt;
            }

            const float pad = 4.0f;
            float px = player.x + pad;
            float py = player.y + pad;
            float pw = PLAYER_SIZE - pad * 2.0f;
            float ph = PLAYER_SIZE - pad * 2.0f;

            // Сбор 3 монет
            for (auto& coin : coins) {
                if (coin.collected) continue;
                float coinScreenX = coin.x - worldScroll;
                float coinScreenY = coin.y;
                float boxSize = coin.r * 2.0f;

                if (intersects(px, py, pw, ph,
                               coinScreenX - coin.r, coinScreenY - coin.r,
                               boxSize, boxSize)) {
                    coin.collected = true;
                    ++collectedCoins;
                    spawnParticles(particles, coinScreenX, coinScreenY, 16,
                                   SDL_Color{250, 204, 21, 255}, 1.1f);
                }
            }

            // Препятствия
            for (auto& obs : obstacles) {
                float ox = obs.x - worldScroll;
                if (ox + obs.w < -100.0f || ox > WINDOW_WIDTH + 100.0f) continue;

                if (obs.type == ObstacleType::FlarePad) {
                    if (!obs.triggered && intersects(px, py, pw, ph, ox, obs.y, obs.w, obs.h)) {
                        obs.triggered = true;
                        player.flareTimer = FLARE_DURATION;
                        player.vy = FLARE_JUMP_VELOCITY;
                        player.onGround = false;
                        spawnParticles(particles, ox + obs.w * 0.5f, obs.y, 22,
                                       SDL_Color{255, 130, 30, 255}, 1.3f);
                    }
                } else if (obs.type == ObstacleType::Block) {
                    bool horizontalOverlap = (px + pw > ox + 3.0f) && (px < ox + obs.w - 3.0f);
                    bool landedOnTop = horizontalOverlap &&
                                     prevBottom <= obs.y + 12.0f &&
                                     (player.y + PLAYER_SIZE) >= obs.y &&
                                     player.vy >= 0.0f;
                    if (landedOnTop) {
                        player.y = obs.y - PLAYER_SIZE;
                        player.vy = 0.0f;
                        player.onGround = true;
                        player.angle = std::round(player.angle / 90.0f) * 90.0f;
                    } else if (intersects(px, py, pw, ph,
                                          ox + 3.0f, obs.y + 4.0f,
                                          obs.w - 6.0f, obs.h - 4.0f)) {
                        gameOver = true;
                        spawnParticles(particles, player.x + PLAYER_SIZE * 0.5f,
                                       player.y + PLAYER_SIZE * 0.5f, 28,
                                       SDL_Color{244, 63, 94, 255}, 1.4f);
                        break;
                    }
  
