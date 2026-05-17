#include <iostream>
#include <windows.h>
#include <GL/glut.h>
#include <cmath>
#include <vector>
#include <cstdlib>
#include <mmsystem.h>
#include <string>
#pragma comment(lib, "winmm.lib")

using namespace std;

#define PI 3.14159265
#define SCREEN_WIDTH_SCALED 700
#define SCREEN_HEIGHT_SCALED 800

// TRANSITION & GLOBAL VARIABLES
int activeScene = 1;
bool isTransitioning = false;
float transitionOffset = 0.0f;
bool animPaused = false;
bool isMuted = false;

// CAMPING SCENE VARIABLES 
#define CAMP_NUM_DROPS 400
float animTime = 0.0f;

// User controlled bounded speed overrides
float userWaterfallSpeed = 1.0f;
float currentWaterfallSpeed = 1.0f;
float waterfallAnimTime = 0.0f;

float userWindmillSpeed = 1.0f;
float currentWindmillSpeed = 1.0f;
float windmillAngle = 0.0f;
float windPhase = 0.0f;

float rippleAnimTime = 0.0f;
float birdWingPhase = 0.0f;

float camp_shipX = -200.0f;
float shipSpeedBase = 1.5f; 
float shipSpeedMultiplier = 1.0f;
float bird_position = -200.0f;
float bird_wings_position = 0.0f;

enum CampState { DAY, TO_SUNSET, SUNSET, TO_NIGHT, NIGHT, TO_DAY };
CampState currentState = DAY;

float sunsetFactor = 0.0f;
float nightFactor = 0.0f;
float sun1_X = 1600.0f, sun1_Y = 900.0f;
float sun2_X = 2000.0f, sun2_Y = 500.0f;
float moon_X = 1400.0f, moon_Y = 1200.0f;

bool camp_isRaining = false;
bool wasRaining = false;
float rainTransition = 0.0f;
float rainIntensity = 1.2f;
float lightningTimer = 5.0f;
float flashAlpha = 0.0f;
int lightningX = 250;
float camp_rainX[CAMP_NUM_DROPS];
float camp_rainY[CAMP_NUM_DROPS];
float camp_rainSpeed[CAMP_NUM_DROPS];
float rainbowTimer = 0.0f;

// CITY SCENE VARIABLES 
#define CITY_MAX_RAIN 1000
bool city_isNight = false;
bool city_isRaining = false;
float city_vehicleMove = 0.0f;
float city_vehicleSpeed = 0.0f;
int city_vehicleMoveFlag = 0;
float city_metroX = -300.0f;
float city_metroSpeed = 1.0f;
int city_metroMoveFlag = 0;
float city_shipX = 800.0f;
float city_shipSpeed = 1.0f;
int city_shipMoveFlag = 0;
float city_p = -300.0f;

struct CityRaindrop {
    float x, y;
    float speed;
} city_rain[CITY_MAX_RAIN];

// MUSIC LOGIC
static bool isWfOpen = false;

void playMusic() {
    if (isMuted) {
        PlaySound(NULL, NULL, 0);
        if (isWfOpen) {
            mciSendStringA("stop wf", NULL, 0, 0);
            mciSendStringA("close wf", NULL, 0, 0);
            isWfOpen = false;
        }
        return;
    }
    if (activeScene == 1) {
        if (!isWfOpen) {
            mciSendStringA("open \"waterfall_campsite.wav\" type waveaudio alias wf", NULL, 0, 0);
            mciSendStringA("play wf repeat", NULL, 0, 0);
            isWfOpen = true;
        }
        if (camp_isRaining) {
            PlaySound(TEXT("rain_thunderstrom_campsite.wav"), NULL, SND_ASYNC | SND_LOOP | SND_FILENAME);
        } else if (currentState == NIGHT || currentState == TO_NIGHT) {
            PlaySound(TEXT("night_campsite.wav"), NULL, SND_ASYNC | SND_LOOP | SND_FILENAME);
        } else if (currentState == SUNSET || currentState == TO_SUNSET) {
            PlaySound(TEXT("sunset_campsite.wav"), NULL, SND_ASYNC | SND_LOOP | SND_FILENAME);
        } else if (currentState == TO_DAY) {
            PlaySound(TEXT("birds_campsite.wav"), NULL, SND_ASYNC | SND_LOOP | SND_FILENAME);
        } else {
            PlaySound(TEXT("sunny_campsite.wav"), NULL, SND_ASYNC | SND_LOOP | SND_FILENAME);
        }
    } else {
        if (isWfOpen) {
            mciSendStringA("stop wf", NULL, 0, 0);
            mciSendStringA("close wf", NULL, 0, 0);
            isWfOpen = false;
        }
        if (city_isRaining) {
            PlaySound(TEXT("rain3.wav"), NULL, SND_ASYNC | SND_LOOP | SND_FILENAME);
        } else if (city_isNight) {
            PlaySound(TEXT("nightt.wav"), NULL, SND_ASYNC | SND_LOOP | SND_FILENAME);
        } else {
            PlaySound(TEXT("day.wav"), NULL, SND_ASYNC | SND_LOOP | SND_FILENAME);
        }
    }
}

// STATE RESET FUNCTIONS
void resetCamp() {
    camp_shipX = -200.0f;
    bird_position = -200.0f;
    windmillAngle = 0.0f;
    windPhase = 0.0f;
    rippleAnimTime = 0.0f;
    birdWingPhase = 0.0f;
    animTime = 0.0f;
    waterfallAnimTime = 0.0f;
    camp_isRaining = false;
    wasRaining = false;
    rainTransition = 0.0f;
    rainIntensity = 1.2f;
    currentState = DAY;
    sunsetFactor = 0.0f;
    nightFactor = 0.0f;
    sun1_X = 1600.0f; sun1_Y = 900.0f;
    userWindmillSpeed = 1.0f;
    currentWindmillSpeed = 1.0f;
    userWaterfallSpeed = 1.0f;
    currentWaterfallSpeed = 1.0f;
    shipSpeedMultiplier = 1.0f;
    rainbowTimer = 0.0f;
}

void resetCity() {
    city_vehicleMove = 0.0f;
    city_metroX = -300.0f;
    city_shipX = 800.0f;
    city_p = -300.0f;
    city_isNight = false;
    city_isRaining = false;
    city_vehicleMoveFlag = 0;
    city_metroMoveFlag = 0;
    city_shipMoveFlag = 0;
    city_vehicleSpeed = 0.0f;
    city_metroSpeed = 1.0f;
    city_shipSpeed = 1.0f;
}

// CAMPING DRAW UTILITIES 
void getTintedColorVal(int r, int g, int b, int &outR, int &outG, int &outB) {
    int sr = r, sg = (g * 130) / 255, sb = (b * 60) / 255;
    int nr = (r * 30) / 255, ng = (g * 80) / 255, nb = (b * 160) / 255;

    float dayFactor = max(0.0f, 1.0f - sunsetFactor - nightFactor);
    float fr = r * dayFactor + sr * sunsetFactor + nr * nightFactor;
    float fg = g * dayFactor + sg * sunsetFactor + ng * nightFactor;
    float fb = b * dayFactor + sb * sunsetFactor + nb * nightFactor;

    outR = (int)fr; 
    outG = (int)fg; 
    outB = (int)fb;
}

void setTintedColor(int r, int g, int b) {
    int fR, fG, fB;
    getTintedColorVal(r, g, b, fR, fG, fB);
    glColor3ub(fR, fG, fB);
}

void setTintedColor3f(float r, float g, float b) {
    int fR, fG, fB;
    getTintedColorVal((int)(r*255), (int)(g*255), (int)(b*255), fR, fG, fB);
    glColor3f(fR / 255.0f, fG / 255.0f, fB / 255.0f);
}

void setColorExplicit(int dr, int dg, int db, int sr, int sg, int sb, int nr, int ng, int nb) {
    float dayFactor = max(0.0f, 1.0f - sunsetFactor - nightFactor);
    float fr = dr * dayFactor + sr * sunsetFactor + nr * nightFactor;
    float fg = dg * dayFactor + sg * sunsetFactor + ng * nightFactor;
    float fb = db * dayFactor + sb * sunsetFactor + nb * nightFactor;

    glColor3ub((int)fr, (int)fg, (int)fb);
}

void drawCampCircle(float cx, float cy, float r, int segments = 30) {
    glBegin(GL_POLYGON);
    for (int i = 0; i < segments; i++) {
        float theta = 2.0f * PI * i / segments;
        glVertex2f(r * cosf(theta) + cx, r * sinf(theta) + cy);
    }
    glEnd();
}

void drawCampEllipse(float cx, float cy, float rx, float ry, int segments = 30) {
    glBegin(GL_POLYGON);
    for (int i = 0; i < segments; i++) {
        float theta = 2.0f * PI * i / segments;
        glVertex2f(rx * cosf(theta) + cx, ry * sinf(theta) + cy);
    }
    glEnd();
}

void drawFilledBezier(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4, float base_y, int r, int g, int b) {
    setTintedColor(r, g, b);
    glBegin(GL_POLYGON);
    glVertex2f(x1, base_y);
    for (float t = 0; t <= 1.0f; t += 0.005f) {
        float mt = 1.0f - t;
        float x = mt * mt * mt * x1 + 3 * mt * mt * t * x2 + 3 * mt * t * t * x3 + t * t * t * x4;
        float y = mt * mt * mt * y1 + 3 * mt * mt * t * y2 + 3 * mt * t * t * y3 + t * t * t * y4;
        glVertex2f(x, y);
    }
    glVertex2f(x4, base_y);
    glEnd();
}

void drawSmoothMountain(float cx, float baseY, float width, float height, int r, int g, int b) {
    setTintedColor(r + 20, g + 25, b + 30);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, baseY);
    glVertex2f(cx - width, baseY);
    for (float t = 0.0f; t <= 1.0f; t += 0.02f) {
        float mt = 1.0f - t;
        float px = mt * mt * (cx - width) + 2 * mt * t * (cx - width * 0.1f) + t * t * cx;
        float py = mt * mt * baseY + 2 * mt * t * (baseY + height * 0.35f) + t * t * (baseY + height);
        glVertex2f(px, py);
    }
    glEnd();

    setTintedColor(r - 15, g - 15, b - 10);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, baseY);
    for (float t = 0.0f; t <= 1.0f; t += 0.02f) {
        float mt = 1.0f - t;
        float px = mt * mt * cx + 2 * mt * t * (cx + width * 0.1f) + t * t * (cx + width);
        float py = mt * mt * (baseY + height) + 2 * mt * t * (baseY + height * 0.35f) + t * t * baseY;
        glVertex2f(px, py);
    }
    glVertex2f(cx + width, baseY);
    glEnd();

    setTintedColor(250, 255, 255);
    glBegin(GL_POLYGON);
    glVertex2f(cx, baseY + height);
    for (float t = 1.0f; t >= 0.65f; t -= 0.02f) {
        float mt = 1.0f - t;
        float px = mt * mt * (cx - width) + 2 * mt * t * (cx - width * 0.1f) + t * t * cx;
        float py = mt * mt * baseY + 2 * mt * t * (baseY + height * 0.35f) + t * t * (baseY + height);
        glVertex2f(px, py);
    }
    glVertex2f(cx - width * 0.15f, baseY + height * 0.75f);
    glVertex2f(cx - width * 0.05f, baseY + height * 0.65f);
    glVertex2f(cx, baseY + height * 0.6f);
    glEnd(); 

    setTintedColor(210, 225, 235);
    glBegin(GL_POLYGON);
    glVertex2f(cx, baseY + height);
    for (float t = 0.0f; t <= 0.35f; t += 0.02f) {
        float mt = 1.0f - t;
        float px = mt * mt * cx + 2 * mt * t * (cx + width * 0.1f) + t * t * (cx + width);
        float py = mt * mt * (baseY + height) + 2 * mt * t * (baseY + height * 0.35f) + t * t * baseY;
        glVertex2f(px, py);
    }
    glVertex2f(cx + width * 0.15f, baseY + height * 0.72f);
    glVertex2f(cx + width * 0.05f, baseY + height * 0.68f);
    glVertex2f(cx, baseY + height * 0.6f);
    glEnd(); 
}

void drawLineMountain(float cx, float baseY, float width, float height, int baseR, int baseG, int baseB, int peakR, int peakG, int peakB) {
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    for (float x = cx - width; x <= cx + width; x += 1.0f) {
        float nx = (x - cx) / width;
        float abs_nx = fabs(nx);
        float mt = 1.0f - abs_nx;
        float currentHeight = height * (mt * mt * (3.0f - 2.0f * mt));

        if (mt > 0.05f) {
            currentHeight += sin(nx * 15.0f) * (height * 0.06f) * mt;
            currentHeight += cos(nx * 25.0f) * (height * 0.04f) * mt;
        }
        if (currentHeight < 0) {
            currentHeight = 0;
        }

        float shadowFactor;
        if (nx < 0) {
            shadowFactor = 1.0f + (-nx) * 0.35f;
        } else {
            shadowFactor = 1.0f - (nx) * 0.45f;
        }

        int crBaseR = min(255, (int)(baseR * shadowFactor));
        int crBaseG = min(255, (int)(baseG * shadowFactor));
        int crBaseB = min(255, (int)(baseB * shadowFactor));

        int crPeakR = min(255, (int)(peakR * shadowFactor));
        int crPeakG = min(255, (int)(peakG * shadowFactor));
        int crPeakB = min(255, (int)(peakB * shadowFactor));

        setTintedColor(crBaseR, crBaseG, crBaseB);
        glVertex2f(x, baseY);
        setTintedColor(crPeakR, crPeakG, crPeakB);
        glVertex2f(x, baseY + currentHeight);
    }
    glEnd();
    glLineWidth(1.0f);
}

void drawWindmill(float cx, float cy, float scale, float rotationOffset) {
    float poleHeight = 160.0f;
    setTintedColor(140, 150, 160);
    glBegin(GL_POLYGON);
    glVertex2f(cx - 4 * scale, cy); 
    glVertex2f(cx + 5 * scale, cy);
    glVertex2f(cx + 3 * scale, cy + poleHeight * scale); 
    glVertex2f(cx - 1 * scale, cy + poleHeight * scale);
    glEnd();

    setTintedColor(210, 215, 220);
    glBegin(GL_POLYGON);
    glVertex2f(cx - 4 * scale, cy); 
    glVertex2f(cx + 4 * scale, cy);
    glVertex2f(cx + 2 * scale, cy + poleHeight * scale); 
    glVertex2f(cx - 2 * scale, cy + poleHeight * scale);
    glEnd();

    float hubY = cy + poleHeight * scale;
    setTintedColor(180, 185, 190);
    drawCampCircle(cx, hubY, 6 * scale, 20); 

    setTintedColor(230, 235, 240);
    drawCampCircle(cx, hubY, 3 * scale, 20);

    glPushMatrix();
    glTranslatef(cx, hubY, 0.0f);
    glRotatef(windmillAngle + rotationOffset, 0.0f, 0.0f, 1.0f);

    glColor3ub(255, 60, 60); 
    drawCampCircle(0, 3.5f * scale, 1.5f * scale, 10);

    for (int i = 0; i < 3; i++) {
        glRotatef(120.0f, 0.0f, 0.0f, 1.0f);
        setTintedColor(200, 205, 210);
        glBegin(GL_POLYGON);
        glVertex2f(-2 * scale, 5 * scale); 
        glVertex2f(2 * scale, 5 * scale);
        glVertex2f(6 * scale, 75 * scale);
        glVertex2f(0 * scale, 80 * scale);
        glEnd();

        setTintedColor(245, 250, 255);
        glBegin(GL_POLYGON);
        glVertex2f(-3 * scale, 5 * scale); 
        glVertex2f(1 * scale, 5 * scale);
        glVertex2f(4 * scale, 75 * scale); 
        glVertex2f(-2 * scale, 80 * scale);
        glEnd();
    }
    glPopMatrix();
}

float wrapX(float startX, float speedMultiplier) {
    float x = startX - animTime * 8.0f * speedMultiplier;
    float width = 2500.0f;
    float shifted = fmod(x + 500.0f, width);
    if (shifted < 0) shifted += width;
    return shifted - 500.0f;
}

void drawCampCloud(float cx, float cy, float scale) {
    if (rainTransition > 0.0f) {
        setTintedColor(30, 35, 45); 
        float os = scale * (1.0f + 0.1f * rainTransition);
        drawCampCircle(cx, cy - 5 * os, 25 * os);
        drawCampCircle(cx + 30 * os, cy - 5 * os, 30 * os);
        drawCampCircle(cx - 25 * os, cy - 5 * os, 20 * os);
        drawCampCircle(cx, cy, 25 * os);
        drawCampCircle(cx + 25 * os, cy + 10 * os, 30 * os);
        drawCampCircle(cx + 50 * os, cy, 25 * os);
        drawCampCircle(cx + 25 * os, cy - 10 * os, 20 * os);
        drawCampCircle(cx - 20 * os, cy + 5 * os, 20 * os);
        drawCampCircle(cx - 40 * os, cy - 5 * os, 15 * os);
        drawCampCircle(cx + 65 * os, cy - 5 * os, 18 * os);
    }
    
    setTintedColor(210 - 110 * rainTransition, 225 - 115 * rainTransition, 240 - 120 * rainTransition);
    drawCampCircle(cx, cy - 5 * scale, 25 * scale);
    drawCampCircle(cx + 30 * scale, cy - 5 * scale, 30 * scale);
    drawCampCircle(cx - 25 * scale, cy - 5 * scale, 20 * scale);

    setTintedColor(255 - 135 * rainTransition, 255 - 135 * rainTransition, 255 - 135 * rainTransition);
    drawCampCircle(cx, cy, 25 * scale);
    drawCampCircle(cx + 25 * scale, cy + 10 * scale, 30 * scale);
    drawCampCircle(cx + 50 * scale, cy, 25 * scale);
    drawCampCircle(cx + 25 * scale, cy - 10 * scale, 20 * scale);
    drawCampCircle(cx - 20 * scale, cy + 5 * scale, 20 * scale);
    drawCampCircle(cx - 40 * scale, cy - 5 * scale, 15 * scale);
    drawCampCircle(cx + 65 * scale, cy - 5 * scale, 18 * scale);
}

