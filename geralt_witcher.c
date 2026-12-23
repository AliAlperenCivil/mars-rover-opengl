/*
 * ============================================================================
 *  WITCHER 3: GERALT OF RIVIA & KAER MORHEN AVLUSU - 3B OPENGL SAHNESI
 * ============================================================================
 *  Teknolojiler : C / OpenGL (Standart GLUT + GLU - FreeGLUT uyumlu)
 *  Derleme (Win): gcc geralt_witcher.c -o geralt_witcher.exe -Wall -Wextra -lfreeglut -lopengl32 -lglu32 -lm
 *  Derleme (Lin): gcc geralt_witcher.c -o geralt_witcher -Wall -Wextra -lglut -lGL -lGLU -lm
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
#define STAR_COUNT  180
#define EMBER_COUNT 28

/* ============================================================================
 * 1. SAHNE DURUMU VE SABIT CEVRE VERILERI
 * ============================================================================ */
typedef struct {
    float x, z, yaw, speed, walkPhase, walkBlend;
    float headYaw, torsoYaw, rArmPitch, rElbowPitch, lArmPitch;
    int   activeSword;     /* 0: Kinda, 1: Celik Kilic, 2: Gumus Kilic */
    float slashTimer, igniTimer, dummyWobble;
    int   quenActive, combatStance, medallionAlert;
    int   lightMoonOn, lightFireOn, lightSignOn, duskMode;
    int   cameraMode, demoMode, showHUD;
    float camYaw, camPitch, camDist, animTime;
} SceneState;

static SceneState g;
static GLUquadric *gQuad = NULL;
static int gWinW = 1280, gWinH = 760, gDrag = 0, gLastX = 0, gLastY = 0;
static unsigned char gKey[256];
static int gSpec[4]; /* 0:Sol, 1:Sag, 2:Yukari, 3:Asagi */
static float gStars[STAR_COUNT][4], gEmbers[EMBER_COUNT][4];

static const float FIRE_X = 5.2f, FIRE_Z = -3.8f;
static const float DUMMY_X = -5.0f, DUMMY_Z = -3.2f;
static const float gPines[][3] = {
    {-19.5f,-18.5f,1.35f}, {-11.0f,-20.0f,1.20f}, {  2.5f,-21.0f,1.40f}, { 12.0f,-19.5f,1.25f},
    { 19.5f,-15.0f,1.30f}, { 18.5f, -2.0f,1.15f}, { 17.5f,  7.5f,1.28f}, { 11.5f, 15.5f,1.10f},
    { -4.5f, 16.5f,1.22f}, {-15.5f, 14.0f,1.30f}, {-20.5f,  5.0f,1.18f}, {-21.0f, -5.5f,1.35f}
};
static const float gRocks[][4] = {
    { 10.5f, -9.5f,1.10f,0.72f}, { 12.0f,  4.5f,0.95f,0.60f}, {-11.0f,  8.5f,1.20f,0.78f},
    {  8.2f, 10.5f,0.85f,0.55f}, { -9.5f,-11.5f,1.00f,0.65f}, {  3.0f,-11.8f,0.70f,0.45f},
    {-12.8f, -1.5f,0.90f,0.58f}, { 13.5f, -3.0f,1.15f,0.74f}
};

/* ============================================================================
 * 2. YARDIMCI GEOMETRI, MATERYAL VE METIN FONKSIYONLARI
 * ============================================================================ */
static float clampf(float v, float lo, float hi) { return (v < lo) ? lo : ((v > hi) ? hi : v); }

static void resetState(void) {
    SceneState init = {
        0.0f, 1.5f, 12.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 14.0f, 0.0f,
        0, 0.0f, 0.0f, 0.0f,
        0, 0, 0,
        1, 1, 1, 0,
        0, 0, 1,
        24.0f, 16.0f, 6.2f, g.animTime
    };
    g = init;
}

static void initParticles(void) {
    unsigned int s = 20261223u;
    int i;
    for (i = 0; i < STAR_COUNT; ++i) {
        float th, ph;
        s = s * 1664525u + 1013904223u; th = ((float)(s & 0xFFFFu) / 65535.0f) * 2.0f * PI;
        s = s * 1664525u + 1013904223u; ph = 0.14f + ((float)(s & 0xFFFFu) / 65535.0f) * (PI * 0.42f);
        s = s * 1664525u + 1013904223u;
        gStars[i][0] = 95.0f * cosf(ph) * cosf(th);
        gStars[i][1] = 95.0f * sinf(ph);
        gStars[i][2] = 95.0f * cosf(ph) * sinf(th);
        gStars[i][3] = 0.50f + 0.50f * ((float)(s & 0xFFFFu) / 65535.0f);
    }
    for (i = 0; i < EMBER_COUNT; ++i) {
        s = s * 1664525u + 1013904223u; gEmbers[i][0] = ((float)(s & 0xFFFFu) / 65535.0f) * 2.0f * PI;
        s = s * 1664525u + 1013904223u; gEmbers[i][1] = 0.15f + 0.85f * ((float)(s & 0xFFFFu) / 65535.0f);
        s = s * 1664525u + 1013904223u; gEmbers[i][2] = (float)(s & 0xFFFFu) / 65535.0f;
        s = s * 1664525u + 1013904223u; gEmbers[i][3] = 0.55f + 0.70f * ((float)(s & 0xFFFFu) / 65535.0f);
    }
}

static void setMatEmA(float r, float gr, float b, float a, float spec, float shine,
                      float er, float eg, float eb) {
    GLfloat amb[4] = { r * 0.36f, gr * 0.36f, b * 0.36f, a };
    GLfloat dif[4] = { r, gr, b, a }, spe[4] = { spec, spec, spec, a }, emi[4] = { er, eg, eb, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, amb);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, dif);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, spe);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shine);
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emi);
}
static void setMatEm(float r, float gr, float b, float spec, float shine, float er, float eg, float eb) {
    setMatEmA(r, gr, b, 1.0f, spec, shine, er, eg, eb);
}
static void setMat(float r, float gr, float b, float spec, float shine) {
    setMatEmA(r, gr, b, 1.0f, spec, shine, 0.0f, 0.0f, 0.0f);
}

static void drawBox(float x, float y, float z, float sx, float sy, float sz) {
    glPushMatrix(); glTranslatef(x, y, z); glScalef(sx, sy, sz); glutSolidCube(1.0); glPopMatrix();
}
static void drawBoxZ(float x, float y, float z, float ang, float sx, float sy, float sz) {
    glPushMatrix(); glTranslatef(x, y, z); glRotatef(ang, 0,0,1); glScalef(sx, sy, sz); glutSolidCube(1.0); glPopMatrix();
}
static void drawSphere(float x, float y, float z, float r, int sl) {
    glPushMatrix(); glTranslatef(x, y, z); glutSolidSphere(r, sl, sl); glPopMatrix();
}
static void drawEllipsoid(float x, float y, float z, float sx, float sy, float sz, int sl) {
    glPushMatrix(); glTranslatef(x, y, z); glScalef(sx, sy, sz); glutSolidSphere(1.0, sl, sl); glPopMatrix();
}
static void drawUpCone(float x, float y, float z, float r, float h, int sl) {
    glPushMatrix(); glTranslatef(x, y, z); glRotatef(-90.0f, 1,0,0); glutSolidCone(r, h, sl, 1); glPopMatrix();
}

/* Z ekseni boyunca kapali silindir (tum GLUT surumleriyle uyumlu) */
static void drawCyl(float r0, float r1, float len, int sl) {
    gluCylinder(gQuad, r0, r1, len, sl, 1);
    glPushMatrix(); glRotatef(180.0f, 1,0,0); gluDisk(gQuad, 0.0, r0, sl, 1); glPopMatrix();
    glPushMatrix(); glTranslatef(0, 0, len);  gluDisk(gQuad, 0.0, r1, sl, 1); glPopMatrix();
}
static void drawVertCyl(float x, float y, float z, float r0, float r1, float len, int sl) {
    glPushMatrix(); glTranslatef(x, y, z); glRotatef(-90.0f, 1,0,0); drawCyl(r0, r1, len, sl); glPopMatrix();
}
static void drawDownCyl(float y, float r0, float r1, float len, int sl) {
    glPushMatrix(); glTranslatef(0.0f, y, 0.0f); glRotatef(90.0f, 1,0,0); drawCyl(r0, r1, len, sl); glPopMatrix();
}
static void drawText(float x, float y, void *font, const char *s) {
    glRasterPos2f(x, y);
    while (*s) glutBitmapCharacter(font, *s++);
}
static void applyLight(GLenum id, const GLfloat *pos, const GLfloat *amb,
                       const GLfloat *dif, const GLfloat *spe) {
    glEnable(id);
    glLightfv(id, GL_POSITION, pos); glLightfv(id, GL_AMBIENT, amb);
    glLightfv(id, GL_DIFFUSE, dif);  glLightfv(id, GL_SPECULAR, spe);
}

