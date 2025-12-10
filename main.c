/*
 * CHICKEN LAUNCHER - Un mini-jeu style "Yeti Sports"
 * Compilé avec Raylib pour portabilité maximale
 * 
 * Contrôles:
 *   ESPACE - Valider la puissance / Utiliser le "flap" de poule
 *   R      - Recommencer
 *   ESC    - Quitter
 */

#include "raylib.h"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>

// ============================================================================
// CONSTANTES
// ============================================================================

#define SCREEN_WIDTH 1280
#define SCREEN_HEIGHT 720
#define GROUND_Y 620
#define GRAVITY 980.0f
#define AIR_FRICTION 0.998f
#define GROUND_FRICTION 0.92f
#define BOUNCE_FACTOR 0.4f
#define MIN_VELOCITY 30.0f
#define WORLD_SCROLL_THRESHOLD 400

#define MAX_OBSTACLES 50
#define MAX_BONUSES 30
#define MAX_CLOUDS 15
#define MAX_PARTICLES 100

// ============================================================================
// TYPES
// ============================================================================

typedef enum {
    GAME_TITLE,
    GAME_AIM,
    GAME_POWER,
    GAME_FLYING,
    GAME_ROLLING,
    GAME_STOPPED,
    GAME_SCORE
} GameState;

typedef enum {
    OBS_ROCK,
    OBS_TREE,
    OBS_HAY
} ObstacleType;

typedef enum {
    BONUS_TRAMPOLINE,
    BONUS_WIND,
    BONUS_RAMP
} BonusType;

typedef struct {
    Vector2 pos;
    Vector2 vel;
    float rotation;
    float angularVel;
    bool flapping;
    int flapFrame;
    bool hasFlap;      // A encore son "vol de poule"
    bool onGround;
} Chicken;

typedef struct {
    Vector2 pos;
    ObstacleType type;
    Rectangle hitbox;
    bool active;
} Obstacle;

typedef struct {
    Vector2 pos;
    BonusType type;
    Rectangle hitbox;
    bool active;
    bool used;
    float animTimer;
} Bonus;

typedef struct {
    Vector2 pos;
    float speed;
    float scale;
} Cloud;

typedef struct {
    Vector2 pos;
    Vector2 vel;
    Color color;
    float life;
    float maxLife;
    bool active;
} Particle;

// ============================================================================
// VARIABLES GLOBALES
// ============================================================================

static GameState gameState = GAME_TITLE;
static Chicken chicken = {0};
static float cameraX = 0;
static float power = 0;
static float powerDir = 1;
static float angle = 45;
static float angleDir = 1;
static float distance = 0;
static float maxDistance = 0;
static int score = 0;
static int highScore = 0;

static Obstacle obstacles[MAX_OBSTACLES];
static Bonus bonuses[MAX_BONUSES];
static Cloud clouds[MAX_CLOUDS];
static Particle particles[MAX_PARTICLES];

static float launchRandomness = 0;
static float titleTimer = 0;

// ============================================================================
// FONCTIONS UTILITAIRES
// ============================================================================

float Lerp(float a, float b, float t) {
    return a + (b - a) * t;
}

float RandomFloat(float min, float max) {
    return min + (float)rand() / RAND_MAX * (max - min);
}

void SpawnParticle(Vector2 pos, Vector2 vel, Color color, float life) {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (!particles[i].active) {
            particles[i].pos = pos;
            particles[i].vel = vel;
            particles[i].color = color;
            particles[i].life = life;
            particles[i].maxLife = life;
            particles[i].active = true;
            break;
        }
    }
}

void SpawnFeathers(Vector2 pos, int count) {
    for (int i = 0; i < count; i++) {
        Vector2 vel = {
            RandomFloat(-100, 100),
            RandomFloat(-200, -50)
        };
        Color featherColor = (rand() % 2) ? WHITE : ORANGE;
        SpawnParticle(pos, vel, featherColor, RandomFloat(0.5f, 1.5f));
    }
}