void drawRainbow() {
    if (rainbowTimer <= 0.0f) return;

    float alpha = 1.0f;
    if (rainbowTimer > 2.5f) 
    {
        alpha = (3.0f - rainbowTimer) / 0.5f; 
    }
    else if (rainbowTimer < 0.5f) 
    {
        alpha = rainbowTimer / 0.5f;
    }

    float shade = 1.0f - (sunsetFactor * 0.3f) - (nightFactor * 0.7f);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glLineWidth(12.0f);
    
    float colors[7][3] = {
        {255, 0, 0}, {255, 127, 0}, {255, 255, 0}, {0, 255, 0},
        {0, 0, 255}, {75, 0, 130}, {148, 0, 211}
    };
    
    float cx = 280.0f, cy = 400.0f;
    for (int i = 0; i < 7; i++) {
        glColor4f((colors[i][0] / 255.0f) * shade, 
                  (colors[i][1] / 255.0f) * shade, 
                  (colors[i][2] / 255.0f) * shade, 
                  alpha * 0.5f);
        glBegin(GL_LINE_STRIP);
        for(int a = 0; a <= 180; a += 5) {
            float rad = a * PI / 180.0f;
            float rx = 400.0f - i * 8.0f; 
            float ry = 400.0f - i * 8.0f;
            float px = cx + cos(rad) * rx;
            float py = cy + sin(rad) * ry;
            if (py >= 400.0f) glVertex2f(px, py); 
        }
        glEnd();
    }
    glLineWidth(1.0f);
    glDisable(GL_BLEND);
}

void drawPineTree(float cx, float cy, float scale, int r, int g, int b, int layers = 5, float swayAngle = 0.0f) {
    setTintedColor(35, 65, 35);
    drawCampEllipse(cx + 15 * scale, cy - 5 * scale, 35 * scale, 10 * scale, 30);

    glPushMatrix();
    glTranslatef(cx, cy, 0.0f);
    glRotatef(swayAngle, 0.0f, 0.0f, 1.0f);
    glTranslatef(-cx, -cy, 0.0f);

    setTintedColor(60, 35, 15);
    glBegin(GL_QUADS);
    glVertex2f(cx - 5 * scale, cy); 
    glVertex2f(cx + 5 * scale, cy);
    glVertex2f(cx + 3 * scale, cy + 50 * scale); 
    glVertex2f(cx - 3 * scale, cy + 50 * scale);
    glEnd();

    for (int i = 0; i < layers; i++) {
        float y_bottom = cy + (15 + i * 20) * scale;
        float y_top = y_bottom + (50 - i * 5) * scale;
        float width = (40 - i * 6) * scale;

        setTintedColor(r - 15, g - 25, b - 10);
        glBegin(GL_TRIANGLES);
        glVertex2f(cx - width, y_bottom); 
        glVertex2f(cx + width, y_bottom); 
        glVertex2f(cx, y_top);
        glEnd();

        setTintedColor(r, g, b);
        glBegin(GL_TRIANGLES);
        glVertex2f(cx - width * 0.85f, y_bottom + 4 * scale);
        glVertex2f(cx + width * 0.85f, y_bottom + 4 * scale);
        glVertex2f(cx, y_top);
        glEnd();

        setTintedColor(r + 20, g + 30, b + 15);
        glBegin(GL_TRIANGLES);
        glVertex2f(cx - width * 0.75f, y_bottom + 8 * scale);
        glVertex2f(cx, y_bottom + 8 * scale);
        glVertex2f(cx, y_top - 5 * scale);
        glEnd();
    }
    glPopMatrix();
}

void drawBushyTree(float cx, float cy, float scale, int r, int g, int b, float swayAngle = 0.0f) {
    setTintedColor(35, 65, 35);
    drawCampEllipse(cx + 12 * scale, cy - 4 * scale, 30 * scale, 8 * scale, 30);

    glPushMatrix();
    glTranslatef(cx, cy, 0.0f);
    glRotatef(swayAngle, 0.0f, 0.0f, 1.0f);
    glTranslatef(-cx, -cy, 0.0f);

    setTintedColor(70, 45, 25);
    glBegin(GL_QUADS);
    glVertex2f(cx - 4 * scale, cy); 
    glVertex2f(cx + 4 * scale, cy);
    glVertex2f(cx + 2 * scale, cy + 30 * scale); 
    glVertex2f(cx - 2 * scale, cy + 30 * scale);
    glEnd();

    setTintedColor(r - 15, g - 20, b - 10);
    drawCampCircle(cx - 15 * scale, cy + 25 * scale, 18 * scale);
    drawCampCircle(cx + 15 * scale, cy + 25 * scale, 18 * scale);

    setTintedColor(r, g, b);
    drawCampCircle(cx, cy + 40 * scale, 22 * scale);
    drawCampCircle(cx - 12 * scale, cy + 32 * scale, 18 * scale);
    drawCampCircle(cx + 12 * scale, cy + 32 * scale, 18 * scale);
    glPopMatrix();
}

void drawChunkyRock(float cx, float cy, float rx, float ry, int r, int g, int b) {
    setTintedColor(r - 40, g - 40, b - 40);
    drawCampEllipse(cx + 2, cy - 4, rx, ry, 30);

    setTintedColor(r, g, b);
    drawCampEllipse(cx, cy, rx, ry, 30);

    setTintedColor(r + 30, g + 30, b + 30);
    glBegin(GL_POLYGON);
    for (int i = 0; i <= 15; i++) {
        float theta = PI + (PI * i / 15.0f);
        glVertex2f((rx * 0.8f) * cosf(theta) + cx, (ry * 0.8f) * sinf(theta) + cy + ry * 0.2f);
    }
    glEnd();
}

void drawCruiserBoat(float cx, float cy, float scale) {
    setTintedColor(25, 55, 95);
    drawCampEllipse(cx, cy - 5 * scale, 130 * scale, 15 * scale, 30);

    setTintedColor(20, 30, 60);
    glBegin(GL_POLYGON);
    glVertex2f(cx - 120 * scale, cy + 20 * scale); 
    glVertex2f(cx + 120 * scale, cy + 20 * scale);
    glVertex2f(cx + 100 * scale, cy); 
    glVertex2f(cx - 100 * scale, cy);
    glEnd();

    setTintedColor(240, 240, 245);
    glBegin(GL_QUADS);
    glVertex2f(cx - 115 * scale, cy + 15 * scale); 
    glVertex2f(cx + 115 * scale, cy + 15 * scale);
    glVertex2f(cx + 117 * scale, cy + 18 * scale); 
    glVertex2f(cx - 117 * scale, cy + 18 * scale);
    glEnd();

    setTintedColor(245, 240, 230);
    glBegin(GL_QUADS);
    glVertex2f(cx - 100 * scale, cy + 20 * scale); 
    glVertex2f(cx + 90 * scale, cy + 20 * scale);
    glVertex2f(cx + 80 * scale, cy + 45 * scale);  
    glVertex2f(cx - 95 * scale, cy + 45 * scale);
    glEnd();

    setTintedColor(230, 225, 215);
    glBegin(GL_QUADS);
    glVertex2f(cx - 70 * scale, cy + 45 * scale); 
    glVertex2f(cx + 60 * scale, cy + 45 * scale);
    glVertex2f(cx + 50 * scale, cy + 65 * scale); 
    glVertex2f(cx - 65 * scale, cy + 65 * scale);
    glEnd();

    setTintedColor(200, 140, 80);
    glBegin(GL_QUADS);
    glVertex2f(cx - 102 * scale, cy + 45 * scale); 
    glVertex2f(cx + 85 * scale, cy + 45 * scale);
    glVertex2f(cx + 83 * scale, cy + 48 * scale);  
    glVertex2f(cx - 100 * scale, cy + 48 * scale);
    glVertex2f(cx - 72 * scale, cy + 65 * scale);  
    glVertex2f(cx + 65 * scale, cy + 65 * scale);
    glVertex2f(cx + 63 * scale, cy + 68 * scale);  
    glVertex2f(cx - 70 * scale, cy + 68 * scale);
    glEnd();
    
    float lightFade = 1.0f;

    for (int i = 0; i < 5; i++) {
        glBegin(GL_QUADS);
        if (nightFactor > 0.0f) {
            float r = 30 * (1 - nightFactor) + 255 * nightFactor;
            float g = 50 * (1 - nightFactor) + 240 * nightFactor;
            float b = 70 * (1 - nightFactor) + 120 * nightFactor;
            r = r * lightFade + 20.0f * (1.0f - lightFade);
            g = g * lightFade + 25.0f * (1.0f - lightFade);
            b = b * lightFade + 30.0f * (1.0f - lightFade);
            glColor3ub((int)r, (int)g, (int)b);
        } else {
            setTintedColor(30, 50, 70);
        }
        
        float wx = cx - 80 * scale + (i * 35 * scale);
        glVertex2f(wx, cy + 25 * scale); 
        glVertex2f(wx + 20 * scale, cy + 25 * scale);
        glVertex2f(wx + 18 * scale, cy + 38 * scale); 
        glVertex2f(wx + 2 * scale, cy + 38 * scale);
        glEnd();
        
        if (i < 3) {
            glBegin(GL_QUADS);
            float tx = cx - 50 * scale + (i * 35 * scale);
            glVertex2f(tx, cy + 50 * scale); 
            glVertex2f(tx + 20 * scale, cy + 50 * scale);
            glVertex2f(tx + 18 * scale, cy + 60 * scale); 
            glVertex2f(tx + 2 * scale, cy + 60 * scale);
            glEnd();
        }
    }
}

void drawTent(float cx, float cy, float scale) {
    setTintedColor(35, 65, 35);
    drawCampEllipse(cx + 40 * scale, cy - 10 * scale, 130 * scale, 25 * scale, 30);

    setTintedColor(188, 117, 40);
    glBegin(GL_POLYGON);
    glVertex2f(cx - 60 * scale, cy); 
    glVertex2f(cx - 65 * scale, cy + 30 * scale);
    glVertex2f(cx + 80 * scale, cy + 120 * scale); 
    glVertex2f(cx + 150 * scale, cy + 10 * scale);
    glVertex2f(cx + 135 * scale, cy - 25 * scale); 
    glVertex2f(cx, cy - 35 * scale);
    glEnd();

    setTintedColor(226, 140, 0);
    glBegin(GL_POLYGON);
    glVertex2f(cx - 80 * scale, cy + 25 * scale); 
    glVertex2f(cx - 5 * scale, cy + 120 * scale);
    glVertex2f(cx + 80 * scale, cy + 120 * scale); 
    glVertex2f(cx - 10 * scale, cy + 5 * scale);
    glEnd();

    float lightFade = 1.0f;
    
    if (nightFactor > 0.0f && lightFade > 0.01f) {
        float r = 255.0f;
        float g = 183.0f + (240.0f - 183.0f) * nightFactor;
        float b = 68.0f + (120.0f - 68.0f) * nightFactor;
        int offR, offG, offB;
        getTintedColorVal(255, 183, 68, offR, offG, offB);
        r = offR + (r - offR) * lightFade;
        g = offG + (g - offG) * lightFade;
        b = offB + (b - offB) * lightFade;
        glColor3ub((int)r, (int)g, (int)b);
    } else {
        setTintedColor(255, 183, 68);
    }

    glBegin(GL_POLYGON);
    glVertex2f(cx, cy - 35 * scale); 
    glVertex2f(cx - 10 * scale, cy + 5 * scale);
    glVertex2f(cx + 78 * scale, cy + 118 * scale); 
    glVertex2f(cx + 150 * scale, cy + 10 * scale);
    glVertex2f(cx + 135 * scale, cy - 25 * scale);
    glEnd();

    setTintedColor(188, 117, 40);
    glBegin(GL_POLYGON);
    glVertex2f(cx + 85 * scale, cy - 30 * scale); 
    glVertex2f(cx + 80 * scale, cy + 60 * scale);
    glVertex2f(cx + 75 * scale, cy + 60 * scale); 
    glVertex2f(cx + 75 * scale, cy - 30 * scale);
    glEnd();

    setTintedColor(124, 63, 0);
    glLineWidth(2);
    glBegin(GL_LINES);
    glVertex2f(cx - 50 * scale, cy - 35 * scale); 
    glVertex2f(cx - 10 * scale, cy + 5 * scale);
    glVertex2f(cx - 105 * scale, cy + 10 * scale); 
    glVertex2f(cx - 80 * scale, cy + 25 * scale);
    glVertex2f(cx + 185 * scale, cy - 15 * scale); 
    glVertex2f(cx + 150 * scale, cy + 10 * scale);
    glEnd();
    glLineWidth(1);

    setTintedColor(147, 76, 0);
    glBegin(GL_TRIANGLES);
    glVertex2f(cx - 55 * scale, cy - 30 * scale); 
    glVertex2f(cx - 45 * scale, cy - 30 * scale);
    glVertex2f(cx - 50 * scale, cy - 45 * scale); 
    glVertex2f(cx - 110 * scale, cy + 15 * scale);
    glVertex2f(cx - 100 * scale, cy + 15 * scale); 
    glVertex2f(cx - 105 * scale, cy);
    glVertex2f(cx + 180 * scale, cy - 10 * scale); 
    glVertex2f(cx + 190 * scale, cy - 10 * scale);
    glVertex2f(cx + 185 * scale, cy - 25 * scale);
    glEnd();
}

void fire1() {
    glBegin(GL_POLYGON);
    glVertex2f(673, 154);
    glVertex2f(673, 140);
    glVertex2f(671, 141);
    glVertex2f(668, 142);
    glVertex2f(666, 145);
    glVertex2f(664, 147);
    glVertex2f(662, 150);
    glVertex2f(659, 155);
    glVertex2f(659, 157);
    glVertex2f(658, 159);
    glVertex2f(658, 163);
    glVertex2f(659, 166);
    glVertex2f(660, 170);
    glVertex2f(661, 173);
    glVertex2f(662, 175);
    glVertex2f(663, 176);
    glVertex2f(665, 175);
    glVertex2f(667, 174);
    glVertex2f(669, 173);
    glVertex2f(670, 173);
    glVertex2f(671, 174);
    glVertex2f(671, 175);
    glVertex2f(670, 176);
    glVertex2f(669, 178);
    glVertex2f(668, 180);
    glVertex2f(668, 182);
    glVertex2f(668, 184);
    glVertex2f(669, 185);
    glVertex2f(669, 186);
    glVertex2f(670, 187);
    glVertex2f(670, 188);
    glVertex2f(671, 188);
    glVertex2f(673, 189);
    glVertex2f(674, 190);
    glVertex2f(675, 190);
    glVertex2f(676, 191);
    glVertex2f(676, 191);
    glVertex2f(676, 190);
    glVertex2f(676, 188);
    glVertex2f(676, 188);
    glVertex2f(676, 187);
    glVertex2f(676, 186);
    glVertex2f(676, 186);
    glVertex2f(676, 185);
    glVertex2f(677, 185);
    glVertex2f(678, 185);
    glVertex2f(679, 186);
    glVertex2f(679, 187);
    glVertex2f(680, 187);
    glVertex2f(681, 189);
    glVertex2f(682, 191);
    glVertex2f(682, 193);
    glVertex2f(682, 194);
    glVertex2f(683, 196);
    glVertex2f(683, 198);
    glVertex2f(684, 198);
    glVertex2f(685, 197);
    glVertex2f(686, 196);
    glVertex2f(687, 195);
    glVertex2f(687, 194);
    glVertex2f(688, 193);
    glVertex2f(689, 192);
    glVertex2f(690, 190);
    glVertex2f(690, 189);
    glVertex2f(691, 188);
    glVertex2f(691, 187);
    glVertex2f(691, 186);
    glVertex2f(691, 185);
    glVertex2f(692, 185);
    glVertex2f(692, 184);
    glVertex2f(693, 184);
    glVertex2f(693, 184);
    glVertex2f(694, 185);
    glVertex2f(695, 185);
    glVertex2f(696, 186);
    glVertex2f(697, 188);
    glVertex2f(698, 188);
    glVertex2f(697, 187);
    glVertex2f(697, 185);
   	glVertex2f(696, 183);
   	glVertex2f(696, 182);
   	glVertex2f(696, 181);
   	glVertex2f(697, 179);
   	glVertex2f(697, 178);
    glVertex2f(697, 177);
    glVertex2f(697, 176);
    glVertex2f(698, 174);
    glVertex2f(698, 173);
    glVertex2f(698, 172);
    glVertex2f(699, 172);
    glVertex2f(699, 172);
    glVertex2f(700, 172);
    glVertex2f(701, 173);
    glVertex2f(702, 175);
    glVertex2f(703, 176);
    glVertex2f(704, 177);
    glVertex2f(704, 178);
    glVertex2f(705, 177);
    glVertex2f(705, 176);
    glVertex2f(705, 175);
    glVertex2f(705, 173);
    glVertex2f(707, 156);
    glVertex2f(705, 154);
    glVertex2f(702, 151);
    glVertex2f(700, 149);
    glVertex2f(697, 147);
    glVertex2f(694, 144);
    glVertex2f(691, 142);
    glVertex2f(688, 141);
    glVertex2f(682, 139);
    glVertex2f(679, 138);
    glVertex2f(675, 139);
    glVertex2f(673, 140);
    glEnd();
}

void fire2() {
    glBegin(GL_POLYGON);
    glVertex2f(677, 143);
    glVertex2f(673, 140);
    glVertex2f(671, 143);
    glVertex2f(669, 145);
    glVertex2f(669, 146);
    glVertex2f(668, 147);
    glVertex2f(667, 149);
    glVertex2f(665, 152);
    glVertex2f(664, 156);
    glVertex2f(664, 157);
    glVertex2f(664, 159);
    glVertex2f(664, 160);
    glVertex2f(664, 162);
    glVertex2f(664, 164);
    glVertex2f(665, 165);
    glVertex2f(666, 163);
    glVertex2f(667, 162);
    glVertex2f(668, 161);
    glVertex2f(669, 160);
    glVertex2f(669, 159);
    glVertex2f(670, 159);
    glVertex2f(670, 159);
    glVertex2f(671, 160);
    glVertex2f(672, 161);
    glVertex2f(673, 163);
    glVertex2f(674, 165);
    glVertex2f(674, 167);
    glVertex2f(674, 167);
    glVertex2f(674, 167);
    glVertex2f(674, 169);
    glVertex2f(674, 171);
    glVertex2f(675, 172);
    glVertex2f(674, 172);
    glVertex2f(674, 174);
    glVertex2f(675, 175);
    glVertex2f(675, 177);
    glVertex2f(675, 177);
    glVertex2f(676, 176);
    glVertex2f(676, 174);
    glVertex2f(677, 173);
    glVertex2f(679, 171);
    glVertex2f(680, 170);
    glVertex2f(681, 169);
    glVertex2f(683, 168);
    glVertex2f(684, 168);
    glVertex2f(685, 169);
    glVertex2f(686, 170);
    glVertex2f(686, 172);
    glVertex2f(686, 174);
    glVertex2f(687, 173);
    glVertex2f(689, 171);
    glVertex2f(690, 169);
    glVertex2f(690, 168);
    glVertex2f(691, 166);
    glVertex2f(691, 166);
    glVertex2f(691, 166);
    glVertex2f(692, 166);
    glVertex2f(692, 166);
    glVertex2f(692, 168);
    glVertex2f(693, 168);
    glVertex2f(693, 170);
    glVertex2f(694, 169);
    glVertex2f(695, 167);
    glVertex2f(695, 164);
    glVertex2f(695, 162);
    glVertex2f(695, 160);
    glVertex2f(695, 159);
    glVertex2f(694, 157);
    glVertex2f(694, 156);
    glVertex2f(693, 155);
    glVertex2f(694, 154);
    glVertex2f(696, 155);
    glVertex2f(697, 156);
    glVertex2f(697, 156);
    glVertex2f(698, 157);
    glVertex2f(699, 158);
    glVertex2f(699, 158);
    glVertex2f(699, 157);
    glVertex2f(699, 155);
    glVertex2f(698, 153);
    glVertex2f(698, 152);
    glVertex2f(697, 151);
    glVertex2f(696, 148);
    glVertex2f(695, 147);
   	glVertex2f(695, 146);
   	glVertex2f(694, 145);
   	glVertex2f(694, 144);
   	glVertex2f(691, 142);
   	glVertex2f(689, 141);
   	glVertex2f(689, 141);
    glVertex2f(686, 140);
    glVertex2f(684, 139);
    glVertex2f(681, 138);
    glVertex2f(678, 138);
    glVertex2f(676, 139);
    glVertex2f(675, 139);
    glVertex2f(674, 139);
    glVertex2f(673, 140);
    glEnd();
}

