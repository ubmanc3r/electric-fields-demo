/* clang -std=c99 main.c -o main.exe -ID:/scripts/tools/c_cpp_libs/raylib/src -LD:/scripts/tools/c_cpp_libs/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm -luser32 -lshell32 -Wall -Wextra */
#include "raylib.h"
#include "raymath.h"
#include <math.h>
#include <stdbool.h>

#define PARTICLE_RADIUS_MIN 5
#define PARTICLE_ARRAY_MAX 10
#define CHARGE_RADIUS_MIN 15
#define CHARGE_SCALE_FACTOR 5
#define CHARGE_ARRAY_MAX 4

Vector2 screenSize = {900.0f, 900.0f};
Camera2D camera = {.zoom = 1.0f};
const float cameraZoomStep = 0.05f;
const float cameraZoomMin = 0.5f;
const float cameraZoomMax = 2.5f;

const Color C_NEUTRAL = GRAY;
const Color C_BG      = WHITE;

typedef struct particle {
    Vector2 pos, vel;
    float q;
} Particle;

typedef struct Charge {
    Vector2 pos;
    float q;
    bool selected;
} Charge;

bool doAnimate = true;
Particle particleArray[PARTICLE_ARRAY_MAX];
int particleArrayCapacity = sizeof(particleArray) / sizeof(particleArray[0]);
int particleCount;

Charge chargeArray[CHARGE_ARRAY_MAX];
int chargeArrayCapacity = sizeof(chargeArray) / sizeof(chargeArray[0]);
int chargeCount;
int chargeDragIndex = -1;
int chargeSelectedIndex = -1;

float chargeSR = CHARGE_RADIUS_MIN;

Vector2 dragOffset = {0};

static bool out_of_bounds(Vector2 v) {
    float limitX = (GetScreenWidth()  / 2.0f) / camera.zoom;
    float limitY = (GetScreenHeight() / 2.0f) / camera.zoom;
    return fabsf(v.x) > limitX || fabsf(v.y) > limitY;
}
static Vector2 norm(Vector2 v) {
    float m = sqrtf(v.x*v.x + v.y*v.y);
    return (m > 1e-8f) ? (Vector2){ v.x/m, v.y/m } : (Vector2){0,0};
}
Vector2 E_at(Vector2 p) {
    Vector2 sum = {0};
    for (int i = 0; i < chargeCount; ++i) {
        Vector2 d = Vector2Subtract(p, chargeArray[i].pos);
        float r2  = d.x*d.x + d.y*d.y;
        if (r2 < 100.0f) r2 = 100.0f;
        float inv = chargeArray[i].q / r2;
        sum.x += d.x * inv;
        sum.y += d.y * inv;
    }
    return sum;
}

void particle_add(Vector2 pos, float q) {
    if (particleCount >= PARTICLE_ARRAY_MAX) return;
    particleArray[particleCount++] = (Particle){.pos = pos, .q = q};
}
void particle_update(Particle *p, float dt) {
    Vector2 E = E_at(p->pos);
    float k = 50000.0f;
    float b = k * p->q;
    Vector2 a = {b * E.x, b * E.y};

    p->vel.x += a.x * dt;
    p->vel.y += a.y * dt;

    /* Terminal velocity */
    float speed = sqrtf(p->vel.x*p->vel.x + p->vel.y*p->vel.y);
    float max_speed = 300.0f;
    if (speed > max_speed) {
        p->vel.x = (p->vel.x / speed) * max_speed;
        p->vel.y = (p->vel.y / speed) * max_speed;
    }

    p->pos.x += p->vel.x * dt;
    p->pos.y += p->vel.y * dt;
}
void particle_draw(Particle *p) {
    float q_abs  = (p->q >= 0) ? p->q : p->q * -1;
    float chargeSR = q_abs * CHARGE_SCALE_FACTOR + PARTICLE_RADIUS_MIN;

    Color color;
    if      (p->q > 0)  color = GREEN;
    else if (p->q == 0) color = C_NEUTRAL;
    else                color = PURPLE;

    float offset = chargeSR/2;
    float thick  = chargeSR/6;

    DrawCircleV(p->pos, chargeSR, color);

    if (p->q == 0)
        return;
    DrawLineEx((Vector2){p->pos.x - offset, p->pos.y}, (Vector2){p->pos.x + offset, p->pos.y}, thick, BLACK);
    if (p->q < 0)
        return;
    DrawLineEx((Vector2){p->pos.x, p->pos.y - offset}, (Vector2){p->pos.x, p->pos.y + offset}, thick, BLACK);
}

