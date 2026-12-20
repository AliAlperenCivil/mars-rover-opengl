/*
 * ============================================================================
 *  MARS KESIF ARACI (ROVER) VE KIZIL GEZEGEN USSU - 3B OPENGL SAHNESI
 * ============================================================================
 *  Ders       : Ileri Bilgisayar Grafikleri
 *  Teknoloji  : C / OpenGL (Standart GLUT + GLU - FreeGLUT uyumlu)
 *  Teslim     : Harici dosya bagimliligi olmayan tek .c kaynak dosyasi
 *
 *  Derleme (Windows - MSYS2 UCRT64):
 *    gcc mars_rover.c -o mars_rover.exe -Wall -Wextra -lfreeglut -lopengl32 -lglu32 -lm
 *
 *  Derleme (Linux):
 *    gcc mars_rover.c -o mars_rover -Wall -Wextra -lglut -lGL -lGLU -lm
 * ============================================================================
 */

/* ============================================================================
 * 1. BASLIK DOSYALARI VE SABITLER
 * ============================================================================ */
#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define PI 3.14159265358979323846f
#define DEG2RAD (PI / 180.0f)

#define WINDOW_INIT_W 1280
#define WINDOW_INIT_H 760

#define ARENA_LIMIT 36.0f   /* Rover surus alani siniri */
#define TERRAIN_HALF 64.0f  /* Zemin yari genisligi */
#define TERRAIN_DIVS 80     /* Spot isik kalitesi icin zemin segment sayisi */
#define WHEEL_RADIUS 0.48f  /* Tekerlek yaricapi (y = 0'a tam oturur) */
#define STAR_COUNT 180

/* ============================================================================
 * 2. SAHNE VE MODEL DURUM YAPILARI
 * ============================================================================ */
typedef struct {
    float x, z;
    float radius;
    float height;
} FeaturePos;

typedef struct {
    float x, y, z;
    float brightness;
} Star;

typedef struct {
    /* Rover konum ve hareket durumu */
    float x;
    float z;
    float yaw;          /* Govde yon acisi (derece) */
    float speed;        /* Anlik ileri/geri hiz */
    float wheelSpin;    /* 6 tekerlek donus acisi */
    float steerAngle;   /* On/arka tekerlek direksiyon acisi */

    /* Bagimsiz hareket eden alt parcalar */
    float mastYaw;      /* Kamera diregi baslik donusu (Q/E) */
    float armBaseYaw;   /* Robotik kol omuz donusu (J/L) */
    float armPitch;     /* Robotik kol kaldirma acisi (I/K) */
    float gripperOpen;  /* Kiskac aciklik acisi (U/O) */
    float panelAngle;   /* Gunes paneli mevcut acisi (0=katli, 85=acik) */
    int panelsDeployed; /* Gunes paneli hedef durumu (P) */
    float radarAngle;   /* Radar canagi donus acisi */
    int radarActive;    /* Radar otomatik donus bayragi (T) */
    int laserActive;    /* Lazer tarama isini bayragi (F) */

    /* Isik ve atmosfer ayarlari */
    int lightSunOn;     /* GL_LIGHT0: Mars Gunesi (1) */
    int lightSpotOn;    /* GL_LIGHT1: Rover Spot Fari (2) */
    int lightBeaconOn;  /* GL_LIGHT2: Us Sinyal Feneri (3) */
    int nightMode;      /* Gece / Gunduz modu (N) */

    /* Kamera ve sunum ayarlari */
    int cameraMode;     /* 0: Orbit, 1: Takip, 2: Genel Bakis (C) */
    float camYaw;       /* Orbit yatay acisi */
    float camPitch;     /* Orbit dikey acisi */
    float camDist;      /* Orbit uzakligi */
    int demoMode;       /* Otomatik parca sovu (Space) */
    int showHUD;        /* Ekran ustu bilgi paneli (H) */

    /* Animasyon saati */
    float animTime;
} SceneState;

static SceneState gState;
static GLUquadric *gQuadric = NULL;
static int gWinW = WINDOW_INIT_W;
static int gWinH = WINDOW_INIT_H;

/* Klavye basili tutma ve fare surukleme durumlari */
static unsigned char gKeyDown[256];
static int gSpecialDown[4]; /* 0:Left, 1:Right, 2:Up, 3:Down */
static int gMouseDragging = 0;
static int gLastMouseX = 0;
static int gLastMouseY = 0;

/* Prosedurel cevre verileri (deterministik konumlar) */
static Star gStars[STAR_COUNT];

static const FeaturePos gCraters[] = {
    { 11.0f,  -8.0f, 3.6f, 0.28f },
    { -7.5f,  13.5f, 4.4f, 0.34f },
    { 18.0f,  15.0f, 5.2f, 0.40f },
    {-21.0f,   6.0f, 3.9f, 0.30f },
    {  4.0f, -22.0f, 4.8f, 0.36f },
    { 24.0f, -19.0f, 6.0f, 0.45f }
};
static const int gCraterCount = (int)(sizeof(gCraters) / sizeof(gCraters[0]));

static const FeaturePos gRocks[] = {
    {  6.5f,   5.0f, 0.75f, 0.55f },
    {  7.4f,   4.4f, 0.42f, 0.35f },
    { -5.5f,  -6.0f, 0.65f, 0.48f },
    { 14.5f,   2.5f, 1.10f, 0.80f },
    {-11.5f,   8.0f, 0.90f, 0.65f },
    {  2.0f,  15.5f, 0.85f, 0.58f },
    { -4.0f, -17.0f, 1.25f, 0.90f },
    { 19.0f,  -6.5f, 1.05f, 0.72f },
    {-18.0f, -20.0f, 1.40f, 0.95f },
    { 10.0f,  21.0f, 1.15f, 0.78f }
};
static const int gRockCount = (int)(sizeof(gRocks) / sizeof(gRocks[0]));

/* Mars Ussu ve Sinyal Feneri sabit konumlari */
static const float BASE_X = -15.0f;
static const float BASE_Z = -14.0f;
static const float BEACON_X = -10.5f;
static const float BEACON_Y = 7.4f;
static const float BEACON_Z = -11.5f;

/* ============================================================================
 * 3. YARDIMCI MATEMATIK, MATERYAL VE GEOMETRI FONKSIYONLARI
 * ============================================================================ */
static float clampf(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static void resetState(void) {
    gState.x = 0.0f;
    gState.z = 2.0f;
    gState.yaw = 20.0f;
    gState.speed = 0.0f;
    gState.wheelSpin = 0.0f;
    gState.steerAngle = 0.0f;

    gState.mastYaw = 0.0f;
    gState.armBaseYaw = 0.0f;
    gState.armPitch = 20.0f;
    gState.gripperOpen = 24.0f;
    gState.panelAngle = 82.0f;
    gState.panelsDeployed = 1;
    gState.radarAngle = 0.0f;
    gState.radarActive = 1;
    gState.laserActive = 0;

    gState.lightSunOn = 1;
    gState.lightSpotOn = 1;
    gState.lightBeaconOn = 1;
    gState.nightMode = 0;

    gState.cameraMode = 0;
    gState.camYaw = 38.0f;
    gState.camPitch = 24.0f;
    gState.camDist = 11.5f;
    gState.demoMode = 0;
    gState.showHUD = 1;
}

static void initStars(void) {
    unsigned int seed = 20261220u;
    int i;
    for (i = 0; i < STAR_COUNT; ++i) {
        float theta, phi, r;
        seed = seed * 1664525u + 1013904223u;
        theta = ((float)(seed & 0xFFFFu) / 65535.0f) * 2.0f * PI;
        seed = seed * 1664525u + 1013904223u;
        phi = 0.14f + ((float)(seed & 0xFFFFu) / 65535.0f) * (PI * 0.42f);
        seed = seed * 1664525u + 1013904223u;
        gStars[i].brightness = 0.55f + 0.45f * ((float)(seed & 0xFFFFu) / 65535.0f);

        r = 95.0f;
        gStars[i].x = r * cosf(phi) * cosf(theta);
        gStars[i].y = r * sinf(phi);
        gStars[i].z = r * cosf(phi) * sinf(theta);
    }
}

/* Materyal ozelliklerini (diffuse, specular, shininess, emission) tek noktadan ayarla */
static void setMaterial(float r, float g, float b,
                        float spec, float shininess,
                        float emR, float emG, float emB) {
    GLfloat ambient[4];
    GLfloat diffuse[4];
    GLfloat specular[4];
    GLfloat emission[4];

    ambient[0] = r * 0.35f; ambient[1] = g * 0.35f; ambient[2] = b * 0.35f; ambient[3] = 1.0f;
    diffuse[0] = r;         diffuse[1] = g;         diffuse[2] = b;         diffuse[3] = 1.0f;
    specular[0] = spec;     specular[1] = spec;     specular[2] = spec;     specular[3] = 1.0f;
    emission[0] = emR;      emission[1] = emG;      emission[2] = emB;      emission[3] = 1.0f;

    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, ambient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininess);
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emission);
}