/* ============================================================================
 * 3. COKLU AYDINLATMA VE ATMOSFER (3 BAGIMSIZ ISIK + GL_FOG)
 * ============================================================================ */
static void setupLighting(void) {
    GLfloat skyNight[4] = {0.04f,0.06f,0.12f,1}, skyDusk[4] = {0.16f,0.14f,0.23f,1};
    GLfloat ambNight[4] = {0.16f,0.19f,0.26f,1}, ambDusk[4] = {0.24f,0.20f,0.24f,1};
    GLfloat *sky = g.duskMode ? skyDusk : skyNight;
    float yr = g.yaw * DEG2RAD, fx = sinf(yr), fz = cosf(yr);

    glClearColor(sky[0], sky[1], sky[2], 1.0f);
    glFogfv(GL_FOG_COLOR, sky);
    glFogf(GL_FOG_DENSITY, g.duskMode ? 0.010f : 0.013f);
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, g.duskMode ? ambDusk : ambNight);

    /* GL_LIGHT0: Dolunay (gece) / Alacakaranlik gunesi (yonlu ana isik) */
    if (g.lightMoonOn) {
        GLfloat pos[4] = {24.0f, 34.0f, 22.0f, 0.0f};
        GLfloat amb[4] = {g.duskMode?0.20f:0.14f, g.duskMode?0.17f:0.16f, g.duskMode?0.18f:0.22f, 1};
        GLfloat dif[4] = {g.duskMode?0.95f:0.68f, g.duskMode?0.76f:0.76f, g.duskMode?0.64f:0.95f, 1};
        GLfloat spe[4] = {0.80f, 0.85f, 0.96f, 1.0f};
        applyLight(GL_LIGHT0, pos, amb, dif, spe);
    } else glDisable(GL_LIGHT0);

    /* GL_LIGHT1: Kaer Morhen Kamp Atesi (titresen sicak noktasal isik) */
    if (g.lightFireOn) {
        float flk = 0.86f + 0.10f * sinf(g.animTime * 9.5f) + 0.06f * cosf(g.animTime * 17.0f);
        GLfloat pos[4] = {FIRE_X, 1.35f + 0.08f * sinf(g.animTime * 12.0f), FIRE_Z, 1.0f};
        GLfloat amb[4] = {0.14f*flk, 0.06f*flk, 0.02f, 1}, dif[4] = {flk, 0.50f*flk, 0.16f*flk, 1};
        GLfloat spe[4] = {flk, 0.62f*flk, 0.25f*flk, 1};
        applyLight(GL_LIGHT1, pos, amb, dif, spe);
        glLightf(GL_LIGHT1, GL_CONSTANT_ATTENUATION, 0.65f);
        glLightf(GL_LIGHT1, GL_LINEAR_ATTENUATION, 0.075f);
        glLightf(GL_LIGHT1, GL_QUADRATIC_ATTENUATION, 0.012f);
    } else glDisable(GL_LIGHT1);

    /* GL_LIGHT2: Geralt'a Bagli Dinamik Witcher Isareti / On Dolgu Isigi */
    if (g.lightSignOn) {
        GLfloat pos[4] = {g.x + fx * 1.45f, 2.25f, g.z + fz * 1.45f, 1.0f};
        GLfloat amb[4] = {0.06f, 0.07f, 0.09f, 1}, dif[4] = {0.48f, 0.56f, 0.72f, 1};
        GLfloat spe[4] = {0.62f, 0.72f, 0.88f, 1};
        if (g.igniTimer > 0.01f) {
            float p = 0.75f + 0.25f * sinf(g.animTime * 28.0f);
            pos[0] = g.x + fx * 1.65f; pos[1] = 1.85f; pos[2] = g.z + fz * 1.65f;
            dif[0] = p; dif[1] = 0.42f * p; dif[2] = 0.08f;
            spe[0] = 1.0f; spe[1] = 0.60f; spe[2] = 0.20f;
        } else if (g.quenActive) {
            float p = 0.82f + 0.18f * sinf(g.animTime * 6.0f);
            pos[0] = g.x; pos[1] = 1.75f; pos[2] = g.z;
            dif[0] = 0.96f * p; dif[1] = 0.78f * p; dif[2] = 0.22f * p;
            spe[0] = 1.0f; spe[1] = 0.88f; spe[2] = 0.45f;
        } else if (g.medallionAlert) {
            float p = 0.65f + 0.35f * sinf(g.animTime * 16.0f);
            dif[0] = 0.90f * p; dif[1] = 0.20f * p; dif[2] = 0.16f * p;
        }
        applyLight(GL_LIGHT2, pos, amb, dif, spe);
        glLightf(GL_LIGHT2, GL_CONSTANT_ATTENUATION, 0.75f);
        glLightf(GL_LIGHT2, GL_LINEAR_ATTENUATION, 0.14f);
        glLightf(GL_LIGHT2, GL_QUADRATIC_ATTENUATION, 0.025f);
    } else glDisable(GL_LIGHT2);
}

/* ============================================================================
 * 4. KAER MORHEN AVLUSU VE ARKA PLAN TASARIMI
 * ============================================================================ */
static void drawSkyAndGround(void) {
    const int N = 40;
    const float H = 36.0f, step = (2.0f * H) / (float)N;
    int i, ix, iz;

    /* Yildizlar + Dolunay / Alacakaranlik Gunesi */
    glDisable(GL_LIGHTING); glDisable(GL_FOG);
    if (!g.duskMode) {
        glPointSize(2.0f);
        glBegin(GL_POINTS);
        for (i = 0; i < STAR_COUNT; ++i) {
            float b = gStars[i][3] * (0.78f + 0.22f * sinf(g.animTime * 2.0f + (float)i));
            glColor3f(b * 0.90f, b * 0.94f, b);
            glVertex3f(gStars[i][0], gStars[i][1], gStars[i][2]);
        }
        glEnd();
    }
    if (g.duskMode) {
        glColor3f(1.00f, 0.72f, 0.42f);
        drawSphere(42.0f, 26.0f, -78.0f, 2.5f, 20);
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE);
        glColor4f(1.00f, 0.56f, 0.22f, 0.22f);
        drawSphere(42.0f, 26.0f, -78.0f, 4.3f, 18);
        glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    } else {
        glColor3f(0.88f, 0.92f, 1.00f);
        drawSphere(36.0f, 38.0f, -66.0f, 3.2f, 20);
    }
    glEnable(GL_FOG); glEnable(GL_LIGHTING);

    /* Ufukta Mavi Daglar (Blue Mountains) silueti */
    setMat(0.11f, 0.13f, 0.18f, 0.08f, 8.0f);
    for (i = 0; i < 20; ++i) {
        float a = (float)i * (2.0f * PI / 20.0f), d = 56.0f + 9.0f * sinf((float)i * 1.9f);
        drawUpCone(cosf(a) * d, -0.5f, sinf(a) * d,
                   10.0f + 5.0f * fabsf(sinf((float)i * 2.1f)),
                   14.0f + 10.0f * fabsf(cosf((float)i * 1.3f)), 7);
    }

    /* Avlu tas zemini ve cevre dag topragi */
    for (iz = 0; iz < N; ++iz) {
        float z0 = -H + (float)iz * step, z1 = z0 + step;
        glBegin(GL_QUAD_STRIP);
        for (ix = 0; ix <= N; ++ix) {
            float x = -H + (float)ix * step, n = 0.025f * sinf(x * 0.7f) * cosf(z0 * 0.7f);
            if (x > -16.5f && x < 16.5f && z0 > -15.8f && z0 < 14.8f)
                setMat(0.24f + n, 0.24f + n, 0.26f + n, 0.18f, 18.0f);
            else
                setMat(0.16f + n, 0.18f + n, 0.16f + n, 0.06f, 8.0f);
            glNormal3f(0.0f, 1.0f, 0.0f);
            glVertex3f(x, 0.0f, z0); glVertex3f(x, 0.0f, z1);
        }
        glEnd();
    }

    /* GL_LINES ile tas avlu doseme cizgileri */
    glDisable(GL_LIGHTING); glColor3f(0.12f, 0.13f, 0.15f);
    glBegin(GL_LINES);
    for (ix = -16; ix <= 16; ix += 2) { glVertex3f((float)ix, 0.015f, -15.5f); glVertex3f((float)ix, 0.015f, 14.5f); }
    for (iz = -15; iz <= 14; iz += 2) { glVertex3f(-16.0f, 0.015f, (float)iz); glVertex3f(16.0f, 0.015f, (float)iz); }
    glEnd();
    glEnable(GL_LIGHTING);
}

