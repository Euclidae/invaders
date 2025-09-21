#pragma once

#include "game.h"

enum GameState {
    MENU,
    PLAYING,
    PAUSED,
    GAME_OVER
};

struct UI {
    GameState current_state;
    bool show_menu;
    bool show_pause;
    size_t menu_selection;
    size_t high_score;
};

void init_ui(UI& ui);
void handle_ui_input(UI& ui, SDL_Event& event, Game& game);
void render_menu(Buffer* buffer, const UI& ui, const Sprite& text_spritesheet, uint32_t text_color);
void render_pause_menu(Buffer* buffer, const UI& ui, const Sprite& text_spritesheet, uint32_t text_color);
void render_game_over(Buffer* buffer, UI& ui, const Sprite& text_spritesheet, uint32_t text_color, size_t score);
void start_game(UI& ui, Game& game);
void pause_game(UI& ui);
void resume_game(UI& ui);
void reset_game_ui(UI& ui, Game& game);
