/*
 * ============================================================================
 *  MARS KESIF ARACI (ROVER) VE KIZIL GEZEGEN USSU - 3B OPENGL SAHNESI
 * ============================================================================
 *  Teknolojiler : C / OpenGL (Standart GLUT + GLU - FreeGLUT uyumlu)
 *  Derleme (Win): gcc mars_rover.c -o mars_rover.exe -Wall -Wextra -lfreeglut -lopengl32 -lglu32 -lm
 *  Derleme (Lin): gcc mars_rover.c -o mars_rover -Wall -Wextra -lglut -lGL -lGLU -lm
 * ============================================================================
 */

#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define PI          3.14159265358979323846f
#define DEG2RAD     (PI / 180.0f)
#define ARENA_LIMIT 36.0f
#define TERRAIN_H   64.0f
#define TERRAIN_DIV 80
#define WHEEL_R     0.48f
#define STAR_COUNT  180

/* ============================================================================
 * 1. SAHNE DURUMU VE SABIT CEVRE VERILERI
 * ============================================================================ */
typedef struct {
    float x, z, yaw, speed, wheelSpin, steerAngle;
    float mastYaw, armBaseYaw, armPitch, gripperOpen, panelAngle, radarAngle;
    int panelsDeployed, radarActive, laserActive;
    int lightSunOn, lightSpotOn, lightBeaconOn, nightMode;
    int cameraMode, demoMode, showHUD;
    float camYaw, camPitch, camDist, animTime;
} SceneState;

static SceneState g;
static GLUquadric *gQuad = NULL;
static int gWinW = 1280, gWinH = 760, gDrag = 0, gLastX = 0, gLastY = 0;
static unsigned char gKey[256];
static int gSpec[4]; /* 0:Sol, 1:Sag, 2:Yukari, 3:Asagi */
static float gStars[STAR_COUNT][4]; /* x, y, z, parlaklik */

static const float gCraters[][4] = {
    { 11.0f,-8.0f,3.6f,0.28f}, { -7.5f,13.5f,4.4f,0.34f}, { 18.0f,15.0f,5.2f,0.40f},
    {-21.0f, 6.0f,3.9f,0.30f}, {  4.0f,-22.0f,4.8f,0.36f}, { 24.0f,-19.0f,6.0f,0.45f}
};
static const float gRocks[][4] = {
    {  6.5f,  5.0f,0.75f,0.55f}, {  7.4f,  4.4f,0.42f,0.35f}, { -5.5f, -6.0f,0.65f,0.48f},
    { 14.5f,  2.5f,1.10f,0.80f}, {-11.5f,  8.0f,0.90f,0.65f}, {  2.0f, 15.5f,0.85f,0.58f},
    { -4.0f,-17.0f,1.25f,0.90f}, { 19.0f, -6.5f,1.05f,0.72f}, {-18.0f,-20.0f,1.40f,0.95f},
    { 10.0f, 21.0f,1.15f,0.78f}
};
static const float BASE_X = -15.0f, BASE_Z = -14.0f;
static const float BEACON_X = -10.5f, BEACON_Y = 7.4f, BEACON_Z = -11.5f;

/* ============================================================================
 * 2. YARDIMCI GEOMETRI, MATERYAL VE METIN FONKSIYONLARI
 * ============================================================================ */
static float clampf(float v, float lo, float hi) {
    return (v < lo) ? lo : ((v > hi) ? hi : v);
}

static void resetState(void) {
    SceneState init = {
        0.0f, 2.0f, 20.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 20.0f, 24.0f, 82.0f, 0.0f,
        1, 1, 0,
        1, 1, 1, 0,
        0, 0, 1,
        38.0f, 24.0f, 11.5f, g.animTime
    };
    g = init;
}

static void initStars(void) {
    unsigned int seed = 20261220u;
    int i;
    for (i = 0; i < STAR_COUNT; ++i) {
        float th, ph;
        seed = seed * 1664525u + 1013904223u;
        th = ((float)(seed & 0xFFFFu) / 65535.0f) * 2.0f * PI;
        seed = seed * 1664525u + 1013904223u;
        ph = 0.14f + ((float)(seed & 0xFFFFu) / 65535.0f) * (PI * 0.42f);
        seed = seed * 1664525u + 1013904223u;
        gStars[i][0] = 95.0f * cosf(ph) * cosf(th);
        gStars[i][1] = 95.0f * sinf(ph);
        gStars[i][2] = 95.0f * cosf(ph) * sinf(th);
        gStars[i][3] = 0.55f + 0.45f * ((float)(seed & 0xFFFFu) / 65535.0f);
    }
}

static void setMatEm(float r, float gr, float b, float spec, float shine,
                     float er, float eg, float eb) {
    GLfloat amb[4] = { r * 0.35f, gr * 0.35f, b * 0.35f, 1.0f };
    GLfloat dif[4] = { r, gr, b, 1.0f };
    GLfloat spe[4] = { spec, spec, spec, 1.0f };
    GLfloat emi[4] = { er, eg, eb, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, amb);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, dif);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, spe);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shine);
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emi);
}

static void setMat(float r, float gr, float b, float spec, float shine) {
    setMatEm(r, gr, b, spec, shine, 0.0f, 0.0f, 0.0f);
}

static void drawBox(float x, float y, float z, float sx, float sy, float sz) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(sx, sy, sz);
    glutSolidCube(1.0);
    glPopMatrix();
}

static void drawSphere(float x, float y, float z, float r, int sl) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glutSolidSphere(r, sl, sl);
    glPopMatrix();
}