static void drawTorchSconce(float x, float y, float z) {
    float flk = 0.85f + 0.15f * sinf(g.animTime * 14.0f + x);
    setMat(0.16f, 0.15f, 0.14f, 0.5f, 36.0f);
    drawBox(x, y - 0.18f, z - 0.15f, 0.12f, 0.30f, 0.35f);
    drawVertCyl(x, y - 0.22f, z + 0.05f, 0.05f, 0.08f, 0.42f, 8);
    setMatEm(1.0f, 0.58f, 0.14f, 0.2f, 8.0f, 0.95f * flk, 0.48f * flk, 0.10f);
    drawUpCone(x, y + 0.18f, z + 0.05f, 0.14f, 0.45f * flk, 8);
}

static void drawKaerMorhenFortress(void) {
    int i;
    /* Kuzey ana sur + mazgallar + payandalar */
    setMat(0.28f, 0.28f, 0.30f, 0.15f, 16.0f);
    drawBox(0.0f, 3.4f, -16.0f, 32.0f, 6.8f, 1.6f);
    for (i = -15; i <= 15; i += 2) drawBox((float)i, 7.25f, -16.0f, 1.05f, 0.95f, 1.75f);
    setMat(0.24f, 0.24f, 0.27f, 0.14f, 14.0f);
    for (i = -12; i <= 12; i += 6) if (i != 0) drawBox((float)i, 2.8f, -14.9f, 1.1f, 5.6f, 0.85f);

    /* Kemerli kale kapisi + demir kusaklar + iki duvar mesalesi */
    setMat(0.22f, 0.22f, 0.25f, 0.16f, 16.0f);
    drawBox(-2.25f, 2.4f, -15.05f, 0.75f, 4.8f, 0.65f);
    drawBox( 2.25f, 2.4f, -15.05f, 0.75f, 4.8f, 0.65f);
    drawBox( 0.0f,  5.0f, -15.05f, 5.25f, 0.85f, 0.70f);
    setMat(0.22f, 0.14f, 0.09f, 0.15f, 12.0f); drawBox(0.0f, 2.25f, -15.18f, 3.8f, 4.5f, 0.30f);
    setMat(0.15f, 0.16f, 0.18f, 0.65f, 52.0f);
    drawBox(0.0f, 2.25f, -15.00f, 0.10f, 4.5f, 0.10f);
    drawBox(0.0f, 1.35f, -15.00f, 3.8f, 0.14f, 0.12f);
    drawBox(0.0f, 3.25f, -15.00f, 3.8f, 0.14f, 0.12f);
    drawTorchSconce(-3.2f, 3.3f, -14.9f);
    drawTorchSconce( 3.2f, 3.3f, -14.9f);

    /* Bati yan sur + yikik dogu sur parcasi */
    setMat(0.27f, 0.27f, 0.29f, 0.14f, 14.0f);
    drawBox(-16.5f, 2.9f, -4.5f, 1.5f, 5.8f, 22.0f);
    for (i = -14; i <= 5; i += 2) drawBox(-16.5f, 6.2f, (float)i, 1.65f, 0.85f, 1.05f);
    drawBox(16.5f, 2.2f, -10.0f, 1.5f, 4.4f, 11.0f);
    drawBox(16.5f, 1.3f,  -3.5f, 1.4f, 2.6f, 3.2f);

    /* Kuzeybati Gozetleme Kulesi */
    setMat(0.29f, 0.29f, 0.32f, 0.16f, 18.0f); drawVertCyl(-15.8f,  0.0f, -15.4f, 2.85f, 2.65f, 11.2f, 16);
    setMat(0.22f, 0.23f, 0.26f, 0.18f, 20.0f); drawVertCyl(-15.8f, 10.9f, -15.4f, 3.10f, 3.10f,  0.65f, 16);
    setMat(0.15f, 0.16f, 0.20f, 0.22f, 24.0f); drawUpCone(-15.8f, 11.5f, -15.4f, 3.35f, 4.4f, 16);
    setMatEm(0.95f, 0.68f, 0.25f, 0.2f, 12.0f, 0.80f, 0.50f, 0.14f);
    drawBox(-13.8f, 8.2f, -13.5f, 0.36f, 0.95f, 0.36f);
    drawBox(-13.8f, 5.4f, -13.5f, 0.36f, 0.85f, 0.36f);
}