/* Z ekseni boyunca kapali silindir (gluCylinder + iki ucta gluDisk) */
static void drawCappedCylinder(float baseR, float topR, float length, int slices) {
    gluCylinder(gQuadric, baseR, topR, length, slices, 1);

    /* Alt kapak (normal -Z) */
    glPushMatrix();
    glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
    gluDisk(gQuadric, 0.0, baseR, slices, 1);
    glPopMatrix();

    /* Ust kapak (normal +Z) */
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, length);
    gluDisk(gQuadric, 0.0, topR, slices, 1);
    glPopMatrix();
}

static void drawBitmapText(float x, float y, void *font, const char *text) {
    const char *p = text;
    glRasterPos2f(x, y);
    while (*p) {
        glutBitmapCharacter(font, *p);
        ++p;
    }
}

/* ============================================================================
 * 4. COKLU AYDINLATMA VE ATMOSFER SISTEMI (3 BAGIMSIZ ISIK KAYNAGI)
 * ============================================================================ */
static void setupLightingAndAtmosphere(void) {
    GLfloat skyColor[4];
    GLfloat globalAmb[4];

    /* Gece / Gunduz gokyuzu ve atmosfer sisi (GL_FOG) ayarlari */
    if (gState.nightMode) {
        skyColor[0] = 0.04f; skyColor[1] = 0.06f; skyColor[2] = 0.13f; skyColor[3] = 1.0f;
        globalAmb[0] = 0.07f; globalAmb[1] = 0.08f; globalAmb[2] = 0.14f; globalAmb[3] = 1.0f;
        glFogf(GL_FOG_DENSITY, 0.014f);
    } else {
        skyColor[0] = 0.74f; skyColor[1] = 0.42f; skyColor[2] = 0.27f; skyColor[3] = 1.0f;
        globalAmb[0] = 0.18f; globalAmb[1] = 0.12f; globalAmb[2] = 0.10f; globalAmb[3] = 1.0f;
        glFogf(GL_FOG_DENSITY, 0.010f);
    }

    glClearColor(skyColor[0], skyColor[1], skyColor[2], 1.0f);
    glFogfv(GL_FOG_COLOR, skyColor);
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, globalAmb);

    /* --- ISIK 0 (GL_LIGHT0): Mars Gunesi (Yonlu ana isik) --- */
    if (gState.lightSunOn) {
        GLfloat sunPos[4] = { 0.55f, 0.72f, 0.42f, 0.0f }; /* w=0: yonlu isik */
        GLfloat sunAmb[4];
        GLfloat sunDif[4];
        GLfloat sunSpe[4];

        if (gState.nightMode) {
            /* Gece modunda soluk mavi ay/yildiz isigi */
            sunAmb[0] = 0.05f; sunAmb[1] = 0.07f; sunAmb[2] = 0.13f; sunAmb[3] = 1.0f;
            sunDif[0] = 0.22f; sunDif[1] = 0.28f; sunDif[2] = 0.46f; sunDif[3] = 1.0f;
            sunSpe[0] = 0.28f; sunSpe[1] = 0.34f; sunSpe[2] = 0.52f; sunSpe[3] = 1.0f;
        } else {
            /* Gunduz modunda sicak Mars gunesi */
            sunAmb[0] = 0.24f; sunAmb[1] = 0.15f; sunAmb[2] = 0.12f; sunAmb[3] = 1.0f;
            sunDif[0] = 1.00f; sunDif[1] = 0.86f; sunDif[2] = 0.70f; sunDif[3] = 1.0f;
            sunSpe[0] = 1.00f; sunSpe[1] = 0.92f; sunSpe[2] = 0.80f; sunSpe[3] = 1.0f;
        }

        glEnable(GL_LIGHT0);
        glLightfv(GL_LIGHT0, GL_POSITION, sunPos);
        glLightfv(GL_LIGHT0, GL_AMBIENT, sunAmb);
        glLightfv(GL_LIGHT0, GL_DIFFUSE, sunDif);
        glLightfv(GL_LIGHT0, GL_SPECULAR, sunSpe);
    } else {
        glDisable(GL_LIGHT0);
    }

    /* --- ISIK 1 (GL_LIGHT1): Rover On Spot Fari (Aracla hareket edip doner) --- */
    if (gState.lightSpotOn) {
        float rad = gState.yaw * DEG2RAD;
        float dirX = sinf(rad);
        float dirZ = cosf(rad);
        GLfloat spotPos[4];
        GLfloat spotDir[3];
        GLfloat spotAmb[4] = { 0.03f, 0.03f, 0.03f, 1.0f };
        GLfloat spotDif[4] = { 1.00f, 0.97f, 0.86f, 1.0f };
        GLfloat spotSpe[4] = { 1.00f, 1.00f, 0.95f, 1.0f };

        spotPos[0] = gState.x + dirX * 1.48f;
        spotPos[1] = 1.20f;
        spotPos[2] = gState.z + dirZ * 1.48f;
        spotPos[3] = 1.0f; /* Konumsal isik */

        spotDir[0] = dirX;
        spotDir[1] = -0.24f; /* Hafif zemine egimli far huzmesi */
        spotDir[2] = dirZ;

        glEnable(GL_LIGHT1);
        glLightfv(GL_LIGHT1, GL_POSITION, spotPos);
        glLightfv(GL_LIGHT1, GL_SPOT_DIRECTION, spotDir);
        glLightfv(GL_LIGHT1, GL_AMBIENT, spotAmb);
        glLightfv(GL_LIGHT1, GL_DIFFUSE, spotDif);
        glLightfv(GL_LIGHT1, GL_SPECULAR, spotSpe);
        glLightf(GL_LIGHT1, GL_SPOT_CUTOFF, 34.0f);
        glLightf(GL_LIGHT1, GL_SPOT_EXPONENT, 9.0f);
        glLightf(GL_LIGHT1, GL_CONSTANT_ATTENUATION, 0.9f);
        glLightf(GL_LIGHT1, GL_LINEAR_ATTENUATION, 0.025f);
        glLightf(GL_LIGHT1, GL_QUADRATIC_ATTENUATION, 0.003f);
    } else {
        glDisable(GL_LIGHT1);
    }

    /* --- ISIK 2 (GL_LIGHT2): Mars Ussu Sinyal Feneri (Nabizli camgobegi nokta isik) --- */
    if (gState.lightBeaconOn) {
        float pulse = 0.45f + 0.55f * (0.5f + 0.5f * sinf(gState.animTime * 4.2f));
        GLfloat beaconPos[4] = { BEACON_X, BEACON_Y, BEACON_Z, 1.0f };
        GLfloat beaconAmb[4] = { 0.02f * pulse, 0.10f * pulse, 0.14f * pulse, 1.0f };
        GLfloat beaconDif[4] = { 0.15f * pulse, 0.88f * pulse, 1.00f * pulse, 1.0f };
        GLfloat beaconSpe[4] = { 0.40f * pulse, 0.95f * pulse, 1.00f * pulse, 1.0f };

        glEnable(GL_LIGHT2);
        glLightfv(GL_LIGHT2, GL_POSITION, beaconPos);
        glLightfv(GL_LIGHT2, GL_AMBIENT, beaconAmb);
        glLightfv(GL_LIGHT2, GL_DIFFUSE, beaconDif);
        glLightfv(GL_LIGHT2, GL_SPECULAR, beaconSpe);
        glLightf(GL_LIGHT2, GL_CONSTANT_ATTENUATION, 0.8f);
        glLightf(GL_LIGHT2, GL_LINEAR_ATTENUATION, 0.045f);
        glLightf(GL_LIGHT2, GL_QUADRATIC_ATTENUATION, 0.0045f);
    } else {
        glDisable(GL_LIGHT2);
    }
}