/* Z ekseni boyunca kapali silindir (gluCylinder + iki ucta gluDisk) */
static void drawCyl(float r0, float r1, float len, int sl) {
    gluCylinder(gQuad, r0, r1, len, sl, 1);
    glPushMatrix(); glRotatef(180.0f, 1.0f, 0.0f, 0.0f); gluDisk(gQuad, 0.0, r0, sl, 1); glPopMatrix();
    glPushMatrix(); glTranslatef(0.0f, 0.0f, len);       gluDisk(gQuad, 0.0, r1, sl, 1); glPopMatrix();
}

static void drawVertCyl(float x, float y, float z, float r0, float r1, float len, int sl) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    drawCyl(r0, r1, len, sl);
    glPopMatrix();
}

static void drawText(float x, float y, void *font, const char *s) {
    glRasterPos2f(x, y);
    while (*s) glutBitmapCharacter(font, *s++);
}

/* ============================================================================
 * 3. COKLU AYDINLATMA VE ATMOSFER (3 BAGIMSIZ ISIK + GL_FOG)
 * ============================================================================ */
static void setupLighting(void) {
    GLfloat skyDay[4] = {0.74f, 0.42f, 0.27f, 1.0f}, skyNgt[4] = {0.04f, 0.06f, 0.13f, 1.0f};
    GLfloat ambDay[4] = {0.18f, 0.12f, 0.10f, 1.0f}, ambNgt[4] = {0.07f, 0.08f, 0.14f, 1.0f};
    GLfloat *sky = g.nightMode ? skyNgt : skyDay;

    glClearColor(sky[0], sky[1], sky[2], 1.0f);
    glFogfv(GL_FOG_COLOR, sky);
    glFogf(GL_FOG_DENSITY, g.nightMode ? 0.014f : 0.010f);
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, g.nightMode ? ambNgt : ambDay);

    /* GL_LIGHT0: Mars Gunesi (yonlu isik, w = 0) */
    if (g.lightSunOn) {
        GLfloat pos[4]  = {0.55f, 0.72f, 0.42f, 0.0f};
        GLfloat aD[4]   = {0.24f, 0.15f, 0.12f, 1.0f}, aN[4] = {0.05f, 0.07f, 0.13f, 1.0f};
        GLfloat dD[4]   = {1.00f, 0.86f, 0.70f, 1.0f}, dN[4] = {0.22f, 0.28f, 0.46f, 1.0f};
        GLfloat sD[4]   = {1.00f, 0.92f, 0.80f, 1.0f}, sN[4] = {0.28f, 0.34f, 0.52f, 1.0f};
        glEnable(GL_LIGHT0);
        glLightfv(GL_LIGHT0, GL_POSITION, pos);
        glLightfv(GL_LIGHT0, GL_AMBIENT,  g.nightMode ? aN : aD);
        glLightfv(GL_LIGHT0, GL_DIFFUSE,  g.nightMode ? dN : dD);
        glLightfv(GL_LIGHT0, GL_SPECULAR, g.nightMode ? sN : sD);
    } else glDisable(GL_LIGHT0);

    /* GL_LIGHT1: Rover On Spot Fari (aracla birlikte hareket edip doner) */
    if (g.lightSpotOn) {
        float r = g.yaw * DEG2RAD, dx = sinf(r), dz = cosf(r);
        GLfloat pos[4] = {g.x + dx * 1.48f, 1.20f, g.z + dz * 1.48f, 1.0f};
        GLfloat dir[3] = {dx, -0.24f, dz};
        GLfloat amb[4] = {0.03f, 0.03f, 0.03f, 1.0f};
        GLfloat dif[4] = {1.00f, 0.97f, 0.86f, 1.0f};
        GLfloat spe[4] = {1.00f, 1.00f, 0.95f, 1.0f};
        glEnable(GL_LIGHT1);
        glLightfv(GL_LIGHT1, GL_POSITION, pos);
        glLightfv(GL_LIGHT1, GL_SPOT_DIRECTION, dir);
        glLightfv(GL_LIGHT1, GL_AMBIENT, amb);
        glLightfv(GL_LIGHT1, GL_DIFFUSE, dif);
        glLightfv(GL_LIGHT1, GL_SPECULAR, spe);
        glLightf(GL_LIGHT1, GL_SPOT_CUTOFF, 34.0f);
        glLightf(GL_LIGHT1, GL_SPOT_EXPONENT, 9.0f);
        glLightf(GL_LIGHT1, GL_CONSTANT_ATTENUATION, 0.9f);
        glLightf(GL_LIGHT1, GL_LINEAR_ATTENUATION, 0.025f);
        glLightf(GL_LIGHT1, GL_QUADRATIC_ATTENUATION, 0.003f);
    } else glDisable(GL_LIGHT1);

    /* GL_LIGHT2: Mars Ussu Sinyal Feneri (nabizli camgobegi nokta isik) */
    if (g.lightBeaconOn) {
        float p = 0.45f + 0.55f * (0.5f + 0.5f * sinf(g.animTime * 4.2f));
        GLfloat pos[4] = {BEACON_X, BEACON_Y, BEACON_Z, 1.0f};
        GLfloat amb[4] = {0.02f * p, 0.10f * p, 0.14f * p, 1.0f};
        GLfloat dif[4] = {0.15f * p, 0.88f * p, 1.00f * p, 1.0f};
        GLfloat spe[4] = {0.40f * p, 0.95f * p, 1.00f * p, 1.0f};
        glEnable(GL_LIGHT2);
        glLightfv(GL_LIGHT2, GL_POSITION, pos);
        glLightfv(GL_LIGHT2, GL_AMBIENT, amb);
        glLightfv(GL_LIGHT2, GL_DIFFUSE, dif);
        glLightfv(GL_LIGHT2, GL_SPECULAR, spe);
        glLightf(GL_LIGHT2, GL_CONSTANT_ATTENUATION, 0.8f);
        glLightf(GL_LIGHT2, GL_LINEAR_ATTENUATION, 0.045f);
        glLightf(GL_LIGHT2, GL_QUADRATIC_ATTENUATION, 0.0045f);
    } else glDisable(GL_LIGHT2);
}