static void drawCampfireAndProps(void) {
    int i;
    /* 1. Kamp Atesi (tas cember + odunlar + titresen alevler + 28 ucusan koz) */
    glPushMatrix();
    glTranslatef(FIRE_X, 0.0f, FIRE_Z);
    setMat(0.32f, 0.31f, 0.33f, 0.12f, 10.0f);
    for (i = 0; i < 10; ++i) {
        float a = (float)i * (2.0f * PI / 10.0f);
        drawEllipsoid(cosf(a) * 1.02f, 0.18f, sinf(a) * 1.02f, 0.30f, 0.20f, 0.26f, 8);
    }
    setMat(0.24f, 0.14f, 0.08f, 0.08f, 6.0f);
    for (i = 0; i < 4; ++i) {
        glPushMatrix(); glRotatef((float)i * 45.0f + 12.0f, 0,1,0);
        glTranslatef(0.0f, 0.14f, -0.70f); drawCyl(0.11f, 0.09f, 1.40f, 8); glPopMatrix();
    }
    if (g.lightFireOn) {
        float t = g.animTime;
        float s1 = 0.88f + 0.18f * sinf(t * 11.0f), s2 = 0.84f + 0.20f * cosf(t * 15.0f);
        float s3 = 0.86f + 0.18f * sinf(t * 13.5f + 1.4f);
        setMatEm(0.92f, 0.26f, 0.05f, 0.1f, 6.0f, 0.88f, 0.24f, 0.04f);
        drawEllipsoid(0.0f, 0.12f, 0.0f, 0.66f, 0.13f, 0.66f, 12);

        /* Cok dilli titresen kamp atesi (ayri acili kirmizi-turuncu-sari diller) */
        setMatEm(1.0f, 0.32f, 0.04f, 0.1f, 8.0f, 0.96f, 0.28f, 0.03f);
        glPushMatrix(); glTranslatef( 0.20f, 0.16f,  0.12f); glRotatef( 14.0f*sinf(t*9.0f), 0,0,1); drawUpCone(0,0,0, 0.22f, 0.92f*s2, 8); glPopMatrix();
        glPushMatrix(); glTranslatef(-0.22f, 0.16f, -0.10f); glRotatef(-16.0f*cosf(t*10.0f),1,0,1); drawUpCone(0,0,0, 0.23f, 0.98f*s3, 8); glPopMatrix();
        glPushMatrix(); glTranslatef( 0.04f, 0.16f, -0.22f); glRotatef( 12.0f*sinf(t*12.0f),1,0,0); drawUpCone(0,0,0, 0.20f, 0.86f*s1, 8); glPopMatrix();

        setMatEm(1.0f, 0.68f, 0.12f, 0.1f, 8.0f, 1.0f, 0.62f, 0.10f);
        drawUpCone(0.04f * sinf(t * 10.0f), 0.18f, 0.04f * cosf(t * 9.0f), 0.27f, 1.28f * s1, 9);
        drawUpCone(-0.12f, 0.18f, 0.14f, 0.19f, 0.95f * s2, 8);

        setMatEm(1.0f, 0.95f, 0.58f, 0.1f, 8.0f, 1.0f, 0.92f, 0.45f);
        drawUpCone(0.02f, 0.20f, 0.02f, 0.14f, 0.78f * s3, 8);

        /* Yari saydam sicak ates halesi */
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE);
        setMatEmA(1.0f, 0.46f, 0.08f, 0.24f, 0.1f, 8.0f, 1.0f, 0.42f, 0.06f);
        drawUpCone(0.0f, 0.14f, 0.0f, 0.52f, 1.48f * s1, 10);
        glDepthMask(GL_TRUE); glDisable(GL_BLEND);

        setMatEm(1.0f, 0.55f, 0.12f, 0.1f, 8.0f, 1.0f, 0.52f, 0.10f);
        for (i = 0; i < EMBER_COUNT; ++i) {
            float cyc = fmodf(gEmbers[i][2] + t * 0.28f * gEmbers[i][3], 1.0f);
            float ang = gEmbers[i][0] + t * 0.9f, rad = gEmbers[i][1] * (0.55f + cyc * 1.45f);
            drawSphere(cosf(ang) * rad, 0.35f + cyc * 4.4f, sinf(ang) * rad, 0.036f * (1.0f - 0.65f * cyc), 6);
        }
    }
    glPopMatrix();

    /* 2. Ahsap Talim Mankeni (yakininda kilic savrulunca sallanir) */
    glPushMatrix();
    glTranslatef(DUMMY_X, 0.0f, DUMMY_Z);
    glRotatef(28.0f, 0,1,0);
    if (g.dummyWobble > 0.01f)
        glRotatef(sinf(g.animTime * 26.0f) * 14.0f * g.dummyWobble, 1.0f, 0.0f, 0.6f);
    setMat(0.32f, 0.21f, 0.12f, 0.10f, 8.0f);
    drawVertCyl(0.0f, 0.0f, 0.0f, 0.09f, 0.08f, 2.35f, 10);
    drawBox(0.0f, 1.72f, 0.0f, 1.35f, 0.12f, 0.12f);
    setMat(0.62f, 0.52f, 0.30f, 0.08f, 6.0f); drawVertCyl(0.0f, 1.02f, 0.0f, 0.28f, 0.33f, 0.92f, 12);
    setMat(0.28f, 0.18f, 0.10f, 0.15f, 12.0f);
    drawVertCyl(0.0f, 1.25f, 0.0f, 0.32f, 0.32f, 0.10f, 12);
    drawVertCyl(0.0f, 1.60f, 0.0f, 0.34f, 0.34f, 0.10f, 12);
    setMat(0.34f, 0.36f, 0.40f, 0.70f, 56.0f); drawVertCyl(0.0f, 1.98f, 0.0f, 0.20f, 0.18f, 0.38f, 12);
    glPopMatrix();

    /* 3. Cam Agaclari (12 adet) + Avlu Kayalari */
    for (i = 0; i < (int)(sizeof(gPines) / sizeof(gPines[0])); ++i) {
        float sc = gPines[i][2];
        glPushMatrix(); glTranslatef(gPines[i][0], 0.0f, gPines[i][1]); glScalef(sc, sc, sc);
        setMat(0.24f, 0.15f, 0.09f, 0.06f, 6.0f); drawVertCyl(0, 0, 0, 0.28f, 0.18f, 2.1f, 8);
        setMat(0.10f, 0.22f, 0.13f, 0.08f, 10.0f);
        drawUpCone(0, 1.7f, 0, 1.85f, 3.0f, 9);
        drawUpCone(0, 3.4f, 0, 1.42f, 2.6f, 9);
        drawUpCone(0, 4.9f, 0, 0.95f, 2.2f, 9);
        glPopMatrix();
    }
    setMat(0.27f, 0.27f, 0.29f, 0.10f, 10.0f);
    for (i = 0; i < (int)(sizeof(gRocks) / sizeof(gRocks[0])); ++i)
        drawEllipsoid(gRocks[i][0], gRocks[i][3] * 0.48f, gRocks[i][1],
                      gRocks[i][2], gRocks[i][3], gRocks[i][2] * 0.82f, 8);
}

/* ============================================================================
 * 5. WITCHER 3 GERALT OF RIVIA 3B MODELI (REFERANSA UYUMLU)
 * ============================================================================ */
static void drawWitcherSword(int isSilver, int drawBlade) {
    /* Kabza (Celik: sicak kahverengi deri, Gumus: koyu siyah-gumus) */
    if (isSilver) setMat(0.24f, 0.26f, 0.32f, 0.48f, 44.0f);
    else          setMat(0.54f, 0.32f, 0.18f, 0.28f, 22.0f);
    drawVertCyl(0.0f, -0.20f, 0.0f, 0.032f, 0.028f, 0.38f, 10);

    /* Topuz + Balcak (Gumus kilicta belirgin V-sekli, Celikte duz balcak) */
    setMat(0.84f, 0.86f, 0.92f, 0.92f, 84.0f);
    drawSphere(0.0f, isSilver ? -0.24f : -0.22f, 0.0f, isSilver ? 0.056f : 0.046f, 10);
    if (isSilver) {
        drawBox(0.0f, -0.24f, 0.0f, 0.110f, 0.030f, 0.110f);
        drawBoxZ( 0.105f, 0.23f, 0.0f,  32.0f, 0.23f, 0.040f, 0.048f);
        drawBoxZ(-0.105f, 0.23f, 0.0f, -32.0f, 0.23f, 0.040f, 0.048f);
        drawBox(0.0f, 0.18f, 0.0f, 0.09f, 0.055f, 0.055f);
    } else {
        drawBox(0.0f, 0.18f, 0.0f, 0.36f, 0.042f, 0.048f);
    }

    /* Namlu (sadece kilic eldeyken cizilir) */
    if (drawBlade) {
        if (isSilver) setMatEm(0.95f, 0.97f, 1.00f, 1.00f, 115.0f, 0.08f, 0.11f, 0.16f);
        else          setMat(0.80f, 0.83f, 0.88f, 0.92f, 92.0f);
        drawBox(0.0f, 0.88f, 0.0f, 0.074f, 1.34f, 0.024f);
        glPushMatrix(); glTranslatef(0, 1.55f, 0); glRotatef(-90.0f, 1,0,0);
        glScalef(1.0f, 0.34f, 1.0f); glutSolidCone(0.038f, 0.23f, 6, 1); glPopMatrix();
        setMat(0.48f, 0.52f, 0.58f, 0.72f, 64.0f);
        drawBox(0.0f, 0.82f, 0.0f, 0.016f, 1.12f, 0.028f);
    }
}