/* ============================================================================
 * 5. ARKA PLAN VE CEVRE TASARIMI (MARS ARAZISI, DAGLAR, GOKYUZU, US)
 * ============================================================================ */
static void drawSkyAndMoons(void) {
    int i;

    /* Yildizlar (GL_POINTS - gece parlak, gunduz soluk) */
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glPointSize(2.0f);
    glBegin(GL_POINTS);
    for (i = 0; i < STAR_COUNT; ++i) {
        float b = gStars[i].brightness * (gState.nightMode ? 1.0f : 0.28f);
        glColor3f(b, b * 0.96f, b * 1.0f);
        glVertex3f(gStars[i].x, gStars[i].y, gStars[i].z);
    }
    glEnd();
    glEnable(GL_LIGHTING);

    /* Gunduz Mars Gunesi diski (GL_LIGHT0 dogrultusunda) */
    if (!gState.nightMode && gState.lightSunOn) {
        glPushMatrix();
        glTranslatef(44.0f, 56.0f, 34.0f);
        setMaterial(1.0f, 0.92f, 0.72f, 0.0f, 1.0f, 1.0f, 0.86f, 0.58f);
        glutSolidSphere(4.2, 24, 24);
        glPopMatrix();
    }

    /* Mars Uydulari: Phobos ve Deimos (yavas yorunge hareketi) */
    glPushMatrix();
    glRotatef(gState.animTime * 2.2f, 0.0f, 1.0f, 0.0f);
    glTranslatef(-48.0f, 34.0f, -52.0f);
    setMaterial(0.76f, 0.70f, 0.65f, 0.15f, 8.0f, 0.08f, 0.07f, 0.06f);
    glScalef(1.25f, 0.92f, 1.0f);
    glutSolidSphere(2.4, 18, 18);
    glPopMatrix();

    glPushMatrix();
    glRotatef(-gState.animTime * 1.1f, 0.0f, 1.0f, 0.0f);
    glTranslatef(56.0f, 42.0f, -44.0f);
    setMaterial(0.68f, 0.66f, 0.64f, 0.15f, 8.0f, 0.05f, 0.05f, 0.06f);
    glutSolidSphere(1.3, 16, 16);
    glPopMatrix();

    glEnable(GL_FOG);
}

static void drawTerrainAndGrid(void) {
    float step = (2.0f * TERRAIN_HALF) / (float)TERRAIN_DIVS;
    int ix, iz;

    /* Yuksek segmentli Mars zemini (spot isik konisi yumusak ve net gorunur) */
    setMaterial(0.66f, 0.28f, 0.16f, 0.08f, 10.0f, 0.0f, 0.0f, 0.0f);
    glNormal3f(0.0f, 1.0f, 0.0f);
    for (iz = 0; iz < TERRAIN_DIVS; ++iz) {
        float z0 = -TERRAIN_HALF + iz * step;
        float z1 = z0 + step;
        glBegin(GL_QUAD_STRIP);
        for (ix = 0; ix <= TERRAIN_DIVS; ++ix) {
            float x = -TERRAIN_HALF + ix * step;
            glVertex3f(x, 0.0f, z0);
            glVertex3f(x, 0.0f, z1);
        }
        glEnd();
    }

    /* Kesif alani referans/telemetri kilavuz cizgileri (GL_LINES) */
    glDisable(GL_LIGHTING);
    glLineWidth(1.0f);
    if (gState.nightMode) {
        glColor3f(0.16f, 0.22f, 0.30f);
    } else {
        glColor3f(0.54f, 0.24f, 0.14f);
    }
    glBegin(GL_LINES);
    for (ix = -36; ix <= 36; ix += 6) {
        glVertex3f((float)ix, 0.015f, -36.0f);
        glVertex3f((float)ix, 0.015f,  36.0f);
        glVertex3f(-36.0f, 0.015f, (float)ix);
        glVertex3f( 36.0f, 0.015f, (float)ix);
    }
    glEnd();
    glEnable(GL_LIGHTING);
}

static void drawCratersRocksAndMountains(void) {
    int i;

    /* Mars Kraterleri */
    for (i = 0; i < gCraterCount; ++i) {
        glPushMatrix();
        glTranslatef(gCraters[i].x, 0.02f, gCraters[i].z);

        /* Koyu krater ic zemini */
        setMaterial(0.42f, 0.17f, 0.10f, 0.05f, 6.0f, 0.0f, 0.0f, 0.0f);
        glPushMatrix();
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        gluDisk(gQuadric, 0.0, gCraters[i].radius * 0.78f, 24, 1);
        glPopMatrix();

        /* Krater kenar halkasi (silindir/kesik koni) */
        setMaterial(0.72f, 0.33f, 0.19f, 0.06f, 8.0f, 0.0f, 0.0f, 0.0f);
        glPushMatrix();
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        gluCylinder(gQuadric, gCraters[i].radius, gCraters[i].radius * 0.80f,
                    gCraters[i].height, 24, 1);
        glPopMatrix();

        glPopMatrix();
    }

    /* Kayalar ve tas bloklari */
    for (i = 0; i < gRockCount; ++i) {
        glPushMatrix();
        glTranslatef(gRocks[i].x, gRocks[i].height * 0.36f, gRocks[i].z);
        glRotatef((float)(i * 37), 0.0f, 1.0f, 0.0f);
        glScalef(gRocks[i].radius, gRocks[i].height, gRocks[i].radius * 0.82f);
        setMaterial(0.50f, 0.24f, 0.15f, 0.10f, 12.0f, 0.0f, 0.0f, 0.0f);
        glutSolidSphere(1.0, 10, 8);
        glPopMatrix();
    }

    /* Ufuk cizgisindeki Mars dag siluetleri (18 koni/tepe) */
    setMaterial(0.52f, 0.22f, 0.13f, 0.05f, 6.0f, 0.0f, 0.0f, 0.0f);
    for (i = 0; i < 18; ++i) {
        float ang = (float)i * (2.0f * PI / 18.0f);
        float dist = 54.0f + (float)((i * 7) % 6);
        float mx = cosf(ang) * dist;
        float mz = sinf(ang) * dist;
        float baseR = 7.5f + (float)((i * 5) % 6);
        float peakH = 6.5f + (float)((i * 11) % 9);

        glPushMatrix();
        glTranslatef(mx, -0.2f, mz);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        glutSolidCone(baseR, peakH, 12, 2);
        glPopMatrix();
    }
}