void charge_add(Vector2 pos, float q) {
    if (chargeCount >= CHARGE_ARRAY_MAX) return;
    chargeArray[chargeCount++] = (Charge){ .pos = pos, .q = q, .selected = false };
    chargeSelectedIndex = chargeCount-1;
}
void charge_remove(int index) {
    if (index < 0 || index >= chargeCount)
        return;
    for (int i = index; i < chargeCount - 1; ++i) {
        chargeArray[i] = chargeArray[i+1];
    }
    chargeCount--;
    chargeSelectedIndex = -1;
    chargeDragIndex = -1;
}
float charge_radius(const Charge *c) {
    float q_abs = (c->q >= 0) ? c->q : -c->q;
    float r = q_abs * CHARGE_SCALE_FACTOR + CHARGE_RADIUS_MIN;
    return (r < CHARGE_RADIUS_MIN) ? CHARGE_RADIUS_MIN : r;
}
void charge_draw(Charge *charge) {
    float q_abs  = (charge->q >= 0) ? charge->q : charge->q * -1;
    float chargeSR = q_abs * CHARGE_SCALE_FACTOR + CHARGE_RADIUS_MIN;
    if (chargeSR < CHARGE_RADIUS_MIN)
        chargeSR = CHARGE_RADIUS_MIN;
    Color color;
    if      (charge->q > 0)  color = RED;
    else if (charge->q == 0) color = C_NEUTRAL;
    else                     color = BLUE;

    DrawCircleV(charge->pos, chargeSR, color);
    float offset = chargeSR/2;
    float thick  = chargeSR/6;

    if (charge->selected)
        DrawCircleLinesV(charge->pos, chargeSR + 4, color);

    if (charge->q == 0)
        return;
    DrawLineEx((Vector2){charge->pos.x - offset, charge->pos.y}, (Vector2){charge->pos.x + offset, charge->pos.y}, thick, BLACK);
    if (charge->q < 0)
        return;
    DrawLineEx((Vector2){charge->pos.x, charge->pos.y - offset}, (Vector2){charge->pos.x, charge->pos.y + offset}, thick, BLACK);
}
Vector2 rk4_step(Vector2 p, float h) {
    Vector2 k1 = norm(E_at(p));
    Vector2 k2 = norm(E_at((Vector2){p.x + h*0.5f*k1.x, p.y + h*0.5f*k1.y}));
    Vector2 k3 = norm(E_at((Vector2){p.x + h*0.5f*k2.x, p.y + h*0.5f*k2.y}));
    Vector2 k4 = norm(E_at((Vector2){p.x + h*k3.x, p.y + h*k3.y}));
    return (Vector2){
        p.x + (h/6.0f) * (k1.x + 2*k2.x + 2*k3.x + k4.x),
        p.y + (h/6.0f) * (k1.y + 2*k2.y + 2*k3.y + k4.y)
    };
}
static bool near_any_charge(Vector2 p) {
    for (int i = 0; i < chargeCount; ++i) {
        if (chargeArray[i].q == 0)
            continue;
        float r = charge_radius(&chargeArray[i]) + 2.0f;
        Vector2 d = Vector2Subtract(p, chargeArray[i].pos);
        if (d.x*d.x + d.y*d.y < r*r)
            return true;
    }
    return false;
}
void trace_line(Vector2 start, float h, int max_steps) {
    Vector2 p = start;
    for (int step = 0; step < max_steps; ++step) {
        Vector2 next = rk4_step(p, h);
        if (near_any_charge(next) || out_of_bounds(next))
            break;
        DrawLineV(p, next, LIGHTGRAY);
        p = next;
    }
}
void draw_field(void) {
    const int   seeds_per_charge = 20;
    const float seed_radius_pad  = 4.0f;
    const float step             = 3.0f;
    const int   max_steps        = 700;
    
    for (int i = 0; i < chargeCount; ++i) {
        if (chargeArray[i].q == 0) continue;

        float r = charge_radius(&chargeArray[i]) + seed_radius_pad;

        for (int s = 0; s < seeds_per_charge; ++s) {
            float a = (2.0f * PI * s) / seeds_per_charge;
            Vector2 seed = {
                chargeArray[i].pos.x + r * cosf(a),
                chargeArray[i].pos.y + r * sinf(a)
            };

            float dir = (chargeArray[i].q > 0) ? 1.0f : -1.0f;
            trace_line(seed, step * dir, max_steps);
        }
    }
}