// ============================================================================
// INITIALISATION
// ============================================================================

void InitClouds(void) {
    for (int i = 0; i < MAX_CLOUDS; i++) {
        clouds[i].pos.x = RandomFloat(-200, SCREEN_WIDTH + 5000);
        clouds[i].pos.y = RandomFloat(30, 250);
        clouds[i].speed = RandomFloat(10, 40);
        clouds[i].scale = RandomFloat(0.5f, 1.5f);
    }
}

void GenerateWorld(void) {
    // Génération procédurale des obstacles
    for (int i = 0; i < MAX_OBSTACLES; i++) {
        obstacles[i].active = false;
    }
    
    float x = 800; // Commence après la zone de lancement
    int obsIndex = 0;
    
    while (x < 20000 && obsIndex < MAX_OBSTACLES) {
        if (rand() % 100 < 40) { // 40% chance d'obstacle
            obstacles[obsIndex].active = true;
            obstacles[obsIndex].type = rand() % 3;
            obstacles[obsIndex].pos.x = x;
            
            switch (obstacles[obsIndex].type) {
                case OBS_ROCK:
                    obstacles[obsIndex].pos.y = GROUND_Y - 30;
                    obstacles[obsIndex].hitbox = (Rectangle){x - 25, GROUND_Y - 50, 50, 50};
                    break;
                case OBS_TREE:
                    obstacles[obsIndex].pos.y = GROUND_Y - 100;
                    obstacles[obsIndex].hitbox = (Rectangle){x - 15, GROUND_Y - 180, 30, 180};
                    break;
                case OBS_HAY:
                    obstacles[obsIndex].pos.y = GROUND_Y - 40;
                    obstacles[obsIndex].hitbox = (Rectangle){x - 35, GROUND_Y - 60, 70, 60};
                    break;
            }
            obsIndex++;
        }
        x += RandomFloat(150, 400);
    }
    
    // Génération des bonus
    for (int i = 0; i < MAX_BONUSES; i++) {
        bonuses[i].active = false;
    }
    
    x = 600;
    int bonusIndex = 0;
    
    while (x < 18000 && bonusIndex < MAX_BONUSES) {
        if (rand() % 100 < 25) { // 25% chance de bonus
            bonuses[bonusIndex].active = true;
            bonuses[bonusIndex].used = false;
            bonuses[bonusIndex].type = rand() % 3;
            bonuses[bonusIndex].pos.x = x;
            bonuses[bonusIndex].animTimer = RandomFloat(0, 6.28f);
            
            switch (bonuses[bonusIndex].type) {
                case BONUS_TRAMPOLINE:
                    bonuses[bonusIndex].pos.y = GROUND_Y - 20;
                    bonuses[bonusIndex].hitbox = (Rectangle){x - 40, GROUND_Y - 40, 80, 40};
                    break;
                case BONUS_WIND:
                    bonuses[bonusIndex].pos.y = RandomFloat(200, 450);
                    bonuses[bonusIndex].hitbox = (Rectangle){x - 60, bonuses[bonusIndex].pos.y - 40, 120, 80};
                    break;
                case BONUS_RAMP:
                    bonuses[bonusIndex].pos.y = GROUND_Y - 10;
                    bonuses[bonusIndex].hitbox = (Rectangle){x - 50, GROUND_Y - 30, 100, 30};
                    break;
            }
            bonusIndex++;
        }
        x += RandomFloat(300, 600);
    }
}

void ResetGame(void) {
    chicken.pos = (Vector2){150, GROUND_Y - 40};
    chicken.vel = (Vector2){0, 0};
    chicken.rotation = 0;
    chicken.angularVel = 0;
    chicken.flapping = false;
    chicken.flapFrame = 0;
    chicken.hasFlap = true;
    chicken.onGround = true;
    
    cameraX = 0;
    power = 0;
    powerDir = 1;
    angle = 45;
    angleDir = 1;
    distance = 0;
    score = 0;
    
    // Nouvelle randomisation basée sur le temps système
    launchRandomness = (float)(clock() % 1000) / 1000.0f * 0.2f - 0.1f; // -10% à +10%
    
    for (int i = 0; i < MAX_PARTICLES; i++) {
        particles[i].active = false;
    }
    
    GenerateWorld();
    gameState = GAME_AIM;
}