/* ============================================================================
 * 4. ARKA PLAN VE CEVRE (GOKYUZU, ZEMIN, KRATER, DAGLAR VE MARS USSU)
 * ============================================================================ */
static void drawEnvironment(void) {
    int i, ix, iz;
    float step = (2.0f * TERRAIN_H) / (float)TERRAIN_DIV;
    float pulse = 0.45f + 0.55f * (0.5f + 0.5f * sinf(g.animTime * 4.2f));
    float winGlow = g.nightMode ? 0.85f : 0.25f;

    /* Yildizlar, Gunes diski ve Phobos/Deimos uydulari */
    glDisable(GL_LIGHTING); glDisable(GL_FOG);
    glPointSize(2.0f);
    glBegin(GL_POINTS);
    for (i = 0; i < STAR_COUNT; ++i) {
        float b = gStars[i][3] * (g.nightMode ? 1.0f : 0.28f);
        glColor3f(b, b * 0.96f, b);
        glVertex3f(gStars[i][0], gStars[i][1], gStars[i][2]);
    }
    glEnd();
    glEnable(GL_LIGHTING);

    if (!g.nightMode && g.lightSunOn) {
        setMatEm(1.0f, 0.92f, 0.72f, 0.0f, 1.0f, 1.0f, 0.86f, 0.58f);
        drawSphere(44.0f, 56.0f, 34.0f, 4.2f, 22);
    }
    glPushMatrix(); glRotatef(g.animTime * 2.2f, 0.0f, 1.0f, 0.0f);
    glTranslatef(-48.0f, 34.0f, -52.0f); glScalef(1.25f, 0.92f, 1.0f);
    setMatEm(0.76f, 0.70f, 0.65f, 0.15f, 8.0f, 0.08f, 0.07f, 0.06f);
    glutSolidSphere(2.4, 16, 16); glPopMatrix();

    glPushMatrix(); glRotatef(-g.animTime * 1.1f, 0.0f, 1.0f, 0.0f);
    setMatEm(0.68f, 0.66f, 0.64f, 0.15f, 8.0f, 0.05f, 0.05f, 0.06f);
    drawSphere(56.0f, 42.0f, -44.0f, 1.3f, 14); glPopMatrix();
    glEnable(GL_FOG);

    /* Yuksek segmentli Mars zemini (spot isigin net gorunmesi icin) */
    setMat(0.66f, 0.28f, 0.16f, 0.08f, 10.0f);
    glNormal3f(0.0f, 1.0f, 0.0f);
    for (iz = 0; iz < TERRAIN_DIV; ++iz) {
        float z0 = -TERRAIN_H + iz * step, z1 = z0 + step;
        glBegin(GL_QUAD_STRIP);
        for (ix = 0; ix <= TERRAIN_DIV; ++ix) {
            float x = -TERRAIN_H + ix * step;
            glVertex3f(x, 0.0f, z0); glVertex3f(x, 0.0f, z1);
        }
        glEnd();
    }

    /* Zemin kesif kilavuz izgarasi (GL_LINES) */
    glDisable(GL_LIGHTING);
    glColor3f(g.nightMode ? 0.16f : 0.54f, g.nightMode ? 0.22f : 0.24f, g.nightMode ? 0.30f : 0.14f);
    glBegin(GL_LINES);
    for (i = -36; i <= 36; i += 6) {
        glVertex3f((float)i, 0.015f, -36.0f); glVertex3f((float)i, 0.015f, 36.0f);
        glVertex3f(-36.0f, 0.015f, (float)i); glVertex3f( 36.0f, 0.015f, (float)i);
    }
    glEnd();
    glEnable(GL_LIGHTING);

    /* 6 Krater, 10 Kaya ve 18 Ufuk Dagi */
    for (i = 0; i < (int)(sizeof(gCraters) / sizeof(gCraters[0])); ++i) {
        glPushMatrix();
        glTranslatef(gCraters[i][0], 0.02f, gCraters[i][1]);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        setMat(0.42f, 0.17f, 0.10f, 0.05f, 6.0f);
        gluDisk(gQuad, 0.0, gCraters[i][2] * 0.78f, 22, 1);
        setMat(0.72f, 0.33f, 0.19f, 0.06f, 8.0f);
        gluCylinder(gQuad, gCraters[i][2], gCraters[i][2] * 0.80f, gCraters[i][3], 22, 1);
        glPopMatrix();
    }
    setMat(0.50f, 0.24f, 0.15f, 0.10f, 12.0f);
    for (i = 0; i < (int)(sizeof(gRocks) / sizeof(gRocks[0])); ++i) {
        glPushMatrix();
        glTranslatef(gRocks[i][0], gRocks[i][3] * 0.36f, gRocks[i][1]);
        glRotatef((float)(i * 37), 0.0f, 1.0f, 0.0f);
        glScalef(gRocks[i][2], gRocks[i][3], gRocks[i][2] * 0.82f);
        glutSolidSphere(1.0, 10, 8);
        glPopMatrix();
    }
    setMat(0.52f, 0.22f, 0.13f, 0.05f, 6.0f);
    for (i = 0; i < 18; ++i) {
        float ang = (float)i * (2.0f * PI / 18.0f), d = 54.0f + (float)((i * 7) % 6);
        glPushMatrix();
        glTranslatef(cosf(ang) * d, -0.2f, sinf(ang) * d);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        glutSolidCone(7.5 + (i * 5) % 6, 6.5 + (i * 11) % 9, 12, 2);
        glPopMatrix();
    }

    /* Mars Ussu: platform, yasam kubbesi, 6 pencere, tunel ve gunes paneli */
    glPushMatrix();
    glTranslatef(BASE_X, 0.0f, BASE_Z);
    setMat(0.45f, 0.44f, 0.46f, 0.20f, 20.0f);
    drawVertCyl(0.0f, 0.0f, 0.0f, 4.6f, 4.4f, 0.55f, 26);

    setMat(0.86f, 0.87f, 0.90f, 0.45f, 42.0f);
    glPushMatrix(); glTranslatef(0.0f, 0.50f, 0.0f); glScalef(1.0f, 0.78f, 1.0f);
    glutSolidSphere(4.0, 26, 18); glPopMatrix();

    setMatEm(0.95f, 0.80f, 0.40f, 0.5f, 30.0f, 0.95f * winGlow, 0.72f * winGlow, 0.28f * winGlow);
    for (i = 0; i < 6; ++i) {
        glPushMatrix(); glRotatef((float)i * 60.0f, 0.0f, 1.0f, 0.0f);
        drawBox(0.0f, 1.65f, 3.65f, 1.10f, 0.52f, 0.22f); glPopMatrix();
    }
    setMat(0.75f, 0.76f, 0.80f, 0.35f, 28.0f);
    glPushMatrix(); glTranslatef(3.2f, 1.2f, 1.2f); glRotatef(70.0f, 0.0f, 1.0f, 0.0f);
    drawCyl(1.05f, 1.05f, 3.2f, 18); glPopMatrix();

    setMat(0.28f, 0.32f, 0.38f, 0.40f, 32.0f);
    glPushMatrix(); glTranslatef(6.2f, 1.15f, 2.3f); glRotatef(70.0f, 0.0f, 1.0f, 0.0f);
    drawBox(0.0f, 0.0f, 0.0f, 1.6f, 2.2f, 0.5f); glPopMatrix();

    setMat(0.50f, 0.52f, 0.56f, 0.30f, 24.0f);
    drawVertCyl(-6.0f, 0.0f, 1.8f, 0.18f, 0.14f, 1.6f, 12);
    setMat(0.10f, 0.22f, 0.48f, 0.75f, 64.0f);
    glPushMatrix(); glTranslatef(-6.0f, 1.75f, 1.8f); glRotatef(30.0f, 1.0f, 0.0f, 0.0f);
    drawBox(0.0f, 0.0f, 0.0f, 3.8f, 0.10f, 2.0f); glPopMatrix();
    glPopMatrix();

    /* Sinyal Feneri Kulesi (GL_LIGHT2 kaynagi + gergi telleri) */
    glPushMatrix();
    glTranslatef(BEACON_X, 0.0f, BEACON_Z);
    setMat(0.62f, 0.64f, 0.68f, 0.50f, 40.0f);
    drawVertCyl(0.0f, 0.0f, 0.0f, 0.24f, 0.12f, BEACON_Y - 0.3f, 16);

    glDisable(GL_LIGHTING); glColor3f(0.55f, 0.58f, 0.64f); glLineWidth(1.5f);
    glBegin(GL_LINES);
    for (i = 0; i < 3; ++i) {
        float ang = (float)i * (2.0f * PI / 3.0f);
        glVertex3f(0.0f, BEACON_Y - 1.4f, 0.0f); glVertex3f(cosf(ang) * 2.2f, 0.0f, sinf(ang) * 2.2f);
    }
    glEnd(); glLineWidth(1.0f); glEnable(GL_LIGHTING);

    if (g.lightBeaconOn)
        setMatEm(0.20f, 0.90f, 1.0f, 0.6f, 40.0f, 0.20f * pulse, 0.92f * pulse, 1.0f * pulse);
    else
        setMat(0.18f, 0.30f, 0.35f, 0.25f, 16.0f);
    drawSphere(0.0f, BEACON_Y, 0.0f, 0.42f, 18);
    glPopMatrix();
}