void fire3() {
    glBegin(GL_POLYGON);
    glVertex2f(679, 142);
    glVertex2f(679, 138);
    glVertex2f(679, 138);
    glVertex2f(678, 139);
    glVertex2f(677, 138);
    glVertex2f(677, 139);
    glVertex2f(677, 140);
    glVertex2f(676, 140);
    glVertex2f(676, 141);
    glVertex2f(675, 142);
    glVertex2f(675, 142);
    glVertex2f(674, 143);
    glVertex2f(673, 144);
    glVertex2f(673, 145);
    glVertex2f(672, 146);
    glVertex2f(672, 147);
    glVertex2f(672, 148);
    glVertex2f(672, 148);
    glVertex2f(671, 149);
    glVertex2f(672, 148);
    glVertex2f(673, 148);
    glVertex2f(673, 148);
    glVertex2f(673, 147);
    glVertex2f(674, 147);
    glVertex2f(674, 147);
    glVertex2f(675, 147);
    glVertex2f(675, 147);
    glVertex2f(675, 147);
    glVertex2f(675, 147);
    glVertex2f(675, 148);
    glVertex2f(675, 148);
    glVertex2f(675, 148);
    glVertex2f(675, 149);
    glVertex2f(675, 151);
    glVertex2f(675, 152);
    glVertex2f(675, 153);
    glVertex2f(675, 154);
    glVertex2f(675, 155);
    glVertex2f(675, 156);
    glVertex2f(675, 157);
    glVertex2f(675, 157);
    glVertex2f(675, 157);
    glVertex2f(675, 157);
    glVertex2f(675, 157);
    glVertex2f(675, 158);
    glVertex2f(676, 158);
    glVertex2f(676, 157);
    glVertex2f(676, 157);
    glVertex2f(677, 157);
    glVertex2f(678, 156);
    glVertex2f(678, 156);
    glVertex2f(679, 155);
    glVertex2f(680, 154);
    glVertex2f(680, 154);
    glVertex2f(681, 153);
    glVertex2f(681, 152);
    glVertex2f(682, 152);
    glVertex2f(682, 151);
    glVertex2f(682, 151);
    glVertex2f(682, 151);
    glVertex2f(682, 150);
    glVertex2f(682, 150);
    glVertex2f(682, 150);
    glVertex2f(683, 150);
    glVertex2f(683, 151);
    glVertex2f(683, 152);
    glVertex2f(684, 153);
    glVertex2f(684, 154);
    glVertex2f(684, 154);
    glVertex2f(685, 155);
    glVertex2f(685, 157);
    glVertex2f(685, 157);
    glVertex2f(685, 158);
    glVertex2f(685, 158);
    glVertex2f(685, 159);
    glVertex2f(685, 159);
    glVertex2f(686, 159);
    glVertex2f(686, 159);
    glVertex2f(686, 158);
    glVertex2f(686, 157);
    glVertex2f(687, 156);
    glVertex2f(687, 155);
    glVertex2f(688, 155);
    glVertex2f(688, 153);
    glVertex2f(688, 152);
    glVertex2f(689, 150);
    glVertex2f(689, 149);
    glVertex2f(689, 149);
    glVertex2f(689, 148);
    glVertex2f(689, 148);
    glVertex2f(689, 148);
    glVertex2f(689, 148);
    glVertex2f(689, 147);
    glVertex2f(689, 147);
    glVertex2f(689, 147);
    glVertex2f(689, 147);
    glVertex2f(688, 147);
    glVertex2f(688, 146);
    glVertex2f(689, 146);
    glVertex2f(689, 146);
    glVertex2f(689, 146);
    glVertex2f(691, 147);
    glVertex2f(692, 148);
    glVertex2f(692, 147);
    glVertex2f(691, 145);
    glVertex2f(691, 145);
    glVertex2f(690, 143);
    glVertex2f(689, 142);
    glVertex2f(689, 141);
    glVertex2f(689, 141);
    glVertex2f(687, 140);
    glVertex2f(685, 139);
    glVertex2f(684, 139);
    glVertex2f(682, 139);
    glVertex2f(682, 139);
    glVertex2f(681, 139);
    glVertex2f(680, 138);
    glVertex2f(678, 138);
    glEnd();
}

void drawCustomFire(int frame) {
    if (frame == 0) fire1();
    else if (frame == 1) fire2();
    else fire3();
}

void drawCampfire(float cx, float cy, float scale) {
    setTintedColor(35, 65, 35);
    drawCampEllipse(cx + 15 * scale, cy - 5 * scale, 45 * scale, 15 * scale, 30);

    for (int i = 0; i < 12; i++) {
        float angle = i * 2 * PI / 12;
        float sx = cx + cos(angle) * 35 * scale;
        float sy = cy + sin(angle) * 15 * scale - (sy > cy ? 5 : 0);
        drawChunkyRock(sx, sy, 10 * scale, 6 * scale, 130, 120, 110);
    }

    setTintedColor(142, 84, 0);
    glBegin(GL_QUADS);
    glVertex2f(cx - 20 * scale, cy - 5 * scale); 
    glVertex2f(cx - 15 * scale, cy - 15 * scale);
    glVertex2f(cx + 25 * scale, cy - 5 * scale); 
    glVertex2f(cx + 20 * scale, cy + 5 * scale);
    glVertex2f(cx + 25 * scale, cy - 15 * scale); 
    glVertex2f(cx + 30 * scale, cy - 5 * scale);
    glVertex2f(cx - 15 * scale, cy + 10 * scale); 
    glVertex2f(cx - 20 * scale, cy + 5 * scale);
    glEnd();

    setTintedColor(114, 71, 43);
    glBegin(GL_LINES);
    glVertex2f(cx - 15 * scale, cy - 10 * scale); 
    glVertex2f(cx + 20 * scale, cy);
    glVertex2f(cx + 25 * scale, cy - 10 * scale); 
    glVertex2f(cx - 15 * scale, cy + 5 * scale);
    glEnd();

    float fireVis = 1.0f - rainTransition;
    if (fireVis > 0.01f) {
        int frame = (int)(animTime * 8.0f) % 3;

        if (nightFactor > 0.0f) {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            float baseRadius = 25.0f * scale * fireVis;
            for (int i = 1; i <= 15; i++) {
                float r = baseRadius + i * 6.0f * scale;
                float alpha = max(0.0f, 0.15f - (i * 0.01f)) * nightFactor * fireVis;
                glColor4f(1.0f, 0.6f, 0.2f, alpha);
                drawCampCircle(cx + 5 * scale, cy + 15 * scale, r, 40);
            }
            glDisable(GL_BLEND);
        }

        glPushMatrix();
        glTranslatef(cx + 5.0f * scale, cy - 8.0f * scale, 0); 
        glScalef(scale * 1.3f * fireVis, scale * 1.3f * fireVis, 1.0f); 
        glTranslatef(-683.5f, -138.0f, 0); 
        
        glColor3ub(244, 119, 61);
        drawCustomFire(frame);

        glPushMatrix();
        glTranslatef(683.5f, 138.0f, 0);
        glScalef(0.7f, 0.7f, 1.0f);
        glTranslatef(-683.5f, -138.0f, 0);
        glColor3ub(249, 193, 56);
        drawCustomFire((frame + 1) % 3);
        glPopMatrix();

        glPushMatrix();
        glTranslatef(683.5f, 138.0f, 0);
        glScalef(0.4f, 0.4f, 1.0f);
        glTranslatef(-683.5f, -138.0f, 0);
        glColor3ub(252, 226, 170);
        drawCustomFire((frame + 2) % 3);
        glPopMatrix();

        glPopMatrix();
    }
}

void drawStump(float cx, float cy, float scale) {
    setTintedColor(35, 65, 35);
    drawCampEllipse(cx + 15 * scale, cy - 5 * scale, 25 * scale, 10 * scale, 30);

    setTintedColor(100, 60, 30);
    glBegin(GL_QUADS);
    glVertex2f(cx - 20 * scale, cy); 
    glVertex2f(cx + 20 * scale, cy);
    glVertex2f(cx + 20 * scale, cy + 35 * scale);
    glVertex2f(cx - 20 * scale, cy + 35 * scale);
    glEnd();

    setTintedColor(200, 160, 110);
    drawCampEllipse(cx, cy + 35 * scale, 20 * scale, 8 * scale, 20);

    setTintedColor(160, 120, 70);
    drawCampEllipse(cx, cy + 35 * scale, 14 * scale, 5 * scale, 20);
    drawCampEllipse(cx, cy + 35 * scale, 8 * scale, 3 * scale, 20);
}

void setWindowColor() {
    float lightFade = 1.0f; 
    if (nightFactor > 0.0f) {
        float r = 0.27f * (1.0f - nightFactor) + 1.0f * nightFactor;
        float g = 0.21f * (1.0f - nightFactor) + 0.9f * nightFactor;
        float b = 0.01f * (1.0f - nightFactor) + 0.4f * nightFactor;
        int offR, offG, offB;
        getTintedColorVal((int)(0.27f*255), (int)(0.21f*255), (int)(0.01f*255), offR, offG, offB);
        r = (offR / 255.0f) + (r - offR / 255.0f) * lightFade;
        g = (offG / 255.0f) + (g - offG / 255.0f) * lightFade;
        b = (offB / 255.0f) + (b - offB / 255.0f) * lightFade;
        glColor3f(r, g, b);
    } else {
        setTintedColor3f(0.27f, 0.21f, 0.01f);
    }
}

void drawCabinOriginal() {
    glLineWidth(1);

    glBegin(GL_QUADS);
    setTintedColor3f(0.61f, 0.52f, 0.21f);
    glVertex2f(595, 514); 
    glVertex2f(556, 510); 
    glVertex2f(556, 497); 
    glVertex2f(595, 497);
    glEnd();

    glBegin(GL_QUADS);
    setTintedColor3f(0.75f, 0.63f, 0.25f);
    glVertex2f(617, 510); 
    glVertex2f(595, 514); 
    glVertex2f(595, 497); 
    glVertex2f(617, 497);
    glEnd();

    glBegin(GL_POLYGON);
    setTintedColor3f(0.5f, 0.41f, 0.13f);
    glVertex2f(578, 528); 
    glVertex2f(595, 514); 
    glVertex2f(565, 510); 
    glVertex2f(574, 519);
    glEnd();

    glBegin(GL_POLYGON);
    setTintedColor3f(0.77f, 0.77f, 0.77f);
    glVertex2f(621, 510); 
    glVertex2f(612, 519); 
    glVertex2f(578, 528); 
    glVertex2f(595, 514);
    glEnd();

    glBegin(GL_POLYGON);
    setTintedColor3f(0.77f, 0.77f, 0.77f);
    glVertex2f(574, 519); 
    glVertex2f(561, 519); 
    glVertex2f(552, 510); 
    glVertex2f(565, 510);
    glEnd();

    glBegin(GL_LINES);
    setTintedColor3f(0.29f, 0.16f, 0.0f);
    glVertex2f(621, 510); 
    glVertex2f(595, 514); 
    glVertex2f(595, 514); 
    glVertex2f(578, 527);
    glVertex2f(578, 527); 
    glVertex2f(565, 510); 
    glVertex2f(595, 514); 
    glVertex2f(552, 510);
    glVertex2f(574, 519); 
    glVertex2f(561, 519); 
    glVertex2f(561, 519); 
    glVertex2f(552, 510);
    glEnd();

    glLineWidth(4);
    glBegin(GL_LINES);
    setTintedColor3f(0.29f, 0.16f, 0.0f);
    glVertex2f(579, 526); 
    glVertex2f(567, 510);
    glEnd();

    glLineWidth(2);
    glBegin(GL_LINES);
    setTintedColor3f(0.29f, 0.16f, 0.0f);
    glVertex2f(621, 510); 
    glVertex2f(595, 514); 
    glVertex2f(578, 527); 
    glVertex2f(565, 510);
    glVertex2f(595, 514); 
    glVertex2f(552, 510);
    glEnd();

    glBegin(GL_QUADS);
    setTintedColor3f(0.41f, 0.31f, 0.0f);
    glVertex2f(578, 497); 
    glVertex2f(578, 506); 
    glVertex2f(574, 506); 
    glVertex2f(574, 497);
    glVertex2f(591, 506); 
    glVertex2f(591, 501); 
    glVertex2f(582, 501); 
    glVertex2f(582, 506);
    glVertex2f(570, 506); 
    glVertex2f(570, 501); 
    glVertex2f(561, 501); 
    glVertex2f(561, 506);
    glEnd();

    setWindowColor();
    glBegin(GL_QUADS);
    glVertex2f(612, 506); 
    glVertex2f(608, 506); 
    glVertex2f(608, 501); 
    glVertex2f(612, 501);
    glVertex2f(603, 506); 
    glVertex2f(599, 506); 
    glVertex2f(599, 501); 
    glVertex2f(603, 501);
    glEnd();

    glLineWidth(1);
    glBegin(GL_LINES);
    setTintedColor3f(0.29f, 0.16f, 0.0f);
    glVertex2f(619, 501); 
    glVertex2f(619, 497); 
    glVertex2f(616, 501); 
    glVertex2f(616, 497);
    glVertex2f(612, 501); 
    glVertex2f(612, 497); 
    glVertex2f(608, 501); 
    glVertex2f(608, 497);
    glVertex2f(604, 501); 
    glVertex2f(604, 497); 
    glVertex2f(595, 501); 
    glVertex2f(595, 497);
    glVertex2f(591, 501); 
    glVertex2f(591, 497); 
    glVertex2f(582, 501); 
    glVertex2f(582, 497);
    glVertex2f(578, 501); 
    glVertex2f(578, 497); 
    glVertex2f(574, 501); 
    glVertex2f(574, 497);
    glVertex2f(565, 501); 
    glVertex2f(565, 497); 
    glVertex2f(561, 501); 
    glVertex2f(561, 497);
    glVertex2f(556, 501); 
    glVertex2f(556, 497); 
    glVertex2f(553, 501); 
    glVertex2f(553, 497);
    glVertex2f(619, 501); 
    glVertex2f(591, 501); 
    glVertex2f(591, 501); 
    glVertex2f(552, 501);
    glEnd();

    glLineWidth(2);
    glBegin(GL_LINES);
    setTintedColor3f(0.29f, 0.16f, 0.0f);
    glVertex2f(619, 497); 
    glVertex2f(591, 497); 
    glVertex2f(591, 497); 
    glVertex2f(552, 497);
    glVertex2f(591, 497); 
    glVertex2f(591, 489); 
    glVertex2f(591, 497); 
    glVertex2f(591, 489);
    glVertex2f(578, 497); 
    glVertex2f(578, 487); 
    glVertex2f(583, 497); 
    glVertex2f(583, 488);
    glVertex2f(569, 497); 
    glVertex2f(569, 489); 
    glVertex2f(561, 497); 
    glVertex2f(561, 489);
    glVertex2f(556, 497); 
    glVertex2f(556, 489); 
    glVertex2f(599, 497); 
    glVertex2f(599, 489);
    glVertex2f(606, 497); 
    glVertex2f(606, 492); 
    glVertex2f(612, 497); 
    glVertex2f(612, 493);
    glEnd();
}

void drawPlacedCabin(float tx, float ty, float scale) {
    glPushMatrix();
    glTranslatef(tx, ty, 0);
    glScalef(scale, scale, 1.0f);
    glTranslatef(-580.0f, -500.0f, 0.0f);
    drawCabinOriginal();
    glPopMatrix();
}

void drawWaterfallOriginal() {
    setTintedColor(80, 130, 180);
    glBegin(GL_POLYGON);
    glVertex2f(1725,425); 
    glVertex2f(1725,426); 
    glVertex2f(1725,428); 
    glVertex2f(1726,431);
    glVertex2f(1726,434); 
    glVertex2f(1727,439); 
    glVertex2f(1728,444); 
    glVertex2f(1728,446);
    glVertex2f(1729,449); 
    glVertex2f(1730,457); 
    glVertex2f(1731,465); 
    glVertex2f(1733,475);
    glVertex2f(1734,486); 
    glVertex2f(1735,492); 
    glVertex2f(1738,510); 
    glVertex2f(1739,515);
    glVertex2f(1741,525); 
    glVertex2f(1742,536); 
    glVertex2f(1745,552); 
    glVertex2f(1747,562);
    glVertex2f(1748,572); 
    glVertex2f(1749,574); 
    glVertex2f(1750,575); 
    glVertex2f(1752,575);
    glVertex2f(1754,576); 
    glVertex2f(1755,577); 
    glVertex2f(1754,581); 
    glVertex2f(1754,587);
    glVertex2f(1755,591); 
    glVertex2f(1754,594); 
    glVertex2f(1756,594); 
    glVertex2f(1757,595);
    glVertex2f(1758,595); 
    glVertex2f(1759,592); 
    glVertex2f(1760,588); 
    glVertex2f(1760,584);
    glVertex2f(1759,580); 
    glVertex2f(1759,577); 
    glVertex2f(1758,575); 
    glVertex2f(1756,574);
    glVertex2f(1754,573); 
    glVertex2f(1752,572); 
    glVertex2f(1752,571); 
    glVertex2f(1752,567);
    glVertex2f(1752,565); 
    glVertex2f(1752,555); 
    glVertex2f(1753,547); 
    glVertex2f(1754,535);
    glVertex2f(1755,503); 
    glVertex2f(1757,485); 
    glVertex2f(1757,465); 
    glVertex2f(1759,454);
    glVertex2f(1759,444); 
    glVertex2f(1760,436); 
    glVertex2f(1760,430); 
    glVertex2f(1760,425);
    glEnd();

    setTintedColor(70, 120, 170);
    glBegin(GL_POLYGON);
    glVertex2f(1760,425); 
    glVertex2f(1760,430); 
    glVertex2f(1760,436); 
    glVertex2f(1759,444);
    glVertex2f(1759,454); 
    glVertex2f(1757,465); 
    glVertex2f(1757,485); 
    glVertex2f(1755,503);
    glVertex2f(1754,535); 
    glVertex2f(1753,547); 
    glVertex2f(1752,555); 
    glVertex2f(1752,565);
    glVertex2f(1752,567); 
    glVertex2f(1752,571); 
    glVertex2f(1752,572); 
    glVertex2f(1754,573);
    glVertex2f(1756,574); 
    glVertex2f(1758,575); 
    glVertex2f(1759,577); 
    glVertex2f(1759,580);
    glVertex2f(1760,584); 
    glVertex2f(1760,588); 
    glVertex2f(1759,592); 
    glVertex2f(1758,595);
    glVertex2f(1757,595); 
    glVertex2f(1756,594); 
    glVertex2f(1754,594); 
    glVertex2f(1755,591);
    glVertex2f(1754,587); 
    glVertex2f(1754,581); 
    glVertex2f(1755,577); 
    glVertex2f(1754,576);
    glVertex2f(1752,575); 
    glVertex2f(1750,575); 
    glVertex2f(1749,574); 
    glVertex2f(1748,572);
    glVertex2f(1747,562); 
    glVertex2f(1745,552); 
    glVertex2f(1742,536); 
    glVertex2f(1741,525);
    glVertex2f(1739,515); 
    glVertex2f(1738,510); 
    glVertex2f(1735,492); 
    glVertex2f(1734,486);
    glVertex2f(1733,475); 
    glVertex2f(1731,465); 
    glVertex2f(1730,457); 
    glVertex2f(1729,449);
    glVertex2f(1728,446); 
    glVertex2f(1728,444); 
    glVertex2f(1727,439); 
    glVertex2f(1726,434);
    glVertex2f(1726,431); 
    glVertex2f(1725,428); 
    glVertex2f(1725,426); 
    glVertex2f(1725,425);
    glEnd();
}

