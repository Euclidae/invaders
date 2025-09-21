// Space Invaders - SDL3 + OpenGL implementation
// Development state as of 21 September 2025
// Based on tutorial by Nick Tasios (nicktasios.nl)
#include "game.h"
#include "sprites.h"
#include "ui.h"
#include <iomanip>
#include <cstdlib>
#include <ctime>

int main(int argc, char* argv[])
{
    const size_t buffer_width = 224;
    const size_t buffer_height = 256;
    
    srand(time(nullptr));

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        error_callback(std::string(SDL_GetError()));
        return -1;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    SDL_Window* window = SDL_CreateWindow("Space Invaders", 
                                         2 * buffer_width, 2 * buffer_height,
                                         SDL_WINDOW_OPENGL);
    if(!window)
    {
        error_callback(std::string(SDL_GetError()));
        SDL_Quit();
        return -1;
    }

    SDL_GLContext gl_context = SDL_GL_CreateContext(window);
    if(!gl_context)
    {
        error_callback(std::string(SDL_GetError()));
        SDL_DestroyWindow(window);
        SDL_Quit();
        return -1;
    }

    if (!gladLoadGL()) {
        std::cerr << "Error initializing GLAD." << std::endl;
        SDL_GL_DestroyContext(gl_context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return -1;
    }

    int glVersion[2] = {-1, 1};
    glGetIntegerv(GL_MAJOR_VERSION, &glVersion[0]);
    glGetIntegerv(GL_MINOR_VERSION, &glVersion[1]);

    gl_debug(__FILE__, __LINE__);

    std::cout << "Using OpenGL: " << glVersion[0] << "." << glVersion[1] << std::endl;
    std::cout << "Renderer used: " << glGetString(GL_RENDERER) << std::endl;
    std::cout << "Shading Language: " << glGetString(GL_SHADING_LANGUAGE_VERSION) << std::endl;

    SDL_GL_SetSwapInterval(1);

    glClearColor(1.0, 0.0, 0.0, 1.0);

    Buffer buffer;
    buffer.width  = buffer_width;
    buffer.height = buffer_height;
    // this is our main framebuffer - every pixel gets written here before being sent to GPU
    buffer.data   = new uint32_t[buffer.width * buffer.height];

    buffer_clear(&buffer, 0);

    GLuint buffer_texture;
    glGenTextures(1, &buffer_texture);
    glBindTexture(GL_TEXTURE_2D, buffer_texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, buffer.width, buffer.height, 0, GL_RGBA, GL_UNSIGNED_INT_8_8_8_8, buffer.data);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    GLuint fullscreen_triangle_vao;
    glGenVertexArrays(1, &fullscreen_triangle_vao);

    static const char* fragment_shader =
        "\n"
        "#version 330\n"
        "\n"
        "uniform sampler2D buffer;\n"
        "noperspective in vec2 TexCoord;\n"
        "\n"
        "out vec3 outColor;\n"
        "\n"
        "void main(void){\n"
        "    outColor = texture(buffer, TexCoord).rgb;\n"
        "}\n";

    static const char* vertex_shader =
        "\n"
        "#version 330\n"
        "\n"
        "noperspective out vec2 TexCoord;\n"
        "\n"
        "void main(void){\n"
        "\n"
        "    TexCoord.x = (gl_VertexID == 2)? 2.0: 0.0;\n"
        "    TexCoord.y = (gl_VertexID == 1)? 2.0: 0.0;\n"
        "    \n"
        "    gl_Position = vec4(2.0 * TexCoord - 1.0, 0.0, 1.0);\n"
        "}\n";

    GLuint shader_id = glCreateProgram();

    {
        GLuint shader_vp = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(shader_vp, 1, &vertex_shader, 0);
        glCompileShader(shader_vp);
        validate_shader(shader_vp, vertex_shader);
        glAttachShader(shader_id, shader_vp);
        glDeleteShader(shader_vp);
    }

    {
        GLuint shader_fp = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(shader_fp, 1, &fragment_shader, 0);
        glCompileShader(shader_fp);
        validate_shader(shader_fp, fragment_shader);
        glAttachShader(shader_id, shader_fp);
        glDeleteShader(shader_fp);
    }

    glLinkProgram(shader_id);

    if(!validate_program(shader_id)){
        std::cerr << "Error while validating shader." << std::endl;
        SDL_GL_DestroyContext(gl_context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        glDeleteVertexArrays(1, &fullscreen_triangle_vao);
        delete[] buffer.data;
        return -1;
    }

    glUseProgram(shader_id);

    GLint location = glGetUniformLocation(shader_id, "buffer");
    glUniform1i(location, 0);

    glDisable(GL_DEPTH_TEST);
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(fullscreen_triangle_vao);

    Sprite alien_sprites[6];
    alien_sprites[0].width = 8; alien_sprites[0].height = 8; alien_sprites[0].data = alien_sprite_0_data;
    alien_sprites[1].width = 8; alien_sprites[1].height = 8; alien_sprites[1].data = alien_sprite_1_data;
    alien_sprites[2].width = 11; alien_sprites[2].height = 8; alien_sprites[2].data = alien_sprite_2_data;
    alien_sprites[3].width = 11; alien_sprites[3].height = 8; alien_sprites[3].data = alien_sprite_3_data;
    alien_sprites[4].width = 12; alien_sprites[4].height = 8; alien_sprites[4].data = alien_sprite_4_data;
    alien_sprites[5].width = 12; alien_sprites[5].height = 8; alien_sprites[5].data = alien_sprite_5_data;

    Sprite alien_death_sprite;
    alien_death_sprite.width = 13; alien_death_sprite.height = 7; alien_death_sprite.data = alien_death_sprite_data;

    Sprite player_sprite;
    player_sprite.width = 11; player_sprite.height = 7; player_sprite.data = player_sprite_data;

    Sprite text_spritesheet;
    text_spritesheet.width = 5; text_spritesheet.height = 7; text_spritesheet.data = text_spritesheet_data;

    Sprite number_spritesheet = text_spritesheet;
    number_spritesheet.data += 16 * 35;

    Sprite bullet_sprite;
    bullet_sprite.width = 1; bullet_sprite.height = 3; bullet_sprite.data = bullet_sprite_data;

    Sprite barrier_sprite;
    barrier_sprite.width = 12; barrier_sprite.height = 12; barrier_sprite.data = barrier_sprite_data;

    // set up alien animations - each alien type has 2 frames for that classic "walking" effect
    SpriteAnimation alien_animation[3];
    for(size_t i = 0; i < 3; ++i)
    {
        alien_animation[i].loop = true;
        alien_animation[i].num_frames = 2;
        alien_animation[i].frame_duration = 10; // switch frames every 10 game ticks
        alien_animation[i].time = 0;
        alien_animation[i].frames = new Sprite*[2];
        alien_animation[i].frames[0] = &alien_sprites[2 * i];     // frame 1
        alien_animation[i].frames[1] = &alien_sprites[2 * i + 1]; // frame 2
    }

    Game game;
    game.width = buffer_width;
    game.height = buffer_height;
    game.num_bullets = 0;
    game.num_aliens = 55;
    game.num_barriers = 4;
    game.num_asteroids = 0;
    game.aliens = new Alien[game.num_aliens];
    game.game_over = false;
    game.aliens_move_right = true;
    game.alien_move_timer = 0;
    game.alien_shoot_timer = 0;
    game.asteroid_spawn_timer = 0;
    
    // Initialize UI
    UI ui;
    init_ui(ui);

    // Position player at center-bottom of screen (Y=0 is at bottom in this coordinate system)
    const size_t player_width = 11;
    const size_t player_height = 7;
    game.player.x = (game.width - player_width) / 2; // center horizontally
    game.player.y = 20; // Above the white line (Y=0 is bottom, so higher Y = higher on screen)
    game.player.life = 5;
    
    // Initialize barriers - 5 player ship heights above player (Y=0 is at bottom)
    const size_t barrier_offset = 5;
    size_t barrier_y = game.player.y + (barrier_offset * player_height); // Above player = higher Y
    
    // Calculate barrier spacing
    const size_t barrier_width = 12;
    const size_t barrier_spacing = (game.width - (game.num_barriers * barrier_width)) / (game.num_barriers + 1);
    
    for(size_t i = 0; i < game.num_barriers; ++i)
    {
        game.barriers[i].x = barrier_spacing + i * (barrier_width + barrier_spacing);
        game.barriers[i].y = barrier_y;
        game.barriers[i].damage = new uint8_t[144];
        for(size_t j = 0; j < 144; ++j)
        {
            game.barriers[i].damage[j] = 1;
        }
    }

    const size_t alien_rows = 5;
    const size_t alien_cols = 11;
    const size_t alien_width = 12;
    const size_t alien_height = 8;
    const size_t alien_spacing_x = 16;
    const size_t alien_spacing_y = 17;
    const size_t alien_start_x = 20;
    const size_t alien_start_y = barrier_y + 20;
    
    for(size_t yi = 0; yi < alien_rows; ++yi)
    {
        for(size_t xi = 0; xi < alien_cols; ++xi)
        {
            Alien& alien = game.aliens[yi * alien_cols + xi];
            alien.type = (alien_rows - yi) / 2 + 1;
            alien.x = alien_start_x + xi * alien_spacing_x;
            alien.y = alien_start_y + yi * alien_spacing_y;
        }
    }

    uint8_t* death_counters = new uint8_t[game.num_aliens];
    for(size_t i = 0; i < game.num_aliens; ++i)
    {
        death_counters[i] = 10;
    }

    uint32_t clear_color = rgb_to_uint32(0, 0, 0); // Black background
    uint32_t text_color = rgb_to_uint32(255, 255, 255); // White text
    uint32_t sprite_color = rgb_to_uint32(0, 100, 255); // Blue sprites
    size_t score = 0;
    size_t credits = 0;

    game_running = true;
    int player_move_dir = 0;
    SDL_Event event;
    while (game_running)
    {
        // Handle UI events
        while (SDL_PollEvent(&event)) {
            if(ui.current_state == PLAYING)
            {
                handle_input(event);
            }
            handle_ui_input(ui, event, game);
        }
        
        // Render based on UI state
        buffer_clear(&buffer, clear_color);
        
        if(ui.current_state == MENU)
        {
            render_menu(&buffer, ui, text_spritesheet, text_color);
        }
        else if(ui.current_state == GAME_OVER)
        {
            render_game_over(&buffer, ui, text_spritesheet, text_color, score);
        }
        else if(ui.current_state == PAUSED)
        {
            // Render game first, then overlay pause menu
            render_game(&buffer, game, alien_animation, alien_death_sprite, player_sprite, 
                       bullet_sprite, barrier_sprite, text_spritesheet, number_spritesheet,
                       text_color, sprite_color, score, credits, death_counters);
            render_pause_menu(&buffer, ui, text_spritesheet, text_color);
        }
        else // PLAYING
        {
            render_game(&buffer, game, alien_animation, alien_death_sprite, player_sprite, 
                       bullet_sprite, barrier_sprite, text_spritesheet, number_spritesheet,
                       text_color, sprite_color, score, credits, death_counters);
        }
        
        // Update game logic only when playing
        if(ui.current_state == PLAYING)
        {
            update_game_logic(game, alien_animation, bullet_sprite, score, death_counters, 
                             player_sprite, move_dir, fire_pressed, player_move_dir);
        }
        
        // Render to screen
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, buffer.width, buffer.height, GL_RGBA, GL_UNSIGNED_INT_8_8_8_8, buffer.data);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        SDL_GL_SwapWindow(window);
    }

    SDL_GL_DestroyContext(gl_context);
    SDL_DestroyWindow(window);
    SDL_Quit();

    glDeleteVertexArrays(1, &fullscreen_triangle_vao);

    for(size_t i = 0; i < 3; ++i)
    {
        delete[] alien_animation[i].frames;
    }
    for(size_t i = 0; i < game.num_barriers; ++i)
    {
        delete[] game.barriers[i].damage;
    }
    delete[] buffer.data;
    delete[] game.aliens;
    delete[] death_counters;

    return 0;
}
