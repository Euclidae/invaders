#include "game.h"
#include "sprites.h"

bool game_running = false;
int move_dir = 0;
bool fire_pressed = 0;

void validate_shader(GLuint shader, const char *file) {
    GLint status;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &status);
    if (status == GL_FALSE) {
        GLint info_log_length;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &info_log_length);
        GLchar *info_log = new GLchar[info_log_length];
        glGetShaderInfoLog(shader, info_log_length, NULL, info_log);
        std::cerr << "Shader compilation error in " << file << ": " << info_log << std::endl;
        delete[] info_log;
    }
}

bool validate_program(GLuint program) {
    GLint status;
    glGetProgramiv(program, GL_LINK_STATUS, &status);
    if (status == GL_FALSE) {
        GLint info_log_length;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &info_log_length);
        GLchar *info_log = new GLchar[info_log_length];
        glGetProgramInfoLog(program, info_log_length, NULL, info_log);
        std::cerr << "Program linking error: " << info_log << std::endl;
        delete[] info_log;
        return false;
    }
    return true;
}

void error_callback(const std::string& description)
{
    std::cerr << "Error: " << description << std::endl;
}

void handle_input(SDL_Event& event) {
    switch(event.type) {
    case SDL_EVENT_KEY_DOWN:
        switch(event.key.key) {
        case SDLK_ESCAPE:
            game_running = false;
            break;
        case SDLK_RIGHT:
            move_dir += 1;
            break;
        case SDLK_LEFT:
            move_dir -= 1;
            break;
        case SDLK_SPACE:
            fire_pressed = true;
            break;
        default:
            break;
        }
        break;
    case SDL_EVENT_KEY_UP:
        switch(event.key.key) {
        case SDLK_RIGHT:
            move_dir -= 1;
            break;
        case SDLK_LEFT:
            move_dir += 1;
            break;
        case SDLK_SPACE:
            fire_pressed = false;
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

void buffer_clear(Buffer* buffer, uint32_t color)
{
    if(!buffer || !buffer->data) return;
    
    for(size_t i = 0; i < buffer->width * buffer->height; ++i)
    {
        buffer->data[i] = color;
    }
}

bool sprite_overlap_check(
    const Sprite& sp_a, size_t x_a, size_t y_a,
    const Sprite& sp_b, size_t x_b, size_t y_b
)
{
    if(x_a < x_b + sp_b.width && x_a + sp_a.width > x_b &&
       y_a < y_b + sp_b.height && y_a + sp_a.height > y_b)
    {
        return true;
    }

    return false;
}

void buffer_draw_sprite(Buffer* buffer, const Sprite& sprite, size_t x, size_t y, uint32_t color)
{
    if(!buffer || !buffer->data || !sprite.data) return;
    
    for(size_t xi = 0; xi < sprite.width; ++xi)
    {
        for(size_t yi = 0; yi < sprite.height; ++yi)
        {
            // check if this pixel should be drawn (sprite.data is 1 for solid, 0 for transparent)
            if(sprite.data[yi * sprite.width + xi] &&
               (sprite.height - 1 + y - yi) < buffer->height &&
               (x + xi) < buffer->width)
            {
                // opengl NDC is confusing - y=0 is at bottom, not top like most people expect
                // that's why we do (sprite.height - 1 + y - yi) to flip the sprite
                buffer->data[(sprite.height - 1 + y - yi) * buffer->width + (x + xi)] = color;
            }
        }
    }
}

void buffer_draw_number(
    Buffer* buffer,
    const Sprite& number_spritesheet, size_t number,
    size_t x, size_t y,
    uint32_t color)
{
    if(!buffer || !number_spritesheet.data) return;
    
    uint8_t digits[64];
    size_t num_digits = 0;

    size_t current_number = number;
    do
    {
        if(num_digits >= 64) break; // Prevent buffer overflow
        digits[num_digits++] = current_number % 10;
        current_number = current_number / 10;
    }
    while(current_number > 0);

    size_t xp = x;
    size_t stride = number_spritesheet.width * number_spritesheet.height;
    Sprite sprite = number_spritesheet;
    for(size_t i = 0; i < num_digits; ++i)
    {
        uint8_t digit = digits[num_digits - i - 1];
        if(digit > 9) continue; // Safety check
        sprite.data = number_spritesheet.data + digit * stride;
        buffer_draw_sprite(buffer, sprite, xp, y, color);
        xp += sprite.width + 1;
    }
}

void buffer_draw_text(
    Buffer* buffer,
    const Sprite& text_spritesheet,
    const char* text,
    size_t x, size_t y,
    uint32_t color)
{
    size_t xp = x;
    size_t stride = text_spritesheet.width * text_spritesheet.height;
    Sprite sprite = text_spritesheet;
    for(const char* charp = text; *charp != '\0'; ++charp)
    {
        char character = *charp - 32;
        if(character < 0 || character >= 65) continue;

        sprite.data = text_spritesheet.data + character * stride;
        buffer_draw_sprite(buffer, sprite, xp, y, color);
        xp += sprite.width + 1;
    }
}

// pretty neat trick - returning an int for colors is actually smart
// 4 bytes = 32 bits, so we can pack RGBA into a single integer via bitshifting
// makes it way easier to store colors in arrays and pass them around
uint32_t rgb_to_uint32(uint8_t r, uint8_t g, uint8_t b)
{
    return (r << 24) | (g << 16) | (b << 8) | 255; // alpha always 255 (opaque)
}

// barriers have a damage map - each pixel can be destroyed individually
// this gives that classic "chipping away" effect when bullets hit
void buffer_draw_barrier(Buffer* buffer, const Barrier& barrier, const Sprite& barrier_sprite, uint32_t color)
{
    if(!buffer || !buffer->data || !barrier.damage || !barrier_sprite.data) return;
    
    for(size_t xi = 0; xi < barrier_sprite.width; ++xi)
    {
        for(size_t yi = 0; yi < barrier_sprite.height; ++yi)
        {
            size_t damage_idx = yi * barrier_sprite.width + xi;
            if(damage_idx < 144 && // 12x12 = 144
               barrier.damage[damage_idx] && // only draw if this pixel isn't destroyed
               barrier_sprite.data[damage_idx] &&
               (barrier.y + yi) < buffer->height &&
               (barrier.x + xi) < buffer->width)
            {
                buffer->data[(barrier.y + yi) * buffer->width + (barrier.x + xi)] = color;
            }
        }
    }
}

bool barrier_collision_check(const Barrier& barrier, size_t x, size_t y)
{
    if(!barrier.damage) return false;
    
    if(x >= barrier.x && x < barrier.x + 12 && 
       y >= barrier.y && y < barrier.y + 12)
    {
        size_t damage_idx = (y - barrier.y) * 12 + (x - barrier.x);
        if(damage_idx < 144) // 12x12 = 144
        {
            return barrier.damage[damage_idx];
        }
    }
    return false;
}

void damage_barrier(Barrier& barrier, size_t x, size_t y)
{
    if(!barrier.damage) return;
    
    if(x >= barrier.x && x < barrier.x + 12 && 
       y >= barrier.y && y < barrier.y + 12)
    {
        size_t damage_idx = (y - barrier.y) * 12 + (x - barrier.x);
        if(damage_idx < 144) // 12x12 = 144
        {
            barrier.damage[damage_idx] = 0;
        }
    }
}

void reset_game(Game& game)
{
    game.game_over = false;
    game.aliens_move_right = true;
    game.alien_move_timer = 0;
    game.alien_shoot_timer = 0;
    game.asteroid_spawn_timer = 0;
    game.num_bullets = 0;
    
    for(size_t yi = 0; yi < 5; ++yi)
    {
        for(size_t xi = 0; xi < 11; ++xi)
        {
            Alien& alien = game.aliens[yi * 11 + xi];
            alien.type = (5 - yi) / 2 + 1;
            alien.x = 16 * xi + 20 + 2;
            alien.y = 17 * yi + 128;
        }
    }
    
    for(size_t i = 0; i < game.num_barriers; ++i)
    {
        for(size_t j = 0; j < 144; ++j)
        {
            game.barriers[i].damage[j] = 1;
        }
    }
    
    for(size_t i = 0; i < GAME_MAX_ASTEROIDS; ++i)
    {
        game.asteroids[i].active = false;
    }
}

void update_aliens(Game& game)
{
    if(!game.aliens) return;
    
    ++game.alien_move_timer;
    
    if(game.alien_move_timer >= 60) // Move every 60 frames (1 second at 60fps)
    {
        game.alien_move_timer = 0;
        
        bool should_move_down = false;
        
        for(size_t ai = 0; ai < game.num_aliens; ++ai)
        {
            const Alien& alien = game.aliens[ai];
            if(alien.type == ALIEN_DEAD) continue;
            
            if((game.aliens_move_right && alien.x + 12 >= game.width - 10) ||
               (!game.aliens_move_right && alien.x <= 10))
            {
                should_move_down = true;
                break;
            }
        }
        
        if(should_move_down)
        {
            game.aliens_move_right = !game.aliens_move_right;
            for(size_t ai = 0; ai < game.num_aliens; ++ai)
            {
                if(game.aliens[ai].type != ALIEN_DEAD)
                {
                    game.aliens[ai].y -= 8; // Move down (Y=0 is at bottom)
                    if(game.aliens[ai].y <= 32) // Aliens reached bottom (Y=0 is bottom)
                    {
                        game.game_over = true;
                        return;
                    }
                }
            }
        }
        else
        {
            int move_dir = game.aliens_move_right ? 4 : -4;
            for(size_t ai = 0; ai < game.num_aliens; ++ai)
            {
                if(game.aliens[ai].type != ALIEN_DEAD)
                {
                    game.aliens[ai].x += move_dir;
                }
            }
        }
    }
    
    // Alien shooting - they shoot randomly from bottom-most aliens in each column
    ++game.alien_shoot_timer;
    if(game.alien_shoot_timer >= 30) // Shoot every 30 frames (0.5 seconds)
    {
        game.alien_shoot_timer = 0;
        
        // Find bottom-most alien in each column
        bool column_has_alien[11] = {false};
        size_t bottom_aliens[11];
        
        for(size_t ai = 0; ai < game.num_aliens; ++ai)
        {
            const Alien& alien = game.aliens[ai];
            if(alien.type == ALIEN_DEAD) continue;
            
            size_t col = (alien.x - 20) / 16;
            if(col < 11 && (!column_has_alien[col] || alien.y > game.aliens[bottom_aliens[col]].y))
            {
                column_has_alien[col] = true;
                bottom_aliens[col] = ai;
            }
        }
        
        for(size_t col = 0; col < 11; ++col)
        {
            // 10% chance each column will shoot (makes it feel random but not overwhelming)
            if(column_has_alien[col] && rand() % 10 == 0)
            {
                spawn_alien_bullet(game, game.aliens[bottom_aliens[col]]);
                break; // only one shot per frame
            }
        }
    }
}

void spawn_alien_bullet(Game& game, const Alien& alien)
{
    if(game.num_bullets >= GAME_MAX_BULLETS) return;
    
    game.bullets[game.num_bullets].x = alien.x + 6;
    game.bullets[game.num_bullets].y = alien.y + 8;
    game.bullets[game.num_bullets].dir = -2;
    game.bullets[game.num_bullets].is_player_bullet = false;
    ++game.num_bullets;
}

void update_bullets(Game& game, const Sprite& bullet_sprite)
{
    for(size_t bi = 0; bi < game.num_bullets;)
    {
        Bullet& bullet = game.bullets[bi];
        bullet.y += bullet.dir;
        
        if(bullet.y >= game.height || bullet.y < bullet_sprite.height)
        {
            game.bullets[bi] = game.bullets[game.num_bullets - 1];
            --game.num_bullets;
            continue;
        }
        
        for(size_t bar_i = 0; bar_i < game.num_barriers; ++bar_i)
        {
            if(barrier_collision_check(game.barriers[bar_i], bullet.x, bullet.y))
            {
                damage_barrier(game.barriers[bar_i], bullet.x, bullet.y);
                game.bullets[bi] = game.bullets[game.num_bullets - 1];
                --game.num_bullets;
                goto next_bullet;
            }
        }
        
        if(bullet.is_player_bullet)
        {
            for(size_t ai = 0; ai < game.num_aliens; ++ai)
            {
                const Alien& alien = game.aliens[ai];
                if(alien.type == ALIEN_DEAD) continue;
                
                if(bullet.x >= alien.x && bullet.x < alien.x + 12 &&
                   bullet.y >= alien.y && bullet.y < alien.y + 8)
                {
                    game.aliens[ai].type = ALIEN_DEAD;
                    // Note: Score will be updated in main loop
                    game.bullets[bi] = game.bullets[game.num_bullets - 1];
                    --game.num_bullets;
                    goto next_bullet;
                }
            }
        }
        else
        {
            if(bullet.x >= game.player.x && bullet.x < game.player.x + 11 &&
               bullet.y >= game.player.y && bullet.y < game.player.y + 7)
            {
                if(game.player.life > 0)
                {
                    --game.player.life;
                    if(game.player.life == 0)
                    {
                        game.game_over = true;
                    }
                }
                game.bullets[bi] = game.bullets[game.num_bullets - 1];
                --game.num_bullets;
                goto next_bullet;
            }
        }
        
        next_bullet:
        ++bi;
    }
}

void update_asteroids(Game& game)
{
    ++game.asteroid_spawn_timer;
    
    // Spawn asteroids occasionally
    if(game.asteroid_spawn_timer >= 300) // Every 5 seconds at 60fps
    {
        game.asteroid_spawn_timer = 0;
        spawn_asteroid(game);
    }
    
    // Update existing asteroids
    for(size_t i = 0; i < GAME_MAX_ASTEROIDS; ++i)
    {
        Asteroid& asteroid = game.asteroids[i];
        if(!asteroid.active) continue;
        
        asteroid.x += asteroid.vel_x;
        asteroid.y += asteroid.vel_y;
        
        // Check collision with barriers
        for(size_t bi = 0; bi < game.num_barriers; ++bi)
        {
            Barrier& barrier = game.barriers[bi];
            if(asteroid.x < barrier.x + 12 && asteroid.x + asteroid.size > barrier.x &&
               asteroid.y < barrier.y + 12 && asteroid.y + asteroid.size > barrier.y)
            {
                // Damage barrier at collision point (3x3 area)
                size_t local_x = asteroid.x - barrier.x;
                size_t local_y = asteroid.y - barrier.y;
                if(local_x < 12 && local_y < 12)
                {
                    for(int dx = -1; dx <= 1; ++dx)
                    {
                        for(int dy = -1; dy <= 1; ++dy)
                        {
                            int damage_x = local_x + dx;
                            int damage_y = local_y + dy;
                            if(damage_x >= 0 && damage_x < 12 && damage_y >= 0 && damage_y < 12)
                            {
                                barrier.damage[damage_y * 12 + damage_x] = 0;
                            }
                        }
                    }
                }
                asteroid.active = false;
                break;
            }
        }
        
        // Check collision with aliens
        for(size_t ai = 0; ai < game.num_aliens; ++ai)
        {
            Alien& alien = game.aliens[ai];
            if(alien.type == ALIEN_DEAD) continue;
            
            if(asteroid.x < alien.x + 12 && asteroid.x + asteroid.size > alien.x &&
               asteroid.y < alien.y + 8 && asteroid.y + asteroid.size > alien.y)
            {
                // Destroy alien
                alien.type = ALIEN_DEAD;
                asteroid.active = false;
                break;
            }
        }
        
        if(asteroid.x >= game.width + 10 || asteroid.y >= game.height + 10)
        {
            asteroid.active = false;
        }
    }
}

void spawn_asteroid(Game& game)
{
    // Find inactive asteroid slot
    for(size_t i = 0; i < GAME_MAX_ASTEROIDS; ++i)
    {
        Asteroid& asteroid = game.asteroids[i];
        if(!asteroid.active)
        {
            asteroid.active = true;
            asteroid.size = rand() % 3; // Random size
            asteroid.vel_x = (rand() % 3) + 1; // Speed 1-3
            asteroid.vel_y = (rand() % 2) + 1; // Speed 1-2
            
            // Start from top of screen
            asteroid.x = rand() % (game.width - 10);
            asteroid.y = 0;
            
            break;
        }
    }
}

void draw_asteroid(Buffer* buffer, const Asteroid& asteroid, uint32_t color)
{
    uint8_t* sprite_data;
    size_t sprite_width, sprite_height;
    
    switch(asteroid.size)
    {
        case 0: // Small
            sprite_data = asteroid_small_data;
            sprite_width = sprite_height = 4;
            break;
        case 1: // Medium
            sprite_data = asteroid_medium_data;
            sprite_width = sprite_height = 5;
            break;
        case 2: // Large
            sprite_data = asteroid_large_data;
            sprite_width = sprite_height = 6;
            break;
        default:
            return;
    }
    
    for(size_t xi = 0; xi < sprite_width; ++xi)
    {
        for(size_t yi = 0; yi < sprite_height; ++yi)
        {
            if(sprite_data[yi * sprite_width + xi] &&
               (asteroid.y + yi) < buffer->height &&
               (asteroid.x + xi) < buffer->width)
            {
                buffer->data[(asteroid.y + yi) * buffer->width + (asteroid.x + xi)] = color;
            }
        }
    }
}

void render_game(Buffer* buffer, Game& game, SpriteAnimation* alien_animation, 
                const Sprite& alien_death_sprite, const Sprite& player_sprite,
                const Sprite& bullet_sprite, const Sprite& barrier_sprite,
                const Sprite& text_spritesheet, const Sprite& number_spritesheet,
                uint32_t text_color, uint32_t sprite_color, size_t score, size_t credits, uint8_t* death_counters)
{
    // Draw UI elements
    buffer_draw_text(buffer, text_spritesheet, "SCORE", 4, game.height - text_spritesheet.height - 7, text_color);
    
    std::ostringstream credit_text;
    credit_text << "CREDIT " << credits;
    buffer_draw_text(buffer, text_spritesheet, credit_text.str().c_str(), 164, 7, text_color);
    
    buffer_draw_number(buffer, number_spritesheet, score, 4 + 2 * number_spritesheet.width, game.height - 2 * number_spritesheet.height - 12, text_color);
    
    // Draw lives
    std::ostringstream lives_text;
    lives_text << "LIVES: " << game.player.life;
    buffer_draw_text(buffer, text_spritesheet, lives_text.str().c_str(), 4, 7, text_color);

    // Draw background stars
    for(size_t i = 0; i < 50; ++i)
    {
        size_t star_x = (i * 17) % game.width;
        size_t star_y = (i * 23) % (game.height - 50);
        if(star_x < game.width && star_y < game.height)
        {
            buffer->data[star_y * game.width + star_x] = rgb_to_uint32(100, 100, 255);
        }
    }

    for(size_t i = 0; i < game.width; ++i)
    {
        buffer->data[game.width * 16 + i] = text_color;
    }

    // Draw barriers
    for(size_t i = 0; i < game.num_barriers; ++i)
    {
        buffer_draw_barrier(buffer, game.barriers[i], barrier_sprite, sprite_color);
    }

    // Draw aliens
    for(size_t ai = 0; ai < game.num_aliens; ++ai)
    {
        const Alien& alien = game.aliens[ai];
        if(alien.type == ALIEN_DEAD && death_counters && death_counters[ai] > 0)
        {
            buffer_draw_sprite(buffer, alien_death_sprite, alien.x, alien.y, sprite_color);
        }
        else if(alien.type > 0 && alien.type <= 3) // Valid alien types
        {
            const SpriteAnimation& animation = alien_animation[alien.type - 1];
            size_t current_frame = animation.time / animation.frame_duration;
            const Sprite& sprite = *animation.frames[current_frame];
            buffer_draw_sprite(buffer, sprite, alien.x, alien.y, sprite_color);
        }
    }

    // Draw bullets
    for(size_t bi = 0; bi < game.num_bullets; ++bi)
    {
        const Bullet& bullet = game.bullets[bi];
        buffer_draw_sprite(buffer, bullet_sprite, bullet.x, bullet.y, sprite_color);
    }

    // Draw player
    buffer_draw_sprite(buffer, player_sprite, game.player.x, game.player.y, sprite_color);
    
    // Draw asteroids
    for(size_t i = 0; i < GAME_MAX_ASTEROIDS; ++i)
    {
        if(game.asteroids[i].active)
        {
            draw_asteroid(buffer, game.asteroids[i], sprite_color);
        }
    }
}

void update_game_logic(Game& game, SpriteAnimation* alien_animation, const Sprite& bullet_sprite,
                      size_t& score, uint8_t* death_counters, const Sprite& player_sprite,
                      int move_dir, bool fire_pressed, int player_move_dir)
{
    // Update animations
    for(size_t i = 0; i < 3; ++i)
    {
        ++alien_animation[i].time;
        if(alien_animation[i].time == alien_animation[i].num_frames * alien_animation[i].frame_duration)
        {
            alien_animation[i].time = 0;
        }
    }

    // Update game systems
    update_aliens(game);
    update_bullets(game, bullet_sprite);
    update_asteroids(game);

    // Update death counters and scoring
    for(size_t ai = 0; ai < game.num_aliens; ++ai)
    {
        const Alien& alien = game.aliens[ai];
        if(alien.type == ALIEN_DEAD && death_counters[ai])
        {
            --death_counters[ai];
            // Add score when alien dies
            if(death_counters[ai] == 9) // Just died this frame
            {
                score += 10 * (4 - alien.type);
            }
        }
    }

    // Player movement
    player_move_dir = 2 * move_dir;

    if(player_move_dir != 0)
    {
        if(game.player.x + player_sprite.width + player_move_dir > game.width)
        {
            game.player.x = game.width - player_sprite.width - 1;
        }
        else if((int)game.player.x + player_move_dir < 0)
        {
            game.player.x = 0;
        }
        else 
        {
            game.player.x += player_move_dir;
        }
    }

    // Player shooting
    if(fire_pressed && game.num_bullets < GAME_MAX_BULLETS)
    {
        game.bullets[game.num_bullets].x = game.player.x + player_sprite.width / 2;
        game.bullets[game.num_bullets].y = game.player.y + player_sprite.height;
        game.bullets[game.num_bullets].dir = 2;
        game.bullets[game.num_bullets].is_player_bullet = true;
        ++game.num_bullets;
    }
}