void drawWaterfallStreaks(float t) {
    glLineWidth(2.0f);
    int numStreaks = 10;
    for(int i = 0; i < numStreaks; i++) {
        float startY = 590.0f, endY = 425.0f, dropLength = 20.0f + (i * 3.0f);
        float speed = 40.0f + (i % 4) * 15.0f;
        float y = startY - fmod(t * speed + i * 55.0f, startY - endY + dropLength);
        float topY = y, bottomY = y - dropLength;

        if (topY > startY) {
            topY = startY;
        }
        if (bottomY < endY) {
            bottomY = endY;
        }

        if (topY > bottomY) {
            float t_top = (topY - 425.0f) / (590.0f - 425.0f);
            float t_bot = (bottomY - 425.0f) / (590.0f - 425.0f);
            float minX_top = 1728.0f * (1.0f - t_top) + 1754.0f * t_top;
            float maxX_top = 1757.0f * (1.0f - t_top) + 1758.0f * t_top;
            float minX_bot = 1728.0f * (1.0f - t_bot) + 1754.0f * t_bot;
            float maxX_bot = 1757.0f * (1.0f - t_bot) + 1758.0f * t_bot;
            float u = (float)i / (float)(numStreaks - 1);
            float x_top = minX_top + (maxX_top - minX_top) * u;
            float x_bot = minX_bot + (maxX_bot - minX_bot) * u;

            setTintedColor(190, 235, 255);
            glBegin(GL_LINES);
            glVertex2f(x_top, topY); glVertex2f(x_bot, bottomY);
            glEnd();
        }
    }
    glLineWidth(1.0f);
}

void drawWaterfallFoam(float cx, float cy, float t) {
    int lakeR = 65, lakeG = 120, lakeB = 170;
    for (int i = 0; i < 4; i++) {
        float progress = fmod(t * 1.5f + i * 1.5f, 6.0f) / 6.0f;
        float rw = 30.0f + progress * 130.0f;
        float rh = 5.0f + progress * 25.0f;
        float blend = progress * progress;
        int r = 255 - blend * (255 - lakeR);
        int g = 255 - blend * (255 - lakeG);
        int b = 255 - blend * (255 - lakeB);
        setTintedColor(r, g, b);
        drawCampEllipse(cx, cy, rw, rh, 30);
    }

    for (int i = 0; i < 15; i++) {
        float pulse = sin(t * 12.0f + i * 1.5f);
        float radiusX = 10.0f + pulse * 4.0f, radiusY = 3.0f + pulse * 1.5f;
        float offsetX = (i - 7.0f) * 3.5f, offsetY = cos(t * 10.0f + i) * 2.0f;
        if (i % 3 == 0) {
            setTintedColor(255, 255, 255);
        } else if (i % 3 == 1) {
            setTintedColor(210, 240, 255);
        } else {
            setTintedColor(180, 220, 245);
        }
        drawCampEllipse(cx + offsetX, cy + offsetY, radiusX, radiusY, 15);
    }

    for(int i = 0; i < 8; i++) {
        float dropTime = fmod(t * 4.0f + i * 3.14f, 2.0f);
        float dx = cx + sin(i * 1.3f) * 35.0f;
        float dy = cy + (dropTime * 25.0f) - (dropTime * dropTime * 18.0f);
        if (dy > cy) {
            setTintedColor(230, 250, 255);
            drawCampCircle(dx, dy, 2.0f);
        }
    }
}

void drawPlacedWaterfall(float tx, float ty, float scaleX, float scaleY, float t) {
    glPushMatrix();
    glTranslatef(tx, ty, 0);
    glScalef(scaleX, scaleY, 1.0f);
    glTranslatef(-1740.0f, -425.0f, 0.0f);
    drawWaterfallOriginal();
    drawWaterfallStreaks(t);
    drawWaterfallFoam(1742.0f, 425.0f, t);
    glPopMatrix();
}

void drawLoopingRipple(float startX, float y, float width, float height, float speed, float t, int r, int g, int b) {
    setTintedColor(r, g, b);
    float ampScale = 1.0f + (0.5f * rainTransition);
    float currentX = startX - t * speed;
    currentX = fmod(currentX, 2200.0f);
    if (currentX < 0) currentX += 2200.0f;
    currentX -= 200.0f;
    drawCampEllipse(currentX, y, width + sin(t * 2.0f + startX) * width * 0.05f * ampScale, height * ampScale, 15);
}

void drawWaterRipplesAnimated(float t) {
    drawLoopingRipple(200, 350, 250, 12, 2.0f, t, 55, 105, 155);
    drawLoopingRipple(1100, 320, 300, 15, 2.4f, t, 50, 95, 145);
    drawLoopingRipple(500, 250, 200, 10, 3.0f, t, 35, 75, 125);
    drawLoopingRipple(1600, 200, 350, 18, 3.6f, t, 30, 65, 115);

    drawLoopingRipple(100, 380, 50, 2, 3.0f, t, 80, 130, 180);
    drawLoopingRipple(600, 370, 70, 2.5f, 3.4f, t, 75, 125, 175);
    drawLoopingRipple(1400, 385, 40, 1.5f, 2.8f, t, 80, 135, 185);
    drawLoopingRipple(1800, 360, 60, 2, 3.2f, t, 70, 120, 170);

    drawLoopingRipple(300, 310, 55, 2.5f, 4.4f, t, 60, 105, 155);
    drawLoopingRipple(800, 290, 80, 3, 5.0f, t, 55, 100, 150);
    drawLoopingRipple(1200, 330, 45, 2, 4.0f, t, 65, 115, 165);
    drawLoopingRipple(1700, 280, 65, 2.5f, 4.8f, t, 50, 95, 145);

    drawLoopingRipple(200, 230, 60, 3, 6.4f, t, 40, 80, 130);
    drawLoopingRipple(700, 180, 45, 2, 7.6f, t, 35, 70, 120);
    drawLoopingRipple(1000, 210, 70, 3.5f, 6.0f, t, 45, 85, 135);
    drawLoopingRipple(1500, 170, 50, 2.5f, 8.0f, t, 30, 65, 115);
    drawLoopingRipple(1900, 240, 85, 4, 5.6f, t, 40, 85, 135);
}

void drawCampBird(float x, float y, float wingOffset) {
    setTintedColor(30, 30, 40); 
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    glVertex2f(x, y); glVertex2f(x + 12, y);
    glEnd();
    
    glBegin(GL_LINES);
    glVertex2f(x + 6, y); glVertex2f(x + 2, y + 6 + wingOffset);
    glVertex2f(x + 6, y); glVertex2f(x + 10, y + 6 + wingOffset);
    glEnd();
    glLineWidth(1.0f);
}

void drawCampSun(float sunX, float sunY) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    float baseRadius = 40.0f;
    setColorExplicit(255, 220, 120, 255, 237, 0, 255, 237, 0);
    drawCampCircle(sunX, sunY, baseRadius);

    for (int i = 1; i <= 25; i++) {
        float r = baseRadius + i * 6.0f;
        float alpha = max(0.0f, 0.25f - (i * 0.01f));
        float dayFactor = max(0.0f, 1.0f - sunsetFactor - nightFactor);
        float cr = 1.0f;
        float cg = 0.9f * dayFactor + 0.7f * sunsetFactor + 0.7f * nightFactor;
        float cb = 0.6f * dayFactor + 0.0f * sunsetFactor + 0.0f * nightFactor;
        glColor4f(cr, cg, cb, alpha);
        drawCampCircle(sunX, sunY, r, 60);
    }
    glDisable(GL_BLEND);
}

void drawCampMoon(float cx, float cy) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    float baseRadius = 35.0f;
    glColor3ub(200, 240, 255);
    drawCampCircle(cx, cy, baseRadius);

    for (int i = 1; i <= 15; i++) {
        float r = baseRadius + i * 4.0f;
        float alpha = max(0.0f, 0.15f - (i * 0.01f));
        glColor4f(0.7f, 0.9f, 1.0f, alpha);
        drawCampCircle(cx, cy, r, 40);
    }
    glDisable(GL_BLEND);
    glColor4f(0.6f, 0.8f, 0.9f, 0.5f);
    drawCampCircle(cx - 10, cy + 10, 8);
    drawCampCircle(cx + 12, cy - 5, 6);
    drawCampCircle(cx - 5, cy - 15, 10);
}

void drawCampStars() {
    if (nightFactor <= 0.0f) {
        return;
    }
    glColor4f(1.0f, 1.0f, 1.0f, nightFactor);
    glPointSize(2.0f);
    glBegin(GL_POINTS);
    glVertex2f(304, 821); 
    glVertex2f(356, 856); 
    glVertex2f(608, 817);
    glVertex2f(755, 829); 
    glVertex2f(844, 856); 
    glVertex2f(869, 903);
    glVertex2f(761, 929); 
    glVertex2f(735, 882); 
    glVertex2f(787, 895);
    glVertex2f(619, 900); 
    glVertex2f(899, 823); 
    glVertex2f(1745, 780);
    glVertex2f(1835, 833); 
    glVertex2f(1515, 1019); 
    glVertex2f(1475, 906);
    glVertex2f(1250, 794); 
    glVertex2f(879, 1025); 
    glVertex2f(431, 979);
    glVertex2f(318, 1041); 
    glVertex2f(266, 861); 
    glVertex2f(61, 930);
    glVertex2f(147, 954); 
    glVertex2f(162, 777); 
    glVertex2f(413, 726);
    glVertex2f(1182, 802); 
    glVertex2f(1076, 982); 
    glVertex2f(1315, 787);
    glEnd();
    glPointSize(1.0f);
}

void drawCampRain() {
    if (rainTransition <= 0.0f) return;
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.7f, 0.8f, 0.9f, 0.6f * rainTransition);
    glLineWidth(1.5f);
    glBegin(GL_LINES);
    for(int i = 0; i < CAMP_NUM_DROPS; i++) {
        glVertex2f(camp_rainX[i], camp_rainY[i]);
        glVertex2f(camp_rainX[i] - 5.0f * rainIntensity, camp_rainY[i] + 15.0f * rainIntensity);
    }
    glEnd();
    glDisable(GL_BLEND);
    glLineWidth(1.0f);
}

// CITY DRAW UTILITIES
void drawCityCircle(GLfloat rx, GLfloat ry, GLfloat cx, GLfloat cy) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= 360; i++) {
        float angle = 3.14159265f * i / 180.0f;
        float x = rx * cosf(angle);
        float y = ry * sinf(angle);
        glVertex2f((x + cx), (y + cy));
    }
    glEnd();
}

void drawCitySky() {
    glBegin(GL_QUADS);
    if(city_isRaining && !city_isNight) {
        glColor3ub(80, 90, 100);  
        glVertex2f(0, 800); 
        glVertex2f(700, 800);
        glColor3ub(150, 160, 165);
        glVertex2f(700, 400); 
        glVertex2f(0, 400);
    } else if(city_isRaining && city_isNight) {
        glColor3ub(0, 0, 0);      
        glVertex2f(0, 800); 
        glVertex2f(700, 800);
        glColor3ub(92, 92, 92);   
        glVertex2f(700, 400); 
        glVertex2f(0, 400);
    } else if(city_isNight) {
        glColor3ub(0, 0, 0);      
        glVertex2f(0, 800); 
        glVertex2f(700, 800);
        glColor3ub(25, 70, 130);  
        glVertex2f(700, 400); 
        glVertex2f(0, 400);
    } else {
        glColor3ub(46, 183, 255); 
        glVertex2f(0, 800); 
        glVertex2f(700, 800);
        glColor3ub(196, 243, 255);
        glVertex2f(700, 400); 
        glVertex2f(0, 400);
    }
    glEnd();
}

void drawSunAndClouds() {
    glBegin(GL_QUADS);
        glColor3ub(0, 150, 220); 
        glVertex2f(0, 0); 
        glVertex2f(800, 0);
        glColor3ub(0, 90, 150);  
        glVertex2f(800, 150); 
        glVertex2f(0, 150);
    glEnd();
    
    glBegin(GL_QUADS);
        glColor3f(0.2, 0.2, 0.2); 
        glVertex2f(0, 150); 
        glVertex2f(800, 150);
        glVertex2f(800, 300); 
        glVertex2f(0, 300);
    glEnd();
    
    for (int i = 0; i < 800; i += 100) {
        glBegin(GL_QUADS);
        glColor3f(1.0, 1.0, 1.0); 
        glVertex2f(i, 225); 
        glVertex2f(i + 50, 225);
        glVertex2f(i + 50, 230); 
        glVertex2f(i, 230);
        glEnd();
    }
    
    glBegin(GL_QUADS);
    glColor3f(0.2, 0.2, 0.2); 
    glVertex2f(0, 155); 
    glVertex2f(800, 155);
    glVertex2f(800, 160); 
    glVertex2f(0, 160);
    glEnd();

    if(city_isNight && !city_isRaining) {
        glColor3ub(230, 230, 220); 
        drawCityCircle(18, 36, 400, 705);
    } else if(!city_isRaining) {
        glColor3ub(253, 183, 77); 
        drawCityCircle(18, 36, 400, 705);
    }

    glColor3ub(232, 241, 255); 
    drawCityCircle(13, 20, 400, 665);
    glColor3ub(252, 254, 255); 
    drawCityCircle(11, 18, 400, 665);
    glColor3ub(232, 241, 255); 
    drawCityCircle(10, 20, 410, 675);
    glColor3ub(252, 254, 255); 
    drawCityCircle(10, 20, 412, 672);
    glColor3ub(232, 241, 255); 
    drawCityCircle(13, 20, 410, 655);
    glColor3ub(221, 229, 247); 
    drawCityCircle(9, 20, 420, 680);
    glColor3ub(252, 254, 255); 
    drawCityCircle(8, 18, 420, 679);
    glColor3ub(232, 241, 255); 
    drawCityCircle(9, 20, 420, 650);
    glColor3ub(252, 254, 255); 
    drawCityCircle(8, 18, 420, 652);
    glColor3ub(221, 229, 247); 
    drawCityCircle(9, 20, 430, 685);
    glColor3ub(252, 254, 255); 
    drawCityCircle(8, 18, 430, 683);
    glColor3ub(232, 241, 255); 
    drawCityCircle(9, 20, 425, 655);
    glColor3ub(252, 254, 255); 
    drawCityCircle(8, 18, 435, 657);
    glColor3ub(232, 241, 255); 
    drawCityCircle(9, 20, 440, 675);
    glColor3ub(221, 229, 247); 
    drawCityCircle(8, 18, 445, 665);
    glColor3ub(252, 254, 255); 
    drawCityCircle(8, 18, 443, 663);
    glColor3ub(252, 254, 255); 
    drawCityCircle(18, 18, 420, 664);
    glColor3ub(252, 254, 255); 
    drawCityCircle(18, 25, 417, 665);

    glColor3ub(232, 241, 255); 
    drawCityCircle(13, 20, city_p+200, 745);
    glColor3ub(252, 254, 255); 
    drawCityCircle(11, 18, city_p+200, 745);
    glColor3ub(232, 241, 255); 
    drawCityCircle(10, 20, city_p+210, 755);
    glColor3ub(252, 254, 255); 
    drawCityCircle(10, 20, city_p+212, 762);
    glColor3ub(232, 241, 255); 
    drawCityCircle(13, 20, city_p+210, 735);
    glColor3ub(221, 229, 247); 
    drawCityCircle(9, 20, city_p+220, 750);
    glColor3ub(252, 254, 255); 
    drawCityCircle(8, 18, city_p+220, 759);
    glColor3ub(232, 241, 255); 
    drawCityCircle(9, 20, city_p+220, 756);
    glColor3ub(252, 254, 255); 
    drawCityCircle(8, 18, city_p+220, 752);
    glColor3ub(232, 241, 255); 
    drawCityCircle(9, 20, city_p+230, 765);
    glColor3ub(252, 254, 255); 
    drawCityCircle(8, 18, city_p+230, 761);
    glColor3ub(232, 241, 255); 
    drawCityCircle(9, 20, city_p+225, 745);
    glColor3ub(252, 254, 255); 
    drawCityCircle(8, 18, city_p+235, 747);
    glColor3ub(232, 241, 255); 
    drawCityCircle(9, 20, city_p+240, 755);
    glColor3ub(232, 241, 255); 
    drawCityCircle(8, 18, city_p+243, 745);
    glColor3ub(252, 254, 255); 
    drawCityCircle(8, 18, city_p+240, 743);
    glColor3ub(173, 197, 224); 
    drawCityCircle(8, 18, city_p+230, 733);
    glColor3ub(252, 254, 255); 
    drawCityCircle(8, 18, city_p+230, 738);
    glColor3ub(173, 197, 224); 
    drawCityCircle(8, 18, city_p+220, 723);
    glColor3ub(252, 254, 255); 
    drawCityCircle(8, 18, city_p+220, 728);
}