static void drawMarsBase(void) {
    float beaconPulse = 0.45f + 0.55f * (0.5f + 0.5f * sinf(gState.animTime * 4.2f));
    float winGlow = gState.nightMode ? 0.85f : 0.25f;
    int i;

    glPushMatrix();
    glTranslatef(BASE_X, 0.0f, BASE_Z);

    /* Yasam kubbesi betonu / platformu */
    setMaterial(0.45f, 0.44f, 0.46f, 0.20f, 20.0f, 0.0f, 0.0f, 0.0f);
    glPushMatrix();
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    drawCappedCylinder(4.6f, 4.4f, 0.55f, 28);
    glPopMatrix();

    /* Ana yasam kubbesi (kure) */
    setMaterial(0.86f, 0.87f, 0.90f, 0.45f, 42.0f, 0.0f, 0.0f, 0.0f);
    glPushMatrix();
    glTranslatef(0.0f, 0.50f, 0.0f);
    glScalef(1.0f, 0.78f, 1.0f);
    glutSolidSphere(4.0, 28, 20);
    glPopMatrix();

    /* Kubbe aydinlatmali gozlem pencereleri */
    setMaterial(0.95f, 0.80f, 0.40f, 0.5f, 30.0f,
                0.95f * winGlow, 0.72f * winGlow, 0.28f * winGlow);
    for (i = 0; i < 6; ++i) {
        float ang = (float)i * 60.0f;
        glPushMatrix();
        glRotatef(ang, 0.0f, 1.0f, 0.0f);
        glTranslatef(0.0f, 1.65f, 3.65f);
        glScalef(1.10f, 0.52f, 0.22f);
        glutSolidCube(1.0);
        glPopMatrix();
    }

    /* Hava kilidi ve baglanti tuneli (silindir + kup kapi) */
    setMaterial(0.75f, 0.76f, 0.80f, 0.35f, 28.0f, 0.0f, 0.0f, 0.0f);
    glPushMatrix();
    glTranslatef(3.2f, 1.2f, 1.2f);
    glRotatef(70.0f, 0.0f, 1.0f, 0.0f);
    drawCappedCylinder(1.05f, 1.05f, 3.2f, 20);
    glPopMatrix();

    setMaterial(0.28f, 0.32f, 0.38f, 0.40f, 32.0f, 0.0f, 0.0f, 0.0f);
    glPushMatrix();
    glTranslatef(6.2f, 1.15f, 2.3f);
    glRotatef(70.0f, 0.0f, 1.0f, 0.0f);
    glScalef(1.6f, 2.2f, 0.5f);
    glutSolidCube(1.0);
    glPopMatrix();

    /* Us yanindaki sabit gunes paneli dizisi */
    glPushMatrix();
    glTranslatef(-6.0f, 0.0f, 1.8f);
    setMaterial(0.50f, 0.52f, 0.56f, 0.30f, 24.0f, 0.0f, 0.0f, 0.0f);
    glPushMatrix();
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    drawCappedCylinder(0.18f, 0.14f, 1.6f, 12);
    glPopMatrix();

    glTranslatef(0.0f, 1.75f, 0.0f);
    glRotatef(30.0f, 1.0f, 0.0f, 0.0f);
    setMaterial(0.10f, 0.22f, 0.48f, 0.75f, 64.0f, 0.0f, 0.0f, 0.0f);
    glScalef(3.8f, 0.10f, 2.0f);
    glutSolidCube(1.0);
    glPopMatrix();

    glPopMatrix();

    /* --- Sinyal Feneri Kulesi (GL_LIGHT2'nin fiziksel kaynagi) --- */
    glPushMatrix();
    glTranslatef(BEACON_X, 0.0f, BEACON_Z);

    /* Metal direk (silindir) */
    setMaterial(0.62f, 0.64f, 0.68f, 0.50f, 40.0f, 0.0f, 0.0f, 0.0f);
    glPushMatrix();
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    drawCappedCylinder(0.24f, 0.12f, BEACON_Y - 0.3f, 16);
    glPopMatrix();

    /* Gergi telleri (GL_LINES) */
    glDisable(GL_LIGHTING);
    glColor3f(0.55f, 0.58f, 0.64f);
    glLineWidth(1.5f);
    glBegin(GL_LINES);
    for (i = 0; i < 3; ++i) {
        float ang = (float)i * (2.0f * PI / 3.0f);
        glVertex3f(0.0f, BEACON_Y - 1.4f, 0.0f);
        glVertex3f(cosf(ang) * 2.2f, 0.0f, sinf(ang) * 2.2f);
    }
    glEnd();
    glEnable(GL_LIGHTING);

    /* Tepedeki parlayan camgobegi sinyal feneri kuresi */
    glTranslatef(0.0f, BEACON_Y, 0.0f);
    if (gState.lightBeaconOn) {
        setMaterial(0.20f, 0.90f, 1.0f, 0.6f, 40.0f,
                    0.20f * beaconPulse, 0.92f * beaconPulse, 1.0f * beaconPulse);
    } else {
        setMaterial(0.18f, 0.30f, 0.35f, 0.25f, 16.0f, 0.0f, 0.0f, 0.0f);
    }
    glutSolidSphere(0.42, 20, 20);
    glPopMatrix();
}

/* ============================================================================
 * 6. HIYERARSIK MARS ROVER MODELI (7 BAGIMSIZ HAREKETLI ALT PARCA)
 * ============================================================================ */

/* Tek bir tekerlek: lastik (silindir) + jant diski + donusu gosteren capraz cizgiler */
static void drawSingleWheel(float xPos, float zPos, float steerDeg) {
    int i;
    glPushMatrix();
    glTranslatef(xPos, WHEEL_RADIUS, zPos);

    /* Bagimsiz direksiyon donusu (Y ekseni) */
    glRotatef(steerDeg, 0.0f, 1.0f, 0.0f);

    /* Tekerlek donme hareketi (X ekseni - ileri gidiste ileri yuvarlanir) */
    glRotatef(gState.wheelSpin, 1.0f, 0.0f, 0.0f);

    /* Silindiri X eksenine yatir */
    glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
    glTranslatef(0.0f, 0.0f, -0.18f);

    /* Koyu metalik dis lastik */
    setMaterial(0.16f, 0.17f, 0.19f, 0.25f, 18.0f, 0.0f, 0.0f, 0.0f);
    drawCappedCylinder(WHEEL_RADIUS, WHEEL_RADIUS, 0.36f, 20);

    /* Ic parlak jant gobegi */
    setMaterial(0.76f, 0.78f, 0.82f, 0.70f, 64.0f, 0.0f, 0.0f, 0.0f);
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, -0.02f);
    drawCappedCylinder(WHEEL_RADIUS * 0.45f, WHEEL_RADIUS * 0.45f, 0.40f, 14);
    glPopMatrix();

    /* Donusu gozle cok net gostermek icin jant kollari (6 kucuk kup) */
    setMaterial(0.88f, 0.56f, 0.12f, 0.50f, 32.0f, 0.0f, 0.0f, 0.0f);
    for (i = 0; i < 4; ++i) {
        glPushMatrix();
        glTranslatef(0.0f, 0.0f, 0.18f);
        glRotatef((float)i * 45.0f, 0.0f, 0.0f, 1.0f);
        glScalef(WHEEL_RADIUS * 1.85f, 0.07f, 0.41f);
        glutSolidCube(1.0);
        glPopMatrix();
    }

    glPopMatrix();
}

/* Acilip katlanan gunes paneli kanadi (side: -1 sol, +1 sag) */
static void drawSolarWing(float side) {
    int i;
    glPushMatrix();
    /* Govde kenari mentese noktasi */
    glTranslatef(side * 0.88f, 1.38f, -0.10f);

    /* Mentese silindiri */
    setMaterial(0.55f, 0.57f, 0.60f, 0.60f, 48.0f, 0.0f, 0.0f, 0.0f);
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, -0.75f);
    drawCappedCylinder(0.06f, 0.06f, 1.50f, 12);
    glPopMatrix();

    /* Bagimsiz acilma/katlanma donusu (Z ekseni etrafinda) */
    glRotatef(side * (90.0f - gState.panelAngle), 0.0f, 0.0f, 1.0f);

    /* Panel cercevesi ve fotovoltaik yuzey */
    glTranslatef(side * 0.85f, 0.0f, 0.0f);
    setMaterial(0.09f, 0.20f, 0.48f, 0.80f, 72.0f, 0.0f, 0.0f, 0.0f);
    glPushMatrix();
    glScalef(1.65f, 0.06f, 1.50f);
    glutSolidCube(1.0);
    glPopMatrix();

    /* Gunes hucresi izgarasi (GL_LINES) */
    glDisable(GL_LIGHTING);
    glColor3f(0.65f, 0.78f, 0.95f);
    glLineWidth(1.2f);
    glBegin(GL_LINES);
    for (i = -3; i <= 3; ++i) {
        float xLine = (float)i * 0.24f;
        glVertex3f(xLine, 0.036f, -0.73f);
        glVertex3f(xLine, 0.036f,  0.73f);
    }
    for (i = -2; i <= 2; ++i) {
        float zLine = (float)i * 0.30f;
        glVertex3f(-0.80f, 0.036f, zLine);
        glVertex3f( 0.80f, 0.036f, zLine);
    }
    glEnd();
    glEnable(GL_LIGHTING);

    glPopMatrix();
}

