#include <SDL2/SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <vector>

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
};

struct Block {
    float x, y, w, h;
    bool isFlarePad = false;
};

struct Spike {
    float x, y, w, h; // Bounding box of triangular spike
};

struct Particle {
    float x, y;
    float vx, vy;
    float life;
    float maxLife;
    float size;
    SDL_Color color;
};

struct Player {
    float x = 160.0f;
    float y = 0.0f;
    float size = 44.0f;
    float vy = 0.0f;
    float angle = 0.0f;
    bool onGround = false;
    bool alive = true;
    int flareCharge = 0;
};

class GeometryDashFlareGame {
public:
    static constexpr int WINDOW_W = 1280;
    static constexpr int WINDOW_H = 720;
    static constexpr float GROUND_Y = 580.0f;
    static constexpr float GRAVITY = 2450.0f;
    static constexpr float JUMP_VELOCITY = -790.0f;
    static constexpr float PAD_VELOCITY = -1040.0f;
    static constexpr float BASE_SCROLL_SPEED = 470.0f;

    GeometryDashFlareGame()
        : window_(nullptr), renderer_(nullptr), running_(true), paused_(false) {
        std::srand(static_cast<unsigned int>(std::time(nullptr)));
    }

    ~GeometryDashFlareGame() {
        cleanup();
    }

    bool init() {
        if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
            std::cerr << "SDL_Init Error: " << SDL_GetError() << "\n";
            return false;
        }

        window_ = SDL_CreateWindow(
            "Geometry Dash Flare (C++ SDL2)",
            SDL_WINDOWPOS_CENTERED,
            SDL_WINDOWPOS_CENTERED,
            WINDOW_W,
            WINDOW_H,
            SDL_WINDOW_SHOWN
        );

        if (!window_) {
            std::cerr << "SDL_CreateWindow Error: " << SDL_GetError() << "\n";
            return false;
        }

        renderer_ = SDL_CreateRenderer(
            window_,
            -1,
            SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
        );

        if (!renderer_) {
            std::cerr << "SDL_CreateRenderer Error: " << SDL_GetError() << "\n";
            return false;
        }

        SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);
        buildLevel();
        resetPlayer();
        return true;
    }

    void run() {
        Uint64 lastCounter = SDL_GetPerformanceCounter();
        const double freq = static_cast<double>(SDL_GetPerformanceFrequency());

        while (running_) {
            Uint64 now = SDL_GetPerformanceCounter();
            float dt = static_cast<float>((now - lastCounter) / freq);
            lastCounter = now;

            if (dt > 0.05f) {
                dt = 0.05f;
            }

            handleEvents();

            if (!paused_) {
                update(dt);
            }

            render();
        }
    }

