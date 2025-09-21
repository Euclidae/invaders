#include "ui.h"
#include "game.h"
#include <iostream>

void init_ui(UI& ui) {
    ui.current_state = MENU;
    ui.show_menu = true;
    ui.show_pause = false;
    ui.menu_selection = 0;
    ui.high_score = 0;
}

void handle_ui_input(UI& ui, SDL_Event& event, Game& game) {
    switch(event.type) {
        case SDL_EVENT_KEY_DOWN:
            switch(event.key.key) {
                case SDLK_ESCAPE:
                    if(ui.current_state == PLAYING) {
                        pause_game(ui);
                    } else if(ui.current_state == PAUSED) {
                        resume_game(ui);
                    } else {
                        game_running = false;
                    }
                    break;
                case SDLK_RETURN:
                case SDLK_SPACE:
                    if(ui.current_state == MENU) {
                        if(ui.menu_selection == 0) {
                            start_game(ui, game);
                        } else {
                            game_running = false;
                        }
                    } else if(ui.current_state == PAUSED) {
                        resume_game(ui);
                    } else if(ui.current_state == GAME_OVER) {
                        reset_game_ui(ui, game);
                    }
                    break;
                case SDLK_UP:
                    if(ui.current_state == MENU && ui.menu_selection > 0) {
                        --ui.menu_selection;
                    }
                    break;
                case SDLK_DOWN:
                    if(ui.current_state == MENU && ui.menu_selection < 1) {
                        ++ui.menu_selection;
                    }
                    break;
                case SDLK_R:
                    if(ui.current_state == GAME_OVER) {
                        reset_game_ui(ui, game);
                    }
                    break;
                case SDLK_P:
                    if(ui.current_state == PLAYING) {
                        pause_game(ui);
                    } else if(ui.current_state == PAUSED) {
                        resume_game(ui);
                    }
                    break;
                default:
                    break;
            }
            break;
        case SDL_EVENT_QUIT:
            game_running = false;
            break;
        default:
            break;
    }
}

void render_menu(Buffer* buffer, const UI& ui, const Sprite& text_spritesheet, uint32_t text_color) {
    // Title - centered
    buffer_draw_text(buffer, text_spritesheet, "SPACE INVADERS", 
                    50, 50, text_color);
    
    // Menu options - centered
    buffer_draw_text(buffer, text_spritesheet, "START GAME", 
                    75, buffer->height/2 - 10, 
                    ui.menu_selection == 0 ? text_color : rgb_to_uint32(128, 128, 128));
    
    buffer_draw_text(buffer, text_spritesheet, "QUIT", 
                    95, buffer->height/2 + 20, 
                    ui.menu_selection == 1 ? text_color : rgb_to_uint32(128, 128, 128));
    
    // Instructions - positioned to fit
    buffer_draw_text(buffer, text_spritesheet, "USE ARROW KEYS TO NAVIGATE", 
                    20, buffer->height - 40, rgb_to_uint32(128, 128, 128));
    buffer_draw_text(buffer, text_spritesheet, "PRESS ENTER TO SELECT", 
                    35, buffer->height - 25, rgb_to_uint32(128, 128, 128));
}

void render_pause_menu(Buffer* buffer, const UI& ui, const Sprite& text_spritesheet, uint32_t text_color) {
    // Semi-transparent overlay effect (simple darkening)
    for(size_t i = 0; i < buffer->width * buffer->height; ++i) {
        uint32_t pixel = buffer->data[i];
        uint8_t r = (pixel >> 24) & 0xFF;
        uint8_t g = (pixel >> 16) & 0xFF;
        uint8_t b = (pixel >> 8) & 0xFF;
        r = r / 2;
        g = g / 2;
        b = b / 2;
        buffer->data[i] = rgb_to_uint32(r, g, b);
    }
    
    // Pause text - centered
    buffer_draw_text(buffer, text_spritesheet, "PAUSED", 
                    80, buffer->height/2 - 10, text_color);
    
    buffer_draw_text(buffer, text_spritesheet, "PRESS ESC OR P TO RESUME", 
                    20, buffer->height/2 + 20, rgb_to_uint32(128, 128, 128));
}

void render_game_over(Buffer* buffer, UI& ui, const Sprite& text_spritesheet, uint32_t text_color, size_t score) {
    buffer_draw_text(buffer, text_spritesheet, "GAME OVER", 
                    75, buffer->height/2 - 30, text_color);
    
    std::ostringstream score_text;
    score_text << "SCORE: " << score;
    buffer_draw_text(buffer, text_spritesheet, score_text.str().c_str(), 
                    70, buffer->height/2, text_color);
    
    if(score > ui.high_score) {
        ui.high_score = score;
        buffer_draw_text(buffer, text_spritesheet, "NEW HIGH SCORE!", 
                        40, buffer->height/2 + 20, rgb_to_uint32(255, 255, 0));
    }
    
    buffer_draw_text(buffer, text_spritesheet, "PRESS R TO RESTART", 
                    35, buffer->height/2 + 40, text_color);
    
    buffer_draw_text(buffer, text_spritesheet, "PRESS ENTER FOR MENU", 
                    25, buffer->height/2 + 55, rgb_to_uint32(128, 128, 128));
}

void start_game(UI& ui, Game& game) {
    ui.current_state = PLAYING;
    ui.show_menu = false;
    reset_game(game);
}

void pause_game(UI& ui) {
    ui.current_state = PAUSED;
    ui.show_pause = true;
}

void resume_game(UI& ui) {
    ui.current_state = PLAYING;
    ui.show_pause = false;
}

void reset_game_ui(UI& ui, Game& game) {
    ui.current_state = PLAYING;
    ui.show_pause = false;
    reset_game(game);
}