/* Kamera diregi (mast), donen kamera basligi (Q/E) ve lazer tarama isini (F) */
static void drawCameraMast(void) {
    glPushMatrix();
    glTranslatef(0.42f, 1.46f, 0.78f);

    /* Dikey kamera diregi (silindir) */
    setMaterial(0.72f, 0.74f, 0.78f, 0.55f, 44.0f, 0.0f, 0.0f, 0.0f);
    glPushMatrix();
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    drawCappedCylinder(0.09f, 0.075f, 1.15f, 14);
    glPopMatrix();

    /* Boyun eklem kuresi */
    glTranslatef(0.0f, 1.18f, 0.0f);
    setMaterial(0.25f, 0.27f, 0.30f, 0.40f, 30.0f, 0.0f, 0.0f, 0.0f);
    glutSolidSphere(0.13, 14, 14);

    /* Bagimsiz kamera basligi donusu (mastYaw) */
    glRotatef(gState.mastYaw, 0.0f, 1.0f, 0.0f);

    /* Kamera kafasi govdesi (kup) */
    setMaterial(0.92f, 0.92f, 0.94f, 0.45f, 36.0f, 0.0f, 0.0f, 0.0f);
    glPushMatrix();
    glTranslatef(0.0f, 0.14f, 0.06f);
    glScalef(0.66f, 0.30f, 0.38f);
    glutSolidCube(1.0);
    glPopMatrix();

    /* Sol ve sag optik lensler (silindir + koyu cam kure) */
    setMaterial(0.18f, 0.20f, 0.24f, 0.65f, 60.0f, 0.0f, 0.0f, 0.0f);
    glPushMatrix();
    glTranslatef(-0.16f, 0.14f, 0.23f);
    drawCappedCylinder(0.08f, 0.08f, 0.12f, 14);
    setMaterial(0.10f, 0.45f, 0.85f, 0.90f, 96.0f, 0.05f, 0.15f, 0.28f);
    glTranslatef(0.0f, 0.0f, 0.11f);
    glutSolidSphere(0.065, 12, 12);
    glPopMatrix();

    setMaterial(0.18f, 0.20f, 0.24f, 0.65f, 60.0f, 0.0f, 0.0f, 0.0f);
    glPushMatrix();
    glTranslatef(0.16f, 0.14f, 0.23f);
    drawCappedCylinder(0.08f, 0.08f, 0.12f, 14);
    setMaterial(0.10f, 0.45f, 0.85f, 0.90f, 96.0f, 0.05f, 0.15f, 0.28f);
    glTranslatef(0.0f, 0.0f, 0.11f);
    glutSolidSphere(0.065, 12, 12);
    glPopMatrix();

    /* Merkez lazer tarayici mercegi */
    glPushMatrix();
    glTranslatef(0.0f, 0.14f, 0.26f);
    if (gState.laserActive) {
        setMaterial(0.1f, 1.0f, 0.3f, 0.6f, 40.0f, 0.1f, 1.0f, 0.35f);
    } else {
        setMaterial(0.25f, 0.25f, 0.25f, 0.3f, 20.0f, 0.0f, 0.0f, 0.0f);
    }
    glutSolidSphere(0.05, 10, 10);
    glPopMatrix();

    /* Animasyonlu Lazer Tarama Isini (GL_LINES - F tusu ile ac/kapa) */
    if (gState.laserActive) {
        float sweep = sinf(gState.animTime * 5.0f) * 1.15f;
        glDisable(GL_LIGHTING);
        glLineWidth(2.4f);
        glBegin(GL_LINES);
        /* Ana tarama huzmesi */
        glColor3f(0.15f, 1.0f, 0.35f);
        glVertex3f(0.0f, 0.14f, 0.28f);
        glVertex3f(sweep, -2.55f, 4.8f);
        /* Tarama yelpazesi kenar cizgileri */
        glColor3f(0.10f, 0.72f, 0.25f);
        glVertex3f(0.0f, 0.14f, 0.28f);
        glVertex3f(-1.25f, -2.55f, 4.8f);
        glVertex3f(0.0f, 0.14f, 0.28f);
        glVertex3f( 1.25f, -2.55f, 4.8f);
        /* Zemin tarama cizgisi */
        glColor3f(0.35f, 1.0f, 0.55f);
        glVertex3f(-1.25f, -2.55f, 4.8f);
        glVertex3f( 1.25f, -2.55f, 4.8f);
        glEnd();
        glEnable(GL_LIGHTING);
    }

    glPopMatrix();
}

/* Donen radar / yuksek kazancli anten canagi (T tusu ile baslat/durdur) */
static void drawRadarDish(void) {
    glPushMatrix();
    glTranslatef(-0.46f, 1.46f, -0.68f);

    /* Radar destek diregi (silindir) */
    setMaterial(0.62f, 0.64f, 0.68f, 0.50f, 40.0f, 0.0f, 0.0f, 0.0f);
    glPushMatrix();
    glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    drawCappedCylinder(0.07f, 0.06f, 0.72f, 12);
    glPopMatrix();

    /* Donen kafa (radarAngle) */
    glTranslatef(0.0f, 0.76f, 0.0f);
    glRotatef(gState.radarAngle, 0.0f, 1.0f, 0.0f);
    glRotatef(-28.0f, 1.0f, 0.0f, 0.0f);

    /* Canak govdesi (genis yassi koni) */
    setMaterial(0.88f, 0.88f, 0.90f, 0.65f, 52.0f, 0.0f, 0.0f, 0.0f);
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.20f);
    glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
    glutSolidCone(0.52, 0.20, 22, 2);
    glPopMatrix();

    /* Alıcı kure ve uc destek teli (GL_LINES) */
    setMaterial(0.88f, 0.52f, 0.10f, 0.60f, 40.0f, 0.0f, 0.0f, 0.0f);
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.42f);
    glutSolidSphere(0.075, 12, 12);
    glPopMatrix();

    glDisable(GL_LIGHTING);
    glColor3f(0.80f, 0.82f, 0.86f);
    glLineWidth(1.5f);
    glBegin(GL_LINES);
    glVertex3f( 0.36f,  0.00f, 0.10f); glVertex3f(0.0f, 0.0f, 0.42f);
    glVertex3f(-0.36f,  0.00f, 0.10f); glVertex3f(0.0f, 0.0f, 0.42f);
    glVertex3f( 0.00f,  0.36f, 0.10f); glVertex3f(0.0f, 0.0f, 0.42f);
    glEnd();
    glEnable(GL_LIGHTING);

    glPopMatrix();
}