void drawBus() {
    glBegin(GL_QUADS);
    glColor3ub(255, 81, 76); 
    glVertex2f(90, 228); 
    glVertex2f(95, 228); 
    glVertex2f(95, 230); 
    glVertex2f(90, 230);
    glColor3ub(26, 26, 0); 
    glVertex2f(94, 219); 
    glVertex2f(96, 219); 
    glVertex2f(96, 230); 
    glVertex2f(94, 230);
    glColor3ub(255, 81, 76); 
    glVertex2f(10, 210); 
    glVertex2f(90, 210); 
    glVertex2f(90, 235); 
    glVertex2f(10, 235);
    glColor3ub(255, 81, 76); 
    glVertex2f(10, 185); 
    glVertex2f(92, 185); 
    glVertex2f(92, 210); 
    glVertex2f(10, 210);
    glColor3ub(0, 51, 0); 
    glVertex2f(11, 211); 
    glVertex2f(89, 211); 
    glVertex2f(89, 232); 
    glVertex2f(11, 232);
    glColor3ub(230, 255, 255); 
    glVertex2f(12, 215); 
    glVertex2f(20, 215); 
    glVertex2f(20, 230); 
    glVertex2f(12, 230);
    glColor3ub(230, 255, 255); 
    glVertex2f(22, 215);
    glVertex2f(30, 215); 
    glVertex2f(30, 230); 
    glVertex2f(22, 230);
    glEnd();

    glColor3ub(255, 255, 204); 
    drawCityCircle(4, 8, 45, 195); 
    drawCityCircle(2, 4, 55, 205); 
    drawCityCircle(3, 6, 15, 205);
    drawCityCircle(2, 4, 35, 195); 
    drawCityCircle(2, 4, 75, 205);

    glColor3ub(0, 0, 0); 
    drawCityCircle(5, 10, 25, 185); 
    glColor3ub(255, 255, 255); 
    drawCityCircle(3, 6, 25, 185);
    glColor3ub(0, 0, 0); 
    drawCityCircle(5, 10, 78, 185);
    glColor3ub(255, 255, 255); 
    drawCityCircle(3, 6, 78, 185);

    glBegin(GL_POLYGON);
    glColor3ub(192, 192, 192); 
    glVertex2f(94, 192); 
    glVertex2f(92, 190); 
    glVertex2f(92, 195); 
    glVertex2f(94, 193);
    glEnd();

    if(city_isNight) {
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glBegin(GL_TRIANGLES);
        glColor4f(1.0f, 1.0f, 0.5f, 0.35f); 
        glVertex2f(95, 192); 
        glVertex2f(145, 220); 
        glVertex2f(145, 170);
        glEnd();
        glDisable(GL_BLEND);
    }
}

void drawBus2() {
    glBegin(GL_QUADS);
    glColor3ub(255, 81, 76); 
    glVertex2f(610, 293); 
    glVertex2f(605, 293); 
    glVertex2f(605, 295); 
    glVertex2f(610, 295);
    glColor3ub(26, 26, 0); 
    glVertex2f(606, 284); 
    glVertex2f(604, 284); 
    glVertex2f(604, 295); 
    glVertex2f(606, 295);
    glColor3ub(255, 81, 76); 
    glVertex2f(690, 275); 
    glVertex2f(610, 275); 
    glVertex2f(610, 300); 
    glVertex2f(690, 300);
    glColor3ub(255, 81, 76); 
    glVertex2f(690, 250); 
    glVertex2f(608, 250); 
    glVertex2f(608, 275); 
    glVertex2f(690, 275);
    glColor3ub(0, 51, 0); 
    glVertex2f(689, 276); 
    glVertex2f(611, 276); 
    glVertex2f(611, 297); 
    glVertex2f(689, 297);
    glColor3ub(230, 255, 255); 
    glVertex2f(688, 280); 
    glVertex2f(680, 280); 
    glVertex2f(680, 295); 
    glVertex2f(688, 295);
    glColor3ub(230, 255, 255); 
    glVertex2f(678, 280); 
    glVertex2f(670, 280); 
    glVertex2f(670, 295); 
    glVertex2f(678, 295);
    glEnd();

    glColor3ub(255, 255, 204); 
    drawCityCircle(4, 8, 655, 260); 
    drawCityCircle(2, 4, 645, 270); 
    drawCityCircle(3, 6, 685, 270);
    drawCityCircle(2, 4, 665, 260); 
    drawCityCircle(2, 4, 625, 270);

    glColor3ub(0, 0, 0); 
    drawCityCircle(5, 10, 675, 250); 
    glColor3ub(255, 255, 255); 
    drawCityCircle(3, 6, 675, 250);
    glColor3ub(0, 0, 0); 
    drawCityCircle(5, 10, 622, 250); 
    glColor3ub(255, 255, 255); 
    drawCityCircle(3, 6, 622, 250);

    glBegin(GL_POLYGON);
    glColor3ub(192, 192, 192); 
    glVertex2f(606, 257); 
    glVertex2f(608, 255); 
    glVertex2f(608, 260); 
    glVertex2f(606, 258);
    glEnd();

    if(city_isNight) {
        glEnable(GL_BLEND); 
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glBegin(GL_TRIANGLES);
        glColor4f(1.0f, 1.0f, 0.5f, 0.35f); 
        glVertex2f(606, 257); 
        glVertex2f(556, 285); 
        glVertex2f(556, 235);
        glEnd();
        glDisable(GL_BLEND);
    }
}

void drawCar2() {
    glPushMatrix();
    glTranslatef(450, 230, 0); 
    glScalef(0.8f, 0.8f, 1.0f); 
    glTranslatef(-450, -230, 0);
    glColor3ub(255, 0, 0);
    glBegin(GL_POLYGON); 
    glVertex2d(410, 210); 
    glVertex2d(490, 210); 
    glVertex2d(485, 240); 
    glVertex2d(410, 240); 
    glEnd();
    glBegin(GL_POLYGON); 
    glVertex2d(420, 240); 
    glVertex2d(475, 240); 
    glVertex2d(465, 270); 
    glVertex2d(430, 270); 
    glEnd();

    glColor3ub(220, 220, 220);
    glBegin(GL_POLYGON); 
    glVertex2d(425, 240); 
    glVertex2d(445, 240); 
    glVertex2d(445, 260); 
    glVertex2d(430, 260); 
    glEnd();
    glBegin(GL_POLYGON); 
    glVertex2d(450, 240); 
    glVertex2d(470, 240); 
    glVertex2d(465, 260); 
    glVertex2d(450, 260); 
    glEnd();

    glColor3ub(0, 0, 0); 
    drawCityCircle(10, 14, 435, 210); 
    drawCityCircle(10, 14, 465, 210);
    glColor3ub(245, 245, 245); 
    drawCityCircle(6, 10, 435, 210); 
    drawCityCircle(6, 10, 465, 210);

    glBegin(GL_POLYGON);
    glColor3ub(192, 192, 192); 
    glVertex2d(492, 225); 
    glVertex2d(487, 222); 
    glVertex2d(487, 228); 
    glVertex2d(492, 226);
    glEnd();

    if(city_isNight) {
        glEnable(GL_BLEND); 
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glBegin(GL_TRIANGLES);
        glColor4f(1.0f, 1.0f, 0.5f, 0.35f); 
        glVertex2f(492, 225); 
        glVertex2f(540, 250); 
        glVertex2f(540, 200);
        glEnd();
        glDisable(GL_BLEND);
    }
    glPopMatrix();
}

void drawTrafficLight() {
    glBegin(GL_QUADS);
    glColor3ub(32, 171, 40); 
    glVertex2f(0, 300); 
    glVertex2f(800, 300);
    glColor3ub(16, 89, 21); 
    glVertex2f(800, 400); 
    glVertex2f(0, 400);
    glEnd();
}