void input() {
    float wheel = GetMouseWheelMoveV().y;
    Vector2 m_world = GetScreenToWorld2D(GetMousePosition(), camera);

    if (IsKeyPressed(KEY_SPACE)) doAnimate = !doAnimate;
    if (IsKeyPressed(KEY_ONE))   particle_add(m_world, 1.0f);
    if (IsKeyPressed(KEY_TWO))   particle_add(m_world, -1.0f);
    if (IsKeyPressed(KEY_THREE)) charge_add(m_world, 1);
    if (IsKeyPressed(KEY_FOUR))  charge_add(m_world, -1);

    if (IsKeyPressed(KEY_R) && chargeSelectedIndex >= 0) charge_remove(chargeSelectedIndex);

    int active = (chargeSelectedIndex >= 0) ? chargeSelectedIndex : chargeCount -1;
    if (active >= 0 && active < chargeCount) {
        if (IsKeyPressed(KEY_W)) chargeArray[active].q += 1;
        if (IsKeyPressed(KEY_S)) chargeArray[active].q -= 1;
    }

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        for (int i = chargeCount - 1; i >= 0; --i) {
            float r = charge_radius(&chargeArray[i]);
            if (CheckCollisionPointCircle(m_world, chargeArray[i].pos, r)) {
                chargeDragIndex = i;
                chargeSelectedIndex = i;
                dragOffset = (Vector2){
                    m_world.x - chargeArray[i].pos.x,
                    m_world.y - chargeArray[i].pos.y
                };
                break;
            }
        }
    }
    if (IsMouseButtonDown(MOUSE_LEFT_BUTTON) && chargeDragIndex >= 0)
        chargeArray[chargeDragIndex].pos = (Vector2){
                m_world.x - dragOffset.x,
                m_world.y - dragOffset.y
            };
    if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON))
        chargeDragIndex = -1;
    if (wheel < 0 && camera.zoom > cameraZoomMin)
        camera.zoom -= cameraZoomStep;
    else if (wheel > 0 && camera.zoom < cameraZoomMax)
        camera.zoom += cameraZoomStep;
}

int main(void) {
    InitWindow(screenSize.x, screenSize.y, "Electric Fields Demo");
    SetTraceLogLevel(LOG_NONE);
    SetWindowState(FLAG_WINDOW_RESIZABLE);
    SetTargetFPS(90);

    screenSize = (Vector2){GetScreenWidth(), GetScreenHeight()};
    camera.offset = (Vector2){screenSize.x/2.0f, screenSize.y/2.0f};

    charge_add((Vector2){-150, 0}, 1.0f);
    charge_add((Vector2){150, 0}, -1.0f);

    while(!WindowShouldClose()) {
        float dt = GetFrameTime();
        screenSize = (Vector2){GetScreenWidth(), GetScreenHeight()};
        input();
        for (int i = 0; i < chargeCount; ++i)
            chargeArray[i].selected = (i == chargeSelectedIndex);
        if (doAnimate) {
            for (int i = 0; i < particleCount; ++i)
                particle_update(&particleArray[i], dt);
        }
        BeginDrawing();
        ClearBackground(C_BG);

        BeginMode2D(camera);
        draw_field();
        for (int i = 0; i < chargeCount; ++i)
            charge_draw(&chargeArray[i]);
        for (int i = 0; i < particleCount; ++i)
            particle_draw(&particleArray[i]);
        EndMode2D();

        EndDrawing();
    }

    return 0;
}