/* 3 eklemli bagimsiz robotik kol: omuz (J/L), kol (I/K), kiskac (U/O) */
static void drawRoboticArm(void) {
    glPushMatrix();
    /* On sasi baglanti noktasi */
    glTranslatef(-0.32f, 1.15f, 1.28f);

    /* Omuz taban eklemi (kure) + yatay donus (armBaseYaw) */
    setMaterial(0.86f, 0.56f, 0.14f, 0.55f, 40.0f, 0.0f, 0.0f, 0.0f);
    glutSolidSphere(0.16, 16, 16);
    glRotatef(gState.armBaseYaw, 0.0f, 1.0f, 0.0f);

    /* 1. Kol segmenti: dikey aci (armPitch) */
    glRotatef(-gState.armPitch, 1.0f, 0.0f, 0.0f);
    setMaterial(0.78f, 0.80f, 0.84f, 0.65f, 52.0f, 0.0f, 0.0f, 0.0f);
    drawCappedCylinder(0.085f, 0.075f, 0.95f, 14);

    /* Dirsek eklem kuresi + dogal bukulme */
    glTranslatef(0.0f, 0.0f, 0.95f);
    setMaterial(0.86f, 0.56f, 0.14f, 0.55f, 40.0f, 0.0f, 0.0f, 0.0f);
    glutSolidSphere(0.13, 14, 14);

    /* 2. Kol segmenti */
    glRotatef(38.0f + gState.armPitch * 0.55f, 1.0f, 0.0f, 0.0f);
    setMaterial(0.68f, 0.70f, 0.75f, 0.60f, 48.0f, 0.0f, 0.0f, 0.0f);
    drawCappedCylinder(0.070f, 0.058f, 0.80f, 14);

    /* Bilek eklemi */
    glTranslatef(0.0f, 0.0f, 0.80f);
    setMaterial(0.24f, 0.26f, 0.30f, 0.50f, 36.0f, 0.0f, 0.0f, 0.0f);
    glutSolidSphere(0.095, 12, 12);

    /* Sol kiskac parmagi (gripperOpen ile bagimsiz acilir/kapanir) */
    setMaterial(0.90f, 0.42f, 0.10f, 0.50f, 36.0f, 0.0f, 0.0f, 0.0f);
    glPushMatrix();
    glRotatef(-gState.gripperOpen, 0.0f, 1.0f, 0.0f);
    glTranslatef(0.0f, 0.0f, 0.18f);
    glScalef(0.05f, 0.08f, 0.34f);
    glutSolidCube(1.0);
    glPopMatrix();

    /* Sag kiskac parmagi */
    glPushMatrix();
    glRotatef(gState.gripperOpen, 0.0f, 1.0f, 0.0f);
    glTranslatef(0.0f, 0.0f, 0.18f);
    glScalef(0.05f, 0.08f, 0.34f);
    glutSolidCube(1.0);
    glPopMatrix();

    glPopMatrix();
}

static void drawRover(void) {
    float side;
    glPushMatrix();
    glTranslatef(gState.x, 0.0f, gState.z);
    glRotatef(gState.yaw, 0.0f, 1.0f, 0.0f);

    /* --- 1. Ana Sasi ve Govde (Kupler + Arka RTG Silindiri) --- */
    setMaterial(0.88f, 0.88f, 0.90f, 0.45f, 40.0f, 0.0f, 0.0f, 0.0f);
    glPushMatrix();
    glTranslatef(0.0f, 1.12f, 0.0f);
    glScalef(1.70f, 0.64f, 2.45f);
    glutSolidCube(1.0);
    glPopMatrix();

    /* Altin termal folyo kapli alt kasa */
    setMaterial(0.82f, 0.62f, 0.18f, 0.75f, 64.0f, 0.0f, 0.0f, 0.0f);
    glPushMatrix();
    glTranslatef(0.0f, 0.82f, 0.0f);
    glScalef(1.38f, 0.24f, 2.10f);
    glutSolidCube(1.0);
    glPopMatrix();

    /* Ust elektronik kontrol kutusu */
    setMaterial(0.28f, 0.30f, 0.34f, 0.40f, 32.0f, 0.0f, 0.0f, 0.0f);
    glPushMatrix();
    glTranslatef(0.0f, 1.50f, -0.05f);
    glScalef(1.15f, 0.16f, 1.35f);
    glutSolidCube(1.0);
    glPopMatrix();

    /* Arka RTG guc jeneratoru (egik silindir) */
    setMaterial(0.32f, 0.34f, 0.38f, 0.55f, 48.0f, 0.0f, 0.0f, 0.0f);
    glPushMatrix();
    glTranslatef(0.0f, 1.15f, -1.18f);
    glRotatef(155.0f, 1.0f, 0.0f, 0.0f);
    drawCappedCylinder(0.24f, 0.20f, 0.82f, 16);
    glPopMatrix();

    /* On Spot Far Yuvalari (GL_LIGHT1 acikken parlar) */
    for (side = -1.0f; side <= 1.0f; side += 2.0f) {
        glPushMatrix();
        glTranslatef(side * 0.52f, 1.22f, 1.22f);
        setMaterial(0.22f, 0.24f, 0.28f, 0.50f, 40.0f, 0.0f, 0.0f, 0.0f);
        drawCappedCylinder(0.14f, 0.14f, 0.14f, 14);
        glTranslatef(0.0f, 0.0f, 0.13f);
        if (gState.lightSpotOn) {
            setMaterial(1.0f, 0.98f, 0.88f, 0.8f, 64.0f, 1.0f, 0.96f, 0.82f);
        } else {
            setMaterial(0.35f, 0.35f, 0.35f, 0.3f, 20.0f, 0.0f, 0.0f, 0.0f);
        }
        glutSolidSphere(0.11, 12, 12);
        glPopMatrix();
    }

    /* --- 2. Rocker-Bogie Suspansiyon Baglanti Cubuklari --- */
    setMaterial(0.56f, 0.58f, 0.62f, 0.60f, 48.0f, 0.0f, 0.0f, 0.0f);
    for (side = -1.0f; side <= 1.0f; side += 2.0f) {
        /* Yatay yan bogie kirisi */
        glPushMatrix();
        glTranslatef(side * 1.05f, 0.72f, 0.0f);
        glScalef(0.12f, 0.12f, 2.55f);
        glutSolidCube(1.0);
        glPopMatrix();

        /* Govdeye baglanan 3 dikey/capraz aks cubugu */
        glPushMatrix();
        glTranslatef(side * 0.95f, 0.92f, 0.0f);
        glScalef(0.30f, 0.36f, 0.16f);
        glutSolidCube(1.0);
        glPopMatrix();

        glPushMatrix();
        glTranslatef(side * 1.05f, 0.58f,  1.22f);
        glScalef(0.12f, 0.30f, 0.12f);
        glutSolidCube(1.0);
        glPopMatrix();

        glPushMatrix();
        glTranslatef(side * 1.05f, 0.58f, -1.22f);
        glScalef(0.12f, 0.30f, 0.12f);
        glutSolidCube(1.0);
        glPopMatrix();
    }

    /* --- 3. 6 Bagimsiz Tekerlek (On +steer, Orta 0, Arka -0.7*steer) --- */
    drawSingleWheel(-1.26f,  1.22f,  gState.steerAngle);
    drawSingleWheel( 1.26f,  1.22f,  gState.steerAngle);
    drawSingleWheel(-1.26f,  0.00f,  0.0f);
    drawSingleWheel( 1.26f,  0.00f,  0.0f);
    drawSingleWheel(-1.26f, -1.22f, -gState.steerAngle * 0.7f);
    drawSingleWheel( 1.26f, -1.22f, -gState.steerAngle * 0.7f);

    /* --- 4. Sol ve Sag Gunes Panelleri (P ile ac/katla) --- */
    drawSolarWing(-1.0f);
    drawSolarWing( 1.0f);

    /* --- 5. Kamera Diregi ve Lazer Tarayici (Q/E, F) --- */
    drawCameraMast();

    /* --- 6. Donen Radar Canagi (T) --- */
    drawRadarDish();

    /* --- 7. 3 Eklemli Robotik Kol (J/L, I/K, U/O) --- */
    drawRoboticArm();

    glPopMatrix();
}

/* ============================================================================
 * 7. EKRAN USTU 2B BILGI PANELI (ASCII HUD - H ILE GIZLE/GOSTER)
 * ============================================================================ */