void drawAllBuildings() {
    glPushMatrix(); 
    glTranslated(50.0,220.0,0.0); 
    glScalef(0.9, 0.9, 1.0);
    glBegin(GL_QUADS);
    if(city_isNight) {
        glColor3ub(55,60,70);
    } else {
        glColor3ub(204,204,204);
    }
    glVertex2f(200,120); 
    glVertex2f(287,120); 
    glVertex2f(287,395); 
    glVertex2f(200,395);
    if(city_isNight) {
        glColor3ub(75,80,90);
    } else {
        glColor3ub(242,242,242);
    }
    glVertex2f(202.5,120); 
    glVertex2f(284,120); 
    glVertex2f(284,380); 
    glVertex2f(202.5,380);
    glEnd();

    for(int i=0;i<5;i++) {
        float y = 125 + i*55;
        glBegin(GL_QUADS);
        if(city_isNight) {
            glColor3ub(105,70,65);
        } else {
            glColor3ub(177,124,119);
        }
        glVertex2f(205,y); 
        glVertex2f(281,y); 
        glVertex2f(281,y+30); 
        glVertex2f(205,y+30);
        if(city_isNight) {
            glColor3ub(95,60,58);
        } else {
            glColor3ub(177,124,119);
        }
        glVertex2f(281,y); 
        glVertex2f(264,y); 
        glVertex2f(264,y+30); 
        glVertex2f(281,y+30);
        if(city_isNight) {
            glColor3ub(70,45,35);
        } else {
            glColor3ub(123,88,71);
        }
        glVertex2f(205,y-5); 
        glVertex2f(215,y-5);
        glVertex2f(215,y+30); 
        glVertex2f(205,y+30);
        if(city_isNight) {
            glColor3ub(255,220,90);
        } else {
            glColor3ub(255,255,255);
        }
        glVertex2f(209,y+7); 
        glVertex2f(210,y+7); 
        glVertex2f(210,y+22); 
        glVertex2f(209,y+22);
        glVertex2f(223,y+6); 
        glVertex2f(243,y+6); 
        glVertex2f(243,y+22); 
        glVertex2f(223,y+22);
        if(city_isNight) {
            glColor3ub(255,235,120);
        } else {
            glColor3ub(128,197,215);
        }
        glVertex2f(223.5,y+7); 
        glVertex2f(242.5,y+7); 
        glVertex2f(242.5,y+21); 
        glVertex2f(223.5,y+21);
        if(city_isNight) {
            glColor3ub(90,70,45);
        } else {
            glColor3ub(255,255,255);
        }
        glVertex2f(233.1,y+6); 
        glVertex2f(234,y+6); 
        glVertex2f(234,y+22); 
        glVertex2f(233.1,y+22);
        if(city_isNight) {
            glColor3ub(255,220,90);
        } else {
            glColor3ub(255,255,255);
        }
        glVertex2f(253,y+6); 
        glVertex2f(273,y+6); 
        glVertex2f(273,y+22); 
        glVertex2f(253,y+22);
        if(city_isNight) {
            glColor3ub(255,235,120);
        } else {
            glColor3ub(128,197,215);
        }
        glVertex2f(253.5,y+7); 
        glVertex2f(272.5,y+7); 
        glVertex2f(272.5,y+21); 
        glVertex2f(253.5,y+21);
        if(city_isNight) {
            glColor3ub(90,70,45);
        } else {
            glColor3ub(255,255,255);
        }
        glVertex2f(263.1,y+6); 
        glVertex2f(264,y+6); 
        glVertex2f(264,y+22); 
        glVertex2f(263.1,y+22);
        if(city_isNight) {
            glColor3ub(55,60,70);
        } else {
            glColor3ub(204,204,204);
        }
        glVertex2f(202.5,y+35); 
        glVertex2f(284,y+35); 
        glVertex2f(284,y+50); 
        glVertex2f(202.5,y+50);
        glEnd();
    }
    glBegin(GL_QUADS);
    if(city_isNight) {
        glColor3ub(80,80,90);
    } else {
        glColor3ub(140,140,140);
    }
    glVertex2f(273,395); 
    glVertex2f(274,395); 
    glVertex2f(274,520); 
    glVertex2f(273,520);
    glEnd();
    if(city_isNight) {
        glColor3ub(255,100,100);
    } else {
        glColor3ub(102,102,102);
    }
    drawCityCircle(3,6,273,500);
    if(city_isNight) {
        glColor3ub(255,200,200);
    } else {
        glColor3ub(217,217,217);
    }
    drawCityCircle(2.5,5,273,500);
    glPopMatrix();

    glPushMatrix(); 
    glTranslated(103.0,250.0,0.0); 
    glScalef(0.9, 0.9, 1.0);
    glBegin(GL_QUADS);
    if(city_isNight) {
        glColor3ub(50, 60, 75);
    } else {
        glColor3ub(204, 204, 204);
    }
    glVertex2f(575,90); 
    glVertex2f(635,90); 
    glVertex2f(635,475); 
    glVertex2f(575,475);
    if(city_isNight) {
        glColor3ub(65, 75, 90);
    } else {
        glColor3ub(242, 242, 242);
    }
    glVertex2f(577.5,90); 
    glVertex2f(631,90); 
    glVertex2f(631,460); 
    glVertex2f(577.5,460);
    if(city_isNight) {
        glColor3ub(50, 60, 75);
    } else {
        glColor3ub(204, 204, 204);
    }
    glVertex2f(635,90); 
    glVertex2f(665,90); 
    glVertex2f(665,420); 
    glVertex2f(635,420);
    if(city_isNight) {
        glColor3ub(65, 75, 90);
    } else {
        glColor3ub(242, 242, 242);
    }
    glVertex2f(635,90); 
    glVertex2f(662.5,90); 
    glVertex2f(662.5,410); 
    glVertex2f(635,410);
    if(city_isNight) {
        glColor3ub(60, 45, 50);
    } else {
        glColor3ub(177,124,119);
    }
    glVertex2f(637,370); 
    glVertex2f(662.5,370); 
    glVertex2f(662.5,400); 
    glVertex2f(637,400);
    if(city_isNight) {
        glColor3ub(40, 30, 35);
    } else {
        glColor3ub(123, 88, 71);
    }
    glVertex2f(638,365); 
    glVertex2f(648,365); 
    glVertex2f(648,400); 
    glVertex2f(638,400);
    if(city_isNight) {
        glColor3ub(80, 90, 100);
    } else {
        glColor3ub(255, 255, 255);
    }
    glVertex2f(643,365); 
    glVertex2f(644,365); 
    glVertex2f(644,392); 
    glVertex2f(643,392);
    if(city_isNight) {
        glColor3ub(50, 60, 75);
    } else {
        glColor3ub(204, 204, 204);
    }
    for(int i=0; i<6; i++) {
        glVertex2f(615, 90+i*55); 
        glVertex2f(667, 90+i*55); 
        glVertex2f(667, 145+i*55); 
        glVertex2f(615, 145+i*55);
    }
    if(city_isNight) {
        glColor3ub(60, 45, 50);
    } else {
        glColor3ub(177,124,119);
    }
    for(int i=0; i<7; i++) {
        glVertex2f(577.5, 90+i*55); 
        glVertex2f(592, 90+i*55);
        glVertex2f(592, 130+i*55); 
        glVertex2f(577.5, 130+i*55);
    }
    if(city_isNight) {
        glColor3ub(255, 210, 60);
    } else {
        glColor3ub(85,119,119);
    }
    for(int i=0; i<6; i++) {
        glVertex2f(620, 145+i*55); 
        glVertex2f(631, 145+i*55); 
        glVertex2f(631, 185+i*55); 
        glVertex2f(620, 185+i*55);
    }
    if(city_isNight) {
        glColor3ub(255, 230, 100);
    } else {
        glColor3ub(143,175,175);
    }
    glVertex2f(610,90); 
    glVertex2f(631,90); 
    glVertex2f(631,130); 
    glVertex2f(610,130);
    if(city_isNight) {
        glColor3ub(0, 0, 20);
    } else {
        glColor3ub(0, 0, 77);
    }
    glVertex2f(620,90); 
    glVertex2f(621,90); 
    glVertex2f(621,130); 
    glVertex2f(620,130);
    if(city_isNight) {
        glColor3ub(65, 75, 90);
    } else {
        glColor3ub(242, 242, 242);
    }
    glVertex2f(621,100); 
    glVertex2f(622,100); 
    glVertex2f(622,120); 
    glVertex2f(621,120);
    if(city_isNight) {
        glColor3ub(45, 55, 70);
     } else {
        glColor3ub(179, 179, 179);
    }
    for(int i=0; i<6; i++) {
        glVertex2f(575, 130+i*55); 
        glVertex2f(635, 130+i*55); 
        glVertex2f(635, 131+i*55); 
        glVertex2f(575, 131+i*55);
        glVertex2f(575, 145+i*55); 
        glVertex2f(635, 145+i*55); 
        glVertex2f(635, 146+i*55); 
        glVertex2f(575, 146+i*55);
    }
    if(city_isNight) {
        glColor3ub(25, 30, 40);
    } else {
        glColor3ub(89, 89, 89);
    }
    glVertex2f(665,90); 
    glVertex2f(666,90); 
    glVertex2f(666,460); 
    glVertex2f(665,460);
    if(city_isNight) {
        glColor3ub(255, 210, 60);
    } else {
        glColor3ub(85,119,119);
    }
    for(int i=0; i<6; i++) {
        glVertex2f(635, 145+i*55); 
        glVertex2f(662.5, 145+i*55); 
        glVertex2f(662.5, 185+i*55); 
        glVertex2f(635, 185+i*55);
    }
    if(city_isNight) {
        glColor3ub(255, 230, 100);
    } else {
        glColor3ub(143,175,175);
    }
    glVertex2f(635,90); 
    glVertex2f(662.5,90); 
    glVertex2f(662.5,130); 
    glVertex2f(635,130);
    if(city_isNight) {
        glColor3ub(0, 0, 20);
    } else {
        glColor3ub(0, 0, 77);
    }
    glVertex2f(642,90); 
    glVertex2f(643,90); 
    glVertex2f(643,130); 
    glVertex2f(642,130);
    glVertex2f(652,90); 
    glVertex2f(653,90); 
    glVertex2f(653,130); 
    glVertex2f(652,130);
    if(city_isNight) {
        glColor3ub(65, 75, 90);
    } else {
        glColor3ub(242, 242, 242);
    }
    glVertex2f(643,100); 
    glVertex2f(644,100); 
    glVertex2f(644,120); 
    glVertex2f(643,120);
    glVertex2f(653,100); 
    glVertex2f(654,100); 
    glVertex2f(654,120); 
    glVertex2f(653,120);
    if(city_isNight) {
        glColor3ub(10, 15, 25);
    } else {
        glColor3ub(0, 26, 51);
    }
    glVertex2f(635,90); 
    glVertex2f(636,90); 
    glVertex2f(636,460); 
    glVertex2f(635,460);
    if(city_isNight) {
        glColor3ub(35, 45, 55);
    } else {
        glColor3ub(140, 140, 140);
    }
    glVertex2f(635,475); 
    glVertex2f(636,475); 
    glVertex2f(636,600); 
    glVertex2f(635,600);
    glEnd();
    
    if(city_isNight) {
        glColor3ub(25, 30, 40);
    } else {
        glColor3ub(102, 102, 102);
    }
    drawCityCircle(3,6,635,577);
    if(city_isNight) {
        glColor3ub(55, 65, 80);
    } else {
        glColor3ub(217, 217, 217);
    }
    drawCityCircle(2.5,5,635,577);
    if(city_isNight) {
        glColor3ub(25, 30, 40);
    } else {
        glColor3ub(102, 102, 102);
    }
    drawCityCircle(2,4,638,560);
    if(city_isNight) {
        glColor3ub(55, 65, 80);
    } else {
        glColor3ub(217, 217, 217);
    }
    drawCityCircle(1.5,3,638,560);

    glBegin(GL_QUADS);
    if(city_isNight) {
        glColor3ub(65, 75, 90);
    } else {
        glColor3ub(242, 242, 242);
    }
    glVertex2f(483.5,440); 
    glVertex2f(555.2,440); 
    glVertex2f(555.2,472); 
    glVertex2f(483.5,472);
    if(city_isNight) {
        glColor3ub(255, 210, 60);
    } else {
        glColor3ub(85,119,119);
    }
    glVertex2f(483.5,440); 
    glVertex2f(555.2,440); 
    glVertex2f(555.2,467); 
    glVertex2f(483.5,467);
    if(city_isNight) {
        glColor3ub(65, 75, 90);
    } else {
        glColor3ub(242, 242, 242);
    }
    glVertex2f(475,119); 
    glVertex2f(563.5,119); 
    glVertex2f(563.5,442); 
    glVertex2f(475,442);
    if(city_isNight) {
        glColor3ub(255, 210, 60);
    } else {
        glColor3ub(85,119,119);
    }
    glVertex2f(477.5,119); 
    glVertex2f(561,119); 
    glVertex2f(561,434); 
    glVertex2f(477.5,434);
    if(city_isNight) {
        glColor3ub(65, 75, 90);
    } else {
        glColor3ub(242, 242, 242);
    }
    for(int i=0; i<7; i++) {
        glVertex2f(475,150+i*40); 
        glVertex2f(563,150+i*40); 
        glVertex2f(563,154+i*40); 
        glVertex2f(475,154+i*40);
    }
    for(int i=0; i<5; i++) {
        glVertex2f(491+i*14,119); 
        glVertex2f(491.5+i*14,119); 
        glVertex2f(491.5+i*14,440); 
        glVertex2f(491+i*14,440);
    }
    if(city_isNight) {
        glColor3ub(10, 15, 25);
    } else {
        glColor3ub(0, 26, 51);
    }
    glVertex2f(505,140); 
    glVertex2f(533,140); 
    glVertex2f(533,144); 
    glVertex2f(505,144);
    glVertex2f(532,119); 
    glVertex2f(533.6,119); 
    glVertex2f(533.6,140); 
    glVertex2f(532,140);
    glVertex2f(518,119); 
    glVertex2f(519.6,119); 
    glVertex2f(519.6,140); 
    glVertex2f(518,140);
    glVertex2f(505,119); 
    glVertex2f(506.6,119); 
    glVertex2f(506.6,140); 
    glVertex2f(505,140);
    glEnd();

    if(city_isNight) {
        glColor3ub(255, 255, 200);
    } else {
        glColor3ub(255, 255, 255);
    }
    glRasterPos2i(504,455);
    const char* hosp = "HOSPITAL";
    for(int i=0; i<8; i++) 
    {
        glutBitmapCharacter(GLUT_BITMAP_TIMES_ROMAN_10, hosp[i]);
    }

    glBegin(GL_QUADS);
    if(city_isNight) {
        glColor3ub(20, 25, 35);
    } else {
        glColor3ub(52, 67, 74);
    }
    glVertex2f(373,90); 
    glVertex2f(466,90); 
    glVertex2f(466,442); 
    glVertex2f(373,442);
    if(city_isNight) {
        glColor3ub(35, 45, 55);
    } else {
        glColor3ub(91,102,108);
    }
    glVertex2f(377.5,90); 
    glVertex2f(461,90); 
    glVertex2f(461,440); 
    glVertex2f(377.5,440);
    if(city_isNight) {
        glColor3ub(20, 25, 35);
    } else {
        glColor3ub(52, 67, 74);
    }
    glVertex2f(282.5,270); 
    glVertex2f(466,270); 
    glVertex2f(466,281); 
    glVertex2f(282.5,281);
    if(city_isNight) {
        glColor3ub(15, 20, 25);
    } else {
        glColor3ub(33, 46, 47);
    }
    glVertex2f(371,442); 
    glVertex2f(467.5,442); 
    glVertex2f(467.5,451); 
    glVertex2f(371,451);
    if(city_isNight) {
        glColor3ub(10, 12, 15);
    } else {
        glColor3ub(20, 25, 33);
    }
    glVertex2f(371,454); 
    glVertex2f(467.5,454); 
    glVertex2f(467.5,451); 
    glVertex2f(371,451);
    if(city_isNight) {
        glColor3ub(15, 20, 25);
    } else {
        glColor3ub(33, 46, 47);
    }
    glVertex2f(367,454); 
    glVertex2f(471.5,454); 
    glVertex2f(471.5,463); 
    glVertex2f(367,463);
    if(city_isNight) {
        glColor3ub(30, 35, 45);
    } else {
        glColor3ub(72, 85, 93);
    }
    glVertex2f(377.5,433); 
    glVertex2f(461,433); 
    glVertex2f(461,440); 
    glVertex2f(377.5,440);
    if(city_isNight) {
        glColor3ub(12, 20, 25);
    } else {
        glColor3ub(27, 45, 54);
    }
    glVertex2f(382,290); 
    glVertex2f(457,290); 
    glVertex2f(457,429); 
    glVertex2f(382,429);
    if(city_isNight) {
        glColor3ub(90, 90, 100);
    } else {
        glColor3ub(254, 246, 223);
    }
    glVertex2f(383.5,293.6); 
    glVertex2f(455.4,293.6); 
    glVertex2f(455.4,425.4); 
    glVertex2f(383.5,425.4);
    if(city_isNight) {
        glColor3ub(12, 20, 25);
    } else {
        glColor3ub(27, 45, 54);
    }
    glVertex2f(382,314.2); 
    glVertex2f(457,314.2); 
    glVertex2f(457,310.2); 
    glVertex2f(382,310.2);
    glVertex2f(368,409.1); 
    glVertex2f(457,409.1); 
    glVertex2f(457,405.1); 
    glVertex2f(368,405.1);
    glVertex2f(368,429.1); 
    glVertex2f(382,429.1); 
    glVertex2f(382,426); 
    glVertex2f(368,426);
    for(int i=0; i<3; i++) {
        glVertex2f(402+i*18,290); 
        glVertex2f(400.6+i*18,290); 
        glVertex2f(400.6+i*18,426); 
        glVertex2f(402+i*18,426);
    }
    if(city_isNight) {
        glColor3ub(20, 25, 35);
    } else {
        glColor3ub(52, 67, 74);
    }
    glVertex2f(388.5,255.6); 
    glVertex2f(450.2,255.6); 
    glVertex2f(450.2,283.4); 
    glVertex2f(388.5,283.4);
    if(city_isNight) {
        glColor3ub(60, 45, 35);
    } else {
        glColor3ub(182, 138, 94);
    }
    glVertex2f(386.5,258.3); 
    glVertex2f(448.3,258.3); 
    glVertex2f(448.3,287); 
    glVertex2f(386.5,287);
    if(city_isNight) {
        glColor3ub(100, 80, 50);
    } else {
        glColor3ub(250, 201, 143);
    }
    glVertex2f(386.5,281.2); 
    glVertex2f(448.3,281.2); 
    glVertex2f(448.3,279); 
    glVertex2f(386.5,279);
    glVertex2f(386.5,273.2); 
    glVertex2f(448.3,273.2); 
    glVertex2f(448.3,271); 
    glVertex2f(386.5,271);
    glVertex2f(386.5,265.2); 
    glVertex2f(448.3,265.2); 
    glVertex2f(448.3,263); 
    glVertex2f(386.5,263);
    glEnd();

    glPushMatrix(); 
    glTranslated(50.0,25.0,0.0); 
    glScalef(0.9, 0.9, 1.0);
    if(city_isNight) {
        glColor3ub(255, 200, 50);
    } else {
        glColor3ub(31, 46, 53);
    }
    glRasterPos2i(398,270);
    const char* hotel = "HOTEL";
    for(int i=0; i<5; i++) {
        glutBitmapCharacter(GLUT_BITMAP_TIMES_ROMAN_10, hotel[i]);
    }
    glPopMatrix();

    glBegin(GL_QUADS);
    if(city_isNight) {
        glColor3ub(255, 215, 50);
    } else {
        glColor3ub(33, 45, 51);
    }
    for(int i=0; i<5; i++) {
        glVertex2f(377.6,241.4-i*10.5); 
        glVertex2f(460.9,241.4-i*10.5); 
        glVertex2f(460.9,239.2-i*10.5); 
        glVertex2f(377.6,239.2-i*10.5);
    }
    if(city_isNight) {
        glColor3ub(40, 45, 55);
    } else {
        glColor3ub(104, 111, 119);
    }
    glVertex2f(397,110); 
    glVertex2f(442,110); 
    glVertex2f(442,230); 
    glVertex2f(397,230);
    if(city_isNight) {
        glColor3ub(255, 215, 50);
    } else {
        glColor3ub(34, 45, 51);
    }
    glVertex2f(398.5,110); 
    glVertex2f(440,110); 
    glVertex2f(440,226.5); 
    glVertex2f(398.5,226.5);
    if(city_isNight) {
        glColor3ub(255, 235, 100);
    } else {
        glColor3ub(254, 242, 205);
    }
    glVertex2f(401.5,110); 
    glVertex2f(437,110); 
    glVertex2f(437,220.5); 
    glVertex2f(401.5,220.5);
    if(city_isNight) {
        glColor3ub(12, 20, 25);
    } else {
        glColor3ub(27, 45, 54);
    }
    glVertex2f(399,118.7); 
    glVertex2f(440,118.7); 
    glVertex2f(440,124.6); 
    glVertex2f(399,124.6);
    if(city_isNight) {
        glColor3ub(255, 215, 50);
    } else {
        glColor3ub(34, 45, 51);
    }
    glVertex2f(420,110); 
    glVertex2f(416.6,110); 
    glVertex2f(416.6,226); 
    glVertex2f(420,226);
    if(city_isNight) {
        glColor3ub(40, 45, 55);
    } else {
        glColor3ub(104, 111, 119);
    }
    glVertex2f(421,110); 
    glVertex2f(419.6,110); 
    glVertex2f(419.6,226); 
    glVertex2f(421,226);
    if(city_isNight) {
        glColor3ub(255, 215, 50);
    } else {
        glColor3ub(34, 45, 51);
    }
    glVertex2f(424,110); 
    glVertex2f(420.6,110); 
    glVertex2f(420.6,226); 
    glVertex2f(424,226);
    if(city_isNight) {
        glColor3ub(35, 45, 55);
    } else {
        glColor3ub(91, 102, 108);
    }
    glVertex2f(288,110); 
    glVertex2f(373,110); 
    glVertex2f(373,270); 
    glVertex2f(288,270);
    if(city_isNight) {
        glColor3ub(12, 20, 25);
    } else {
        glColor3ub(27, 45, 54);
    }
    glVertex2f(293,120); 
    glVertex2f(368,120); 
    glVertex2f(368,259); 
    glVertex2f(293,259);
    if(city_isNight) {
        glColor3ub(90, 90, 100);
    } else {
        glColor3ub(254, 246, 223);
    }
    glVertex2f(295,124); 
    glVertex2f(366,124); 
    glVertex2f(366,256); 
    glVertex2f(295,256);
    if(city_isNight) {
        glColor3ub(12, 20, 25); 
    } else {
        glColor3ub(27, 45, 54);
    }
    glVertex2f(294.5,190); 
    glVertex2f(368,190); 
    glVertex2f(368,187); 
    glVertex2f(294.5,187);
    for(int i=0; i<3; i++) {
        glVertex2f(350-i*18,120); 
        glVertex2f(348.6-i*18,120); 
        glVertex2f(348.6-i*18,256); 
        glVertex2f(350-i*18,256);
    }
    for(int i=0; i<6; i++) {
        glVertex2f(284.3+i*17.7,280); 
        glVertex2f(282.5+i*17.7,280); 
        glVertex2f(282.5+i*17.7,321); 
        glVertex2f(284.3+i*17.7,321);
    }
    for(int i=0; i<3; i++) {
        glVertex2f(282.5,314-i*10); 
        glVertex2f(372,314-i*10); 
        glVertex2f(372,309.6-i*10); 
        glVertex2f(282.5,309.6-i*10);
    }
    if(city_isNight) {
        glColor3ub(15, 20, 25);
    } else {
        glColor3ub(33, 46, 47);
    }
    glVertex2f(284,90); 
    glVertex2f(471.5,90); 
    glVertex2f(471.5,99); 
    glVertex2f(284,99);
    if(city_isNight) {
        glColor3ub(10, 12, 15);
    } else {
        glColor3ub(20, 25, 33);
    }
    glVertex2f(286,102); 
    glVertex2f(468,102); 
    glVertex2f(468,99); 
    glVertex2f(286,99);
    if(city_isNight) {
        glColor3ub(15, 20, 25);
    } else {
        glColor3ub(33, 46, 47);
    }
    glVertex2f(286,102); 
    glVertex2f(468,102); 
    glVertex2f(468,110); 
    glVertex2f(286,110);
    glEnd();

    glPopMatrix();
}

void drawLampPost() {
    float x = 450, w = 250, y = 50, z = 650;
    glBegin(GL_QUADS);
    glColor3ub(92, 92, 92); 
    glVertex2f(0, 160); 
    glVertex2f(800, 160);
    glColor3ub(145, 142, 142); 
    glVertex2f(800, 130); 
    glVertex2f(0, 130);
    glEnd();

    float pos[] = {z, x, w, y};
    for(int j=0; j<4; j++) {
        float cx = pos[j];
        
        if (city_isNight) {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glBegin(GL_QUADS);
            glColor4ub(255, 255, 0, 200); 
            glVertex2f(cx - 10, 275); 
            glVertex2f(cx + 10, 275);
            glColor4ub(255, 255, 0, 0);   
            glVertex2f(cx + 70, 160); 
            glVertex2f(cx - 70, 160);
            glEnd();
            glDisable(GL_BLEND);
        }
        
        glBegin(GL_QUADS);
        if (city_isNight) {
            glColor3ub(5, 5, 5); 
        } else {
            glColor3ub(20, 20, 20);
        }
        glVertex2f(cx - 10, 150); 
        glVertex2f(cx + 10, 150); 
        glVertex2f(cx + 7, 170); 
        glVertex2f(cx - 7, 170);
        
        if (city_isNight) {
            glColor3ub(10, 10, 10);
        } else {
            glColor3ub(30, 30, 30);
        }
        glVertex2f(cx - 3, 170); 
        glVertex2f(cx + 3, 170); 
        glVertex2f(cx + 3, 270); 
        glVertex2f(cx - 3, 270);
        
        if (city_isNight) {
            glColor3ub(5, 5, 5);
        } else {
            glColor3ub(20, 20, 20);
        }
        glVertex2f(cx - 12, 270); 
        glVertex2f(cx + 12, 270); 
        glVertex2f(cx + 8, 290); 
        glVertex2f(cx - 8, 290);
        glEnd();
        
        if (city_isNight) {
            glColor3ub(255, 255, 100);
        } else {
            glColor3ub(150, 150, 100);
        }
        drawCityCircle(5, 5, cx, 275);
    }
}

void drawOneTree(float x, float y) {
    glColor3ub(95, 50, 20);
    glBegin(GL_QUADS); 
    glVertex2f(x - 9, y); 
    glVertex2f(x + 9, y); 
    glVertex2f(x + 7, y + 45); 
    glVertex2f(x - 7, y + 45); 
    glEnd();
    glColor3ub(130, 75, 35);
    glBegin(GL_QUADS); 
    glVertex2f(x - 2, y + 5); 
    glVertex2f(x + 2, y + 5); 
    glVertex2f(x + 2, y + 40); 
    glVertex2f(x - 2, y + 40); 
    glEnd();
    glColor3ub(0, 75, 20);
    glBegin(GL_TRIANGLES); 
    glVertex2f(x - 42, y + 25); 
    glVertex2f(x + 42, y + 25); 
    glVertex2f(x, y + 90); 
    glEnd();
    glColor3ub(0, 120, 35);
    glBegin(GL_TRIANGLES); 
    glVertex2f(x - 36, y + 32); 
    glVertex2f(x + 36, y + 32); 
    glVertex2f(x, y + 95); 
    glEnd();
    glColor3ub(0, 145, 45);
    glBegin(GL_TRIANGLES); 
    glVertex2f(x - 31, y + 62); 
    glVertex2f(x + 31, y + 62); 
    glVertex2f(x, y + 122); 
    glEnd();
    glColor3ub(20, 165, 55);
    glBegin(GL_TRIANGLES); 
    glVertex2f(x - 24, y + 92); 
    glVertex2f(x + 24, y + 92); 
    glVertex2f(x, y + 145); 
    glEnd();
    glColor3ub(80, 190, 80);
    glBegin(GL_TRIANGLES); 
    glVertex2f(x - 18, y + 68); 
    glVertex2f(x + 5, y + 68);
    glVertex2f(x - 6, y + 105); 
    glEnd();
    glBegin(GL_TRIANGLES); 
    glVertex2f(x - 10, y + 100); 
    glVertex2f(x + 10, y + 100); 
    glVertex2f(x, y + 132); 
    glEnd();
}

void drawFourTrees() {
    drawOneTree(90, 300); 
    drawOneTree(190, 300); 
    drawOneTree(510, 300); 
    drawOneTree(610, 300);
}

