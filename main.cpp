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

const std::vector