/* ============================================================================
 * 5. HIYERARSIK MARS ROVER MODELI (7 BAGIMSIZ HAREKETLI ALT PARCA)
 * ============================================================================ */
static void drawWheel(float x, float z, float steer) {
    int i;
    glPushMatrix();
    glTranslatef(x, WHEEL_R, z);
    glRotatef(steer, 0.0f, 1.0f, 0.0f);
    glRotatef(g.wheelSpin, 1.0f, 0.0f, 0.0f);
    glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
    glTranslatef(0.0f, 0.0f, -0.18f);

    setMat(0.16f, 0.17f, 0.19f, 0.25f, 18.0f); drawCyl(WHEEL_R, WHEEL_R, 0.36f, 20);
    setMat(0.76f, 0.78f, 0.82f, 0.70f, 64.0f);
    glPushMatrix(); glTranslatef(0.0f, 0.0f, -0.02f); drawCyl(WHEEL_R * 0.45f, WHEEL_R * 0.45f, 0.40f, 14); glPopMatrix();

    setMat(0.88f, 0.56f, 0.12f, 0.50f, 32.0f);
    for (i = 0; i < 4; ++i) {
        glPushMatrix(); glTranslatef(0.0f, 0.0f, 0.18f); glRotatef((float)i * 45.0f, 0.0f, 0.0f, 1.0f);
        drawBox(0.0f, 0.0f, 0.0f, WHEEL_R * 1.85f, 0.07f, 0.41f); glPopMatrix();
    }
    glPopMatrix();
}