static void drawGeraltHead(void) {
    glPushMatrix();
    glTranslatef(0.0f, 2.16f, 0.02f);
    glRotatef(g.headYaw, 0.0f, 1.0f, 0.0f);

    /* Boyun, kafa, cene, burun, kas */
    setMat(0.76f, 0.60f, 0.50f, 0.16f, 14.0f);
    drawVertCyl(0.0f, -0.02f, 0.0f, 0.095f, 0.088f, 0.16f, 12);
    drawEllipsoid(0.0f, 0.28f, 0.01f, 0.155f, 0.195f, 0.170f, 16);
    drawBox(0.0f, 0.18f, 0.04f, 0.18f, 0.12f, 0.19f);
    drawBox(0.0f, 0.27f, 0.175f, 0.036f, 0.075f, 0.045f);
    drawBox(0.0f, 0.33f, 0.152f, 0.19f, 0.032f, 0.048f);

    /* Gri-beyaz sakal + sari kedi gozleri + sol goz yara izi */
    setMat(0.74f, 0.76f, 0.79f, 0.12f, 10.0f);
    drawEllipsoid(0.0f, 0.155f, 0.075f, 0.125f, 0.078f, 0.115f, 12);
    drawBox(0.0f, 0.215f, 0.155f, 0.125f, 0.026f, 0.040f);
    setMatEm(1.00f, 0.84f, 0.14f, 0.60f, 48.0f, 0.55f, 0.42f, 0.05f);
    drawSphere(-0.056f, 0.300f, 0.158f, 0.021f, 8);
    drawSphere( 0.056f, 0.300f, 0.158f, 0.021f, 8);
    setMat(0.05f, 0.04f, 0.03f, 0.30f, 30.0f);
    drawBox(-0.056f, 0.300f, 0.177f, 0.008f, 0.028f, 0.008f);
    drawBox( 0.056f, 0.300f, 0.177f, 0.008f, 0.028f, 0.008f);
    setMat(0.56f, 0.25f, 0.22f, 0.12f, 10.0f);
    drawBoxZ(0.068f, 0.305f, 0.166f, -14.0f, 0.015f, 0.135f, 0.012f);

    /* Beyaz sac + omuzlara dokulen yan tutamlar + iki parcali dogal at kuyrugu */
    setMat(0.90f, 0.92f, 0.95f, 0.30f, 26.0f);
    drawEllipsoid(0.0f, 0.36f, -0.02f, 0.178f, 0.140f, 0.190f, 14);
    drawEllipsoid(0.0f, 0.25f, -0.10f, 0.162f, 0.165f, 0.120f, 12);
    glPushMatrix(); glTranslatef(-0.152f, 0.15f, 0.02f); glRotatef( 10.0f, 0,0,1); drawEllipsoid(0,0,0, 0.048f, 0.195f, 0.064f, 10); glPopMatrix();
    glPushMatrix(); glTranslatef( 0.152f, 0.15f, 0.02f); glRotatef(-10.0f, 0,0,1); drawEllipsoid(0,0,0, 0.048f, 0.195f, 0.064f, 10); glPopMatrix();
    setMat(0.32f, 0.20f, 0.12f, 0.22f, 16.0f); drawSphere(0.0f, 0.27f, -0.19f, 0.046f, 8);
    setMat(0.88f, 0.90f, 0.94f, 0.28f, 24.0f);
    glPushMatrix();
    glTranslatef(0.0f, 0.26f, -0.20f);
    glRotatef(34.0f + 5.0f * sinf(g.walkPhase) * g.walkBlend, 1,0,0);
    drawEllipsoid(0.0f, -0.09f, 0.0f, 0.056f, 0.115f, 0.048f, 10);
    glTranslatef(0.0f, -0.17f, 0.0f);
    glRotatef(-20.0f + 4.0f * cosf(g.walkPhase) * g.walkBlend, 1,0,0);
    drawEllipsoid(0.0f, -0.09f, 0.0f, 0.040f, 0.120f, 0.036f, 10);
    glPopMatrix();
    glPopMatrix();
}

static void drawBackScabbard(float x, float y, float z, float ang, int isSilver) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(ang, 0.0f, 0.0f, 1.0f);
    if (isSilver) setMat(0.24f, 0.25f, 0.30f, 0.34f, 28.0f);
    else          setMat(0.46f, 0.28f, 0.16f, 0.26f, 20.0f);
    drawBox(0.0f, -0.14f, 0.0f, 0.090f, isSilver ? 1.38f : 1.34f, 0.046f);
    setMat(0.82f, 0.84f, 0.88f, 0.88f, 76.0f);
    drawBox(0.0f,  0.53f, 0.0f, 0.104f, 0.065f, 0.056f);
    drawBox(0.0f,  0.10f, 0.0f, 0.096f, 0.045f, 0.052f);
    drawBox(0.0f, -0.81f, 0.0f, 0.074f, 0.095f, 0.050f);
    if (g.activeSword != (isSilver ? 2 : 1)) {
        glPushMatrix(); glTranslatef(0.0f, 0.74f, 0.0f); glRotatef(180.0f, 0,0,1);
        drawWitcherSword(isSilver, 0); glPopMatrix();
    }
    glPopMatrix();
}

static void drawGeraltTorsoAndGear(void) {
    float medPulse = (g.medallionAlert || g.igniTimer > 0.01f || g.quenActive)
                     ? (0.65f + 0.35f * sinf(g.animTime * 20.0f)) : 0.45f;
    float medJitter = g.medallionAlert ? 0.012f * sinf(g.animTime * 42.0f) : 0.0f;

    /* Alt karin zincir zirh + deri yan paneller + ust gogus + omuz zincir pelerini */
    setMat(0.42f, 0.45f, 0.50f, 0.74f, 56.0f); drawBox(0.0f, 1.56f, 0.0f, 0.29f, 0.36f, 0.29f);
    setMat(0.40f, 0.29f, 0.21f, 0.24f, 18.0f);
    drawBox(-0.20f, 1.56f, 0.0f, 0.15f, 0.35f, 0.28f);
    drawBox( 0.20f, 1.56f, 0.0f, 0.15f, 0.35f, 0.28f);
    setMat(0.24f, 0.27f, 0.33f, 0.38f, 30.0f); drawBox(0.0f, 1.92f, 0.01f, 0.68f, 0.42f, 0.34f);
    setMat(0.46f, 0.50f, 0.56f, 0.80f, 64.0f); drawBox(0.0f, 2.09f, 0.0f, 0.82f, 0.15f, 0.37f);
    /* Yaka zirhi (gorget) — boyun-omuz gecisini birlestirir */
    setMat(0.32f, 0.22f, 0.15f, 0.28f, 22.0f); drawVertCyl(0.0f, 2.11f, 0.01f, 0.165f, 0.145f, 0.11f, 12);

    /* Capraz kahverengi deri kayislar, omuz biyeleri ve metal halka */
    setMat(0.50f, 0.31f, 0.18f, 0.28f, 22.0f);
    drawBox(-0.36f, 2.02f, 0.01f, 0.17f, 0.055f, 0.38f);
    drawBox( 0.36f, 2.02f, 0.01f, 0.17f, 0.055f, 0.38f);
    drawBoxZ(0.0f, 1.88f,  0.180f,  34.0f, 0.70f, 0.066f, 0.032f);
    drawBoxZ(0.0f, 1.88f,  0.188f, -34.0f, 0.70f, 0.066f, 0.032f);
    drawBoxZ(0.0f, 1.88f, -0.178f,  34.0f, 0.70f, 0.066f, 0.032f);
    setMat(0.84f, 0.86f, 0.90f, 0.90f, 78.0f); drawSphere(-0.11f, 1.91f, 0.198f, 0.038f, 10);

    /* Kurt Okulu Madalyonu (parlak gumus zincir + kurt basi + kirmizi emissive gozler) */
    setMat(0.88f, 0.90f, 0.95f, 0.95f, 90.0f);
    drawBoxZ(-0.07f, 2.05f, 0.190f,  34.0f, 0.014f, 0.22f, 0.014f);
    drawBoxZ( 0.07f, 2.05f, 0.190f, -34.0f, 0.014f, 0.22f, 0.014f);
    glPushMatrix();
    glTranslatef(medJitter, 1.96f, 0.202f);
    drawBox(0.0f, 0.0f, 0.0f, 0.098f, 0.098f, 0.038f);
    glPushMatrix(); glTranslatef(0, -0.02f, 0.020f); glutSolidCone(0.038f, 0.054f, 6, 1); glPopMatrix();
    drawBox(-0.036f, 0.058f, 0.0f, 0.024f, 0.040f, 0.026f);
    drawBox( 0.036f, 0.058f, 0.0f, 0.024f, 0.040f, 0.026f);
    setMatEm(1.0f, 0.14f, 0.10f, 0.8f, 60.0f, 1.00f * medPulse, 0.10f * medPulse, 0.05f);
    drawSphere(-0.022f, 0.014f, 0.024f, 0.012f, 6);
    drawSphere( 0.022f, 0.014f, 0.024f, 0.012f, 6);
    glPopMatrix();

    /* Sirtta sag omuz uzerinden acikca ayrismis iki paralel kilic kini */
    drawBackScabbard( 0.09f, 1.84f, -0.205f, 29.0f, 1); /* Gumus Kilic (ic/ust) */
    drawBackScabbard(-0.12f, 1.66f, -0.258f, 39.0f, 0); /* Celik Kilic (dis/yan) */
}