void InitGame(void) {
    srand((unsigned int)time(NULL));
    InitClouds();
    ResetGame();
    gameState = GAME_TITLE;
}

// ============================================================================
// MISE À JOUR
// ============================================================================

void UpdateParticles(float dt) {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (particles[i].active) {
            particles[i].vel.y += GRAVITY * 0.5f * dt;
            particles[i].pos.x += particles[i].vel.x * dt;
            particles[i].pos.y += particles[i].vel.y * dt;
            particles[i].life -= dt;
            
            if (particles[i].life <= 0) {
                particles[i].active = false;
            }
        }
    }
}

void UpdateClouds(float dt) {
    for (int i = 0; i < MAX_CLOUDS; i++) {
        clouds[i].pos.x -= clouds[i].speed * dt;
        if (clouds[i].pos.x < cameraX - 300) {
            clouds[i].pos.x = cameraX + SCREEN_WIDTH + RandomFloat(100, 500);
            clouds[i].pos.y = RandomFloat(30, 250);
        }
    }
}

void UpdateChicken(float dt) {
    if (gameState == GAME_FLYING || gameState == GAME_ROLLING) {
        // Gravité
        chicken.vel.y += GRAVITY * dt;
        
        // Friction air
        chicken.vel.x *= AIR_FRICTION;
        chicken.vel.y *= AIR_FRICTION;
        
        // Position
        chicken.pos.x += chicken.vel.x * dt;
        chicken.pos.y += chicken.vel.y * dt;
        
        // Rotation
        chicken.rotation += chicken.angularVel * dt;
        chicken.angularVel *= 0.99f;
        
        // Animation flap
        if (chicken.flapping) {
            chicken.flapFrame++;
            if (chicken.flapFrame > 20) {
                chicken.flapping = false;
                chicken.flapFrame = 0;
            }
        }
        
        // Collision sol
        if (chicken.pos.y >= GROUND_Y - 20) {
            chicken.pos.y = GROUND_Y - 20;
            
            if (chicken.vel.y > 100) {
                // Rebond
                chicken.vel.y = -chicken.vel.y * BOUNCE_FACTOR;
                chicken.vel.x *= 0.8f;
                SpawnFeathers(chicken.pos, 3);
                
                if (fabs(chicken.vel.y) < 50) {
                    gameState = GAME_ROLLING;
                    chicken.onGround = true;
                }
            } else {
                chicken.vel.y = 0;
                gameState = GAME_ROLLING;
                chicken.onGround = true;
            }
        }
        
        // Rolling sur le sol
        if (gameState == GAME_ROLLING) {
            chicken.vel.x *= GROUND_FRICTION;
            chicken.angularVel = chicken.vel.x * 2;
            
            if (fabs(chicken.vel.x) < MIN_VELOCITY) {
                gameState = GAME_STOPPED;
            }
        }
        
        // Collisions obstacles
        Rectangle chickenRect = {chicken.pos.x - 20, chicken.pos.y - 20, 40, 40};
        
        for (int i = 0; i < MAX_OBSTACLES; i++) {
            if (obstacles[i].active) {
                Rectangle obsRect = obstacles[i].hitbox;
                obsRect.x -= cameraX;
                
                if (CheckCollisionRecs(chickenRect, (Rectangle){
                    obstacles[i].hitbox.x, obstacles[i].hitbox.y,
                    obstacles[i].hitbox.width, obstacles[i].hitbox.height
                })) {
                    // Collision avec obstacle - ralentissement
                    chicken.vel.x *= 0.5f;
                    chicken.vel.y = -fabs(chicken.vel.y) * 0.3f;
                    SpawnFeathers(chicken.pos, 5);
                }
            }
        }
        
        // Collisions bonus
        for (int i = 0; i < MAX_BONUSES; i++) {
            if (bonuses[i].active && !bonuses[i].used) {
                if (CheckCollisionRecs(chickenRect, (Rectangle){
                    bonuses[i].hitbox.x, bonuses[i].hitbox.y,
                    bonuses[i].hitbox.width, bonuses[i].hitbox.height
                })) {
                    bonuses[i].used = true;
                    
                    switch (bonuses[i].type) {
                        case BONUS_TRAMPOLINE:
                            chicken.vel.y = -600;
                            chicken.vel.x *= 1.2f;
                            gameState = GAME_FLYING;
                            SpawnFeathers(chicken.pos, 3);
                            break;
                        case BONUS_WIND:
                            chicken.vel.x += 300;
                            chicken.vel.y -= 100;
                            break;
                        case BONUS_RAMP:
                            chicken.vel.y = -300;
                            chicken.vel.x += 150;
                            gameState = GAME_FLYING;
                            break;
                    }
                }
            }
        }
        
        // Distance
        distance = chicken.pos.x - 150;
        if (distance > maxDistance) maxDistance = distance;
    }
    
    // Caméra suit la poule
    float targetCameraX = chicken.pos.x - WORLD_SCROLL_THRESHOLD;
    if (targetCameraX > cameraX) {
        cameraX = Lerp(cameraX, targetCameraX, 5.0f * dt);
    }
    if (cameraX < 0) cameraX = 0;
}