static void drawHUD(void) {
    char statusLine[160];
    const char *camNames[3] = { "ORBIT", "FOLLOW", "OVERVIEW" };

    if (!gState.showHUD) return;

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_FOG);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0.0, (double)gWinW, 0.0, (double)gWinH);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    /* Yari saydam koyu arka plan kutusu */
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.05f, 0.07f, 0.12f, 0.72f);
    glBegin(GL_QUADS);
    glVertex2f(12.0f, (float)gWinH - 12.0f);
    glVertex2f(472.0f, (float)gWinH - 12.0f);
    glVertex2f(472.0f, (float)gWinH - 212.0f);
    glVertex2f(12.0f, (float)gWinH - 212.0f);
    glEnd();
    glDisable(GL_BLEND);

    /* Baslik ve anlik durum satiri */
    glColor3f(1.0f, 0.80f, 0.36f);
    drawBitmapText(24.0f, (float)gWinH - 34.0f, GLUT_BITMAP_HELVETICA_18,
                   "MARS ROVER 3D SCENE (OpenGL / GLUT)");

    snprintf(statusLine, sizeof(statusLine),
             "Lights [1]Sun:%s [2]Spot:%s [3]Beacon:%s | [N]%s | [C]%s | Demo:%s",
             gState.lightSunOn ? "ON" : "OFF",
             gState.lightSpotOn ? "ON" : "OFF",
             gState.lightBeaconOn ? "ON" : "OFF",
             gState.nightMode ? "NIGHT" : "DAY",
             camNames[gState.cameraMode],
             gState.demoMode ? "ON" : "OFF");
    glColor3f(0.55f, 0.94f, 1.0f);
    drawBitmapText(24.0f, (float)gWinH - 58.0f, GLUT_BITMAP_HELVETICA_12, statusLine);

    /* Klavye kisayol rehberi */
    glColor3f(0.92f, 0.93f, 0.95f);
    drawBitmapText(24.0f, (float)gWinH - 82.0f, GLUT_BITMAP_HELVETICA_12,
                   "Drive: W/S Forward-Back | A/D Steer (6-wheel drive)");
    drawBitmapText(24.0f, (float)gWinH - 102.0f, GLUT_BITMAP_HELVETICA_12,
                   "Arm  : J/L Base Yaw | I/K Lift Pitch | U/O Gripper");
    drawBitmapText(24.0f, (float)gWinH - 122.0f, GLUT_BITMAP_HELVETICA_12,
                   "Parts: Q/E Camera Mast | P Solar Panels | T Radar | F Laser");
    drawBitmapText(24.0f, (float)gWinH - 142.0f, GLUT_BITMAP_HELVETICA_12,
                   "Scene: 1/2/3 Toggle Lights | N Day/Night | C Camera Mode");
    drawBitmapText(24.0f, (float)gWinH - 162.0f, GLUT_BITMAP_HELVETICA_12,
                   "View : Arrows or Mouse Drag = Orbit | +/- = Zoom");
    drawBitmapText(24.0f, (float)gWinH - 182.0f, GLUT_BITMAP_HELVETICA_12,
                   "Demo : SPACE Auto-Show | H Hide HUD | R Reset | ESC Exit");

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);

    glEnable(GL_FOG);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

/* ============================================================================
 * 8. KAMERA VE EKRAN CIZIM FONKSIYONLARI
 * ============================================================================ */
static void applyCamera(void) {
    float eyeX, eyeY, eyeZ;
    float targetX, targetY, targetZ;

    if (gState.cameraMode == 0) {
        /* Mod 0: Rover merkezli serbest Orbit kamerasi */
        float yawR = gState.camYaw * DEG2RAD;
        float pitchR = gState.camPitch * DEG2RAD;
        targetX = gState.x;
        targetY = 1.45f;
        targetZ = gState.z;
        eyeX = targetX + gState.camDist * cosf(pitchR) * sinf(yawR);
        eyeY = targetY + gState.camDist * sinf(pitchR);
        eyeZ = targetZ + gState.camDist * cosf(pitchR) * cosf(yawR);
    } else if (gState.cameraMode == 1) {
        /* Mod 1: Rover arkasindan dinamik Takip kamerasi */
        float rad = gState.yaw * DEG2RAD;
        targetX = gState.x + sinf(rad) * 2.5f;
        targetY = 1.35f;
        targetZ = gState.z + cosf(rad) * 2.5f;
        eyeX = gState.x - sinf(rad) * 7.8f;
        eyeY = 3.8f;
        eyeZ = gState.z - cosf(rad) * 7.8f;
    } else {
        /* Mod 2: Us ve Rover'i birlikte gosteren Genel Bakis */
        eyeX = 14.0f;
        eyeY = 13.5f;
        eyeZ = 19.0f;
        targetX = (gState.x + BASE_X) * 0.40f;
        targetY = 1.8f;
        targetZ = (gState.z + BASE_Z) * 0.40f;
    }

    if (eyeY < 0.6f) eyeY = 0.6f;
    gluLookAt(eyeX, eyeY, eyeZ, targetX, targetY, targetZ, 0.0, 1.0, 0.0);
}

static void display(void) {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    applyCamera();
    setupLightingAndAtmosphere();

    drawSkyAndMoons();
    drawTerrainAndGrid();
    drawCratersRocksAndMountains();
    drawMarsBase();
    drawRover();

    drawHUD();

    glutSwapBuffers();
}

static void reshape(int w, int h) {
    if (h == 0) h = 1;
    gWinW = w;
    gWinH = h;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(52.0, (double)w / (double)h, 0.25, 220.0);
    glMatrixMode(GL_MODELVIEW);
}

/* ============================================================================
 * 9. ANIMASYON VE FIZIK GUNCELLEME DONGUSU (~60 FPS)
 * ============================================================================ */