static void drawSolarWing(float side) {
    int i;
    glPushMatrix();
    glTranslatef(side * 0.88f, 1.38f, -0.10f);
    setMat(0.55f, 0.57f, 0.60f, 0.60f, 48.0f);
    glPushMatrix(); glTranslatef(0.0f, 0.0f, -0.75f); drawCyl(0.06f, 0.06f, 1.50f, 12); glPopMatrix();

    glRotatef(side * (90.0f - g.panelAngle), 0.0f, 0.0f, 1.0f);
    glTranslatef(side * 0.85f, 0.0f, 0.0f);
    setMat(0.09f, 0.20f, 0.48f, 0.80f, 72.0f);
    drawBox(0.0f, 0.0f, 0.0f, 1.65f, 0.06f, 1.50f);

    glDisable(GL_LIGHTING); glColor3f(0.65f, 0.78f, 0.95f); glLineWidth(1.2f);
    glBegin(GL_LINES);
    for (i = -3; i <= 3; ++i) { glVertex3f(i * 0.24f, 0.036f, -0.73f); glVertex3f(i * 0.24f, 0.036f, 0.73f); }
    for (i = -2; i <= 2; ++i) { glVertex3f(-0.80f, 0.036f, i * 0.30f); glVertex3f( 0.80f, 0.036f, i * 0.30f); }
    glEnd(); glLineWidth(1.0f); glEnable(GL_LIGHTING);
    glPopMatrix();
}

static void drawCameraMast(void) {
    float s;
    glPushMatrix();
    glTranslatef(0.42f, 1.46f, 0.78f);
    setMat(0.72f, 0.74f, 0.78f, 0.55f, 44.0f); drawVertCyl(0.0f, 0.0f, 0.0f, 0.09f, 0.075f, 1.15f, 14);

    glTranslatef(0.0f, 1.18f, 0.0f);
    setMat(0.25f, 0.27f, 0.30f, 0.40f, 30.0f); glutSolidSphere(0.13, 14, 14);
    glRotatef(g.mastYaw, 0.0f, 1.0f, 0.0f);

    setMat(0.92f, 0.92f, 0.94f, 0.45f, 36.0f); drawBox(0.0f, 0.14f, 0.06f, 0.66f, 0.30f, 0.38f);
    for (s = -1.0f; s <= 1.0f; s += 2.0f) {
        glPushMatrix(); glTranslatef(s * 0.16f, 0.14f, 0.23f);
        setMat(0.18f, 0.20f, 0.24f, 0.65f, 60.0f); drawCyl(0.08f, 0.08f, 0.12f, 14);
        setMatEm(0.10f, 0.45f, 0.85f, 0.90f, 96.0f, 0.05f, 0.15f, 0.28f);
        drawSphere(0.0f, 0.0f, 0.11f, 0.065f, 12);
        glPopMatrix();
    }
    if (g.laserActive) setMatEm(0.1f, 1.0f, 0.3f, 0.6f, 40.0f, 0.1f, 1.0f, 0.35f);
    else               setMat(0.25f, 0.25f, 0.25f, 0.3f, 20.0f);
    drawSphere(0.0f, 0.14f, 0.26f, 0.05f, 10);

    if (g.laserActive) {
        float sweep = sinf(g.animTime * 5.0f) * 1.15f;
        glDisable(GL_LIGHTING); glLineWidth(2.4f);
        glBegin(GL_LINES);
        glColor3f(0.15f, 1.0f, 0.35f); glVertex3f(0.0f, 0.14f, 0.28f); glVertex3f(sweep, -2.55f, 4.8f);
        glColor3f(0.10f, 0.72f, 0.25f);
        glVertex3f(0.0f, 0.14f, 0.28f); glVertex3f(-1.25f, -2.55f, 4.8f);
        glVertex3f(0.0f, 0.14f, 0.28f); glVertex3f( 1.25f, -2.55f, 4.8f);
        glColor3f(0.35f, 1.0f, 0.55f); glVertex3f(-1.25f, -2.55f, 4.8f); glVertex3f(1.25f, -2.55f, 4.8f);
        glEnd(); glLineWidth(1.0f); glEnable(GL_LIGHTING);
    }
    glPopMatrix();
}

static void drawRadarDish(void) {
    glPushMatrix();
    glTranslatef(-0.46f, 1.46f, -0.68f);
    setMat(0.62f, 0.64f, 0.68f, 0.50f, 40.0f); drawVertCyl(0.0f, 0.0f, 0.0f, 0.07f, 0.06f, 0.72f, 12);

    glTranslatef(0.0f, 0.76f, 0.0f);
    glRotatef(g.radarAngle, 0.0f, 1.0f, 0.0f);
    glRotatef(-28.0f, 1.0f, 0.0f, 0.0f);

    setMat(0.88f, 0.88f, 0.90f, 0.65f, 52.0f);
    glPushMatrix(); glTranslatef(0.0f, 0.0f, 0.20f); glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
    glutSolidCone(0.52, 0.20, 22, 2); glPopMatrix();

    setMat(0.88f, 0.52f, 0.10f, 0.60f, 40.0f); drawSphere(0.0f, 0.0f, 0.42f, 0.075f, 12);

    glDisable(GL_LIGHTING); glColor3f(0.80f, 0.82f, 0.86f); glLineWidth(1.5f);
    glBegin(GL_LINES);
    glVertex3f( 0.36f, 0.00f, 0.10f); glVertex3f(0.0f, 0.0f, 0.42f);
    glVertex3f(-0.36f, 0.00f, 0.10f); glVertex3f(0.0f, 0.0f, 0.42f);
    glVertex3f( 0.00f, 0.36f, 0.10f); glVertex3f(0.0f, 0.0f, 0.42f);
    glEnd(); glLineWidth(1.0f); glEnable(GL_LIGHTING);
    glPopMatrix();
}