void UpdateTitle(float dt) {
    titleTimer += dt;
    
    if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER)) {
        ResetGame();
    }
}

void UpdateAiming(float dt) {
    // L'angle oscille automatiquement
    angle += angleDir * 60 * dt;
    if (angle > 75) { angle = 75; angleDir = -1; }
    if (angle < 15) { angle = 15; angleDir = 1; }
    
    if (IsKeyPressed(KEY_SPACE)) {
        gameState = GAME_POWER;
    }
}

void UpdatePower(float dt) {
    // La puissance oscille
    power += powerDir * 120 * dt;
    if (power > 100) { power = 100; powerDir = -1; }
    if (power < 0) { power = 0; powerDir = 1; }
    
    if (IsKeyPressed(KEY_SPACE)) {
        // Lancement !
        float finalPower = power * (1.0f + launchRandomness);
        float rad = angle * DEG2RAD;
        float speed = 500 + finalPower * 10; // 500-1500 vitesse
        
        chicken.vel.x = cosf(rad) * speed;
        chicken.vel.y = -sinf(rad) * speed;
        chicken.angularVel = RandomFloat(-200, 200);
        chicken.onGround = false;
        
        SpawnFeathers(chicken.pos, 8);
        
        gameState = GAME_FLYING;
    }
}

void UpdateFlying(float dt) {
    // Utilisation du flap
    if (IsKeyPressed(KEY_SPACE) && chicken.hasFlap && !chicken.onGround) {
        chicken.hasFlap = false;
        chicken.flapping = true;
        chicken.flapFrame = 0;
        
        // Boost de vol
        chicken.vel.y = -350;
        chicken.vel.x += 200;
        
        SpawnFeathers(chicken.pos, 6);
    }
}

void UpdateStopped(float dt) {
    score = (int)(distance / 10);
    if (score > highScore) highScore = score;
    
    static float stopTimer = 0;
    stopTimer += dt;
    
    if (stopTimer > 1.5f) {
        stopTimer = 0;
        gameState = GAME_SCORE;
    }
}

void UpdateScore(float dt) {
    if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER)) {
        ResetGame();
    }
}