static void updateTimer(int value) {
    const float dt = 0.016f;
    float targetPanel;
    float rad;
    (void)value;

    gState.animTime += dt;

    /* --- Surekli basili surus tuslari (W/A/S/D) --- */
    if (gKeyDown['w']) {
        gState.speed = clampf(gState.speed + 8.5f * dt, -5.0f, 7.5f);
    } else if (gKeyDown['s']) {
        gState.speed = clampf(gState.speed - 8.5f * dt, -5.0f, 7.5f);
    } else {
        /* Yumusak durma surtunmesi */
        gState.speed *= 0.90f;
        if (fabsf(gState.speed) < 0.03f) gState.speed = 0.0f;
    }

    if (gKeyDown['a']) {
        gState.steerAngle = clampf(gState.steerAngle + 95.0f * dt, -28.0f, 28.0f);
    } else if (gKeyDown['d']) {
        gState.steerAngle = clampf(gState.steerAngle - 95.0f * dt, -28.0f, 28.0f);
    } else {
        gState.steerAngle *= 0.84f;
        if (fabsf(gState.steerAngle) < 0.2f) gState.steerAngle = 0.0f;
    }

    /* Rover hareketi: yerinde hafif donus + hiza bagli yonlenme ve tekerlek donusu */
    if (fabsf(gState.speed) > 0.05f) {
        float dirSign = (gState.speed >= 0.0f) ? 1.0f : -1.0f;
        gState.yaw += gState.steerAngle * 2.1f * dirSign * dt;
    } else if (gKeyDown['a'] || gKeyDown['d']) {
        /* Dururken yerinde eksen donusu (gercek rover tank donusu) */
        gState.yaw += gState.steerAngle * 1.4f * dt;
        gState.wheelSpin += gState.steerAngle * 2.0f * dt;
    }

    rad = gState.yaw * DEG2RAD;
    gState.x = clampf(gState.x + sinf(rad) * gState.speed * dt, -ARENA_LIMIT, ARENA_LIMIT);
    gState.z = clampf(gState.z + cosf(rad) * gState.speed * dt, -ARENA_LIMIT, ARENA_LIMIT);

    /* Tekerlek donus acisi gercek alinan yola orantili (deg = (ds / R) * 180/PI) */
    gState.wheelSpin += (gState.speed * dt / WHEEL_RADIUS) * (180.0f / PI);
    if (gState.wheelSpin > 360.0f) gState.wheelSpin -= 360.0f;
    if (gState.wheelSpin < -360.0f) gState.wheelSpin += 360.0f;

    /* --- Manuel bagimsiz parca kontrolleri --- */
    if (gKeyDown['q']) gState.mastYaw = clampf(gState.mastYaw + 80.0f * dt, -110.0f, 110.0f);
    if (gKeyDown['e']) gState.mastYaw = clampf(gState.mastYaw - 80.0f * dt, -110.0f, 110.0f);

    if (gKeyDown['j']) gState.armBaseYaw = clampf(gState.armBaseYaw + 75.0f * dt, -75.0f, 75.0f);
    if (gKeyDown['l']) gState.armBaseYaw = clampf(gState.armBaseYaw - 75.0f * dt, -75.0f, 75.0f);

    if (gKeyDown['i']) gState.armPitch = clampf(gState.armPitch + 65.0f * dt, -20.0f, 68.0f);
    if (gKeyDown['k']) gState.armPitch = clampf(gState.armPitch - 65.0f * dt, -20.0f, 68.0f);

    if (gKeyDown['u']) gState.gripperOpen = clampf(gState.gripperOpen + 55.0f * dt, 6.0f, 42.0f);
    if (gKeyDown['o']) gState.gripperOpen = clampf(gState.gripperOpen - 55.0f * dt, 6.0f, 42.0f);

    /* Orbit kamera ok tuslari ve zoom */
    if (gSpecialDown[0]) gState.camYaw -= 70.0f * dt;
    if (gSpecialDown[1]) gState.camYaw += 70.0f * dt;
    if (gSpecialDown[2]) gState.camPitch = clampf(gState.camPitch + 55.0f * dt, 6.0f, 80.0f);
    if (gSpecialDown[3]) gState.camPitch = clampf(gState.camPitch - 55.0f * dt, 6.0f, 80.0f);
    if (gKeyDown['+'] || gKeyDown['=']) gState.camDist = clampf(gState.camDist - 8.0f * dt, 5.0f, 34.0f);
    if (gKeyDown['-'] || gKeyDown['_']) gState.camDist = clampf(gState.camDist + 8.0f * dt, 5.0f, 34.0f);

    /* --- Otomatik Demo Modu (Space): Tum parcalari koreografik sergiler --- */
    if (gState.demoMode) {
        if (!gKeyDown['q'] && !gKeyDown['e']) {
            gState.mastYaw = sinf(gState.animTime * 1.4f) * 65.0f;
        }
        if (!gKeyDown['j'] && !gKeyDown['l']) {
            gState.armBaseYaw = sinf(gState.animTime * 1.1f) * 52.0f;
        }
        if (!gKeyDown['i'] && !gKeyDown['k']) {
            gState.armPitch = 24.0f + sinf(gState.animTime * 1.8f) * 28.0f;
        }
        if (!gKeyDown['u'] && !gKeyDown['o']) {
            gState.gripperOpen = 24.0f + sinf(gState.animTime * 3.2f) * 15.0f;
        }
        gState.camYaw += 16.0f * dt;
    }

    /* Gunes panelleri yumusak acilma/katlanma animasyonu */
    targetPanel = gState.panelsDeployed ? 82.0f : 4.0f;
    gState.panelAngle += (targetPanel - gState.panelAngle) * 5.0f * dt;

    /* Radar canagi bagimsiz donus animasyonu */
    if (gState.radarActive) {
        gState.radarAngle += 55.0f * dt;
        if (gState.radarAngle >= 360.0f) gState.radarAngle -= 360.0f;
    }

    glutPostRedisplay();
    glutTimerFunc(16, updateTimer, 0);
}

/* ============================================================================
 * 10. KLAVYE, FARE GIRISLERI VE PROGRAM GIRIS NOKTASI
 * ============================================================================ */
static void keyboardDown(unsigned char key, int x, int y) {
    unsigned char k = (unsigned char)tolower(key);
    (void)x;
    (void)y;

    gKeyDown[k] = 1;

    switch (k) {
        case 27: /* ESC */
            if (gQuadric) {
                gluDeleteQuadric(gQuadric);
                gQuadric = NULL;
            }
            exit(0);
            break;
        case 'p':
            gState.panelsDeployed = !gState.panelsDeployed;
            break;
        case 't':
            gState.radarActive = !gState.radarActive;
            break;
        case 'f':
            gState.laserActive = !gState.laserActive;
            break;
        case '1':
            gState.lightSunOn = !gState.lightSunOn;
            break;
        case '2':
            gState.lightSpotOn = !gState.lightSpotOn;
            break;
        case '3':
            gState.lightBeaconOn = !gState.lightBeaconOn;
            break;
        case 'n':
            gState.nightMode = !gState.nightMode;
            break;
        case 'c':
            gState.cameraMode = (gState.cameraMode + 1) % 3;
            break;
        case ' ':
            gState.demoMode = !gState.demoMode;
            if (gState.demoMode) {
                gState.laserActive = 1;
            }
            break;
        case 'h':
            gState.showHUD = !gState.showHUD;
            break;
        case 'r':
            resetState();
            break;
        default:
            break;
    }
}

static void keyboardUp(unsigned char key, int x, int y) {
    unsigned char k = (unsigned char)tolower(key);
    (void)x;
    (void)y;
    gKeyDown[k] = 0;
}

static void specialDown(int key, int x, int y) {
    (void)x;
    (void)y;
    if (key == GLUT_KEY_LEFT)  gSpecialDown[0] = 1;
    if (key == GLUT_KEY_RIGHT) gSpecialDown[1] = 1;
    if (key == GLUT_KEY_UP)    gSpecialDown[2] = 1;
    if (key == GLUT_KEY_DOWN)  gSpecialDown[3] = 1;
}

static void specialUp(int key, int x, int y) {
    (void)x;
    (void)y;
    if (key == GLUT_KEY_LEFT)  gSpecialDown[0] = 0;
    if (key == GLUT_KEY_RIGHT) gSpecialDown[1] = 0;
    if (key == GLUT_KEY_UP)    gSpecialDown[2] = 0;
    if (key == GLUT_KEY_DOWN)  gSpecialDown[3] = 0;
}

static void mouseButton(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON) {
        gMouseDragging = (state == GLUT_DOWN);
        gLastMouseX = x;
        gLastMouseY = y;
    } else if (button == 3 && state == GLUT_DOWN) {
        /* Fare tekerlegi yakinlastir */
        gState.camDist = clampf(gState.camDist - 1.0f, 5.0f, 34.0f);
    } else if (button == 4 && state == GLUT_DOWN) {
        /* Fare tekerlegi uzaklastir */
        gState.camDist = clampf(gState.camDist + 1.0f, 5.0f, 34.0f);
    }
}

static void mouseMotion(int x, int y) {
    if (!gMouseDragging) return;
    gState.camYaw -= (float)(x - gLastMouseX) * 0.45f;
    gState.camPitch = clampf(gState.camPitch + (float)(y - gLastMouseY) * 0.35f, 6.0f, 80.0f);
    gLastMouseX = x;
    gLastMouseY = y;
}

static void initOpenGL(void) {
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_NORMALIZE);
    glShadeModel(GL_SMOOTH);
    glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, GL_TRUE);

    glEnable(GL_FOG);
    glFogi(GL_FOG_MODE, GL_EXP2);
    glHint(GL_FOG_HINT, GL_NICEST);

    gQuadric = gluNewQuadric();
    gluQuadricNormals(gQuadric, GLU_SMOOTH);

    initStars();
    resetState();
}

int main(int argc, char **argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(WINDOW_INIT_W, WINDOW_INIT_H);
    glutInitWindowPosition(80, 50);
    glutCreateWindow("Mars Rover 3D Scene - C / OpenGL");

    initOpenGL();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboardDown);
    glutKeyboardUpFunc(keyboardUp);
    glutSpecialFunc(specialDown);
    glutSpecialUpFunc(specialUp);
    glutMouseFunc(mouseButton);
    glutMotionFunc(mouseMotion);
    glutTimerFunc(16, updateTimer, 0);

    glutMainLoop();
    return 0;
}