static void drawRoboticArm(void) {
    float s;
    glPushMatrix();
    glTranslatef(-0.32f, 1.15f, 1.28f);
    setMat(0.86f, 0.56f, 0.14f, 0.55f, 40.0f); glutSolidSphere(0.16, 16, 16);
    glRotatef(g.armBaseYaw, 0.0f, 1.0f, 0.0f);
    glRotatef(-g.armPitch, 1.0f, 0.0f, 0.0f);

    setMat(0.78f, 0.80f, 0.84f, 0.65f, 52.0f); drawCyl(0.085f, 0.075f, 0.95f, 14);
    glTranslatef(0.0f, 0.0f, 0.95f);
    setMat(0.86f, 0.56f, 0.14f, 0.55f, 40.0f); glutSolidSphere(0.13, 14, 14);

    glRotatef(38.0f + g.armPitch * 0.55f, 1.0f, 0.0f, 0.0f);
    setMat(0.68f, 0.70f, 0.75f, 0.60f, 48.0f); drawCyl(0.070f, 0.058f, 0.80f, 14);
    glTranslatef(0.0f, 0.0f, 0.80f);
    setMat(0.24f, 0.26f, 0.30f, 0.50f, 36.0f); glutSolidSphere(0.095, 12, 12);

    setMat(0.90f, 0.42f, 0.10f, 0.50f, 36.0f);
    for (s = -1.0f; s <= 1.0f; s += 2.0f) {
        glPushMatrix(); glRotatef(s * g.gripperOpen, 0.0f, 1.0f, 0.0f);
        drawBox(0.0f, 0.0f, 0.18f, 0.05f, 0.08f, 0.34f); glPopMatrix();
    }
    glPopMatrix();
}

static void drawRover(void) {
    float s;
    glPushMatrix();
    glTranslatef(g.x, 0.0f, g.z);
    glRotatef(g.yaw, 0.0f, 1.0f, 0.0f);

    /* Ana govde, termal alt kasa, elektronik kutu ve arka RTG silindiri */
    setMat(0.88f, 0.88f, 0.90f, 0.45f, 40.0f); drawBox(0.0f, 1.12f,  0.00f, 1.70f, 0.64f, 2.45f);
    setMat(0.82f, 0.62f, 0.18f, 0.75f, 64.0f); drawBox(0.0f, 0.82f,  0.00f, 1.38f, 0.24f, 2.10f);
    setMat(0.28f, 0.30f, 0.34f, 0.40f, 32.0f); drawBox(0.0f, 1.50f, -0.05f, 1.15f, 0.16f, 1.35f);
    setMat(0.32f, 0.34f, 0.38f, 0.55f, 48.0f);
    glPushMatrix(); glTranslatef(0.0f, 1.15f, -1.18f); glRotatef(155.0f, 1.0f, 0.0f, 0.0f);
    drawCyl(0.24f, 0.20f, 0.82f, 16); glPopMatrix();

    /* Farlar ve Rocker-Bogie suspansiyon kollari */
    for (s = -1.0f; s <= 1.0f; s += 2.0f) {
        glPushMatrix(); glTranslatef(s * 0.52f, 1.22f, 1.22f);
        setMat(0.22f, 0.24f, 0.28f, 0.50f, 40.0f); drawCyl(0.14f, 0.14f, 0.14f, 14);
        if (g.lightSpotOn) setMatEm(1.0f, 0.98f, 0.88f, 0.8f, 64.0f, 1.0f, 0.96f, 0.82f);
        else               setMat(0.35f, 0.35f, 0.35f, 0.3f, 20.0f);
        drawSphere(0.0f, 0.0f, 0.13f, 0.11f, 12); glPopMatrix();

        setMat(0.56f, 0.58f, 0.62f, 0.60f, 48.0f);
        drawBox(s * 1.05f, 0.72f,  0.00f, 0.12f, 0.12f, 2.55f);
        drawBox(s * 0.95f, 0.92f,  0.00f, 0.30f, 0.36f, 0.16f);
        drawBox(s * 1.05f, 0.58f,  1.22f, 0.12f, 0.30f, 0.12f);
        drawBox(s * 1.05f, 0.58f, -1.22f, 0.12f, 0.30f, 0.12f);
    }

    drawWheel(-1.26f,  1.22f,  g.steerAngle);       drawWheel(1.26f,  1.22f,  g.steerAngle);
    drawWheel(-1.26f,  0.00f,  0.0f);               drawWheel(1.26f,  0.00f,  0.0f);
    drawWheel(-1.26f, -1.22f, -g.steerAngle * 0.7f);drawWheel(1.26f, -1.22f, -g.steerAngle * 0.7f);
    drawSolarWing(-1.0f); drawSolarWing(1.0f);
    drawCameraMast(); drawRadarDish(); drawRoboticArm();
    glPopMatrix();
}

/* ============================================================================
 * 6. EKRAN USTU 2B HUD, KAMERA, ANIMASYON VE GIRIS ISLEYICILERI
 * ============================================================================ */
