#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

// Constants
#define LOGICAL_WIDTH 800
#define LOGICAL_HEIGHT 400
#define WINDOW_WIDTH 1200
#define WINDOW_HEIGHT 600
#define GROUND_Y 350
#define GRAVITY 0.8f
#define JUMP_FORCE -12.0f
#define INITIAL_WORLD_SPEED 5.0f
#define SPEED_RAMP 1.02f // 2% increase

// Horse dimensions & hitboxes
#define HORSE_W 64
#define HORSE_H 64
#define HORSE_BODY_W 50
#define HORSE_BODY_H 25
#define HORSE_BODY_OFFSET_X 7
#define HORSE_BODY_OFFSET_Y 35
#define HORSE_HEAD_W 20
#define HORSE_HEAD_H 18
#define HORSE_HEAD_OFFSET_X 35
#define HORSE_HEAD_OFFSET_Y 15

// Obstacle (Cactus) dimensions
#define CACTUS_W 40
#define CACTUS_H 60

typedef struct {
    float x, y;
    float dy;
    bool is_grounded;
    int anim_frame;
    Uint32 last_anim_tick;
} Player;

typedef struct {
    float x, y;
    bool active;
    bool cleared;
} Obstacle;

#define MAX_OBSTACLES 5
Obstacle obstacles[MAX_OBSTACLES];

// Global state
SDL_Window* window = NULL;
SDL_Renderer* renderer = NULL;
SDL_Texture* tex_horse1 = NULL;
SDL_Texture* tex_horse2 = NULL;
SDL_Texture* tex_cactus = NULL;
SDL_Texture* tex_ground = NULL;

float world_speed = INITIAL_WORLD_SPEED;
Uint32 next_spawn_time = 0;
float ground_offset = 0;

bool init() {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        printf("SDL could not initialize! SDL_Error: %s\n", SDL_GetError());
        return false;
    }

    window = SDL_CreateWindow("Horse vs Cacti - Endless Runner",
                              SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                              WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_SHOWN);
    if (!window) {
        printf("Window could not be created! SDL_Error: %s\n", SDL_GetError());
        return false;
    }

    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) {
        printf("Renderer could not be created! SDL_Error: %s\n", SDL_GetError());
        return false;
    }

    SDL_RenderSetLogicalSize(renderer, LOGICAL_WIDTH, LOGICAL_HEIGHT);

    int imgFlags = IMG_INIT_PNG;
    if (!(IMG_Init(imgFlags) & imgFlags)) {
        printf("SDL_image could not initialize! SDL_image Error: %s\n", IMG_GetError());
    }

    if (TTF_Init() == -1) {
        printf("SDL_ttf could not initialize! SDL_ttf Error: %s\n", TTF_GetError());
    }

    return true;
}

SDL_Texture* load_texture(const char* path) {
    SDL_Texture* newTexture = IMG_LoadTexture(renderer, path);
    if (newTexture == NULL) {
        printf("Unable to load image %s! SDL_image Error: %s\n", path, IMG_GetError());
    }
    return newTexture;
}

void close_all() {
    SDL_DestroyTexture(tex_horse1);
    SDL_DestroyTexture(tex_horse2);
    SDL_DestroyTexture(tex_cactus);
    SDL_DestroyTexture(tex_ground);

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);

    TTF_Quit();
    IMG_Quit();
    SDL_Quit();
}

bool check_collision(Player* p, Obstacle* o) {
    if (!o->active) return false;

    // Cactus rect
    SDL_Rect cactus_rect = { (int)o->x, (int)o->y, CACTUS_W, CACTUS_H };

    // Player Body Box
    SDL_Rect body_rect = {
        (int)p->x + HORSE_BODY_OFFSET_X,
        (int)p->y + HORSE_BODY_OFFSET_Y,
        HORSE_BODY_W,
        HORSE_BODY_H
    };

    // Player Head Box
    SDL_Rect head_rect = {
        (int)p->x + HORSE_HEAD_OFFSET_X,
        (int)p->y + HORSE_HEAD_OFFSET_Y,
        HORSE_HEAD_W,
        HORSE_HEAD_H
    };

    return SDL_HasIntersection(&cactus_rect, &body_rect) || SDL_HasIntersection(&cactus_rect, &head_rect);
}