static void drawGeraltArm(int isRight) {
    float side = isRight ? -1.0f : 1.0f;
    float walkSwing = sinf(g.walkPhase) * 26.0f * g.walkBlend * (isRight ? 1.0f : -1.0f);
    float shPitch = isRight ? (g.rArmPitch + walkSwing) : (g.lArmPitch + walkSwing);
    float shRoll = side * 9.0f, elPitch = isRight ? g.rElbowPitch : 16.0f;

    if (isRight) {
        if (g.combatStance || g.activeSword != 0) { shPitch -= 28.0f; elPitch += 24.0f; }
        if (g.slashTimer > 0.01f) {
            float p = 1.0f - (g.slashTimer / 0.55f);
            shPitch = -115.0f + p * 145.0f; shRoll = -28.0f + p * 64.0f; elPitch = 22.0f;
        }
    } else {
        if (g.combatStance) { shPitch -= 24.0f; elPitch = 36.0f; }
        if (g.igniTimer > 0.01f) { shPitch = -86.0f; shRoll = 6.0f; elPitch = 10.0f; }
        else if (g.quenActive)   { shPitch = -48.0f; shRoll = 26.0f; elPitch = 42.0f; }
    }

    glPushMatrix();
    glTranslatef(side * 0.39f, 2.02f, 0.0f);
    glRotatef(shPitch, 1,0,0); glRotatef(shRoll, 0,0,1);

    /* Bosluksuz omuz zirhi (pauldron) + zincir kolluk + kapitone on kol + eldiven */
    setMat(0.45f, 0.48f, 0.54f, 0.76f, 58.0f);
    drawEllipsoid(0.0f, 0.02f, 0.0f, 0.145f, 0.125f, 0.155f, 12);
    drawDownCyl(0.0f, 0.102f, 0.086f, 0.34f, 10);
    setMat(0.48f, 0.30f, 0.18f, 0.26f, 20.0f); drawDownCyl(-0.28f, 0.094f, 0.094f, 0.05f, 10);

    glTranslatef(0.0f, -0.34f, 0.0f);
    glRotatef(-elPitch, 1,0,0);
    setMat(0.76f, 0.78f, 0.80f, 0.20f, 16.0f);
    drawSphere(0, 0, 0, 0.084f, 10); drawDownCyl(0.0f, 0.082f, 0.072f, 0.16f, 10);
    setMat(0.28f, 0.21f, 0.18f, 0.34f, 28.0f); drawDownCyl(-0.14f, 0.082f, 0.066f, 0.22f, 10);
    setMat(0.50f, 0.32f, 0.18f, 0.26f, 22.0f); drawBox(0.0f, -0.26f, 0.0f, 0.146f, 0.038f, 0.146f);
    setMat(0.24f, 0.19f, 0.18f, 0.32f, 24.0f); drawSphere(0.0f, -0.37f, 0.01f, 0.070f, 10);

    /* Sag elde cekili kilic + ince soluklasan savurma yayi */
    if (isRight && g.activeSword != 0) {
        glPushMatrix();
        glTranslatef(0.0f, -0.37f, 0.03f); glRotatef(78.0f, 1,0,0);
        drawWitcherSword(g.activeSword == 2, 1);
        if (g.slashTimer > 0.02f) {
            float a = 0.44f * (g.slashTimer / 0.55f);
            float cr = (g.activeSword == 2) ? 0.65f : 0.90f;
            float cg = (g.activeSword == 2) ? 0.85f : 0.92f;
            int s;
            glDisable(GL_LIGHTING);
            glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE);
            glBegin(GL_QUAD_STRIP);
            for (s = 0; s <= 6; ++s) {
                float u = (float)s / 6.0f;
                float y = 0.32f + u * 1.38f;
                float trail = 0.26f * sinf(u * PI);
                glColor4f(cr, cg, 1.0f, a * (0.35f + 0.65f * u)); glVertex3f(0.0f, y, -0.01f);
                glColor4f(cr, cg, 1.0f, 0.0f);                    glVertex3f(0.0f, y - 0.10f, -0.02f - trail);
            }
            glEnd();
            glDepthMask(GL_TRUE); glDisable(GL_BLEND); glEnable(GL_LIGHTING);
        }
        glPopMatrix();
    }

    /* Sol elden fiskiran Igni ates konisi ve kivilcimlar */
    if (!isRight && g.igniTimer > 0.01f) {
        int k;
        float f = 0.85f + 0.20f * sinf(g.animTime * 30.0f);
        glPushMatrix();
        glTranslatef(0.0f, -0.40f, 0.04f); glRotatef(90.0f, 1,0,0);
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE);
        setMatEmA(1.0f, 0.36f, 0.05f, 0.52f, 0.1f, 8.0f, 1.0f, 0.32f, 0.04f);
        glPushMatrix(); glTranslatef(0, 0, 2.35f * f); glRotatef(180.0f, 1,0,0); glutSolidCone(0.75f, 2.35f * f, 14, 1); glPopMatrix();
        setMatEmA(1.0f, 0.82f, 0.20f, 0.72f, 0.1f, 8.0f, 1.0f, 0.78f, 0.16f);
        glPushMatrix(); glTranslatef(0, 0, 1.55f * f); glRotatef(180.0f, 1,0,0); glutSolidCone(0.38f, 1.55f * f, 12, 1); glPopMatrix();
        for (k = 0; k < 8; ++k) {
            float t = fmodf(g.animTime * 3.8f + (float)k * 0.13f, 1.0f), a = (float)k * 1.6f + g.animTime * 6.0f;
            drawSphere(cosf(a) * 0.45f * t, sinf(a) * 0.45f * t, 0.30f + t * 2.4f, 0.06f * (1.0f - 0.5f * t), 6);
        }
        glDepthMask(GL_TRUE); glDisable(GL_BLEND);
        glPopMatrix();
    }
    glPopMatrix();
}

static void drawGeraltLeg(int isRight) {
    float side = isRight ? -1.0f : 1.0f, ph = g.walkPhase + (isRight ? PI : 0.0f);
    float hipPitch = sinf(ph) * 30.0f * g.walkBlend;
    float kneePitch = fmaxf(0.0f, -cosf(ph)) * 38.0f * g.walkBlend;
    if (g.combatStance && g.walkBlend < 0.2f) { hipPitch = isRight ? 14.0f : -16.0f; kneePitch = 18.0f; }

    glPushMatrix();
    glTranslatef(side * 0.17f, 1.28f, 0.0f); glRotatef(hipPitch, 1,0,0);
    setMat(0.22f, 0.25f, 0.32f, 0.20f, 18.0f); drawDownCyl(0.0f, 0.125f, 0.102f, 0.62f, 12);

    glTranslatef(0.0f, -0.62f, 0.0f); glRotatef(kneePitch, 1,0,0);
    drawSphere(0, 0, 0, 0.100f, 10);
    setMat(0.34f, 0.31f, 0.30f, 0.48f, 40.0f); drawBox(0.0f, 0.0f, 0.085f, 0.13f, 0.14f, 0.06f);
    setMat(0.22f, 0.25f, 0.32f, 0.20f, 18.0f); drawDownCyl(0.0f, 0.098f, 0.092f, 0.22f, 10);
    setMat(0.28f, 0.20f, 0.14f, 0.28f, 24.0f); drawDownCyl(-0.18f, 0.102f, 0.086f, 0.42f, 12);
    drawBox(0.0f, -0.61f, 0.07f, 0.17f, 0.10f, 0.29f);
    drawSphere(0.0f, -0.61f, 0.20f, 0.062f, 8);
    glPopMatrix();
}

static void drawQuenShield(void) {
    float p = 0.78f + 0.22f * sinf(g.animTime * 5.0f);
    glPushMatrix();
    glTranslatef(0.0f, 1.48f, 0.0f);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE); glDepthMask(GL_FALSE);
    setMatEmA(1.0f, 0.80f, 0.18f, 0.18f * p, 0.9f, 90.0f, 0.90f * p, 0.65f * p, 0.12f);
    glutSolidSphere(1.62f, 24, 20);
    glRotatef(g.animTime * 42.0f, 0,1,0); glRotatef(22.0f, 1,0,0);
    setMatEmA(1.0f, 0.90f, 0.35f, 0.42f * p, 1.0f, 100.0f, 1.0f, 0.82f, 0.22f);
    glutWireSphere(1.65f, 10, 8);
    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    glPopMatrix();
}