static void drawHUD(void) {
    char st[160];
    const char *cams[3] = {"ORBIT", "FOLLOW", "OVERVIEW"};
    if (!g.showHUD) return;

    glDisable(GL_LIGHTING); glDisable(GL_DEPTH_TEST); glDisable(GL_FOG);
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity();
    gluOrtho2D(0.0, (double)gWinW, 0.0, (double)gWinH);
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();

    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.05f, 0.07f, 0.12f, 0.72f);
    glBegin(GL_QUADS);
    glVertex2f(12.0f, gWinH - 12.0f);  glVertex2f(472.0f, gWinH - 12.0f);
    glVertex2f(472.0f, gWinH - 208.0f); glVertex2f(12.0f, gWinH - 208.0f);
    glEnd();
    glDisable(GL_BLEND);

    glColor3f(1.0f, 0.80f, 0.36f);
    drawText(24.0f, gWinH - 34.0f, GLUT_BITMAP_HELVETICA_18, "MARS ROVER 3D SCENE (OpenGL / GLUT)");
    snprintf(st, sizeof(st), "Lights [1]Sun:%s [2]Spot:%s [3]Beacon:%s | [N]%s | [C]%s | Demo:%s",
             g.lightSunOn ? "ON" : "OFF", g.lightSpotOn ? "ON" : "OFF",
             g.lightBeaconOn ? "ON" : "OFF", g.nightMode ? "NIGHT" : "DAY",
             cams[g.cameraMode], g.demoMode ? "ON" : "OFF");
    glColor3f(0.55f, 0.94f, 1.0f); drawText(24.0f, gWinH - 58.0f,  GLUT_BITMAP_HELVETICA_12, st);
    glColor3f(0.92f, 0.93f, 0.95f);
    drawText(24.0f, gWinH - 82.0f,  GLUT_BITMAP_HELVETICA_12, "Drive: W/S Forward-Back | A/D Steer (6-wheel drive)");
    drawText(24.0f, gWinH - 102.0f, GLUT_BITMAP_HELVETICA_12, "Arm  : J/L Base Yaw | I/K Lift Pitch | U/O Gripper");
    drawText(24.0f, gWinH - 122.0f, GLUT_BITMAP_HELVETICA_12, "Parts: Q/E Camera Mast | P Solar Panels | T Radar | F Laser");
    drawText(24.0f, gWinH - 142.0f, GLUT_BITMAP_HELVETICA_12, "Scene: 1/2/3 Toggle Lights | N Day/Night | C Camera Mode");
    drawText(24.0f, gWinH - 162.0f, GLUT_BITMAP_HELVETICA_12, "View : Arrows or Mouse Drag = Orbit | +/- or Wheel = Zoom");
    drawText(24.0f, gWinH - 182.0f, GLUT_BITMAP_HELVETICA_12, "Demo : SPACE Auto-Show | H Hide HUD | R Reset | ESC Exit");

    glPopMatrix(); glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW);
    glEnable(GL_FOG); glEnable(GL_DEPTH_TEST); glEnable(GL_LIGHTING);
}

static void display(void) {
    float ex, ey, ez, tx, ty, tz;
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();

    if (g.cameraMode == 0) {
        float yr = g.camYaw * DEG2RAD, pr = g.camPitch * DEG2RAD;
        tx = g.x; ty = 1.45f; tz = g.z;
        ex = tx + g.camDist * cosf(pr) * sinf(yr);
        ey = ty + g.camDist * sinf(pr);
        ez = tz + g.camDist * cosf(pr) * cosf(yr);
    } else if (g.cameraMode == 1) {
        float r = g.yaw * DEG2RAD;
        tx = g.x + sinf(r) * 2.5f; ty = 1.35f; tz = g.z + cosf(r) * 2.5f;
        ex = g.x - sinf(r) * 7.8f; ey = 3.80f; ez = g.z - cosf(r) * 7.8f;
    } else {
        ex = 14.0f; ey = 13.5f; ez = 19.0f;
        tx = (g.x + BASE_X) * 0.40f; ty = 1.8f; tz = (g.z + BASE_Z) * 0.40f;
    }
    gluLookAt(ex, (ey < 0.6f) ? 0.6f : ey, ez, tx, ty, tz, 0.0, 1.0, 0.0);

    setupLighting();
    drawEnvironment();
    drawRover();
    drawHUD();
    glutSwapBuffers();
}

static void reshape(int w, int h) {
    gWinW = w; gWinH = (h > 0) ? h : 1;
    glViewport(0, 0, gWinW, gWinH);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    gluPerspective(52.0, (double)gWinW / (double)gWinH, 0.25, 220.0);
    glMatrixMode(GL_MODELVIEW);
}

static void updateTimer(int val) {
    const float dt = 0.016f;
    float rad;
    (void)val;
    g.animTime += dt;

    /* Akici surus ve direksiyon fizigi */
    if (gKey['w'])      g.speed = clampf(g.speed + 8.5f * dt, -5.0f, 7.5f);
    else if (gKey['s']) g.speed = clampf(g.speed - 8.5f * dt, -5.0f, 7.5f);
    else                { g.speed *= 0.90f; if (fabsf(g.speed) < 0.03f) g.speed = 0.0f; }

    if (gKey['a'])      g.steerAngle = clampf(g.steerAngle + 95.0f * dt, -28.0f, 28.0f);
    else if (gKey['d']) g.steerAngle = clampf(g.steerAngle - 95.0f * dt, -28.0f, 28.0f);
    else                { g.steerAngle *= 0.84f; if (fabsf(g.steerAngle) < 0.2f) g.steerAngle = 0.0f; }

    if (fabsf(g.speed) > 0.05f)
        g.yaw += g.steerAngle * 2.1f * ((g.speed >= 0.0f) ? 1.0f : -1.0f) * dt;
    else if (gKey['a'] || gKey['d'])
        { g.yaw += g.steerAngle * 1.4f * dt; g.wheelSpin += g.steerAngle * 2.0f * dt; }

    rad = g.yaw * DEG2RAD;
    g.x = clampf(g.x + sinf(rad) * g.speed * dt, -ARENA_LIMIT, ARENA_LIMIT);
    g.z = clampf(g.z + cosf(rad) * g.speed * dt, -ARENA_LIMIT, ARENA_LIMIT);
    g.wheelSpin = fmodf(g.wheelSpin + (g.speed * dt / WHEEL_R) * (180.0f / PI), 360.0f);

    /* Bagimsiz parca ve kamera kontrolleri */
    if (gKey['q']) g.mastYaw     = clampf(g.mastYaw     + 80.0f * dt, -110.0f, 110.0f);
    if (gKey['e']) g.mastYaw     = clampf(g.mastYaw     - 80.0f * dt, -110.0f, 110.0f);
    if (gKey['j']) g.armBaseYaw  = clampf(g.armBaseYaw  + 75.0f * dt,  -75.0f,  75.0f);
    if (gKey['l']) g.armBaseYaw  = clampf(g.armBaseYaw  - 75.0f * dt,  -75.0f,  75.0f);
    if (gKey['i']) g.armPitch    = clampf(g.armPitch    + 65.0f * dt,  -20.0f,  68.0f);
    if (gKey['k']) g.armPitch    = clampf(g.armPitch    - 65.0f * dt,  -20.0f,  68.0f);
    if (gKey['u']) g.gripperOpen = clampf(g.gripperOpen + 55.0f * dt,    6.0f,  42.0f);
    if (gKey['o']) g.gripperOpen = clampf(g.gripperOpen - 55.0f * dt,    6.0f,  42.0f);

    if (gSpec[0]) g.camYaw -= 70.0f * dt;
    if (gSpec[1]) g.camYaw += 70.0f * dt;
    if (gSpec[2]) g.camPitch = clampf(g.camPitch + 55.0f * dt, 6.0f, 80.0f);
    if (gSpec[3]) g.camPitch = clampf(g.camPitch - 55.0f * dt, 6.0f, 80.0f);
    if (gKey['+'] || gKey['=']) g.camDist = clampf(g.camDist - 8.0f * dt, 5.0f, 34.0f);
    if (gKey['-'] || gKey['_']) g.camDist = clampf(g.camDist + 8.0f * dt, 5.0f, 34.0f);

    if (g.demoMode) {
        if (!gKey['q'] && !gKey['e']) g.mastYaw     = sinf(g.animTime * 1.4f) * 65.0f;
        if (!gKey['j'] && !gKey['l']) g.armBaseYaw  = sinf(g.animTime * 1.1f) * 52.0f;
        if (!gKey['i'] && !gKey['k']) g.armPitch    = 24.0f + sinf(g.animTime * 1.8f) * 28.0f;
        if (!gKey['u'] && !gKey['o']) g.gripperOpen = 24.0f + sinf(g.animTime * 3.2f) * 15.0f;
        g.camYaw += 16.0f * dt;
    }

    g.panelAngle += ((g.panelsDeployed ? 82.0f : 4.0f) - g.panelAngle) * 5.0f * dt;
    if (g.radarActive) g.radarAngle = fmodf(g.radarAngle + 55.0f * dt, 360.0f);

    glutPostRedisplay();
    glutTimerFunc(16, updateTimer, 0);
}