void Update(void) {
    float dt = GetFrameTime();
    
    UpdateParticles(dt);
    UpdateClouds(dt);
    
    switch (gameState) {
        case GAME_TITLE:
            UpdateTitle(dt);
            break;
        case GAME_AIM:
            UpdateAiming(dt);
            break;
        case GAME_POWER:
            UpdatePower(dt);
            break;
        case GAME_FLYING:
            UpdateChicken(dt);
            UpdateFlying(dt);
            break;
        case GAME_ROLLING:
            UpdateChicken(dt);
            break;
        case GAME_STOPPED:
            UpdateStopped(dt);
            break;
        case GAME_SCORE:
            UpdateScore(dt);
            break;
    }
    
    if (IsKeyPressed(KEY_R)) {
        ResetGame();
    }
}

// ============================================================================
// RENDU
// ============================================================================

void DrawCloud(Cloud cloud) {
    float x = cloud.pos.x - cameraX;
    float y = cloud.pos.y;
    float s = cloud.scale;
    
    DrawCircle((int)x, (int)y, 30 * s, (Color){255, 255, 255, 200});
    DrawCircle((int)(x - 25 * s), (int)(y + 10), 25 * s, (Color){255, 255, 255, 200});
    DrawCircle((int)(x + 25 * s), (int)(y + 10), 25 * s, (Color){255, 255, 255, 200});
    DrawCircle((int)(x), (int)(y + 15), 28 * s, (Color){255, 255, 255, 200});
}

void DrawBackground(void) {
    // Ciel dégradé
    DrawRectangleGradientV(0, 0, SCREEN_WIDTH, GROUND_Y, 
        (Color){135, 206, 235, 255}, (Color){200, 230, 255, 255});
    
    // Nuages
    for (int i = 0; i < MAX_CLOUDS; i++) {
        DrawCloud(clouds[i]);
    }
    
    // Montagnes en arrière-plan
    for (int i = 0; i < 10; i++) {
        float x = i * 400 - fmodf(cameraX * 0.1f, 400);
        DrawTriangle(
            (Vector2){x, GROUND_Y},
            (Vector2){x + 200, GROUND_Y - 200},
            (Vector2){x + 400, GROUND_Y},
            (Color){100, 150, 100, 150}
        );
    }
    
    // Sol
    DrawRectangle(0, GROUND_Y, SCREEN_WIDTH, SCREEN_HEIGHT - GROUND_Y, 
        (Color){34, 139, 34, 255});
    
    // Herbe
    DrawRectangle(0, GROUND_Y, SCREEN_WIDTH, 5, (Color){0, 100, 0, 255});
}

void DrawSlingshot(void) {
    if (gameState == GAME_AIM || gameState == GAME_POWER) {
        Vector2 base = {100 - cameraX, GROUND_Y};
        
        // Poteaux du lance-pierre
        DrawLineEx((Vector2){base.x - 20, base.y}, 
                   (Vector2){base.x - 15, base.y - 80}, 8, BROWN);
        DrawLineEx((Vector2){base.x + 20, base.y}, 
                   (Vector2){base.x + 15, base.y - 80}, 8, BROWN);
        
        // Élastique
        Vector2 pullPoint = chicken.pos;
        DrawLineEx((Vector2){base.x - 15, base.y - 75}, pullPoint, 4, (Color){139, 69, 19, 255});
        DrawLineEx((Vector2){base.x + 15, base.y - 75}, pullPoint, 4, (Color){139, 69, 19, 255});
        
        // Ligne de visée
        if (gameState == GAME_AIM || gameState == GAME_POWER) {
            float rad = angle * DEG2RAD;
            Vector2 aimEnd = {
                chicken.pos.x + cosf(rad) * 150,
                chicken.pos.y - sinf(rad) * 150
            };
            DrawLineEx(chicken.pos, aimEnd, 2, (Color){255, 0, 0, 100});
        }
    }
}