static void drawGeralt(void) {
    float bob = fabsf(sinf(g.walkPhase)) * 0.065f * g.walkBlend;
    glPushMatrix();
    glTranslatef(g.x, bob, g.z);
    glRotatef(g.yaw, 0.0f, 1.0f, 0.0f);

    /* Kalca + Kemer + Kupa Kancasi (Trophy Hook) */
    setMat(0.22f, 0.25f, 0.32f, 0.22f, 18.0f); drawBox(0.0f, 1.29f, 0.0f, 0.48f, 0.22f, 0.29f);
    setMat(0.46f, 0.29f, 0.17f, 0.28f, 22.0f); drawBox(0.0f, 1.38f, 0.0f, 0.55f, 0.10f, 0.34f);
    setMat(0.84f, 0.86f, 0.90f, 0.92f, 82.0f); drawBox(0.0f, 1.38f, 0.176f, 0.13f, 0.105f, 0.034f);
    setMat(0.56f, 0.59f, 0.65f, 0.84f, 70.0f);
    drawVertCyl(-0.27f, 1.12f, 0.06f, 0.018f, 0.022f, 0.26f, 8);
    drawBox(-0.32f, 1.12f, 0.06f, 0.11f, 0.026f, 0.028f);
    drawBox(-0.37f, 1.17f, 0.06f, 0.026f, 0.095f, 0.028f);

    drawGeraltLeg(0); drawGeraltLeg(1);
    glPushMatrix();
    glRotatef(g.torsoYaw + (g.combatStance ? -18.0f : 0.0f), 0,1,0);
    drawGeraltTorsoAndGear();
    drawGeraltHead();
    drawGeraltArm(1);
    drawGeraltArm(0);
    glPopMatrix();

    if (g.quenActive) drawQuenShield();
    glPopMatrix();
}

/* ============================================================================
 * 6. KAMERA, HUD VE SAHNE GUNCELLEME (60 FPS)
 * ============================================================================ */
static void applyCamera(void) {
    float yr = g.yaw * DEG2RAD, fx = sinf(yr), fz = cosf(yr);
    if (g.cameraMode == 0) {
        float cy = (g.camYaw + g.yaw) * DEG2RAD, cp = g.camPitch * DEG2RAD;
        gluLookAt(g.x + g.camDist * cosf(cp) * sinf(cy),
                  fmaxf(0.6f, 1.65f + g.camDist * sinf(cp)),
                  g.z + g.camDist * cosf(cp) * cosf(cy),
                  g.x, 1.55f, g.z, 0.0, 1.0, 0.0);
    } else if (g.cameraMode == 1) {
        gluLookAt(g.x + fx * 3.1f - fz * 0.9f, 2.15f, g.z + fz * 3.1f + fx * 0.9f,
                  g.x, 1.78f, g.z, 0.0, 1.0, 0.0);
    } else {
        gluLookAt(13.5f, 11.5f, 15.5f, 0.0f, 1.5f, -3.5f, 0.0, 1.0, 0.0);
    }
}

static void drawHUD(void) {
    const char *sw = (g.activeSword == 1) ? "STEEL" : ((g.activeSword == 2) ? "SILVER" : "SHEATHED");
    const char *cm = (g.cameraMode == 0) ? "ORBIT" : ((g.cameraMode == 1) ? "PORTRAIT" : "COURTYARD");
    char b1[128], b2[128];

    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity();
    gluOrtho2D(0.0, (double)gWinW, 0.0, (double)gWinH);
    glMatrixMode(GL_MODELVIEW);  glPushMatrix(); glLoadIdentity();
    glDisable(GL_LIGHTING); glDisable(GL_DEPTH_TEST); glDisable(GL_FOG);

    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.05f, 0.06f, 0.10f, 0.68f);
    glBegin(GL_QUADS);
    glVertex2f(12, (float)gWinH - 12);  glVertex2f(640, (float)gWinH - 12);
    glVertex2f(640, (float)gWinH - 178); glVertex2f(12, (float)gWinH - 178);
    glEnd();
    glDisable(GL_BLEND);

    glColor3f(0.96f, 0.80f, 0.34f);
    drawText(22, (float)gWinH - 32, GLUT_BITMAP_HELVETICA_18, "WITCHER 3: GERALT & KAER MORHEN (C/OpenGL)");
    glColor3f(0.90f, 0.92f, 0.96f);
    sprintf(b1, "Pos:(%.1f,%.1f)  Sword:%s  Quen:%s  Igni:%s  Cam:%s",
            g.x, g.z, sw, g.quenActive ? "ON" : "OFF", g.igniTimer > 0.01f ? "CAST" : "OFF", cm);
    sprintf(b2, "Lights [1]Moon:%s [2]Fire:%s [3]Sign:%s  [N]Sky:%s  [Space]Demo:%s",
            g.lightMoonOn ? "ON" : "OFF", g.lightFireOn ? "ON" : "OFF",
            g.lightSignOn ? "ON" : "OFF", g.duskMode ? "DUSK" : "NIGHT", g.demoMode ? "ON" : "OFF");
    drawText(22, (float)gWinH - 56, GLUT_BITMAP_9_BY_15, b1);
    drawText(22, (float)gWinH - 76, GLUT_BITMAP_9_BY_15, b2);

    glColor3f(0.74f, 0.85f, 0.96f);
    drawText(22, (float)gWinH - 102, GLUT_BITMAP_8_BY_13, "W/S:Walk  A/D:Turn  Z:Steel  X:Silver  F:Slash  G:Igni  V:Quen");
    drawText(22, (float)gWinH - 120, GLUT_BITMAP_8_BY_13, "Joints: Q/E:Head  Y/B:Torso  I/K:R-Arm  U/O:R-Elbow  J/L:L-Arm  P/T:Pose/Med");
    drawText(22, (float)gWinH - 138, GLUT_BITMAP_8_BY_13, "View: C:Cam  Arrows/MouseDrag:Orbit  Wheel/+/-:Zoom  H:HUD  R:Reset  ESC:Quit");
    glColor3f(0.86f, 0.68f, 0.50f);
    drawText(22, (float)gWinH - 160, GLUT_BITMAP_8_BY_13, "Tip: Approach the wooden training dummy and press F to strike it!");

    glEnable(GL_FOG); glEnable(GL_DEPTH_TEST); glEnable(GL_LIGHTING);
    glPopMatrix(); glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW);
}

static void pushOutCircle(float cx, float cz, float minR) {
    float dx = g.x - cx, dz = g.z - cz, d = sqrtf(dx * dx + dz * dz);
    if (d < minR) {
        if (d < 0.001f) { dx = 0.0f; dz = 1.0f; d = 1.0f; }
        g.x = cx + (dx / d) * minR; g.z = cz + (dz / d) * minR;
    }
}

