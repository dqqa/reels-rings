#include <stdio.h>

#include "raylib.h"
#include "raymath.h"

#define WIN_WIDTH  800
#define WIN_HEIGHT 600
#define WIN_TITLE  "Rings"
#define TARGET_FPS 60

#define RING_COUNT     15
#define RING_WIDTH     3
#define RING_GAP       3
#define RING_GAP_ANGLE 60.0f
#define RING_INIT_RAD  50

#define RING_SPEED      10.0f
#define RING_SPEED_MULT 1.02f

#define BALL_RADIUS 5

#define GLOBAL_G 500.0f

#define EPS 1e-4

#define ARR_LEN(arr) (sizeof(arr) / sizeof((arr)[0]))

typedef struct {
    Vector2 pos;
    float radius;
    float gap_angle;
    float rotation;
    bool alive;
} Ring;

typedef struct {
    Vector2 speed;
    Vector2 pos;
} Ball;

typedef struct {
    Ring *rings;
    size_t ring_count;
    Ball *ball;
    int mult;
} GameState;

void game_update(GameState *state, float dt)
{
    Ball *ball = state->ball;
    ball->pos = Vector2Add(ball->pos, Vector2Scale(ball->speed, dt));
    ball->speed.y += dt * GLOBAL_G;

    for (size_t i = 0; i < state->ring_count; ++i) {
        Ring *r = &state->rings[i];
        if (!r->alive)
            continue;
        
        if (Vector2Length(ball->pos) > r->radius - RING_WIDTH) {
            Vector2 new_speed = Vector2Add(
                Vector2Reflect(
                    ball->speed,
                    Vector2Normalize(Vector2Scale(ball->pos, -1.0f))
                ),
                Vector2Scale(Vector2Normalize(Vector2Scale(
                    Vector2Rotate(ball->speed, -90.0f * state->mult),r->radius * (RING_SPEED + RING_SPEED_MULT * i))), 0.5f
                )
            );

            Vector2 pos_fixed = Vector2Add(
                Vector2Scale(Vector2Normalize(ball->pos), r->radius - RING_WIDTH),
                Vector2Scale(Vector2Normalize(ball->pos), -1 * EPS)
            );

            float angle = -Vector2Angle(
                Vector2Normalize(Vector2Rotate((Vector2){-1.0, 0.0}, r->rotation * DEG2RAD)),
                Vector2Normalize(ball->pos)
            ) * RAD2DEG + 180.0f;
            bool ball_inside_gap = angle <= RING_GAP_ANGLE;

            if (ball_inside_gap) {
                // printf("angle = %f\n", angle);
                r->alive = false;
                state->mult *= -1;
            } else {
                ball->speed = new_speed;
                ball->pos = pos_fixed;
            }
        }
        r->rotation -= dt * (RING_SPEED + RING_SPEED_MULT * i) * state->mult;
    }
}

void game_render(const GameState *state)
{
    Vector2 screen_center = Vector2Scale(
        (Vector2){
            .x = GetRenderWidth(),
            .y = GetRenderHeight(),
        },
        0.5f
    );

    for (size_t i = 0; i < state->ring_count; ++i) {
        const Ring *r = &state->rings[i];
        if (r->alive) {
            DrawRing(
                Vector2Add(r->pos, screen_center),
                r->radius,
                r->radius + RING_WIDTH,
                r->rotation,
                r->rotation + 360.0 - RING_GAP_ANGLE,
                100, 
                RED
            );
        }
    }

    DrawCircleV(Vector2Add(state->ball->pos, screen_center), BALL_RADIUS, GREEN);
}

void generate_rings(Ring *rings, size_t ring_count)
{
    for (size_t i = 0; i < ring_count; ++i) {
        Ring *r = &rings[i];
        r->pos = (Vector2){0.0f, 0.0f};
        r->radius = RING_INIT_RAD + (RING_GAP + RING_WIDTH) * i;
        r->gap_angle = RING_GAP_ANGLE;
        r->rotation = 0.0f;
        r->alive = true;
    }
}

int main(void)
{
    InitWindow(WIN_WIDTH, WIN_HEIGHT, WIN_TITLE);
    SetTargetFPS(TARGET_FPS);
    SetConfigFlags(FLAG_MSAA_4X_HINT);

    Ring rings[RING_COUNT];
    generate_rings(rings, ARR_LEN(rings));
    Ball ball = {
        .pos = (Vector2){0.0f, 0.0f},
        .speed = (Vector2){0.0f, 0.0f}
    };

    GameState state = {
        .rings = rings,
        .ring_count = ARR_LEN(rings),
        .ball = &ball,
        .mult = 1
    };

    while (!WindowShouldClose()) {
        BeginDrawing();

        float dt = GetFrameTime();
        ClearBackground((Color){0x10, 0x10, 0x10});
        game_update(&state, dt);
        game_render(&state);

        EndDrawing();
    }

    CloseWindow();

    return 0;
}