void DrawChicken(void) {
    float x = chicken.pos.x - cameraX;
    float y = chicken.pos.y;
    
    // Corps (ellipse approximée)
    DrawCircle((int)x, (int)y, 25, WHITE);
    DrawCircle((int)x, (int)y, 23, (Color){255, 230, 200, 255});
    
    // Ailes
    if (chicken.flapping && chicken.flapFrame % 4 < 2) {
        // Ailes levées
        DrawCircle((int)(x - 20), (int)(y - 15), 12, WHITE);
        DrawCircle((int)(x + 20), (int)(y - 15), 12, WHITE);
    } else {
        // Ailes baissées
        DrawCircle((int)(x - 18), (int)(y + 5), 10, WHITE);
        DrawCircle((int)(x + 18), (int)(y + 5), 10, WHITE);
    }
    
    // Tête
    DrawCircle((int)(x + 15), (int)(y - 15), 15, WHITE);
    DrawCircle((int)(x + 15), (int)(y - 15), 13, (Color){255, 230, 200, 255});
    
    // Crête
    DrawCircle((int)(x + 15), (int)(y - 28), 6, RED);
    DrawCircle((int)(x + 20), (int)(y - 26), 5, RED);
    
    // Bec
    DrawTriangle(
        (Vector2){x + 25, y - 15},
        (Vector2){x + 35, y - 12},
        (Vector2){x + 25, y - 10},
        ORANGE
    );
    
    // Œil
    DrawCircle((int)(x + 20), (int)(y - 18), 4, WHITE);
    DrawCircle((int)(x + 21), (int)(y - 18), 2, BLACK);
    
    // Pattes
    DrawLineEx((Vector2){x - 5, y + 20}, (Vector2){x - 10, y + 35}, 3, ORANGE);
    DrawLineEx((Vector2){x + 5, y + 20}, (Vector2){x + 10, y + 35}, 3, ORANGE);
    
    // Indicateur de flap disponible
    if (chicken.hasFlap && (gameState == GAME_FLYING || gameState == GAME_ROLLING) && !chicken.onGround) {
        DrawText("FLAP!", (int)(x - 20), (int)(y - 55), 16, YELLOW);
    }
}

void DrawObstacle(Obstacle obs) {
    float x = obs.pos.x - cameraX;
    float y = obs.pos.y;
    
    switch (obs.type) {
        case OBS_ROCK:
            DrawCircle((int)x, (int)y, 30, GRAY);
            DrawCircle((int)(x - 5), (int)(y - 5), 28, DARKGRAY);
            break;
            
        case OBS_TREE:
            // Tronc
            DrawRectangle((int)(x - 10), (int)(y + 20), 20, 80, BROWN);
            // Feuillage
            DrawCircle((int)x, (int)y, 50, DARKGREEN);
            DrawCircle((int)(x - 25), (int)(y + 20), 35, DARKGREEN);
            DrawCircle((int)(x + 25), (int)(y + 20), 35, DARKGREEN);
            break;
            
        case OBS_HAY:
            DrawRectangle((int)(x - 35), (int)(y - 20), 70, 60, GOLD);
            DrawRectangle((int)(x - 30), (int)(y - 15), 60, 50, YELLOW);
            break;
    }
}

void DrawBonus(Bonus bonus) {
    float x = bonus.pos.x - cameraX;
    float y = bonus.pos.y;
    float anim = sinf(bonus.animTimer + GetTime() * 3) * 5;
    
    if (bonus.used) return;
    
    switch (bonus.type) {
        case BONUS_TRAMPOLINE:
            DrawRectangle((int)(x - 40), (int)(y + anim), 80, 15, RED);
            DrawRectangle((int)(x - 35), (int)(y + 15), 10, 20, DARKGRAY);
            DrawRectangle((int)(x + 25), (int)(y + 15), 10, 20, DARKGRAY);
            DrawText("BOING", (int)(x - 25), (int)(y - 20 + anim), 14, RED);
            break;
            
        case BONUS_WIND:
            for (int i = 0; i < 5; i++) {
                float wx = x - 40 + i * 20 + fmodf(GetTime() * 100, 30);
                DrawLineEx((Vector2){wx, y - 10}, (Vector2){wx + 25, y}, 3, (Color){200, 200, 255, 150});
                DrawLineEx((Vector2){wx, y + 10}, (Vector2){wx + 25, y}, 3, (Color){200, 200, 255, 150});
            }
            break;
            
        case BONUS_RAMP:
            DrawTriangle(
                (Vector2){x - 50, GROUND_Y},
                (Vector2){x + 50, GROUND_Y},
                (Vector2){x + 50, GROUND_Y - 40},
                (Color){139, 90, 43, 255}
            );
            break;
    }
}

