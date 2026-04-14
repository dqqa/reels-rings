#include <stdio.h>

#include <string.h>
#include <stdlib.h>
#include <time.h>

#include "raylib.h"
#include "raymath.h"

#define WIN_WIDTH  800
#define WIN_HEIGHT 600
#define WIN_TITLE  "Rings"
#define TARGET_FPS 60

#define RING_COUNT     40
#define RING_WIDTH     3
#define RING_GAP       3
#define RING_GAP_ANGLE 30.0f
#define RING_INIT_RAD  10

#define RING_SPEED      10.0f
#define RING_SPEED_MULT 1.02f

#define BALL_RADIUS    5
#define BALL_MAX_COUNT 6
#define BALL_TRACE_PTS 10

#define GLOBAL_G 500.0f

#define EPS 1e-4

#define ARR_LEN(arr) (sizeof(arr) / sizeof((arr)[0]))

typedef struct {
    Vector2 pos;
    float radius;
    float gap_angle;
    float rotation;
    bool alive;
    Color color;
} Ring;

typedef struct {
    Vector2 speed;
    Vector2 pos;
    Color color;
    Vector2 trace[BALL_TRACE_PTS];
} Ball;

typedef struct {
    Ring *rings;
    size_t ring_count;
    Ball *balls;
    size_t ball_count;
    size_t ball_max_count;
    int mult;
    bool end;
} GameState;

float rand_flt(void)
{
    return (float)rand() / RAND_MAX;
}

void ball_update(Ball *ball, float dt)
{
    ball->pos = Vector2Add(ball->pos, Vector2Scale(ball->speed, dt));
    ball->speed.y += dt * GLOBAL_G;
}

void ball_create(Ball *ball) {
    Color colors[] = {
        YELLOW,  GOLD,   ORANGE, PINK,
        RED,     MAROON, GREEN,  LIME,
        SKYBLUE, BLUE,   VIOLET, BEIGE
    };

    ball->pos = (Vector2) {0.0f, 0.0f};
    ball->speed = (Vector2) {
        (rand_flt() * 2.0f - 1.0f) * 100.0f,
        (rand_flt() * 2.0f - 1.0f) * 100.0f
    };
    ball->color = colors[rand() % ARR_LEN(colors)];

    for (size_t i = 0; i < BALL_TRACE_PTS; ++i) {
        ball->trace[i] = ball->pos;
    }
}

bool ball_collide(const Ball *ball, const Ring *ring) {
    return Vector2Length(ball->pos) > ring->radius - RING_WIDTH;
}

void ball_update_trace(Ball *ball, const Vector2 *new_pos) {
    memmove(&ball->trace[1], &ball->trace[0], sizeof(ball->trace[0]) * (ARR_LEN(ball->trace) - 1));
    ball->trace[0] = *new_pos;
}

void game_update(GameState *state, float dt)
{
    for (size_t j = 0; j < state->ball_count; ++j) {
        ball_update(&state->balls[j], dt);
        ball_update_trace(&state->balls[j], &state->balls[j].pos);
    }

    for (size_t i = 0; i < state->ring_count; ++i) {
        Ring *r = &state->rings[i];
        if (!r->alive)
            continue;        

        for (size_t j = 0; j < state->ball_count; ++j) {
            Ball *ball = &state->balls[j];

            if (ball_collide(ball, r)) {
                Vector2 new_speed = Vector2Add(
                    Vector2Reflect(
                        ball->speed,
                        Vector2Normalize(Vector2Scale(ball->pos, -1.0f))
                    ),
                    Vector2Scale(Vector2Normalize(Vector2Scale(
                        Vector2Rotate(ball->speed, -90.0f * state->mult), r->radius * (RING_SPEED + RING_SPEED_MULT * i))), 0.5f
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
                    r->alive = false;
                    state->mult *= -1;
                    if (i == state->ring_count - 1)
                        state->end = true;
                    
                    if (state->ball_count < state->ball_max_count) {
                        ball_create(&state->balls[state->ball_count]);
                        ++state->ball_count;
                    }
                } else {
                    ball->speed = new_speed;
                    ball->pos = pos_fixed;
                }
            }
        }

        r->rotation -= dt * (RING_SPEED + RING_SPEED_MULT * i) * state->mult;
    }
}

void trace_render(const Vector2 *trace, size_t trace_size, float trace_width, Color c, const Vector2 *offset)
{
    for (size_t i = 0; i < trace_size - 1; ++i) {
        Vector2 start = Vector2Add(trace[i], *offset), end = Vector2Add(trace[i + 1], *offset);
        DrawLineEx(start, end, trace_width, ColorAlpha(c, 1.0f - (float)i / trace_width));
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
                r->color
            );
        }
    }

    for (size_t i = 0; i < state->ball_count; ++i) {
        trace_render(&state->balls[i].trace, BALL_TRACE_PTS, BALL_RADIUS * 2, state->balls[i].color, &screen_center);
        DrawCircleV(Vector2Add(state->balls[i].pos, screen_center), BALL_RADIUS, state->balls[i].color);
    }
}

void generate_rings(Ring *rings, size_t ring_count);

void game_restart(GameState *state)
{
    generate_rings(state->rings, state->ring_count);
    state->end = false;
    state->mult = 1;
    state->ball_count = 1;
    ball_create(&state->balls[0]);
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
        r->color = ColorFromHSV((float)i / ring_count * 360.0f, 1.0f, 1.0f);
    }
}

int main(void)
{
    srand(time(NULL));

    InitWindow(WIN_WIDTH, WIN_HEIGHT, WIN_TITLE);
    SetTargetFPS(TARGET_FPS);
    SetConfigFlags(FLAG_MSAA_4X_HINT);

    Ring rings[RING_COUNT];
    Ball balls[BALL_MAX_COUNT];

    GameState state = {
        .rings = rings,
        .ring_count = ARR_LEN(rings),
        .balls = balls,
        .ball_count = 1,
        .ball_max_count = ARR_LEN(balls)
    };

    game_restart(&state);

    while (!WindowShouldClose()) {
        BeginDrawing();

        if (IsKeyPressed(KEY_SPACE))
            game_restart(&state);

        float dt = GetFrameTime();
        ClearBackground((Color){0x10, 0x10, 0x10, 0xff});
        game_update(&state, dt);
        game_render(&state);

        if (state.end)
            game_restart(&state);

        EndDrawing();
    }

    CloseWindow();

    return 0;
}