void drawMountains() {
    glBegin(GL_TRIANGLES);
    if(city_isNight) {
        glColor3ub(1, 31, 38);
    } else {
        glColor3ub(18, 59, 19);
    }
    glVertex2f(-200, 300); 
    glVertex2f(350, 300); 
    glVertex2f(50, 780);
    
    if(city_isNight) {
        glColor3ub(32, 73, 92);
    } else {
        glColor3ub(65, 125, 70);
    }
    glVertex2f(50, 780); 
    glVertex2f(350, 300); 
    glVertex2f(120, 300);
    
    if(city_isNight) {
        glColor3ub(225, 243, 250);
    } else {
        glColor3ub(255, 255, 255);
    }
    glVertex2f(20, 700); 
    glVertex2f(50, 780); 
    glVertex2f(80, 700);
    glVertex2f(-10, 660); 
    glVertex2f(30, 710); 
    glVertex2f(50, 660);
    glVertex2f(60, 710); 
    glVertex2f(100, 660);
    glVertex2f(50, 780);
    
    if(city_isNight) {
        glColor3ub(90, 105, 125);
    } else {
        glColor3ub(220, 220, 220);
    }
    glVertex2f(10, 640); 
    glVertex2f(40, 680); 
    glVertex2f(70, 640);
    glVertex2f(40, 680); 
    glVertex2f(80, 640); 
    glVertex2f(60, 710);
    
    if(city_isNight) {
        glColor3ub(32, 73, 92);
    } else {
        glColor3ub(90, 120, 95);
    }
    glVertex2f(-90, 300); 
    glVertex2f(400, 300); 
    glVertex2f(120, 600);
    
    if(city_isNight) {
        glColor3ub(1, 31, 38);
    } else {
        glColor3ub(60, 85, 65);
    }
    glVertex2f(120, 600); 
    glVertex2f(400, 300); 
    glVertex2f(170, 300);
    
    if(city_isNight) {
        glColor3ub(140, 160, 180);
    } else {
        glColor3ub(255, 255, 255);
    }
    glVertex2f(90, 550); 
    glVertex2f(120, 600); 
    glVertex2f(150, 550);
    glVertex2f(70, 520); 
    glVertex2f(100, 560); 
    glVertex2f(120, 520);
    glVertex2f(130, 560); 
    glVertex2f(160, 520); 
    glVertex2f(120, 600);
    
    if(city_isNight) {
        glColor3ub(90, 105, 125);
    } else {
        glColor3ub(220, 220, 220);
    }
    glVertex2f(95, 500);
    glVertex2f(120, 530); 
    glVertex2f(145, 500);
    glEnd();
}

void drawMetroBridge() {
    glBegin(GL_QUADS);
    glColor3ub(185, 190, 198); 
    glVertex2f(0, 425); 
    glVertex2f(700, 425); 
    glVertex2f(700, 458); 
    glVertex2f(0, 458);
    glColor3ub(210, 215, 223); 
    glVertex2f(0, 450); 
    glVertex2f(700, 450); 
    glVertex2f(700, 458); 
    glVertex2f(0, 458);
    glColor3ub(135, 140, 148); 
    glVertex2f(0, 425); 
    glVertex2f(700, 425); 
    glVertex2f(700, 432); 
    glVertex2f(0, 432);
    glColor3ub(95, 105, 118);  
    glVertex2f(0, 438); 
    glVertex2f(700, 438); 
    glVertex2f(700, 450); 
    glVertex2f(0, 450);
    glEnd();
    glBegin(GL_LINES);
    glColor3ub(55, 55, 60); 
    glVertex2f(0, 447); 
    glVertex2f(700, 447); 
    glVertex2f(0, 441); 
    glVertex2f(700, 441);
    glColor3ub(180, 190, 200); 
    glVertex2f(0, 444); 
    glVertex2f(700, 444);
    glEnd();
    for(int i = 60; i <= 640; i += 95) {
        glBegin(GL_QUADS);
        glColor3ub(160, 165, 172); 
        glVertex2f(i - 12, 300); 
        glVertex2f(i + 12, 300); 
        glVertex2f(i + 12, 425); 
        glVertex2f(i - 12, 425);
        glColor3ub(120, 125, 132); 
        glVertex2f(i + 4, 300); 
        glVertex2f(i + 12, 300); 
        glVertex2f(i + 12, 425); 
        glVertex2f(i + 4, 425);
        glColor3ub(200, 205, 212); 
        glVertex2f(i - 12, 300); 
        glVertex2f(i - 6, 300); 
        glVertex2f(i - 6, 425); 
        glVertex2f(i - 12, 425);
        glColor3ub(145, 150, 158); 
        glVertex2f(i - 18, 425); 
        glVertex2f(i + 18, 425); 
        glVertex2f(i + 18, 435); 
        glVertex2f(i - 18, 435);
        glEnd();
    }
    glBegin(GL_LINES);
    glColor3ub(110, 115, 125); 
    glVertex2f(0, 433); 
    glVertex2f(700, 433);
    glEnd();
}

void drawMetroRail() {
    glPushMatrix(); 
    glTranslatef(city_metroX, 0.0f, 0.0f);
    glBegin(GL_QUADS);
    glColor3ub(232, 238, 245); 
    glVertex2f(35, 452); 
    glVertex2f(255, 452); 
    glVertex2f(255, 498); 
    glVertex2f(35, 498);
    glEnd();
    glBegin(GL_LINES);
    glColor3ub(160, 170, 180); 
    glVertex2f(255, 452); 
    glVertex2f(255, 498);
    glEnd();
    glBegin(GL_QUADS);
    glColor3ub(70, 78, 90); 
    glVertex2f(40, 490); 
    glVertex2f(252, 490); 
    glVertex2f(252, 498); 
    glVertex2f(40, 498);
    glColor3ub(0, 140, 220); 
    glVertex2f(35, 455); 
    glVertex2f(255, 455); 
    glVertex2f(255, 466); 
    glVertex2f(35, 466);
    glColor3ub(255, 80, 80); 
    glVertex2f(35, 467); 
    glVertex2f(255, 467); 
    glVertex2f(255, 470); 
    glVertex2f(35, 470);
    glColor3ub(45, 65, 90); 
    glVertex2f(50, 472); 
    glVertex2f(248, 472); 
    glVertex2f(248, 488); 
    glVertex2f(50, 488);
    glEnd();
    for(int i = 72; i <= 220; i += 28) {
        glBegin(GL_QUADS);
        glColor3ub(200, 210, 220); 
        glVertex2f(i, 472); 
        glVertex2f(i + 2, 472); 
        glVertex2f(i + 2, 488); 
        glVertex2f(i, 488);
        glEnd();
    }
    for(int i = 95; i <= 185; i += 60) {
        glBegin(GL_QUADS);
        glColor3ub(190, 200, 210); 
        glVertex2f(i, 455); 
        glVertex2f(i + 22, 455); 
        glVertex2f(i + 22, 492); 
        glVertex2f(i, 492);
        glColor3ub(70, 95, 120); 
        glVertex2f(i + 3, 473); 
        glVertex2f(i + 19, 473); 
        glVertex2f(i + 19, 487); 
        glVertex2f(i + 3, 487);
        glEnd();
        glBegin(GL_LINES);
        glColor3ub(130, 140, 150); 
        glVertex2f(i + 11, 455); 
        glVertex2f(i + 11, 492);
        glEnd();
    }
    glBegin(GL_QUADS);
    glColor3ub(255, 70, 70); 
    glVertex2f(38, 472); 
    glVertex2f(42, 472); 
    glVertex2f(42, 478); 
    glVertex2f(38, 478);
    glEnd();
    glBegin(GL_LINES);
    glColor3ub(120, 130, 140); 
    glVertex2f(35, 452); 
    glVertex2f(255, 452);
    glEnd();
    glPopMatrix();
}

void drawBigShip() {
    glPushMatrix(); 
    glTranslatef(city_shipX + 120.0f, 35.0f, 0.0f);
    glBegin(GL_POLYGON);
    if(city_isNight) {
        glColor3ub(15, 20, 40); 
    } else {
        glColor3ub(34, 42, 82);
    }
    glVertex2f(20, 88); 
    glVertex2f(55, 35); 
    glVertex2f(285, 35); 
    glVertex2f(292, 88); 
    glVertex2f(70, 88);
    glEnd();
    
    glBegin(GL_POLYGON);
    if(city_isNight) {
        glColor3ub(80, 10, 20);
    } else {
        glColor3ub(205, 24, 48);
    }
    glVertex2f(55, 35); 
    glVertex2f(285, 35); 
    glVertex2f(282, 12); 
    glVertex2f(75, 12);
    glEnd();
    
    glLineWidth(2.5f);
    glBegin(GL_LINE_STRIP);
    if(city_isNight) {
        glColor3ub(100, 120, 140);
    } else {
        glColor3ub(220, 220, 220);
    }
    glVertex2f(35, 70); 
    glVertex2f(80, 61); 
    glVertex2f(130, 56); 
    glVertex2f(185, 56); 
    glVertex2f(235, 60); 
    glVertex2f(282, 66);
    glEnd();
    glLineWidth(1.0f);
    
    glBegin(GL_POLYGON);
    if(city_isNight) {
        glColor3ub(40, 80, 100);
    } else {
        glColor3ub(153, 251, 255);
    }
    glVertex2f(38, 88); 
    glVertex2f(145, 88);
    if(city_isNight) {
        glColor3ub(100, 120, 140);
    } else {
        glColor3ub(255, 255, 255);
    }
    glVertex2f(125, 145); 
    glVertex2f(62, 145);
    glEnd();
    
    glBegin(GL_POLYGON);
    if(city_isNight) {
        glColor3ub(80, 10, 25);
    } else {
        glColor3ub(200, 20, 50);
    }
    glVertex2f(58, 145); 
    glVertex2f(128, 145); 
    glVertex2f(112, 162); 
    glVertex2f(72, 162);
    glEnd();
    
    glBegin(GL_QUADS);
    if(city_isNight) {
        glColor3ub(60, 70, 80);
    } else {
        glColor3ub(210, 210, 210);
    }
    glVertex2f(80, 162); 
    glVertex2f(112, 162); 
    glVertex2f(112, 175); 
    glVertex2f(80, 175);
    glEnd();
    
    glBegin(GL_LINE_LOOP);
    if(city_isNight) {
        glColor3ub(20, 20, 20);
    } else {
        glColor3ub(55, 55, 55);
    }
    glVertex2f(80, 162); 
    glVertex2f(112, 162); 
    glVertex2f(112, 175); 
    glVertex2f(80, 175);
    glEnd();
    
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    if(city_isNight) {
        glColor3ub(120, 130, 140);
    } else {
        glColor3ub(255, 255, 255);
    }
    glVertex2f(96, 175); 
    glVertex2f(96, 200); 
    glVertex2f(90, 200); 
    glVertex2f(102, 200);
    glEnd();
    glLineWidth(1.0f);
    
    glBegin(GL_QUADS);
    if(city_isNight) {
        glColor3ub(255, 220, 80);
    } else {
        glColor3ub(218, 237, 237);
    }
    glVertex2f(28, 88); 
    glVertex2f(78, 88); 
    glVertex2f(78, 107); 
    glVertex2f(28, 107);
    glEnd();
    
    glBegin(GL_LINE_LOOP);
    if(city_isNight) {
        glColor3ub(150, 100, 20);
    } else {
        glColor3ub(95, 95, 120);
    }
    glVertex2f(28, 88); 
    glVertex2f(78, 88); 
    glVertex2f(78, 107); 
    glVertex2f(28, 107);
    glEnd();
    
    glBegin(GL_LINES);
    if(city_isNight) {
        glColor3ub(150, 100, 20);
    } else {
        glColor3ub(95, 95, 120);
    }
    glVertex2f(53, 88); 
    glVertex2f(53, 107);
    glEnd();
    
    glBegin(GL_QUADS);
    if(city_isNight) {
        glColor3ub(255, 220, 80);
    } else {
        glColor3ub(218, 237, 237);
    }
    glVertex2f(170, 88); 
    glVertex2f(286, 88); 
    glVertex2f(280, 102); 
    glVertex2f(170, 102);
    glEnd();
    
    glBegin(GL_LINES);
    if(city_isNight) {
        glColor3ub(50, 60, 70);
    } else {
        glColor3ub(160, 160, 160);
    }
    glVertex2f(188, 88); 
    glVertex2f(188, 102); 
    glVertex2f(206, 88); 
    glVertex2f(206, 102);
    glVertex2f(224, 88); 
    glVertex2f(224, 102); 
    glVertex2f(242, 88); 
    glVertex2f(242, 102);
    glVertex2f(260, 88); 
    glVertex2f(260, 102);
    glEnd();

    if(city_isNight) {
        glColor3ub(255, 230, 80);
    } else {
        glColor3ub(240, 236, 210);
    }
    drawCityCircle(6, 6, 140, 72); 
    drawCityCircle(6, 6, 188, 62); 
    drawCityCircle(6, 6, 224, 62); 
    drawCityCircle(6, 6, 258, 62);

    glLineWidth(3.0f);
    glBegin(GL_LINES);
    if(city_isNight) {
        glColor3ub(15, 20, 30);
    } else {
        glColor3ub(34, 42, 82);
    }
    glVertex2f(260, 88); 
    glVertex2f(318, 152); 
    glVertex2f(246, 88); 
    glVertex2f(260, 88); 
    glVertex2f(282, 122); 
    glVertex2f(318, 152);
    glEnd();
    glLineWidth(1.2f);
    
    glBegin(GL_LINE_STRIP);
    if(city_isNight) {
        glColor3ub(60, 70, 80);
    } else {
        glColor3ub(190, 190, 190);
    }
    glVertex2f(318, 152); 
    glVertex2f(321, 135); 
    glVertex2f(323, 118); 
    glVertex2f(324, 100);
    glVertex2f(324, 82); 
    glVertex2f(323, 64); 
    glVertex2f(321, 46); 
    glVertex2f(319, 28);
    glEnd();
    
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    if(city_isNight) {
        glColor3ub(60, 90, 130);
    } else {
        glColor3ub(230, 240, 255);
    }
    glVertex2f(70, 10); 
    glVertex2f(330, 10); 
    glVertex2f(60, 5); 
    glVertex2f(340, 5); 
    glVertex2f(80, 0); 
    glVertex2f(310, 0);
    glEnd();
    glPopMatrix();
}

void drawCityRain() {
    if(city_isRaining == false) return;
    glColor3ub(200, 220, 255);
    glLineWidth(1.2f);
    glBegin(GL_LINES);
    for(int i = 0; i < CITY_MAX_RAIN; i++) {
        glVertex2f(city_rain[i].x, city_rain[i].y);
        glVertex2f(city_rain[i].x - 5, city_rain[i].y - 18);
    }
    glEnd();
    glLineWidth(1.0f);
}

// SCENE RENDER LOGIC
void renderCamping() {
    glPushMatrix();
    glScalef(700.0f / 1920.0f, 800.0f / 1080.0f, 1.0f);

    glBegin(GL_QUADS);
    setColorExplicit(60, 130, 220, 214, 35, 66, 5, 5, 40); 
    glVertex2f(0, 1080); 
    glVertex2f(1920, 1080);
    setColorExplicit(120, 180, 240, 255, 160, 40, 10, 30, 80); 
    glVertex2f(1920, 400); 
    glVertex2f(0, 400);
    glEnd();
    
    drawCampStars();

    if (currentState != TO_DAY) {
        if (nightFactor < 1.0f) {
            drawCampSun(sun1_X, sun1_Y);
        }
        if (nightFactor > 0.0f) {
            drawCampMoon(moon_X, moon_Y);
        }
    } else {
        drawCampSun(sun1_X, sun1_Y); 
        drawCampMoon(moon_X, moon_Y); 
        drawCampSun(sun2_X, sun2_Y); 
    }
    
    glPushMatrix();
    glTranslatef(bird_position, -bird_position * 0.05f, 0);
    drawCampBird(30, 835, bird_wings_position); 
    drawCampBird(50, 840, bird_wings_position);
    drawCampBird(70, 845, bird_wings_position); 
    drawCampBird(90, 860, bird_wings_position);
    drawCampBird(73, 865, bird_wings_position); 
    drawCampBird(63, 840, bird_wings_position);
    drawCampBird(80, 850, bird_wings_position);
    drawCampBird(60, 870, bird_wings_position);
    glPopMatrix();

    drawCampCloud(wrapX(300, 1.2f), 950, 1.2f);
    drawCampCloud(wrapX(800, 0.9f), 1000, 1.5f);
    drawCampCloud(wrapX(1300, 1.1f), 920, 1.0f);
    drawCampCloud(wrapX(1050, 1.3f), 900, 1.3f);
    drawCampCloud(wrapX(500, 1.4f), 850, 0.8f);

    if (flashAlpha > 0.0f) {
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(1.0f, 1.0f, 0.8f, flashAlpha * 0.7f);
        glBegin(GL_QUADS);
        glVertex2f(0, 400); 
        glVertex2f(1920, 400); 
        glVertex2f(1920, 1080); 
        glVertex2f(0, 1080);
        glEnd();
        glDisable(GL_BLEND);
    }

    drawRainbow();

    drawSmoothMountain(175, 400, 420, 585, 130, 150, 170);
    drawSmoothMountain(750, 400, 490, 510, 130, 150, 170);
    drawSmoothMountain(475, 400, 465, 420, 110, 130, 145);

    drawLineMountain(1450, 400, 480, 450, 60, 130, 60, 120, 220, 110);
    drawLineMountain(1150, 400, 380, 360, 40, 100, 40, 80, 180, 70);
    drawLineMountain(1750, 400, 350, 380, 40, 100, 40, 80, 180, 70);
    drawLineMountain(1350, 400, 320, 280, 25, 70, 25, 45, 120, 40);
    drawLineMountain(1850, 400, 250, 200, 25, 70, 25, 45, 120, 40);
    
    if (flashAlpha > 0.4f) {
        glEnable(GL_BLEND); 
        glLineWidth(4.0f); 
        glColor4f(1.0f, 1.0f, 1.0f, flashAlpha);
        glBegin(GL_LINE_STRIP);
        float curX = lightningX, curY = 1080.0f;
        glVertex2f(curX, curY);
        while (curY > 500.0f) {
            curX += (rand() % 60) - 30; 
            curY -= (rand() % 60) + 20; 
            glVertex2f(curX, curY);
        }
        glEnd();
        glLineWidth(1.0f); 
        glDisable(GL_BLEND);
    }

    drawPlacedWaterfall(1690, 390, 1.3f, 1.6f, waterfallAnimTime);

    drawWindmill(580, 557, 1.5f, 0.0f);
    drawWindmill(700, 537, 1.2f, 45.0f);

    drawFilledBezier(-100, 400, 250, 650, 650, 600, 1100, 400, 400, 45, 85, 45);
    drawFilledBezier(-50, 400, 300, 580, 700, 520, 1200, 400, 400, 65, 110, 60);

    drawPlacedCabin(380, 430, 1.2f);
    drawPlacedCabin(580, 515, 0.8f);

    float bgMaxSway = 1.0f;
    float fgMaxSway = bgMaxSway + 1.5f;
    float dynamicBgMaxSway = bgMaxSway + (4.0f * rainIntensity * rainTransition);

    for (int i = 0; i < 33; i++) {
        float x = 20 + i * 32;
        float base_y = 470 + sin(i * 0.2f) * 30 - (i * 1.5f);
        float scale = 0.6f + sin(i * 0.7f) * 0.2f;
        int r = 35 + sin(i) * 10, g = 80 + cos(i) * 15, b = 35 + sin(i * 2) * 10;
        float currentSway = dynamicBgMaxSway * sin(windPhase + x * 0.01f);
        if (i % 3 == 0) {
            drawBushyTree(x, base_y, scale * 1.1f, r, g + 10, b, currentSway);
        } else {
            drawPineTree(x, base_y, scale, r, g, b, 3 + (i % 3), currentSway);
        }
    }

    glBegin(GL_QUADS);
    setColorExplicit(65, 120, 170, 255, 143, 74, 10, 40, 90);
    glVertex2f(0, 400); 
    glVertex2f(1920, 400);
    setColorExplicit(45, 90, 145, 214, 104, 45, 5, 20, 60);
    glVertex2f(1920, 275); 
    glVertex2f(0, 275);
    glVertex2f(0, 275); 
    glVertex2f(1920, 275);
    setColorExplicit(25, 60, 110, 160, 60, 20, 2, 10, 30);
    glVertex2f(1920, 150); 
    glVertex2f(0, 150);
    glEnd();

    drawWaterRipplesAnimated(rippleAnimTime);

    float distFromCenter = fabs(camp_shipX - 960.0f);
    float shipScale = max(0.3f, 1.3f - (distFromCenter / 1160.0f) * 0.9f);
    float shipY = 320.0f + sin(animTime * 2.0f) * 3.0f;
    
    glPushMatrix();
    glTranslatef(camp_shipX, shipY, 0.0f);
    if (shipSpeedMultiplier < 0) {
        glScalef(-1.0f, 1.0f, 1.0f);
    }
    glTranslatef(-camp_shipX, -shipY, 0.0f);
    drawCruiserBoat(camp_shipX, shipY, shipScale);
    glPopMatrix();

    setColorExplicit(100, 135, 55, 153, 46, 28, 10, 35, 50);
    glBegin(GL_POLYGON);
    glVertex2f(0, 0); 
    glVertex2f(0, 250); 
    glVertex2f(400, 220); 
    glVertex2f(900, 250);
    glVertex2f(1100, 200); 
    glVertex2f(1200, 180); 
    glVertex2f(1300, 220); 
    glVertex2f(1400, 200);
    glVertex2f(1650, 220); 
    glVertex2f(1920, 280); 
    glVertex2f(1920, 0);
    glEnd();

    setColorExplicit(20, 60, 100, 90, 20, 20, 5, 15, 30);
    glBegin(GL_POLYGON);
    glVertex2f(300, 0); 
    glVertex2f(500, 100); 
    glVertex2f(900, 50); 
    glVertex2f(1000, 0);
    glEnd();

    setTintedColor(35, 65, 35);
    drawCampEllipse(200 + 20, 250 - 5, 80 * 1.1f, 40 * 0.8f, 30); 
    drawChunkyRock(200, 250, 80, 40, 140, 130, 120);
    drawCampEllipse(150 + 15, 220 - 5, 60 * 1.1f, 30 * 0.8f, 30); 
    drawChunkyRock(150, 220, 60, 30, 120, 110, 100);
    drawCampEllipse(1200 + 25, 230 - 5, 100 * 1.1f, 45 * 0.8f, 30); 
    drawChunkyRock(1200, 230, 100, 45, 130, 120, 110);
    drawCampEllipse(1350 + 15, 210 - 5, 70 * 1.1f, 35 * 0.8f, 30); 
    drawChunkyRock(1350, 210, 70, 35, 150, 140, 130);
    drawCampEllipse(1700 + 30, 260 - 5, 120 * 1.1f, 60 * 0.8f, 30); 
    drawChunkyRock(1700, 260, 120, 60, 140, 125, 115);
    drawCampEllipse(1850 + 20, 230 - 5, 90 * 1.1f, 50 * 0.8f, 30); 
    drawChunkyRock(1850, 230, 90, 50, 110, 100, 90);

    setTintedColor(20, 50, 90);
    drawCampEllipse(400 + 15, 50 - 5, 60 * 1.1f, 30 * 0.8f, 30); 
    drawChunkyRock(400, 50, 60, 30, 100, 95, 90);
    drawCampEllipse(600 + 20, 20 - 5, 80 * 1.1f, 40 * 0.8f, 30); 
    drawChunkyRock(600, 20, 80, 40, 120, 115, 110);

    drawCampfire(850, 120, 1.2f);
    drawTent(300, 140, 1.0f);
    drawStump(650, 100, 1.0f);
    drawStump(1100, 110, 1.0f);

    float dynamicFgMaxSway = fgMaxSway + (4.0f * rainIntensity * rainTransition);
    drawPineTree(80, 50, 3.5f, 35, 75, 30, 6, dynamicFgMaxSway * sin(windPhase + 80 * 0.01f));
    drawPineTree(-20, 20, 4.5f, 25, 60, 20, 7, dynamicFgMaxSway * sin(windPhase - 20 * 0.01f));
    drawPineTree(1750, 80, 3.0f, 35, 75, 30, 6, dynamicFgMaxSway * sin(windPhase + 1750 * 0.01f));
    drawPineTree(1880, 10, 4.0f, 25, 60, 20, 7, dynamicFgMaxSway * sin(windPhase + 1880 * 0.01f));
    
    drawCampRain();
    glPopMatrix();
}