void DrawParticles(void) {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (particles[i].active) {
            float alpha = particles[i].life / particles[i].maxLife;
            Color c = particles[i].color;
            c.a = (unsigned char)(alpha * 255);
            DrawCircle(
                (int)(particles[i].pos.x - cameraX), 
                (int)particles[i].pos.y, 
                4, c
            );
        }
    }
}

void DrawUI(void) {
    // Distance
    char distText[64];
    snprintf(distText, sizeof(distText), "Distance: %.1f m", distance / 10);
    DrawText(distText, 20, 20, 24, DARKBLUE);
    
    // High score
    char highText[64];
    snprintf(highText, sizeof(highText), "Record: %d m", highScore);
    DrawText(highText, 20, 50, 18, DARKGRAY);
    
    // Indicateur de flap
    if (chicken.hasFlap) {
        DrawText("[ESPACE] Vol de poule disponible!", SCREEN_WIDTH - 300, 20, 18, GREEN);
    } else {
        DrawText("Vol de poule utilisé", SCREEN_WIDTH - 250, 20, 18, GRAY);
    }
    
    // Barres de visée et puissance
    if (gameState == GAME_AIM) {
        DrawText("VISÉE - Appuyez sur ESPACE", SCREEN_WIDTH/2 - 150, 100, 24, DARKBLUE);
        
        // Barre d'angle
        DrawRectangle(SCREEN_WIDTH/2 - 100, 150, 200, 30, LIGHTGRAY);
        float anglePercent = (angle - 15) / 60;
        DrawRectangle(SCREEN_WIDTH/2 - 100 + (int)(anglePercent * 190), 150, 10, 30, RED);
        
        char angleText[32];
        snprintf(angleText, sizeof(angleText), "Angle: %.0f°", angle);
        DrawText(angleText, SCREEN_WIDTH/2 - 40, 185, 18, BLACK);
    }
    
    if (gameState == GAME_POWER) {
        DrawText("PUISSANCE - Appuyez sur ESPACE", SCREEN_WIDTH/2 - 170, 100, 24, DARKBLUE);
        
        // Barre de puissance
        DrawRectangle(SCREEN_WIDTH/2 - 100, 150, 200, 30, LIGHTGRAY);
        DrawRectangle(SCREEN_WIDTH/2 - 100, 150, (int)(power * 2), 30, 
            ColorFromHSV(120 - power * 1.2f, 0.8f, 0.8f));
        
        char powerText[32];
        snprintf(powerText, sizeof(powerText), "Puissance: %.0f%%", power);
        DrawText(powerText, SCREEN_WIDTH/2 - 50, 185, 18, BLACK);
    }
}

