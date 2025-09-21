#pragma once

#include <cstdint>
#include <iostream>
#include <sstream>
#include <glad/glad.h>
#include <SDL3/SDL.h>

extern bool game_running;
extern int move_dir;
extern bool fire_pressed;

inline void gl_debug(const char *file, int line) {
    GLenum err;
    while((err = glGetError()) != GL_NO_ERROR){
        std::string error;
        
        switch(err) {
            case GL_INVALID_ENUM: error = "GL_INVALID_ENUM"; break;
            case GL_INVALID_VALUE: error = "GL_INVALID_VALUE"; break;
            case GL_INVALID_OPERATION: error = "GL_INVALID_OPERATION"; break;
            case GL_INVALID_FRAMEBUFFER_OPERATION: error = "GL_INVALID_FRAMEBUFFER_OPERATION"; break;
            case GL_OUT_OF_MEMORY: error = "GL_OUT_OF_MEMORY"; break;
            default: error = "UNKNOWN_ERROR"; break;
        }

        std::cerr << error << " - " << file << ": " << line << std::endl;
    }
}

void validate_shader(GLuint shader, const char *file = 0);
bool validate_program(GLuint program);
void error_callback(const std::string& description);
void handle_input(SDL_Event& event);

struct Buffer
{
    size_t width, height;
    uint32_t* data;
};

struct Sprite
{
    size_t width, height;
    uint8_t* data;
};

struct Alien
{
    size_t x, y;
    uint8_t type;
};

struct Bullet
{
    size_t x, y;
    int dir;
    bool is_player_bullet;
};

struct Player
{
    size_t x, y;
    size_t life;
};

#define GAME_MAX_BULLETS 128
#define GAME_MAX_BARRIERS 4
#define GAME_MAX_ASTEROIDS 3

struct Barrier
{
    size_t x, y;
    uint8_t* damage; // 12x12 damage map
};

struct Asteroid
{
    size_t x, y;
    int vel_x, vel_y;
    bool active;
    size_t size; // 0=small, 1=medium, 2=large
};

struct Game
{
    size_t width, height;
    size_t num_aliens;
    size_t num_bullets;
    size_t num_barriers;
    size_t num_asteroids;
    Alien* aliens;
    Player player;
    Bullet bullets[GAME_MAX_BULLETS];
    Barrier barriers[GAME_MAX_BARRIERS];
    Asteroid asteroids[GAME_MAX_ASTEROIDS];
    bool aliens_move_right;
    bool game_over;
    size_t alien_move_timer;
    size_t alien_shoot_timer;
    size_t asteroid_spawn_timer;
};

struct SpriteAnimation
{
    bool loop;
    size_t num_frames;
    size_t frame_duration;
    size_t time;
    Sprite** frames;
};

enum AlienType: uint8_t
{
    ALIEN_DEAD   = 0,
    ALIEN_TYPE_A = 1,
    ALIEN_TYPE_B = 2,
    ALIEN_TYPE_C = 3
};

void buffer_clear(Buffer* buffer, uint32_t color);
bool sprite_overlap_check(
    const Sprite& sp_a, size_t x_a, size_t y_a,
    const Sprite& sp_b, size_t x_b, size_t y_b
);
void buffer_draw_sprite(Buffer* buffer, const Sprite& sprite, size_t x, size_t y, uint32_t color);
void buffer_draw_number(
    Buffer* buffer,
    const Sprite& number_spritesheet, size_t number,
    size_t x, size_t y,
    uint32_t color);
void buffer_draw_text(
    Buffer* buffer,
    const Sprite& text_spritesheet,
    const char* text,
    size_t x, size_t y,
    uint32_t color);
uint32_t rgb_to_uint32(uint8_t r, uint8_t g, uint8_t b);
void buffer_draw_barrier(Buffer* buffer, const Barrier& barrier, const Sprite& barrier_sprite, uint32_t color);
bool barrier_collision_check(const Barrier& barrier, size_t x, size_t y);
void damage_barrier(Barrier& barrier, size_t x, size_t y);
void reset_game(Game& game);
void update_aliens(Game& game);
void update_bullets(Game& game, const Sprite& bullet_sprite);
void spawn_alien_bullet(Game& game, const Alien& alien);
void update_asteroids(Game& game);
void spawn_asteroid(Game& game);
void draw_asteroid(Buffer* buffer, const Asteroid& asteroid, uint32_t color);
void render_game(Buffer* buffer, Game& game, SpriteAnimation* alien_animation, 
                const Sprite& alien_death_sprite, const Sprite& player_sprite,
                const Sprite& bullet_sprite, const Sprite& barrier_sprite,
                const Sprite& text_spritesheet, const Sprite& number_spritesheet,
                uint32_t text_color, uint32_t sprite_color, size_t score, size_t credits, uint8_t* death_counters);
void update_game_logic(Game& game, SpriteAnimation* alien_animation, const Sprite& bullet_sprite,
                      size_t& score, uint8_t* death_counters, const Sprite& player_sprite,
                      int move_dir, bool fire_pressed, int player_move_dir);