static void updateScene(float dt) {
    float move = 0.0f, turn = 0.0f, spd;
    g.animTime += dt;

    if (g.demoMode) {
        float cyc = fmodf(g.animTime, 12.0f);
        g.speed = 2.6f; g.yaw += 24.0f * dt;
        g.x += sinf(g.yaw * DEG2RAD) * g.speed * dt;
        g.z += cosf(g.yaw * DEG2RAD) * g.speed * dt;
        g.headYaw = 28.0f * sinf(g.animTime * 1.4f);
        g.activeSword = (cyc < 6.0f) ? 2 : 1;
        g.combatStance = 1;
        g.quenActive = (cyc > 7.5f && cyc < 11.2f);
        g.medallionAlert = (cyc > 3.0f && cyc < 8.5f);
        if (cyc > 2.2f && cyc < 2.35f && g.slashTimer <= 0.01f) g.slashTimer = 0.55f;
        if (cyc > 5.0f && cyc < 6.6f) g.igniTimer = 0.35f;
    } else {
        if (gKey['w']) move += 1.0f;
        if (gKey['s']) move -= 1.0f;
        if (gKey['a']) turn += 1.0f;
        if (gKey['d']) turn -= 1.0f;
        g.yaw += turn * 110.0f * dt;
        g.speed += (move * 4.6f - g.speed) * clampf(dt * 10.0f, 0.0f, 1.0f);
        g.x += sinf(g.yaw * DEG2RAD) * g.speed * dt;
        g.z += cosf(g.yaw * DEG2RAD) * g.speed * dt;

        if (gKey['q']) g.headYaw     = clampf(g.headYaw + 95.0f * dt, -65.0f, 65.0f);
        if (gKey['e']) g.headYaw     = clampf(g.headYaw - 95.0f * dt, -65.0f, 65.0f);
        if (gKey['y']) g.torsoYaw    = clampf(g.torsoYaw + 85.0f * dt, -45.0f, 45.0f);
        if (gKey['b']) g.torsoYaw    = clampf(g.torsoYaw - 85.0f * dt, -45.0f, 45.0f);
        if (gKey['i']) g.rArmPitch   = clampf(g.rArmPitch - 95.0f * dt, -135.0f, 45.0f);
        if (gKey['k']) g.rArmPitch   = clampf(g.rArmPitch + 95.0f * dt, -135.0f, 45.0f);
        if (gKey['u']) g.rElbowPitch = clampf(g.rElbowPitch + 95.0f * dt, 0.0f, 115.0f);
        if (gKey['o']) g.rElbowPitch = clampf(g.rElbowPitch - 95.0f * dt, 0.0f, 115.0f);
        if (gKey['j']) g.lArmPitch   = clampf(g.lArmPitch - 95.0f * dt, -125.0f, 45.0f);
        if (gKey['l']) g.lArmPitch   = clampf(g.lArmPitch + 95.0f * dt, -125.0f, 45.0f);
        if (gKey['g']) g.igniTimer   = 0.25f;
    }

    g.x = clampf(g.x, -13.8f, 13.8f);
    g.z = clampf(g.z, -12.6f, 13.2f);
    pushOutCircle(FIRE_X, FIRE_Z, 1.75f);
    pushOutCircle(DUMMY_X, DUMMY_Z, 1.05f);
    {
        int i;
        for (i = 0; i < (int)(sizeof(gRocks) / sizeof(gRocks[0])); ++i)
            pushOutCircle(gRocks[i][0], gRocks[i][1], gRocks[i][2] + 0.38f);
    }

    spd = fabsf(g.speed);
    g.walkBlend += (clampf(spd / 2.2f, 0.0f, 1.0f) - g.walkBlend) * clampf(dt * 8.0f, 0.0f, 1.0f);
    g.walkPhase += (g.speed >= 0.0f ? 1.0f : -1.0f) * spd * 2.5f * dt;
    if (g.slashTimer  > 0.0f) g.slashTimer  = fmaxf(0.0f, g.slashTimer  - dt);
    if (g.igniTimer   > 0.0f) g.igniTimer   = fmaxf(0.0f, g.igniTimer   - dt);
    if (g.dummyWobble > 0.0f) g.dummyWobble = fmaxf(0.0f, g.dummyWobble - dt * 0.9f);

    if (gSpec[0]) g.camYaw  -= 75.0f * dt;
    if (gSpec[1]) g.camYaw  += 75.0f * dt;
    if (gSpec[2]) g.camPitch = clampf(g.camPitch + 55.0f * dt, 4.0f, 75.0f);
    if (gSpec[3]) g.camPitch = clampf(g.camPitch - 55.0f * dt, 4.0f, 75.0f);
}

/* ============================================================================
 * 7. GLUT GERI CAGIRIMLARI VE ANA PROGRAM
 * ============================================================================ */
static void display(void) {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    applyCamera();
    setupLighting();
    drawSkyAndGround();
    drawKaerMorhenFortress();
    drawCampfireAndProps();
    drawGeralt();
    if (g.showHUD) drawHUD();
    glutSwapBuffers();
}

static void reshape(int w, int h) {
    gWinW = (w > 1) ? w : 1; gWinH = (h > 1) ? h : 1;
    glViewport(0, 0, gWinW, gWinH);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    gluPerspective(48.0, (double)gWinW / (double)gWinH, 0.15, 200.0);
    glMatrixMode(GL_MODELVIEW);
}

static void timerCb(int v) { (void)v; updateScene(0.016f); glutPostRedisplay(); glutTimerFunc(16, timerCb, 0); }

static void keyDown(unsigned char key, int x, int y) {
    unsigned char k = (unsigned char)tolower(key);
    (void)x; (void)y;
    if (key == 27) exit(0);
    gKey[k] = 1;
    switch (k) {
        case 'z': g.activeSword = (g.activeSword == 1) ? 0 : 1; break;
        case 'x': g.activeSword = (g.activeSword == 2) ? 0 : 2; break;
        case 'f':
            if (g.activeSword == 0) g.activeSword = 1;
            g.slashTimer = 0.55f;
            if ((g.x - DUMMY_X) * (g.x - DUMMY_X) + (g.z - DUMMY_Z) * (g.z - DUMMY_Z) < 9.0f)
                g.dummyWobble = 1.0f;
            break;
        case 'g': g.igniTimer = 0.65f; break;
        case 'v': g.quenActive = !g.quenActive; break;
        case 'p': g.combatStance = !g.combatStance; break;
        case 't': g.medallionAlert = !g.medallionAlert; break;
        case '1': g.lightMoonOn = !g.lightMoonOn; break;
        case '2': g.lightFireOn = !g.lightFireOn; break;
        case '3': g.lightSignOn = !g.lightSignOn; break;
        case 'n': g.duskMode = !g.duskMode; break;
        case 'c': g.cameraMode = (g.cameraMode + 1) % 3; break;
        case ' ': g.demoMode = !g.demoMode; break;
        case 'h': g.showHUD = !g.showHUD; break;
        case 'r': resetState(); break;
        case '+': case '=': g.camDist = clampf(g.camDist - 0.8f, 3.0f, 18.0f); break;
        case '-': case '_': g.camDist = clampf(g.camDist + 0.8f, 3.0f, 18.0f); break;
        default: break;
    }
}
static void keyUp(unsigned char key, int x, int y) { (void)x; (void)y; gKey[(unsigned char)tolower(key)] = 0; }

static void specKey(int key, int down) {
    if      (key == GLUT_KEY_LEFT)  gSpec[0] = down;
    else if (key == GLUT_KEY_RIGHT) gSpec[1] = down;
    else if (key == GLUT_KEY_UP)    gSpec[2] = down;
    else if (key == GLUT_KEY_DOWN)  gSpec[3] = down;
}
static void specDown(int key, int x, int y) { (void)x; (void)y; specKey(key, 1); }
static void specUp  (int key, int x, int y) { (void)x; (void)y; specKey(key, 0); }

static void mouseBtn(int btn, int state, int x, int y) {
    if (btn == GLUT_LEFT_BUTTON) { gDrag = (state == GLUT_DOWN); gLastX = x; gLastY = y; }
    else if (btn == 3 && state == GLUT_DOWN) g.camDist = clampf(g.camDist - 0.7f, 3.0f, 18.0f);
    else if (btn == 4 && state == GLUT_DOWN) g.camDist = clampf(g.camDist + 0.7f, 3.0f, 18.0f);
}
static void mouseMove(int x, int y) {
    if (!gDrag) return;
    g.camYaw  += (float)(x - gLastX) * 0.45f;
    g.camPitch = clampf(g.camPitch + (float)(y - gLastY) * 0.35f, 4.0f, 75.0f);
    gLastX = x; gLastY = y;
}

int main(int argc, char **argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(gWinW, gWinH);
    glutInitWindowPosition(80, 40);
    glutCreateWindow("Witcher 3: Geralt of Rivia & Kaer Morhen - 3D OpenGL");

    glEnable(GL_DEPTH_TEST); glEnable(GL_LIGHTING); glEnable(GL_NORMALIZE);
    glShadeModel(GL_SMOOTH); glEnable(GL_FOG); glFogi(GL_FOG_MODE, GL_EXP2);

    gQuad = gluNewQuadric();
    gluQuadricNormals(gQuad, GLU_SMOOTH);
    initParticles();
    resetState();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyDown);
    glutKeyboardUpFunc(keyUp);
    glutSpecialFunc(specDown);
    glutSpecialUpFunc(specUp);
    glutMouseFunc(mouseBtn);
    glutMotionFunc(mouseMove);
    glutTimerFunc(16, timerCb, 0);
    glutMainLoop();
    return 0;
}