void DrawTitle(void) {
    DrawBackground();
    
    // Titre avec effet
    float bounce = sinf(titleTimer * 3) * 10;
    DrawText("CHICKEN", SCREEN_WIDTH/2 - 180, 150 + (int)bounce, 72, ORANGE);
    DrawText("LAUNCHER", SCREEN_WIDTH/2 - 200, 230 + (int)bounce, 72, RED);
    
    // Poule animée
    float chickenX = SCREEN_WIDTH/2 + sinf(titleTimer * 2) * 50;
    float chickenY = 400 + sinf(titleTimer * 4) * 20;
    
    // Corps simple pour le titre
    DrawCircle((int)chickenX, (int)chickenY, 40, WHITE);
    DrawCircle((int)chickenX, (int)chickenY, 38, (Color){255, 230, 200, 255});
    DrawCircle((int)(chickenX + 25), (int)(chickenY - 20), 20, WHITE);
    DrawCircle((int)(chickenX + 25), (int)(chickenY - 40), 8, RED);
    DrawTriangle(
        (Vector2){chickenX + 40, chickenY - 20},
        (Vector2){chickenX + 55, chickenY - 15},
        (Vector2){chickenX + 40, chickenY - 12},
        ORANGE
    );
    DrawCircle((int)(chickenX + 32), (int)(chickenY - 25), 5, BLACK);
    
    // Instructions
    DrawText("Appuyez sur ESPACE pour jouer", SCREEN_WIDTH/2 - 180, 550, 24, DARKBLUE);
    DrawText("R - Recommencer   ESC - Quitter", SCREEN_WIDTH/2 - 160, 600, 18, GRAY);
    
    // Crédits
    DrawText("Style Yeti Sports - Mini-jeu de lancer", SCREEN_WIDTH/2 - 170, 680, 16, DARKGRAY);
}

void DrawScoreScreen(void) {
    // Fond semi-transparent
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, (Color){0, 0, 0, 150});
    
    // Panneau central
    DrawRectangle(SCREEN_WIDTH/2 - 250, SCREEN_HEIGHT/2 - 150, 500, 300, WHITE);
    DrawRectangleLines(SCREEN_WIDTH/2 - 250, SCREEN_HEIGHT/2 - 150, 500, 300, DARKGRAY);
    
    DrawText("RÉSULTAT", SCREEN_WIDTH/2 - 80, SCREEN_HEIGHT/2 - 120, 36, DARKBLUE);
    
    char scoreText[64];
    snprintf(scoreText, sizeof(scoreText), "Distance: %d m", score);
    DrawText(scoreText, SCREEN_WIDTH/2 - 80, SCREEN_HEIGHT/2 - 40, 28, BLACK);
    
    char highText[64];
    snprintf(highText, sizeof(highText), "Record: %d m", highScore);
    DrawText(highText, SCREEN_WIDTH/2 - 70, SCREEN_HEIGHT/2 + 10, 24, 
        (score >= highScore) ? GOLD : GRAY);
    
    if (score >= highScore && score > 0) {
        DrawText("NOUVEAU RECORD!", SCREEN_WIDTH/2 - 100, SCREEN_HEIGHT/2 + 50, 24, RED);
    }
    
    DrawText("ESPACE - Rejouer", SCREEN_WIDTH/2 - 85, SCREEN_HEIGHT/2 + 100, 20, DARKBLUE);
}

void Draw(void) {
    BeginDrawing();
    ClearBackground(SKYBLUE);
    
    if (gameState == GAME_TITLE) {
        DrawTitle();
    } else {
        DrawBackground();
        
        // Obstacles
        for (int i = 0; i < MAX_OBSTACLES; i++) {
            if (obstacles[i].active) {
                DrawObstacle(obstacles[i]);
            }
        }
        
        // Bonus
        for (int i = 0; i < MAX_BONUSES; i++) {
            if (bonuses[i].active) {
                DrawBonus(bonuses[i]);
            }
        }
        
        DrawSlingshot();
        DrawChicken();
        DrawParticles();
        DrawUI();
        
        if (gameState == GAME_SCORE) {
            DrawScoreScreen();
        }
    }
    
    EndDrawing();
}

// ============================================================================
// MAIN
// ============================================================================

int main(void) {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Chicken Launcher - Style Yeti Sports");
    SetTargetFPS(60);
    
    InitGame();
    
    while (!WindowShouldClose()) {
        Update();
        Draw();
    }
    
    CloseWindow();
    return 0;
}