static void keyboardDown(unsigned char key, int x, int y) {
    unsigned char k = (unsigned char)tolower(key);
    (void)x; (void)y;
    gKey[k] = 1;
    switch (k) {
        case 27:  if (gQuad) gluDeleteQuadric(gQuad); exit(0); break;
        case 'p': g.panelsDeployed = !g.panelsDeployed; break;
        case 't': g.radarActive    = !g.radarActive;    break;
        case 'f': g.laserActive    = !g.laserActive;    break;
        case '1': g.lightSunOn     = !g.lightSunOn;     break;
        case '2': g.lightSpotOn    = !g.lightSpotOn;    break;
        case '3': g.lightBeaconOn  = !g.lightBeaconOn;  break;
        case 'n': g.nightMode      = !g.nightMode;      break;
        case 'c': g.cameraMode     = (g.cameraMode + 1) % 3; break;
        case ' ': g.demoMode       = !g.demoMode; if (g.demoMode) g.laserActive = 1; break;
        case 'h': g.showHUD        = !g.showHUD;        break;
        case 'r': resetState(); break;
        default:  break;
    }
}

static void keyboardUp(unsigned char key, int x, int y) { (void)x; (void)y; gKey[(unsigned char)tolower(key)] = 0; }
static void setSpecial(int key, int down) {
    if (key == GLUT_KEY_LEFT)  gSpec[0] = down;
    if (key == GLUT_KEY_RIGHT) gSpec[1] = down;
    if (key == GLUT_KEY_UP)    gSpec[2] = down;
    if (key == GLUT_KEY_DOWN)  gSpec[3] = down;
}
static void specialDown(int key, int x, int y) { (void)x; (void)y; setSpecial(key, 1); }
static void specialUp(int key, int x, int y)   { (void)x; (void)y; setSpecial(key, 0); }

static void mouseButton(int btn, int st, int x, int y) {
    if (btn == GLUT_LEFT_BUTTON) { gDrag = (st == GLUT_DOWN); gLastX = x; gLastY = y; }
    else if (btn == 3 && st == GLUT_DOWN) g.camDist = clampf(g.camDist - 1.0f, 5.0f, 34.0f);
    else if (btn == 4 && st == GLUT_DOWN) g.camDist = clampf(g.camDist + 1.0f, 5.0f, 34.0f);
}

static void mouseMotion(int x, int y) {
    if (!gDrag) return;
    g.camYaw -= (float)(x - gLastX) * 0.45f;
    g.camPitch = clampf(g.camPitch + (float)(y - gLastY) * 0.35f, 6.0f, 80.0f);
    gLastX = x; gLastY = y;
}

int main(int argc, char **argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(gWinW, gWinH);
    glutInitWindowPosition(80, 50);
    glutCreateWindow("Mars Rover 3D Scene - C / OpenGL");

    glEnable(GL_DEPTH_TEST); glEnable(GL_LIGHTING); glEnable(GL_NORMALIZE);
    glShadeModel(GL_SMOOTH); glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, GL_TRUE);
    glEnable(GL_FOG); glFogi(GL_FOG_MODE, GL_EXP2); glHint(GL_FOG_HINT, GL_NICEST);

    gQuad = gluNewQuadric();
    gluQuadricNormals(gQuad, GLU_SMOOTH);
    initStars();
    resetState();

    glutDisplayFunc(display);       glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboardDown); glutKeyboardUpFunc(keyboardUp);
    glutSpecialFunc(specialDown);   glutSpecialUpFunc(specialUp);
    glutMouseFunc(mouseButton);     glutMotionFunc(mouseMotion);
    glutTimerFunc(16, updateTimer, 0);
    glutMainLoop();
    return 0;
}