void renderCity() {
    drawCitySky();
    drawSunAndClouds();
    drawMountains();

    glPushMatrix();
    glTranslatef(city_vehicleMove, 0, 0);
    drawBus();
    glPopMatrix();

    glPushMatrix();
    glTranslatef(-city_vehicleMove, 0, 0);
    drawBus2();
    glPopMatrix();

    glPushMatrix();
    glTranslatef(city_vehicleMove, 0, 0);
    drawCar2();
    glPopMatrix();

    drawTrafficLight();
    drawAllBuildings();
    drawMetroBridge();
    drawMetroRail();
    drawLampPost();
    drawBigShip();
    drawFourTrees();
    drawCityRain();
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    if (isTransitioning) {
        if (activeScene == 1) {
            glPushMatrix();
            glTranslatef(transitionOffset, 0, 0);
            renderCamping();
            glPopMatrix();

            glPushMatrix();
            glTranslatef(transitionOffset + 700.0f, 0, 0);
            renderCity();
            glPopMatrix();
        } else {
            glPushMatrix();
            glTranslatef(transitionOffset, 0, 0);
            renderCity();
            glPopMatrix();

            glPushMatrix();
            glTranslatef(transitionOffset + 700.0f, 0, 0);
            renderCamping();
            glPopMatrix();
        }
    } else {
        if (activeScene == 1) {
            renderCamping();
        } else {
            renderCity();
        }
    }

    glutSwapBuffers();
}

// UPDATE LOGIC
void campUpdate() {
    animTime += 0.02f;
    camp_shipX += shipSpeedBase * shipSpeedMultiplier;
    
    if (camp_shipX > 2500.0f) {
        camp_shipX = -500.0f;
    } else if (camp_shipX < -500.0f) {
        camp_shipX = 2500.0f;
    }
    
    if (camp_isRaining) {
        if (rainTransition < 1.0f) {
            rainTransition += 0.005f;
        }
    } else {
        if (rainTransition > 0.0f) {
            rainTransition -= 0.005f;
        }
    }
    
    if (wasRaining && !camp_isRaining) {
        rainbowTimer = 5.0f;
    }
    wasRaining = camp_isRaining;
    
    if (rainbowTimer > 0.0f) {
        rainbowTimer -= 0.016f;
    }
    
    float stormRatio = rainIntensity * rainTransition;
    bird_position += 1.5f - (0.8f * (rainIntensity/3.0f) * rainTransition);
    if (bird_position > 2500.0f) {
        bird_position = -200.0f;
    }

    birdWingPhase += (20.0f + 15.0f * stormRatio) * 0.02f;
    bird_wings_position = sin(birdWingPhase) * 3.0f;
    rippleAnimTime += 0.02f * (1.0f + (1.5f * stormRatio));

    float targetWaterfallSpeed = userWaterfallSpeed + (stormRatio * 1.0f);
    currentWaterfallSpeed += (targetWaterfallSpeed - currentWaterfallSpeed) * 0.02f;
    waterfallAnimTime += 0.02f * currentWaterfallSpeed;

    float targetWindmillSpeed = userWindmillSpeed + (stormRatio * 1.5f);
    currentWindmillSpeed += (targetWindmillSpeed - currentWindmillSpeed) * 0.02f; 
    windmillAngle -= currentWindmillSpeed * 10.0f * 0.02f;
    windPhase += currentWindmillSpeed * 0.4f * 0.02f;

    float transitionSpeed = 0.005f;
    if (currentState == TO_SUNSET) {
        sunsetFactor += transitionSpeed;
        if (nightFactor > 0) {
            nightFactor -= transitionSpeed;
        }
        if (sunsetFactor >= 1.0f) { 
            sunsetFactor = 1.0f; 
            nightFactor = 0.0f; 
            currentState = SUNSET; 
            playMusic();
        }
        sun1_X = 1600.0f + 80.0f * sunsetFactor; 
        sun1_Y = 900.0f - 180.0f * sunsetFactor; 
        moon_Y += 2.0f; 
    } else if (currentState == TO_NIGHT) {
        nightFactor += transitionSpeed;
        if (sunsetFactor > 0) {
            sunsetFactor -= transitionSpeed;
        }
        if (nightFactor >= 1.0f) { 
            nightFactor = 1.0f; 
            sunsetFactor = 0.0f; 
            currentState = NIGHT; 
            playMusic();
        }
        sun1_Y -= 2.0f; 
        moon_X = 1400.0f + 80.0f * nightFactor; 
        moon_Y = 1100.0f - 180.0f * nightFactor; 
    } else if (currentState == TO_DAY) {
        if (nightFactor > 0) {
            nightFactor -= transitionSpeed;
        }
        if (sunsetFactor > 0) {
            sunsetFactor -= transitionSpeed;
        }
        float dayProgress = 1.0f - max(nightFactor, sunsetFactor);
        if (nightFactor <= 0.0f && sunsetFactor <= 0.0f) {
            nightFactor = 0.0f; 
            sunsetFactor = 0.0f; 
            currentState = DAY; 
            sun1_X = 1600.0f; 
            sun1_Y = 900.0f; 
            playMusic();
        } else {
            sun1_Y -= 2.0f; 
            moon_Y += 2.0f;
            sun2_X = 2000.0f - 400.0f * dayProgress; 
            sun2_Y = 500.0f + 400.0f * dayProgress;
        }
    }
    
    if (rainTransition > 0.0f) {
        for(int i = 0; i < CAMP_NUM_DROPS; i++) {
            camp_rainY[i] -= camp_rainSpeed[i] * rainIntensity;
            camp_rainX[i] -= (camp_rainSpeed[i] * 0.2f) * rainIntensity; 
            if(camp_rainY[i] < -50.0f) {
                camp_rainY[i] = 900.0f + rand() % 200; 
                camp_rainX[i] = (rand() % 2500) - 200;
            }
        }
        lightningTimer -= 0.016f;
        if (lightningTimer <= 0.0f) {
            flashAlpha = 1.0f; lightningTimer = 10.0f + (rand() % 500) / 100.0f; lightningX = (rand() % 2 == 0) ? 250 : 750;
        }
    }
    if (flashAlpha > 0.0f) {
        flashAlpha -= 0.03f;
        if (flashAlpha < 0.0f) {
            flashAlpha = 0.0f;
        }
    }
}

void cityUpdate() {
    if(city_vehicleMoveFlag == 1) {
        city_vehicleMove += city_vehicleSpeed;
        if(city_vehicleMove > 800) {
            city_vehicleMove = -800;
        }
    }
    if(city_metroMoveFlag == 1) {
        city_metroX += city_metroSpeed;
        if(city_metroX >= 800) {
            city_metroX = -300.0f;
        }
    }
    if(city_shipMoveFlag == 1) {
        city_shipX -= city_shipSpeed;
        if(city_shipX <= -500.0f) {
            city_shipX = 800.0f;
        }
    } else {
        city_shipX = 0.0f; 
    }
    city_p += 0.5f;
    if(city_p > 800) {
        city_p = -300;
    }

    if(city_isRaining) {
        for(int i = 0; i < CITY_MAX_RAIN; i++) {
            city_rain[i].y -= city_rain[i].speed;
            city_rain[i].x -= 1.0f;
            if(city_rain[i].y < 0) {
                city_rain[i].y = 800;
                city_rain[i].x = rand() % 800;
            }
        }
    }
}

void updateAnim(int value) {
    if (isTransitioning) {
        transitionOffset -= 7.0f; 
        if (transitionOffset <= -700.0f) {
            isTransitioning = false;
            transitionOffset = 0.0f;
            activeScene = (activeScene == 1) ? 2 : 1;
            animPaused = false;
            playMusic();
        }
    } else if (!animPaused) {
        if (activeScene == 1) campUpdate();
        else cityUpdate();
    }
    
    glutPostRedisplay();
    glutTimerFunc(16, updateAnim, 0);
}

// KEYBOARD & INIT
void handleKeyboard(unsigned char key, int x, int y) {
    if (key == 'c' && !isTransitioning) {
        isTransitioning = true;
        transitionOffset = 0.0f;
        animPaused = true;
        if (activeScene == 1) {
            resetCity();
        } else {
            resetCamp();
        }
        return;
    }
    
    if (key == 'm') { 
        isMuted = !isMuted; 
        playMusic(); 
        return;
    }

    if (isTransitioning) {
        return;
    }

    if (activeScene == 1) {
        switch(key) {
            case '1': 
            shipSpeedMultiplier += 0.5f; 
            break;
            case '2': 
            shipSpeedMultiplier -= 0.5f; 
            break;
            case '3': 
            userWaterfallSpeed += 0.5f; 
            if (userWaterfallSpeed > 5.0f) {
                userWaterfallSpeed = 5.0f;
            }
            break;
            case '4': 
            userWaterfallSpeed -= 0.5f; 
            if (userWaterfallSpeed < 0.1f) {
                userWaterfallSpeed = 0.1f;
            }
            break;
            case '[': 
            userWindmillSpeed += 0.5f; 
            if (userWindmillSpeed > 7.0f) {
                userWindmillSpeed = 7.0f;
            }
            break;
            case ']': 
            userWindmillSpeed -= 0.5f; 
            if (userWindmillSpeed < 0.1f) {
                userWindmillSpeed = 0.1f;
            }
            break;
            case '5': 
            if (currentState != DAY && currentState != TO_DAY) { 
                currentState = TO_DAY; 
                playMusic(); 
            } 
            break;
            case '6': 
            if (currentState != SUNSET && currentState != TO_SUNSET) { 
                currentState = TO_SUNSET; 
                playMusic(); 
            } 
            break;
            case '7': if (currentState != NIGHT && currentState != TO_NIGHT) { 
                currentState = TO_NIGHT; 
                playMusic(); 
            } 
            break;
            case '8': 
            camp_isRaining = !camp_isRaining; 
            playMusic(); 
            break;
            case '9': 
            rainIntensity = min(3.0f, rainIntensity + 0.3f); 
            break;
            case '0': 
            rainIntensity = max(0.3f, rainIntensity - 0.3f); 
            break;
        }
    } else {
        switch(key) {
            case 'a': 
            city_shipMoveFlag = 1; 
            break;
            case 'y': 
            city_shipSpeed += 1.0f; 
            break;
            case 'u': 
            city_shipSpeed -= 1.0f; 
            break;
            case 't': 
            city_metroMoveFlag = 1; 
            break;
            case 'r': 
            city_metroMoveFlag = 0; 
            break;
            case 'o': 
            city_metroSpeed += 1.0f; 
            break;
            case 'l': 
            city_metroSpeed = max(0.0f, city_metroSpeed - 1.0f); 
            break;
            case 'z': 
            city_vehicleMoveFlag = 1; 
            break;
            case 'x': 
            city_vehicleMoveFlag = 0; 
            break;
            case 'i': 
            city_vehicleSpeed += 0.2f; 
            break; 
            case 'k': 
            city_vehicleSpeed = max(0.0f, city_vehicleSpeed - 0.2f); 
            break;
            case 'n': 
            city_isNight = true; 
            playMusic(); 
            break;
            case 'd': 
            city_isNight = false; 
            playMusic(); 
            break;
            case 'q': 
            city_isRaining = true; 
            playMusic(); 
            break;
            case 'w': 
            city_isRaining = false; 
            playMusic(); 
            break;
        }
    }
}

void printControls() {
    cout << "\n=============================================" << endl;
    cout << "           SCENE TRANSITION CONTROLS           " << endl;
    cout << "=============================================" << endl;
    cout << "c     : Transition to Next Scene (Panoramic Slide)" << endl;
    cout << "m     : Toggle Background Audio Mute" << endl;
    cout << "\n=== CAMPING SCENE CONTROLS (Active in Camp Site Scenario) ===" << endl;
    cout << "1/2   : Ship Speed +/-" << endl;
    cout << "3/4   : Waterfall Speed +/-" << endl;
    cout << "[/]   : Windmill Speed +/-" << endl;
    cout << "5/6/7 : Sunrise / Sunset / Night" << endl;
    cout << "8     : Toggle Rain / Storm" << endl;
    cout << "9/0   : Storm Intensity +/-" << endl;
    cout << "\n=== CITY SCENE CONTROLS (Active in City Scenario) ===" << endl;
    cout << "a     : Start Ship" << endl;
    cout << "y/u   : Ship Speed +/-" << endl;
    cout << "t/r   : Metro Start/Stop" << endl;
    cout << "o/l   : Metro Speed +/-" << endl;
    cout << "z/x   : Vehicles Start/Stop" << endl;
    cout << "i/k   : Vehicles Speed +/-" << endl;
    cout << "n/d   : Night / Day" << endl;
    cout << "q/w   : Rain Start / Stop" << endl;
    cout << "=============================================\n" << endl;
}

void myInit() {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, 700, 0, 800, -10.0, 10.0);
    
    for(int i = 0; i < CITY_MAX_RAIN; i++) {
        city_rain[i].x = rand() % 700;
        city_rain[i].y = rand() % 800;
        city_rain[i].speed = 4 + rand() % 5;
    }
    
    for(int i = 0; i < CAMP_NUM_DROPS; i++) {
        camp_rainX[i] = (rand() % 2500) - 200;
        camp_rainY[i] = rand() % 1000;
        camp_rainSpeed[i] = 15.0f + (rand() % 15);
    }
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);

    int windowWidth = 1450;
    int windowHeight = 750;
    glutInitWindowSize(windowWidth, windowHeight);

    int screenWidth = glutGet(GLUT_SCREEN_WIDTH);
    int screenHeight = glutGet(GLUT_SCREEN_HEIGHT);
    glutInitWindowPosition((screenWidth - windowWidth) / 2, (screenHeight - windowHeight) / 2);
    glutCreateWindow("Interactive Animated Natural Outdoor Campsite Scenario and Smart City Traffic Simulation Scenerio");

    myInit();
    playMusic();
    printControls();

    glutDisplayFunc(display);
    glutKeyboardFunc(handleKeyboard);
    glutTimerFunc(16, updateAnim, 0);

    glutMainLoop();
    return 0;
}