int main(int argc, char* args[]) {
    (void)argc; (void)args;

    if (!init()) {
        return 1;
    }

    tex_horse1 = load_texture("assets/horse_run1.png");
    tex_horse2 = load_texture("assets/horse_run2.png");
    tex_cactus = load_texture("assets/cactus.png");
    tex_ground = load_texture("assets/ground_strip.png");

    Player player = { 100, GROUND_Y - HORSE_H, 0, true, 0, 0 };
    for (int i = 0; i < MAX_OBSTACLES; i++) obstacles[i].active = false;

    bool quit = false;
    SDL_Event e;
    Uint32 last_time = SDL_GetTicks();

    srand((unsigned int)time(NULL));

    while (!quit) {
        Uint32 current_time = SDL_GetTicks();
        // Simple delta time if needed, but we'll use fixed-ish steps for basic physics
        (void)last_time;

        while (SDL_PollEvent(&e) != 0) {
            if (e.type == SDL_QUIT) {
                quit = true;
            } else if (e.type == SDL_KEYDOWN) {
                if (e.key.keysym.sym == SDLK_SPACE && player.is_grounded) {
                    player.dy = JUMP_FORCE;
                    player.is_grounded = false;
                } else if (e.key.keysym.sym == SDLK_ESCAPE) {
                    quit = true;
                }
            }
        }

        // Update Player
        if (!player.is_grounded) {
            player.y += player.dy;
            player.dy += GRAVITY;

            if (player.y >= GROUND_Y - HORSE_H) {
                player.y = GROUND_Y - HORSE_H;
                player.dy = 0;
                player.is_grounded = true;
            }
        }

        // Animation
        if (player.is_grounded) {
            if (current_time > player.last_anim_tick + 100) {
                player.anim_frame = !player.anim_frame;
                player.last_anim_tick = current_time;
            }
        } else {
            player.anim_frame = 0; // Or a jump frame if we had one
        }

        // Spawning
        if (current_time > next_spawn_time) {
            for (int i = 0; i < MAX_OBSTACLES; i++) {
                if (!obstacles[i].active) {
                    obstacles[i].active = true;
                    obstacles[i].x = LOGICAL_WIDTH;
                    obstacles[i].y = GROUND_Y - CACTUS_H;
                    obstacles[i].cleared = false;

                    // Time interval scales inversely with speed to keep distance somewhat consistent
                    // Distance = Speed * Time. We want Distance to be roughly random between 300 and 600.
                    // Time = Distance / Speed.
                    float distance = 300 + (rand() % 300);
                    next_spawn_time = current_time + (Uint32)((distance / world_speed) * 16); // scaling factor
                    break;
                }
            }
        }

        // Update Obstacles & Ground
        ground_offset -= world_speed;
        if (ground_offset <= -32) ground_offset = 0; // Assuming ground texture tiles every 32px or so

        for (int i = 0; i < MAX_OBSTACLES; i++) {
            if (obstacles[i].active) {
                obstacles[i].x -= world_speed;

                // Collision
                if (check_collision(&player, &obstacles[i])) {
                    // Reset game for now on collision
                    printf("Collision! Resetting...\n");
                    world_speed = INITIAL_WORLD_SPEED;
                    for (int j = 0; j < MAX_OBSTACLES; j++) obstacles[j].active = false;
                    player.y = GROUND_Y - HORSE_H;
                    player.dy = 0;
                    player.is_grounded = true;
                    break;
                }

                // Speed ramp when cleared
                if (!obstacles[i].cleared && obstacles[i].x < player.x) {
                    obstacles[i].cleared = true;
                    world_speed *= SPEED_RAMP;
                    printf("Speed increased! New speed: %.2f\n", world_speed);
                }

                if (obstacles[i].x < -CACTUS_W) {
                    obstacles[i].active = false;
                }
            }
        }

        // Render
        SDL_SetRenderDrawColor(renderer, 135, 206, 235, 255); // Sky blue
        SDL_RenderClear(renderer);

        // Draw Ground
        SDL_SetRenderDrawColor(renderer, 100, 100, 100, 255);
        if (tex_ground) {
            for (int x = (int)ground_offset; x < LOGICAL_WIDTH; x += 32) {
                SDL_Rect r = { x, GROUND_Y, 32, 50 };
                SDL_RenderCopy(renderer, tex_ground, NULL, &r);
            }
        } else {
            SDL_Rect r = { 0, GROUND_Y, LOGICAL_WIDTH, LOGICAL_HEIGHT - GROUND_Y };
            SDL_RenderFillRect(renderer, &r);
        }

        // Draw Obstacles
        SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);
        for (int i = 0; i < MAX_OBSTACLES; i++) {
            if (obstacles[i].active) {
                SDL_Rect r = { (int)obstacles[i].x, (int)obstacles[i].y, CACTUS_W, CACTUS_H };
                if (tex_cactus) {
                    SDL_RenderCopy(renderer, tex_cactus, NULL, &r);
                } else {
                    SDL_RenderFillRect(renderer, &r);
                }
            }
        }

        // Draw Player
        SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
        SDL_Rect player_rect = { (int)player.x, (int)player.y, HORSE_W, HORSE_H };
        SDL_Texture* current_tex = player.anim_frame == 0 ? tex_horse1 : tex_horse2;
        if (current_tex) {
            SDL_RenderCopy(renderer, current_tex, NULL, &player_rect);
        } else {
            // Draw dual hitboxes as placeholders
            SDL_Rect body = { (int)player.x + HORSE_BODY_OFFSET_X, (int)player.y + HORSE_BODY_OFFSET_Y, HORSE_BODY_W, HORSE_BODY_H };
            SDL_Rect head = { (int)player.x + HORSE_HEAD_OFFSET_X, (int)player.y + HORSE_HEAD_OFFSET_Y, HORSE_HEAD_W, HORSE_HEAD_H };
            SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
            SDL_RenderFillRect(renderer, &body);
            SDL_SetRenderDrawColor(renderer, 200, 0, 0, 255);
            SDL_RenderFillRect(renderer, &head);
        }

        SDL_RenderPresent(renderer);
        last_time = current_time;
        SDL_Delay(16); // ~60 FPS
    }

    close_all();

    return 0;
}