private:
    SDL_Window* window_;
    SDL_Renderer* renderer_;
    bool running_;
    bool paused_;
    bool jumpHeld_ = false;
    bool jumpBuffer_ = false;

    Player player_;
    std::vector<Block> blocks_;
    std::vector<Spike> spikes_;
    std::vector<Particle> particles_;

    float worldX_ = 0.0f;
    float levelLength_ = 12000.0f;
    float pulseTime_ = 0.0f;
    float flareBoostTimer_ = 0.0f;
    int score_ = 0;
    int bestScore_ = 0;
    int attempt_ = 1;

    void buildLevel() {
        blocks_.clear();
        spikes_.clear();

        // Curated neon blocks and flare bounce pads
        blocks_ = {
            {750.0f, GROUND_Y - 56.0f, 180.0f, 56.0f, false},
            {1120.0f, GROUND_Y - 112.0f, 200.0f, 56.0f, false},
            {1560.0f, GROUND_Y - 24.0f, 64.0f, 24.0f, true},   // Flare Pad
            {2100.0f, GROUND_Y - 64.0f, 240.0f, 64.0f, false},
            {2520.0f, GROUND_Y - 128.0f, 220.0f, 64.0f, false},
            {3150.0f, GROUND_Y - 24.0f, 64.0f, 24.0f, true},
            {3750.0f, GROUND_Y - 72.0f, 320.0f, 72.0f, false},
            {4350.0f, GROUND_Y - 144.0f, 260.0f, 72.0f, false},
            {4950.0f, GROUND_Y - 24.0f, 64.0f, 24.0f, true},
            {5650.0f, GROUND_Y - 80.0f, 280.0f, 80.0f, false},
            {6350.0f, GROUND_Y - 160.0f, 300.0f, 80.0f, false},
            {7100.0f, GROUND_Y - 24.0f, 64.0f, 24.0f, true},
            {7850.0f, GROUND_Y - 90.0f, 340.0f, 90.0f, false},
            {8650.0f, GROUND_Y - 180.0f, 340.0f, 90.0f, false},
            {9550.0f, GROUND_Y - 24.0f, 64.0f, 24.0f, true},
            {10300.0f, GROUND_Y - 110.0f, 420.0f, 110.0f, false}
        };

        // Ground and platform spikes
        float spikePositions[] = {
            620.0f, 1020.0f, 1420.0f, 1850.0f, 1900.0f,
            2380.0f, 2860.0f, 2910.0f, 3450.0f, 4120.0f,
            4170.0f, 4720.0f, 5280.0f, 5330.0f, 6050.0f,
            6820.0f, 6870.0f, 7500.0f, 8300.0f, 8350.0f,
            9150.0f, 9200.0f, 9950.0f, 10850.0f, 10900.0f
        };

        for (float sx : spikePositions) {
            spikes_.push_back({sx, GROUND_Y - 42.0f, 42.0f, 42.0f});
        }
    }

    void resetPlayer() {
        player_.x = 180.0f;
        player_.y = GROUND_Y - player_.size;
        player_.vy = 0.0f;
        player_.angle = 0.0f;
        player_.onGround = true;
        player_.alive = true;
        worldX_ = 0.0f;
        flareBoostTimer_ = 0.0f;
        score_ = 0;
        particles_.clear();
        spawnBurst(player_.x + player_.size * 0.5f, player_.y + player_.size * 0.5f, 24, {0, 245, 255, 255});
    }

    void restartRun() {
        attempt_++;
        paused_ = false;
        resetPlayer();
    }

    void triggerJump() {
        if (!player_.alive) {
            restartRun();
            return;
        }
        jumpBuffer_ = true;
    }

    void handleEvents() {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running_ = false;
            } else if (event.type == SDL_KEYDOWN) {
                if (event.key.repeat == 0) {
                    switch (event.key.keysym.sym) {
                        case SDLK_SPACE:
                        case SDLK_UP:
                        case SDLK_w:
                            jumpHeld_ = true;
                            triggerJump();
                            break;
                        case SDLK_p:
                        case SDLK_ESCAPE:
                            paused_ = !paused_;
                            break;
                        case SDLK_r:
                            restartRun();
                            break;
                        default:
                            break;
                    }
                }
            } else if (event.type == SDL_KEYUP) {
                if (event.key.keysym.sym == SDLK_SPACE ||
                    event.key.keysym.sym == SDLK_UP ||
                    event.key.keysym.sym == SDLK_w) {
                    jumpHeld_ = false;
                }
            } else if (event.type == SDL_MOUSEBUTTONDOWN) {
                if (event.button.button == SDL_BUTTON_LEFT) {
                    jumpHeld_ = true;
                    triggerJump();
                }
            } else if (event.type == SDL_MOUSEBUTTONUP) {
                if (event.button.button == SDL_BUTTON_LEFT) {
                    jumpHeld_ = false;
                }
            }
        }
    }

    void update(float dt) {
        pulseTime_ += dt * 4.2f;

        if (flareBoostTimer_ > 0.0f) {
            flareBoostTimer_ = std::max(0.0f, flareBoostTimer_ - dt);
        }

        updateParticles(dt);

        if (!player_.alive) {
            return;
        }

        float speedMult = (flareBoostTimer_ > 0.0f) ? 1.24f : 1.0f;
        float speed = BASE_SCROLL_SPEED * speedMult;
        worldX_ += speed * dt;

        score_ = static_cast<int>(worldX_ * 0.12f) + (flareBoostTimer_ > 0.0f ? 25 : 0);
        if (score_ > bestScore_) {
            bestScore_ = score_;
        }

        // Execute buffered jump or continuous auto-jump while holding on ground
        if ((jumpBuffer_ || jumpHeld_) && player_.onGround) {
            player_.vy = JUMP_VELOCITY;
            player_.onGround = false;
            jumpBuffer_ = false;
            spawnBurst(player_.x + player_.size * 0.5f, player_.y + player_.size, 12, {0, 245, 255, 255});
        } else {
            jumpBuffer_ = false;
        }

        // Apply vertical physics
        float prevY = player_.y;
        player_.vy += GRAVITY * dt;
        player_.y += player_.vy * dt;

        // Rotate cube smoothly when airborne
        if (!player_.onGround) {
            player_.angle += 460.0f * dt;
        } else {
            // Snap rotation to nearest 90 degrees when grounded
            float nearest90 = std::round(player_.angle / 90.0f) * 90.0f;
            player_.angle += (nearest90 - player_.angle) * std::min(1.0f, dt * 18.0f);
        }

        // Emit trail particles
        if (std::rand() % 2 == 0) {
            SDL_Color trailCol = (flareBoostTimer_ > 0.0f)
                ? SDL_Color{255, 174, 0, 220}
                : SDL_Color{255, 42, 133, 210};
            particles_.push_back({
                player_.x + 4.0f,
                player_.y + player_.size * 0.5f + ((std::rand() % 16) - 8) * 0.5f,
                -speed * 0.35f,
                ((std::rand() % 40) - 20) * 1.5f,
                0.0f,
                0.35f,
                5.0f,
                trailCol
            });
        }

        // Ground collision
        player_.onGround = false;
        if (player_.y + player_.size >= GROUND_Y) {
            player_.y = GROUND_Y - player_.size;
            player_.vy = 0.0f;
            player_.onGround = true;
        }

        // Block & Flare Pad collisions
        for (const auto& b : blocks_) {
            float sx = b.x - worldX_;
            bool overlapX = (player_.x + player_.size - 4.0f > sx) && (player_.x + 4.0f < sx + b.w);
            if (!overlapX) continue;

            if (b.isFlarePad) {
                bool overlapY = (player_.y + player_.size > b.y) && (player_.y < b.y + b.h);
                if (overlapY) {
                    player_.vy = PAD_VELOCITY;
                    player_.onGround = false;
                    flareBoostTimer_ = 1.6f;
                    spawnBurst(sx + b.w * 0.5f, b.y, 26, {255, 174, 0, 255});
                }
                continue;
            }

            // Landing on top of block
            bool wasAbove = (prevY + player_.size <= b.y + 14.0f);
            bool nowTouchingTop = (player_.y + player_.size >= b.y) && (player_.y < b.y + b.h);
            if (wasAbove && nowTouchingTop && player_.vy >= 0.0f) {
                player_.y = b.y - player_.size;
                player_.vy = 0.0f;
                player_.onGround = true;
            } else {
                // Hitting front wall of block
                bool hitFront = (player_.x + player_.size > sx + 6.0f) &&
                                (player_.x < sx + b.w - 6.0f) &&
                                (player_.y + player_.size > b.y + 10.0f) &&
                                (player_.y < b.y + b.h - 4.0f);
                if (hitFront) {
                    killPlayer();
                    return;
                }
            }
        }

        // Spike collisions (slightly forgiving inner hitbox)
        for (const auto& sp : spikes_) {
            float sx = sp.x - worldX_;
            float hitLeft = sx + sp.w * 0.24f;
            float hitRight = sx + sp.w * 0.76f;
            float hitTop = sp.y + sp.h * 0.25f;
            float hitBottom = sp.y + sp.h;

            bool collided = (player_.x + player_.size - 5.0f > hitLeft) &&
                            (player_.x + 5.0f < hitRight) &&
                            (player_.y + player_.size - 3.0f > hitTop) &&
                            (player_.y + 3.0f < hitBottom);
            if (collided) {
                killPlayer();
                return;
            }
        }
    }

    void killPlayer() {
        player_.alive = false;
        spawnBurst(
            player_.x + player_.size * 0.5f,
            player_.y + player_.size * 0.5f,
            42,
            {255, 42, 133, 255}
        );
    }

    void spawnBurst(float x, float y, int count, SDL_Color col) {
        for (int i = 0; i < count; ++i) {
            float angle = (static_cast<float>(std::rand()) / RAND_MAX) * 6.2831853f;
            float spd = 90.0f + (static_cast<float>(std::rand()) / RAND_MAX) * 340.0f;
            float life = 0.35f + (static_cast<float>(std::rand()) / RAND_MAX) * 0.4f;
            particles_.push_back({
                x, y,
                std::cos(angle) * spd,
                std::sin(angle) * spd - 60.0f,
                0.0f, life,
                4.0f + (std::rand() % 5),
                col
            });
        }
    }

    void updateParticles(float dt) {
        for (auto it = particles_.begin(); it != particles_.end();) {
            it->life += dt;
            if (it->life >= it->maxLife) {
                it = particles_.erase(it);
            } else {
                it->x += it->vx * dt;
                it->y += it->vy * dt;
                it->vy += 520.0f * dt;
                ++it;
            }
        }
    }

    void render() {
        // Pulsing neon background
        float pulse = 0.5f + 0.5f * std::sin(pulseTime_);
        Uint8 bgR = static_cast<Uint8>(10 + pulse * 14);
        Uint8 bgG = static_cast<Uint8>(12 + pulse * 10);
        Uint8 bgB = static_cast<Uint8>(30 + pulse * 26);
        SDL_SetRenderDrawColor(renderer_, bgR, bgG, bgB, 255);
        SDL_RenderClear(renderer_);

        // Parallax neon grid lines
        SDL_SetRenderDrawColor(renderer_, 0, 245, 255, 28);
        float gridSpacing = 72.0f;
        float offset = std::fmod(worldX_ * 0.35f, gridSpacing);
        for (float gx = -offset; gx < WINDOW_W; gx += gridSpacing) {
            SDL_RenderDrawLine(renderer_, static_cast<int>(gx), 0, static_cast<int>(gx), static_cast<int>(GROUND_Y));
        }
        for (float gy = 60.0f; gy < GROUND_Y; gy += gridSpacing) {
            SDL_RenderDrawLine(renderer_, 0, static_cast<int>(gy), WINDOW_W, static_cast<int>(gy));
        }

        // Ground & glowing horizon line
        SDL_Rect groundRect{0, static_cast<int>(GROUND_Y), WINDOW_W, WINDOW_H - static_cast<int>(GROUND_Y)};
        SDL_SetRenderDrawColor(renderer_, 12, 16, 38, 255);
        SDL_RenderFillRect(renderer_, &groundRect);

        SDL_SetRenderDrawColor(renderer_, 0, 245, 255, 230);
        SDL_RenderDrawLine(renderer_, 0, static_cast<int>(GROUND_Y), WINDOW_W, static_cast<int>(GROUND_Y));
        SDL_SetRenderDrawColor(renderer_, 255, 42, 133, 170);
        SDL_RenderDrawLine(renderer_, 0, static_cast<int>(GROUND_Y) + 3, WINDOW_W, static_cast<int>(GROUND_Y) + 3);

        // Render blocks & flare pads
        for (const auto& b : blocks_) {
            float sx = b.x - worldX_;
            if (sx + b.w < -40 || sx > WINDOW_W + 40) continue;

            SDL_Rect r{
                static_cast<int>(sx),
                static_cast<int>(b.y),
                static_cast<int>(b.w),
                static_cast<int>(b.h)
            };

            if (b.isFlarePad) {
                SDL_SetRenderDrawColor(renderer_, 255, 174, 0, 255);
                SDL_RenderFillRect(renderer_, &r);
                SDL_SetRenderDrawColor(renderer_, 255, 255, 255, 240);
                SDL_RenderDrawRect(renderer_, &r);
            } else {
                SDL_SetRenderDrawColor(renderer_, 24, 28, 68, 255);
                SDL_RenderFillRect(renderer_, &r);
                SDL_SetRenderDrawColor(renderer_, 255, 42, 133, 245);
                SDL_RenderDrawRect(renderer_, &r);
            }
        }

        // Render triangular spikes
        for (const auto& sp : spikes_) {
            float sx = sp.x - worldX_;
            if (sx + sp.w < -40 || sx > WINDOW_W + 40) continue;

            float x1 = sx;
            float y1 = sp.y + sp.h;
            float x2 = sx + sp.w * 0.5f;
            float y2 = sp.y;
            float x3 = sx + sp.w;
            float y3 = sp.y + sp.h;

            SDL_SetRenderDrawColor(renderer_, 255, 42, 133, 255);
            SDL_RenderDrawLine(renderer_, static_cast<int>(x1), static_cast<int>(y1), static_cast<int>(x2), static_cast<int>(y2));
            SDL_RenderDrawLine(renderer_, static_cast<int>(x2), static_cast<int>(y2), static_cast<int>(x3), static_cast<int>(y3));
            SDL_RenderDrawLine(renderer_, static_cast<int>(x3), static_cast<int>(y3), static_cast<int>(x1), static_cast<int>(y1));

            // Inner fill lines for crisp neon look
            for (int i = 2; i < static_cast<int>(sp.h) - 2; i += 3) {
                float t = static_cast<float>(i) / sp.h;
                float lx = x2 - (sp.w * 0.5f) * t;
                float rx = x2 + (sp.w * 0.5f) * t;
                SDL_SetRenderDrawColor(renderer_, 255, 42, 133, 95);
                SDL_RenderDrawLine(renderer_, static_cast<int>(lx), static_cast<int>(y2 + i), static_cast<int>(rx), static_cast<int>(y2 + i));
            }
        }

        // Render particles
        for (const auto& p : particles_) {
            float alphaRatio = 1.0f - (p.life / p.maxLife);
            Uint8 a = static_cast<Uint8>(std::max(0.0f, std::min(255.0f, p.color.a * alphaRatio)));
            SDL_SetRenderDrawColor(renderer_, p.color.r, p.color.g, p.color.b, a);
            SDL_Rect pr{
                static_cast<int>(p.x - p.size * 0.5f),
                static_cast<int>(p.y - p.size * 0.5f),
                static_cast<int>(p.size),
                static_cast<int>(p.size)
            };
            SDL_RenderFillRect(renderer_, &pr);
        }

        // Render player cube
        if (player_.alive) {
            SDL_Rect cubeRect{
                static_cast<int>(player_.x),
                static_cast<int>(player_.y),
                static_cast<int>(player_.size),
                static_cast<int>(player_.size)
            };
            SDL_SetRenderDrawColor(renderer_, 0, 245, 255, 255);
            SDL_RenderFillRect(renderer_, &cubeRect);

            SDL_SetRenderDrawColor(renderer_, 255, 255, 255, 255);
            SDL_RenderDrawRect(renderer_, &cubeRect);

            int pad = 10;
            SDL_Rect innerRect{
                static_cast<int>(player_.x) + pad,
                static_cast<int>(player_.y) + pad,
                static_cast<int>(player_.size) - pad * 2,
                static_cast<int>(player_.size) - pad * 2
            };
            SDL_SetRenderDrawColor(renderer_, 255, 42, 133, 255);
            SDL_RenderFillRect(renderer_, &innerRect);
        }

        // Progress bar at top of screen
        float progress = std::max(0.0f, std::min(1.0f, worldX_ / levelLength_));
        SDL_Rect progBg{40, 22, WINDOW_W - 80, 12};
        SDL_SetRenderDrawColor(renderer_, 20, 26, 52, 220);
        SDL_RenderFillRect(renderer_, &progBg);

        SDL_Rect progFg{42, 24, static_cast<int>((WINDOW_W - 84) * progress), 8};
        SDL_SetRenderDrawColor(renderer_, 0, 245, 255, 255);
        SDL_RenderFillRect(renderer_, &progFg);

        SDL_RenderPresent(renderer_);
    }

    void cleanup() {
        if (renderer_) {
            SDL_DestroyRenderer(renderer_);
            renderer_ = nullptr;
        }
        if (window_) {
            SDL_DestroyWindow(window_);
            window_ = nullptr;
        }
        SDL_Quit();
    }
};

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    GeometryDashFlareGame game;
    if (!game.init()) {
        return 1;
    }
    game.run();
    return 0;
}
