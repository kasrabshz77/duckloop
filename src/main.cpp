// =====================
// DuckLoop - main.cpp
// =====================

#include <string>
#include <iostream>
#include <vector>
#include <ctime>
#include <cmath>
#include <fstream>
#include <sstream>

// --- OpenGL / GLUT ---
#define GLEW_STATIC
#include <GL/glew.h>
#ifdef _WIN32
  #include <GL/wglew.h>
#endif

// Use Apple GLUT on macOS unless you explicitly compile with FreeGLUT
#if defined(__APPLE__) && !defined(FREEGLUT) && !defined(FREEGLUT_STATIC)
  #include <GLUT/glut.h>   // Apple GLUT (no glutMouseWheelFunc)
#else
  #include <GL/freeglut.h> // FreeGLUT (has glutMouseWheelFunc)
#endif

// --- GLM (GTC only) ---
#define GLM_FORCE_RADIANS
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

// --- stb_image (for textures) ---
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

// --- Project headers ---
#include "Vectors.h"
#include "CubeMesh.h"
#include "QuadMesh.h"
#include "WaveMesh.h"

// =============================
// Global mesh pointers
// =============================
CubeMesh *cubeMesh      = nullptr; // booth pieces
QuadMesh *groundMesh    = nullptr; // ground plane
WaveMesh *topWaveMesh   = nullptr; // top wave overlay

// =============================
// Shader / texture globals
// =============================
GLuint groundProg = 0;    // ground shader (fallback if texture fails)
GLuint targetProg = 0;    // bullseye shader for duck
GLuint gGroundTex = 0;    // ground texture
GLuint gBoothTex = 0;
GLuint gBoothFrontTex = 0;
GLuint scoreProg = 0;
int    gScore    = 0;
GLuint laserProg = 0;

// Attribute locations for VBOs (if needed)
const GLint ATTR_POS = 0; // aPos
const GLint ATTR_NRM = 1; // aNormal

// --------------------
// File / shader helpers
// --------------------
static std::string loadFileStr(const char* path) {
    std::ifstream f(path);
    std::stringstream ss; ss << f.rdbuf();
    return ss.str();
}

static void printShaderLog(GLuint s) {
    GLint len = 0; glGetShaderiv(s, GL_INFO_LOG_LENGTH, &len);
    if (len > 1) {
        std::vector<GLchar> log(len);
        glGetShaderInfoLog(s, len, NULL, log.data());
        fprintf(stderr, "%s\n", log.data());
    }
}

static void printProgramLog(GLuint p) {
    GLint len = 0; glGetProgramiv(p, GL_INFO_LOG_LENGTH, &len);
    if (len > 1) {
        std::vector<GLchar> log(len);
        glGetProgramInfoLog(p, len, NULL, log.data());
        fprintf(stderr, "%s\n", log.data());
    }
}

static GLuint buildProgramFromFiles(const char* vpath,
                                    const char* fpath,
                                    bool bindAttribsForGround = false)
{
    std::string vsrc = loadFileStr(vpath);
    std::string fsrc = loadFileStr(fpath);
    const char* vs = vsrc.c_str();
    const char* fs = fsrc.c_str();

    GLuint v = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(v, 1, &vs, NULL);
    glCompileShader(v); printShaderLog(v);

    GLuint f = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(f, 1, &fs, NULL);
    glCompileShader(f); printShaderLog(f);

    GLuint prog = glCreateProgram();

    if (bindAttribsForGround) {
        glBindAttribLocation(prog, ATTR_POS, "aPos");
       // glBindAttribLocation(prog, ATTR_NRM, "aNormal");
    }

    glAttachShader(prog, v);
    glAttachShader(prog, f);
    glLinkProgram(prog); printProgramLog(prog);

    glDeleteShader(v);
    glDeleteShader(f);
    return prog;
}

// Convenience wrappers
static GLuint buildGroundProgram(const char* vpath, const char* fpath) {
    return buildProgramFromFiles(vpath, fpath, /*bindAttribsForGround=*/true);
}
static GLuint buildTargetProgram(const char* vpath, const char* fpath) {
    return buildProgramFromFiles(vpath, fpath, /*bindAttribsForGround=*/false);
}

// =============================
// Texture loader
// =============================
static GLuint loadTexture2D(const char* path)
{
    int w, h, n;
    stbi_uc* data = stbi_load(path, &w, &h, &n, 0);
    if (!data) {
        std::cerr << "Failed to load texture: " << path << "\n";
        return 0;
    }

    GLenum format = GL_RGB;
    if (n == 4)      format = GL_RGBA;
    else if (n == 3) format = GL_RGB;
    else if (n == 1) format = GL_LUMINANCE;

    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D,
                 0,
                 format,
                 w, h,
                 0,
                 format,
                 GL_UNSIGNED_BYTE,
                 data);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    glGenerateMipmap(GL_TEXTURE_2D);

    glBindTexture(GL_TEXTURE_2D, 0);
    stbi_image_free(data);
    return tex;
}

// --------------------
// Window size
// --------------------
const int vWidth  = 1000;
const int vHeight = 680;

// --------------------
// Light
// --------------------
GLfloat light_ambient[]  = {0.32f, 0.32f, 0.34f, 1.0f};
GLfloat light_diffuse[]  = {0.80f, 0.78f, 0.72f, 1.0f};
GLfloat light_specular[] = {0.18f, 0.18f, 0.18f, 1.0f};

// --------------------
// Booth dimensions (world coords)
// --------------------
float boothLeft   = -7.5f;
float boothRight  = +7.5f;
float boothTopY   = -12.0f;   // inner top opening (black frame)
float boothBotY   = -17.8f;   // inner bottom opening (above trough lid)

// --------------------
// Wave rendering
// --------------------
int   waveSamples = 48;
float waveAmp     = 0.55f;
float waveK       = 1.6f;
bool  gShowTrough = true;

// --------------------
// Duck parametric path
// --------------------
float pathU     = 0.0f;
float pathSpeed = 0.25f;  // advance per 1/60s tick
bool  animOn    = true;
float sineAmp   = 0.70f;  // vertical bobbing on top run
float sineWaves = 2.0f;   // # of sine cycles along the top

// ---- Pancake feature ----
bool  gPancakeOn     = false;  // toggled by 'f'
float gPancakeY      = 1.0f;   // current Y scale
float gPancakeTarget = 1.0f;   // 1.0 normal, ~0.18 pancake
float prevU          = 0.0f;

// ---- Multiple targets on path ----
const int   NUM_TARGETS     = 5;
float       targetOffsets[NUM_TARGETS] = {0.0f, 0.20f, 0.40f, 0.60f, 0.80f};
float       gTargetScale    = 0.78f;
float       gTargetYOffset  = -0.15f;
// ---- Target world positions + hit state ----
float targetWorldX[NUM_TARGETS];
float targetWorldY[NUM_TARGETS];
float targetWorldZ[NUM_TARGETS];
bool  targetDown[NUM_TARGETS] = { false };

// ---- Bullet state ----
bool  gBulletActive = false;
float gBulletX = 0.0f;
float gBulletY = 0.0f;
float gBulletZ = 0.0f;

// speed along -Z (units per second)
float gBulletSpeed = 30.0f;

// -------------------------------------------------
// Gun (Part 4): slide in X/Y using arrow keys
// -------------------------------------------------
// ---- Gun swing (Option 2) ----
float gunSwingAngle = 0.0f;           // 0 = straight ahead
const float gunSwingMin = -35.0f;     // limits of arm swing
const float gunSwingMax =  35.0f;
float gunY = 0.0f;
const float gunYMin = -1.5f;
const float gunYMax =  6.0f;
// ---- Bullet direction (for arm-following shots) ----
float gBulletDirX = 0.0f;
float gBulletDirY = 0.0f;
float gBulletDirZ = -1.0f;

// -------------------------------------------------
// Camera controls
// -------------------------------------------------
static float camBaseZ = 32.0f;
static float camMinZ  = 8.0f;
static float camMaxZ  = 70.0f;
static float camZ     = camBaseZ;

// RMB zoom state
static bool  rmbDown     = false;
static int   lastMyZoom  = 0;
static float zoomSens    = 0.015f;

// LMB orbit state
static bool  lmbDown       = false;
static int   lastMxOrbit   = 0, lastMyOrbit = 0;
static float orbitYawDeg   = 0.0f;    // left/right around Y
static float orbitPitchDeg = -5.0f;  // slight look-down

static const float orbitSensX = 0.25f; // deg per pixel
static const float orbitSensY = 0.25f; // deg per pixel
static const float pitchMin   = -50.0f;
static const float pitchMax   = +50.0f;

static inline float clampf(float v, float a, float b) {
    return (v < a) ? a : (v > b) ? b : v;
}

// Mouse handlers
void onMouse(int button, int state, int x, int y) {
    if (button == GLUT_RIGHT_BUTTON) {
        if (state == GLUT_DOWN) { rmbDown = true;  lastMyZoom = y; }
        else                    { rmbDown = false; }
    }
    if (button == GLUT_LEFT_BUTTON) {
        if (state == GLUT_DOWN) { lmbDown = true;  lastMxOrbit = x; lastMyOrbit = y; }
        else                    { lmbDown = false; }
    }

    // Scroll wheel fallback (buttons 3/4)
    if ((button == 3 || button == 4) && state == GLUT_DOWN) {
        float factor = (button == 3) ? (1.0f - 0.10f) : (1.0f + 0.10f);
        camZ = clampf(camZ * factor, camMinZ, camMaxZ);
        glutPostRedisplay();
    }
}

void onMotion(int x, int y) {
    bool changed = false;

    // Orbit with LMB
    if (lmbDown) {
        int dx = x - lastMxOrbit;
        int dy = y - lastMyOrbit;
        lastMxOrbit = x; lastMyOrbit = y;

        orbitYawDeg   += dx * orbitSensX;
        orbitPitchDeg += -dy * orbitSensY;

        if (orbitYawDeg > 180.0f)  orbitYawDeg -= 360.0f;
        if (orbitYawDeg < -180.0f) orbitYawDeg += 360.0f;
        orbitPitchDeg = clampf(orbitPitchDeg, pitchMin, pitchMax);
        changed = true;
    }

    // Zoom with RMB
    if (rmbDown) {
        int dy = y - lastMyZoom;
        lastMyZoom = y;

        float scale = std::exp(zoomSens * dy);
        camZ = clampf(camZ * scale, camMinZ, camMaxZ);
        changed = true;
    }

    if (changed) glutPostRedisplay();
}

#if defined(FREEGLUT) || defined(FREEGLUT_STATIC)
void onWheel(int wheel, int dir, int x, int y) {
    const float step = 0.12f;
    float factor = (dir > 0) ? (1.0f - step) : (1.0f + step);
    camZ = clampf(camZ * factor, camMinZ, camMaxZ);
    glutPostRedisplay();
}
#endif

// -------------------------------------------------
// Prototypes
// -------------------------------------------------
void initOpenGL(int w, int h);
void reshape(int w, int h);
void display(void);
void tick(int);
void keyPress(unsigned char key, int x, int y);

void drawBooth();
void drawWaves(float zFront = 0.25f);
void drawDuck();
static void drawTopWaveRim();
void drawPlayerGun();              
void drawGunModel();                 
void specialKeyPress(int key, int x, int y);
void fireBullet();
void drawScoreboard();
void drawLaserSpot(); 
// -------------------------------------------------
// Pose helper for parametric path
// -------------------------------------------------
struct Pose { float x,y,z,yaw; };
static inline float lerp(float a, float b, float t){ return a + (b-a)*t; }

Pose targetPose(float u)
{
    const float halfSpan     = 6.0f;
    const float halfRise     = 1.25f;
    const float R            = halfRise;

    const float zFrontTrack  = -0.15f;
    const float zBackTrack   = -0.90f;

    u = fmodf(u, 1.0f);
    if (u < 0.0f) u += 1.0f;

    if (u < 0.40f) {
        float s = u / 0.40f;
        float x = lerp(-halfSpan, +halfSpan, s);
        float y = +halfRise + sineAmp * sinf(2.0f * (float)M_PI * (sineWaves * s));
        float yaw = 0.0f;
        return { x, y, zFrontTrack, yaw };
    }
    else if (u < 0.60f) {
        float s   = (u - 0.40f) / 0.20f;
        float ang = (90.0f - 180.0f * s) * (float)M_PI / 180.0f;
        float x   = +halfSpan + R * cosf(ang);
        float y   = R * sinf(ang) - 0.80f;
        float z   = lerp(zFrontTrack, zBackTrack, s);
        float yaw = lerp(0.0f, 180.0f, s);
        return { x, y, z, yaw };
    }
    else if (u < 0.80f) {
        float s   = (u - 0.60f) / 0.20f;
        float x   = lerp(+halfSpan, -halfSpan, s);
        float y   = -halfRise - 1.35f;
        float yaw = 180.0f;
        return { x, y, zBackTrack, yaw };
    }
    else {
        float s   = (u - 0.80f) / 0.20f;
        float ang = (-90.0f + 180.0f * s) * (float)M_PI / 180.0f;
        float x   = -halfSpan + R * cosf(ang);
        float y   = R * sinf(ang) - 0.80f;
        float z   = lerp(zBackTrack, zFrontTrack, s);
        float yaw = lerp(180.0f, 360.0f, s);
        return { x, y, z, yaw };
    }
}

// -------------------------------------------------
// main
// -------------------------------------------------
int main(int argc, char **argv)
{
    glutInit(&argc, argv);
    const unsigned int displayMode = GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH;
    glutInitDisplayMode(displayMode);
#ifdef GLUT_MULTISAMPLE
    // Request antialiasing only if this GLUT implementation supports it.
    glutInitDisplayMode(displayMode | GLUT_MULTISAMPLE);
    if (!glutGet(GLUT_DISPLAY_MODE_POSSIBLE))
        glutInitDisplayMode(displayMode);
#endif
    glutInitWindowSize(vWidth, vHeight);
    glutInitWindowPosition(200, 30);
    glutCreateWindow("DuckLoop | Carnival Arcade");

    glewExperimental = GL_TRUE;
    GLenum err = glewInit();
    if (err != GLEW_OK) {
        fprintf(stderr, "GLEW init failed: %s\n", glewGetErrorString(err));
        return 1;
    }
    glGetError(); // clear benign GL_INVALID_ENUM from GLEW on mac

    initOpenGL(vWidth, vHeight);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyPress);
    glutSpecialFunc(specialKeyPress);   
    glutMouseFunc(onMouse);
    glutMotionFunc(onMotion);
#if defined(FREEGLUT) || defined(FREEGLUT_STATIC)
    glutMouseWheelFunc(onWheel);
#endif
    glutTimerFunc(16, tick, 0);

    glutMainLoop();
    return 0;
}

// -------------------------------------------------
// Keyboard
// -------------------------------------------------
void keyPress(unsigned char key, int, int)
{
    switch (key)
    {
        case 'f': case 'F':
            gPancakeOn     = !gPancakeOn;
            gPancakeTarget = gPancakeOn ? 0.18f : 1.0f;
            break;

        case ' ':
            animOn = !animOn;
            break;

        case 't': case 'T':
            gShowTrough = !gShowTrough;
            glutPostRedisplay();
            break;

        case 'b': case 'B':            // fire bullet
            fireBullet();
            break;

        default: break;
    }
}

// -------------------------------------------------
// OpenGL init
// -------------------------------------------------
void initOpenGL(int w, int h)
{
    // ----- Lighting -----
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glLightfv(GL_LIGHT0, GL_AMBIENT,  light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE,  light_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, light_specular);

    // Let glColor affect material (ambient+diffuse)
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    // ----- Core GL state -----
    glEnable(GL_DEPTH_TEST);
#ifdef GL_MULTISAMPLE
    if (GLEW_VERSION_1_3 || GLEW_ARB_multisample) {
        GLint sampleBuffers = 0;
        glGetIntegerv(GL_SAMPLE_BUFFERS, &sampleBuffers);
        if (sampleBuffers > 0) glEnable(GL_MULTISAMPLE);
    }
#endif
    glEnable(GL_NORMALIZE);
    glShadeModel(GL_SMOOTH);
    glClearColor(0.10f, 0.17f, 0.25f, 1.0f);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

// ----- Ground mesh: wide and deep in front of booth -----
Vector3 origin = Vector3(-16.0f, 0.0f, 30.6f);  // front-most edge (near camera)
Vector3 dir1v  = Vector3(  1.0f, 0.0f, 0.0f);   // X direction
Vector3 dir2v  = Vector3(  0.0f, 0.0f,-1.0f);   // towards booth (-Z)

// X: 32 units wide  -> [-16, +16]
// Z: 30 units deep  -> [0.6, 30.6] (0.6 is just in front of booth)
groundMesh = new QuadMesh(16, 32.0f);
groundMesh->InitMesh(16, origin, 32.0, 30.0, dir1v, dir2v);
groundMesh->ComputeNormals();



    // original green material (used for fallback shaded ground)
    groundMesh->SetMaterial(
        Vector3(0.0f, 0.05f, 0.0f),   // ambient
        Vector3(0.4f, 0.8f, 0.4f),    // diffuse (green)
        Vector3(0.04f, 0.04f, 0.04f), // specular
        16.0f                         // shininess
    );

    // --- ground shader (fallback if texture missing) ---
    groundProg = buildGroundProgram("shaders/ground.vert", "shaders/ground.frag");
    if (groundProg) std::cerr << "✓ ground shader linked\n";

    // --- bullseye shader for duck ---
    targetProg = buildTargetProgram("shaders/target.vert", "shaders/target.frag");
    if (targetProg) std::cerr << "✓ target shader linked\n";
    else            std::cerr << "✗ target shader FAILED\n";

    // --- score shader ---
    scoreProg = buildTargetProgram("shaders/score.vert", "shaders/score.frag");
    if (scoreProg) std::cerr << "✓ score shader linked\n";
    else           std::cerr << "✗ score shader FAILED\n";

    laserProg  = buildTargetProgram("shaders/laser.vert",  "shaders/laser.frag");
    if (laserProg) std::cerr << "✓ laser shader linked\n";
    else           std::cerr << "✗ laser shader FAILED\n";

    // --- VBO for ground (fallback path, if you ever need untextured VBO) ---
    groundMesh->CreateMeshVBO(/*meshSize=*/16,
                              /*attribVertexPosition=*/ATTR_POS,
                              /*attribVertexNormal=*/ATTR_NRM);

    // ----- Cube mesh for booth pieces -----
    cubeMesh = new CubeMesh();
    cubeMesh->setMaterial(
        Vector3(0.05f, 0.00f, 0.0f),
        Vector3(0.05f, 0.0f, 0.0f),
        Vector3(0.5f,  0.5f, 0.5f),
        4.0f
    );

    // ===== Build the TOP WAVE as a VBO mesh (rail-to-rail) =====
    {
        const float railHalfThick = 0.3f;                 // inner rail thickness/2
        const float x0 = boothLeft  + railHalfThick;      // left inner edge of frame
        const float x1 = boothRight - railHalfThick;      // right inner edge

        const float halfRise     = 1.25f;                 // matches targetPose()
        const float boothOriginY = 0.5f * (boothTopY + boothBotY);

        const int   samples     = 160;                    // smooth curve
        const float contactDrop = 0.90f;                  // duck sits on crest
        const float bandH       = 0.70f;                  // water thickness
        const float zNear       = -0.22f;
        const float zFar        = -0.23f;

        topWaveMesh = new WaveMesh();
        topWaveMesh->build(samples, x0, x1,
                           boothOriginY, halfRise,
                           sineAmp, sineWaves,
                           contactDrop, bandH,
                           zNear, zFar);

        topWaveMesh->upload(/*posAttrib=*/-1, /*nrmAttrib=*/-1);
    }

    // ===== Load textures =====
    gGroundTex = loadTexture2D("textures/ground.png");
    if (!gGroundTex) {
        std::cerr << "WARNING: ground texture failed to load; using old shaded ground.\n";
    } else {
        std::cerr << "✓ ground texture loaded\n";
    }

    gBoothTex = loadTexture2D("textures/booth_wood.png");
    if (!gBoothTex)
        std::cerr << "WARNING: booth texture failed to load.\n";
    else
        std::cerr << "✓ booth texture loaded\n";

    // NEW: front panel texture
    gBoothFrontTex = loadTexture2D("textures/booth_front.png");
    if (!gBoothFrontTex)
        std::cerr << "WARNING: booth front texture failed to load.\n";
    else
        std::cerr << "✓ booth front texture loaded\n";
}

// -------------------------------------------------
// Reshape
// -------------------------------------------------
void reshape(int w, int h)
{
    glViewport(0, 0, (GLsizei)w, (GLsizei)h);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60.0, (GLdouble)(w > 0 ? w : 1) / (GLdouble)(h > 0 ? h : 1), 0.2, 140.0);
}

// -------------------------------------------------
// Top wave rim
// -------------------------------------------------
static void drawTopWaveRim()
{
    const float railHalfThick = 0.3f;
    const float x0 = boothLeft  + railHalfThick;
    const float x1 = boothRight - railHalfThick;

    const float halfRise     = 1.25f;
    const float boothOriginY = 0.5f * (boothTopY + boothBotY);

    const float contactDrop  = 0.90f;
    const int   samples      = 160;

    const float zRim = -0.21f;

    glPushAttrib(GL_ENABLE_BIT | GL_LINE_BIT | GL_COLOR_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glColor4f(0.05f, 0.10f, 0.18f, 1.0f);
    glLineWidth(4.0f);

    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= samples; ++i)
    {
        float t   = (float)i / samples;
        float x   = x0 + t * (x1 - x0);
        float sTop   = t;
        float yCurve = halfRise + sineAmp * sinf(2.0f * (float)M_PI * (sineWaves * sTop));
        float y = boothOriginY + yCurve - contactDrop;
        glVertex3f(x, y, zRim);
    }
    glEnd();

    glPopAttrib();
}

// -------------------------------------------------
// Screen-space backdrop and arcade HUD
// -------------------------------------------------
static void beginScreenOverlay(float width, float height)
{
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT |
                 GL_DEPTH_BUFFER_BIT | GL_TRANSFORM_BIT | GL_LIGHTING_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0.0, width, 0.0, height, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
}

static void endScreenOverlay()
{
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glPopAttrib();
}

static void drawBackdrop()
{
    beginScreenOverlay(1.0f, 1.0f);
    glShadeModel(GL_SMOOTH);
    glBegin(GL_QUADS);
        glColor3f(0.42f, 0.56f, 0.61f);
        glVertex2f(0.0f, 0.0f); glVertex2f(1.0f, 0.0f);
        glColor3f(0.08f, 0.15f, 0.25f);
        glVertex2f(1.0f, 1.0f); glVertex2f(0.0f, 1.0f);
    glEnd();
    endScreenOverlay();
}

static void hudRect(float x, float y, float width, float height)
{
    glBegin(GL_QUADS);
        glVertex2f(x, y); glVertex2f(x + width, y);
        glVertex2f(x + width, y + height); glVertex2f(x, y + height);
    glEnd();
}

static int hudTextWidth(void* font, const std::string& text)
{
    int width = 0;
    for (unsigned char c : text) width += glutBitmapWidth(font, c);
    return width;
}

static void hudText(float x, float y, void* font, const std::string& text)
{
    glRasterPos2f(x, y);
    for (unsigned char c : text) glutBitmapCharacter(font, c);
}

static void drawHUD()
{
    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    const float w = static_cast<float>(viewport[2]);
    const float h = static_cast<float>(viewport[3]);
    if (w < 320.0f || h < 160.0f) return;

    beginScreenOverlay(w, h);
    const float margin = 16.0f;
    const float topY = h - margin - 52.0f;
    const std::string score = "SCORE  " + std::to_string(gScore);
    const float scoreWidth = static_cast<float>(hudTextWidth(GLUT_BITMAP_HELVETICA_18, score)) + 36.0f;

    glColor4f(0.04f, 0.08f, 0.13f, 0.88f);
    hudRect(margin, topY, 180.0f, 52.0f);
    hudRect(w - margin - scoreWidth, topY, scoreWidth, 52.0f);
    glColor4f(1.0f, 0.77f, 0.30f, 1.0f);
    hudRect(margin, topY, 3.0f, 52.0f);
    hudRect(w - margin - scoreWidth, topY, 3.0f, 52.0f);

    glColor3f(0.99f, 0.96f, 0.88f);
    hudText(margin + 15.0f, topY + 29.0f, GLUT_BITMAP_HELVETICA_18, "DuckLoop");
    glColor3f(0.69f, 0.81f, 0.84f);
    hudText(margin + 15.0f, topY + 11.0f, GLUT_BITMAP_HELVETICA_12, "CARNIVAL ARCADE");
    glColor3f(1.0f, 0.77f, 0.30f);
    hudText(w - margin - scoreWidth + 18.0f, topY + 20.0f, GLUT_BITMAP_HELVETICA_18, score);

    const std::string help = w >= 640.0f
        ? "ARROWS  Aim     |     B  Fire     |     LEFT DRAG  Orbit     |     RIGHT DRAG  Zoom"
        : "ARROWS  Aim     |     B  Fire";
    const float helpWidth = static_cast<float>(hudTextWidth(GLUT_BITMAP_HELVETICA_12, help)) + 28.0f;
    if (helpWidth <= w - 2.0f * margin) {
        const float left = (w - helpWidth) * 0.5f;
        glColor4f(0.04f, 0.08f, 0.13f, 0.86f);
        hudRect(left, margin, helpWidth, 30.0f);
        glColor3f(0.99f, 0.96f, 0.88f);
        hudText(left + 14.0f, margin + 11.0f, GLUT_BITMAP_HELVETICA_12, help);
    }

    endScreenOverlay();
}

// -------------------------------------------------
// Display
// -------------------------------------------------
void display(void)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    drawBackdrop();

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    // --- Camera with orbit + zoom ---
    // Aim at the ducks / booth center
    const float tgtX = 0.0f, tgtY = -14.0f, tgtZ = 0.0f;

    float yawR   = orbitYawDeg   * (float)M_PI / 180.0f;
    float pitchR = orbitPitchDeg * (float)M_PI / 180.0f;

    float dirX = std::cos(pitchR) * std::sin(yawR);
    float dirY = std::sin(pitchR);
    float dirZ = std::cos(pitchR) * std::cos(yawR);

    float eyeX = tgtX + camZ * dirX;
    float eyeY = tgtY + camZ * dirY;
    float eyeZ = tgtZ + camZ * dirZ;

    gluLookAt(eyeX, eyeY, eyeZ,
              tgtX, tgtY, tgtZ,
              0.0f, 1.0f, 0.0f);

    // light position
    GLfloat Lpos[] = { 12.0f, 14.0f, 10.0f, 1.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, Lpos);

    // 1) Booth
    drawBooth();

    // 1.5) Top wave overlay
    if (topWaveMesh) {
        glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT);
        glDisable(GL_LIGHTING);
        glDisable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        glColor4f(0.70f, 0.85f, 1.0f, 0.95f);
        topWaveMesh->draw();
        glPopAttrib();

        drawTopWaveRim();
    }

    // Scoreboard
    drawScoreboard();

    // 2) Front lip hiding bottom pass
    glPushMatrix();
        glDisable(GL_LIGHTING);
        glColor3f(0.10f, 0.10f, 0.10f);
        glTranslatef(0.0f, boothBotY + 0.2f, +0.40f);
        glScalef(15.0f, 0.6f, 0.4f);
        cubeMesh->drawCubeMesh();
        glEnable(GL_LIGHTING);
    glPopMatrix();

    // 3) Moving ducks along the loop
    const float boothOriginY = 0.5f * (boothTopY + boothBotY);

    for (int i = 0; i < NUM_TARGETS; ++i)
    {
        float u = pathU + targetOffsets[i];
        u = fmodf(u, 1.0f);
        if (u < 0.0f) u += 1.0f;

        Pose p = targetPose(u);

        // --- world-space center of duck (approx) ---
        float centerX = p.x;
        float centerY = boothOriginY + p.y + gTargetYOffset;
        if (i == 1)      centerY += 0.6f;
        else if (i == 2) centerY -= 0.5f;
        // i == 3,4 only rotate; centerZ unchanged
        float centerZ = p.z;

        targetWorldX[i] = centerX;
        targetWorldY[i] = centerY;
        targetWorldZ[i] = centerZ;

        // --- reset duck if it has gone to the back track ("under") ---
        if (targetDown[i] && centerZ < -0.7f) {
            targetDown[i] = false;
        }

        // --- simple collision test with bullet ---
if (gBulletActive && !targetDown[i]) {
    float dx = gBulletX - centerX;
    float dy = gBulletY - centerY;
    float dz = gBulletZ - centerZ;

    // bigger radius → easier hits
    const float hitRadius = 1.9f;          
    float dist2 = dx*dx + dy*dy + dz*dz;

    if (dist2 < hitRadius * hitRadius) {
        targetDown[i] = true;
        gBulletActive = false;
        gScore += 1;
    }
}


        glPushMatrix();
            glTranslatef(0.0f, boothOriginY, 0.0f);
            glTranslatef(p.x, p.y + gTargetYOffset, p.z);
            glRotatef(p.yaw, 0, 1, 0);

            // pose tweaks
            if (i == 1) {
                glTranslatef(0.0f, 0.6f, 0.0f);
            }
            else if (i == 2) {
                glTranslatef(0.0f, -0.5f, 0.0f);
            }
            else if (i == 3) {
                glRotatef(180.0f, 0, 1, 0);
            }
            else if (i == 4) {
                glRotatef(180.0f, 0, 0, 1);
            }

            // If this duck was hit, flip it down
            if (targetDown[i]) {
                glRotatef(90.0f, 0, 0, 1);  // rotate sideways; tweak axis if you prefer
            }

            glScalef(gTargetScale, gTargetScale * gPancakeY, gTargetScale);
            drawDuck();
        glPopMatrix();
    }

    // 3.2) Player gun
    drawPlayerGun();
    drawLaserSpot();
    // 3.3) Bullet
    if (gBulletActive) {
        glPushMatrix();
            glDisable(GL_TEXTURE_2D);
            glColor3f(1.0f, 0.2f, 0.2f);
            glTranslatef(gBulletX, gBulletY, gBulletZ);
            glutSolidSphere(0.35, 12, 10);
        glPopMatrix();
    }

    // 4) Ground (texture on quadmesh-style grid; fallback shader if texture missing)
    glPushMatrix();
        // Move this whole ground plane down
        glTranslatef(0.0f, -22.5f, 0.0f);

        if (gGroundTex != 0) {
            // Textured ground via QuadMesh, many small quads
            glDisable(GL_LIGHTING);              // show texture without lighting tint
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, gGroundTex);

            glColor3f(1.0f, 1.0f, 1.0f);
            glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

            // Use QuadMesh's textured tiling (fulfills assignment ground-quadmesh requirement)
            groundMesh->DrawMeshTexturedTiled(2.0f, 2.0f);

            glBindTexture(GL_TEXTURE_2D, 0);
            glDisable(GL_TEXTURE_2D);
            glEnable(GL_LIGHTING);
        }
        else {
            // Optional: fallback shaded ground via VBO + shader
            glUseProgram(groundProg);

            GLfloat mv[16], pr[16];
            glGetFloatv(GL_MODELVIEW_MATRIX, mv);
            glGetFloatv(GL_PROJECTION_MATRIX, pr);
            GLint mvLoc = glGetUniformLocation(groundProg, "modelViewMatrix");
            GLint prLoc = glGetUniformLocation(groundProg, "projectionMatrix");
            glUniformMatrix4fv(mvLoc, 1, GL_FALSE, mv);
            glUniformMatrix4fv(prLoc, 1, GL_FALSE, pr);

            groundMesh->drawVBO(16);

            glUseProgram(0);
        }
    glPopMatrix();

    drawHUD();
    glutSwapBuffers();
}

// -------------------------------------------------
// Tick: advance path + pancake anim + bullet
// -------------------------------------------------
void tick(int)
{
    if (animOn) {
        prevU = pathU;
        pathU += pathSpeed * (1.0f / 60.0f);
        if (pathU > 1.0f) pathU -= 1.0f;

        bool wasInBack = (prevU >= 0.60f && prevU < 0.80f);
        bool inBack    = (pathU  >= 0.60f && pathU  < 0.80f);
        if (!wasInBack && inBack && gPancakeOn) {
            gPancakeOn     = false;
            gPancakeTarget = 1.0f;
        }

        const float k = 0.15f;
        gPancakeY += (gPancakeTarget - gPancakeY) * k;
    }

    if (gBulletActive) {
    float dt = 1.0f / 60.0f;

    gBulletX += gBulletDirX * gBulletSpeed * dt;
    gBulletY += gBulletDirY * gBulletSpeed * dt;
    gBulletZ += gBulletDirZ * gBulletSpeed * dt;

    // If it goes far away from the scene, kill it
    float dist2 = gBulletX*gBulletX + gBulletY*gBulletY + gBulletZ*gBulletZ;
    if (dist2 > 900.0f) {
        gBulletActive = false;
    }
}



    glutPostRedisplay();
    glutTimerFunc(16, tick, 0);
}

// -------------------------------------------------
// Waves inside booth opening
// -------------------------------------------------
void drawWaves(float zFront)
{
    glDisable(GL_LIGHTING);
    glColor3f(0.70f, 0.85f, 1.0f);

    float yBase = boothBotY + 0.25f;
    float x0 = boothLeft  + 0.8f;
    float x1 = boothRight - 0.8f;

    glBegin(GL_TRIANGLE_STRIP);
    for (int i = 0; i <= waveSamples; ++i)
    {
        float t = (float)i / waveSamples;
        float x = x0 + t * (x1 - x0);
        float y = yBase + waveAmp * sinf(waveK * x);

        glVertex3f(x, y,  zFront);
        glVertex3f(x, y - 0.15f, -zFront);
    }
    glEnd();

    glEnable(GL_LIGHTING);
}

// -------------------------------------------------
// Booth
// -------------------------------------------------
void drawBooth()
{
    glDisable(GL_LIGHTING);

    // --- Enable booth texture if available ---
    bool haveBoothTex       = (gBoothTex       != 0);
    bool haveBoothFrontTex  = (gBoothFrontTex  != 0);   // front panel texture

    if (haveBoothTex) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, gBoothTex);
        glColor3f(1.0f, 1.0f, 1.0f);                     // don't tint texture
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    }

    // ======================
    // BACK PANEL (textured)
    // ======================
    glPushMatrix();
        glTranslatef(0.0f, -12.8f, -0.6f);
        glScalef(16.0f, 7.8f, 0.4f);
        if (haveBoothTex)
            cubeMesh->drawCubeMeshTextured();
        else {
            glColor3f(0.35f, 0.35f, 0.35f);
            cubeMesh->drawCubeMesh();
        }
    glPopMatrix();

    // ======================
    // SIDE POSTS (textured)
    // ======================
    glPushMatrix();
        glTranslatef(boothLeft-1.0f,  -15.8f, 0.0f);
        glScalef(1.0f, 10.0f, 1.0f);
        if (haveBoothTex)
            cubeMesh->drawCubeMeshTextured();
        else {
            glColor3f(0.58f, 0.58f, 0.66f);
            cubeMesh->drawCubeMesh();
        }
    glPopMatrix();

    glPushMatrix();
        glTranslatef(boothRight+1.0f, -15.8f, 0.0f);
        glScalef(1.0f, 10.0f, 1.0f);
        if (haveBoothTex)
            cubeMesh->drawCubeMeshTextured();
        else {
            glColor3f(0.58f, 0.58f, 0.66f);
            cubeMesh->drawCubeMesh();
        }
    glPopMatrix();

    // ======================
    // ROOF BEAM (textured)
    // ======================
    glPushMatrix();
        glTranslatef(0.0f, boothTopY + 2.4f, 0.0f);
        glScalef(18.0f, 1.6f, 2.2f);
        if (haveBoothTex)
            cubeMesh->drawCubeMeshTextured();
        else {
            glColor3f(0.55f, 0.48f, 0.50f);
            cubeMesh->drawCubeMesh();
        }
    glPopMatrix();

    // After main textured pieces, turn off texturing for the rest
    if (haveBoothTex) {
        glBindTexture(GL_TEXTURE_2D, 0);
        glDisable(GL_TEXTURE_2D);
    }

    // ============================
    // INNER BLACK FRAME (no tex)
    // ============================
    glColor3f(0.05f, 0.05f, 0.05f);
    glPushMatrix(); glTranslatef(boothLeft,  -14.8f, 0.0f); glScalef(0.6f, 6.5f, 0.6f); cubeMesh->drawCubeMesh(); glPopMatrix();
    glPushMatrix(); glTranslatef(boothRight, -14.8f, 0.0f); glScalef(0.6f, 6.5f, 0.6f); cubeMesh->drawCubeMesh(); glPopMatrix();
    glPushMatrix(); glTranslatef(0.0f, boothTopY, 0.0f);   glScalef(15.0f, 0.6f, 0.6f); cubeMesh->drawCubeMesh(); glPopMatrix();
    glPushMatrix(); glTranslatef(0.0f, boothBotY, 0.0f);   glScalef(15.0f, 0.6f, 0.6f); cubeMesh->drawCubeMesh(); glPopMatrix();

    // ======================
    // LOWER TROUGH
    // ======================
    if (gShowTrough) {

        // === BIG FRONT BODY (uses booth_front.png) ===
        if (haveBoothFrontTex) {
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, gBoothFrontTex);
            glColor3f(1.0f, 1.0f, 1.0f);
            glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

            glPushMatrix();
                glTranslatef(0.0f, boothBotY - 1.8f, 0.0f);
                glScalef(16.0f, 3.6f, 4.0f);
                cubeMesh->drawCubeMeshTextured();
            glPopMatrix();

            glBindTexture(GL_TEXTURE_2D, 0);
            glDisable(GL_TEXTURE_2D);
        } else {
            // fallback: old solid colour if texture missing
            glColor3f(0.60f, 0.60f, 0.69f);
            glPushMatrix();
                glTranslatef(0.0f, boothBotY - 1.8f, 0.0f);
                glScalef(16.0f, 3.6f, 4.0f);
                cubeMesh->drawCubeMesh();
            glPopMatrix();
        }

        // top lip: optional second textured element (still uses gBoothTex)
        if (gBoothTex != 0) {
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, gBoothTex);
            glColor3f(1.0f, 1.0f, 1.0f);

            glPushMatrix();
                glTranslatef(0.0f, boothBotY - 0.3f, 0.0f);
                glScalef(15.5f, 0.6f, 3.5f);
                cubeMesh->drawCubeMeshTextured();
            glPopMatrix();

            glBindTexture(GL_TEXTURE_2D, 0);
            glDisable(GL_TEXTURE_2D);
        } else {
            glColor3f(0.75f, 0.75f, 0.82f);
            glPushMatrix();
                glTranslatef(0.0f, boothBotY - 0.3f, 0.0f);
                glScalef(15.5f, 0.6f, 3.5f);
                cubeMesh->drawCubeMesh();
            glPopMatrix();
        }
    }

    // WAVES inside opening
    drawWaves(0.25f);

    // GREEN FLOOR when trough hidden
    if (!gShowTrough) {
        glPushAttrib(GL_ALL_ATTRIB_BITS);
            glEnable(GL_LIGHTING);
            glDisable(GL_COLOR_MATERIAL);

            GLfloat amb[]  = {0.00f, 0.10f, 0.00f, 1.0f};
            GLfloat dif[]  = {0.15f, 0.60f, 0.15f, 1.0f};
            GLfloat spec[] = {0.02f, 0.02f, 0.02f, 1.0f};
            GLfloat shin[] = {16.0f};
            glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT,   amb);
            glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE,   dif);
            glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR,  spec);
            glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, shin);

            glPushMatrix();
                glTranslatef(0.0f, boothBotY + 0.02f, -0.27f);
                glScalef(15.0f, 0.05f, 0.55f);
                cubeMesh->drawCubeMesh();
            glPopMatrix();
        glPopAttrib();
    }

    glEnable(GL_LIGHTING);
}

// -------------------------------------------------
// Duck with shader-based bullseye (option 3)
// -------------------------------------------------
void drawDuck()
{
    glPushMatrix();

      GLfloat noSpec[4] = {0,0,0,1};
      glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, noSpec);
      glMaterialf (GL_FRONT_AND_BACK, GL_SHININESS, 0.0f);

      // BODY
      glPushMatrix();
        glColor3f(1.0f, 0.85f, 0.05f);
        glScalef(2.2f, 1.4f, 1.4f);
        glutSolidSphere(1.0, 24, 18);
      glPopMatrix();

      // HEAD (bullseyes parented here)
      glPushMatrix();
        glTranslatef(1.6f, 0.8f, 0.0f);
        glColor3f(1.0f, 0.85f, 0.05f);
        glScalef(0.9f, 0.9f, 0.9f);
        glutSolidSphere(1.0, 20, 16);

        const int segments = 60;

        // Right bullseye
        glPushMatrix();
          glTranslatef(0.0f, 0.0f, 1.6f);
          glScalef(0.9f, 0.9f, 0.1f);

          glUseProgram(targetProg);
          glBegin(GL_TRIANGLE_FAN);
            glVertex3f(0.0f, 0.0f, 0.0f);
            for (int i = 0; i <= segments; ++i) {
                float ang = (2.0f * (float)M_PI * i) / segments;
                float x = cosf(ang);
                float y = sinf(ang);
                glVertex3f(x, y, 0.0f);
            }
          glEnd();
          glUseProgram(0);
        glPopMatrix();

        // Left bullseye
        glPushMatrix();
          glTranslatef(0.0f, 0.0f, -1.6f);
          glScalef(0.9f, 0.9f, 0.1f);

          glUseProgram(targetProg);
          glBegin(GL_TRIANGLE_FAN);
            glVertex3f(0.0f, 0.0f, 0.0f);
            for (int i = 0; i <= segments; ++i) {
                float ang = (2.0f * (float)M_PI * i) / segments;
                float x = cosf(ang);
                float y = sinf(ang);
                glVertex3f(x, y, 0.0f);
            }
          glEnd();
          glUseProgram(0);
        glPopMatrix();

        // BEAK
        glPushMatrix();
          glTranslatef(0.8f, -0.05f, 0.0f);
          glColor3f(1.0f, 0.45f, 0.05f);
          glScalef(0.7f, 0.3f, 0.35f);
          glutSolidCube(1.0f);
        glPopMatrix();

        // EYES
        glColor3f(0.06f, 0.06f, 0.06f);
        glPushMatrix(); glTranslatef(0.45f, 0.25f,  0.28f); glutSolidSphere(0.08,10,8); glPopMatrix();
        glPushMatrix(); glTranslatef(0.45f, 0.25f, -0.28f); glutSolidSphere(0.08,10,8); glPopMatrix();
      glPopMatrix();

      // WINGS
      glPushMatrix();
        glTranslatef(0.3f, 0.2f,  1.0f);
        glColor3f(1.0f, 0.85f, 0.05f);
        glScalef(0.9f, 0.15f, 0.6f);
        glutSolidSphere(1.0, 16, 12);
      glPopMatrix();

      glPushMatrix();
        glTranslatef(0.3f, 0.2f, -1.0f);
        glColor3f(1.0f, 0.85f, 0.05f);
        glScalef(0.9f, 0.15f, 0.6f);
        glutSolidSphere(1.0, 16, 12);
      glPopMatrix();

      // TAIL
      glPushMatrix();
        glTranslatef(-1.9f, 0.2f, 0.0f);
        glRotatef(20.0f, 0, 0, 1);
        glColor3f(0.98f, 0.90f, 0.15f);
        glScalef(0.7f, 0.25f, 0.35f);
        glutSolidCube(1.0f);
      glPopMatrix();

    glPopMatrix();
}

// -------------------------------------------------
// Special keys: arrow keys move the gun in X/Y
// -------------------------------------------------
void specialKeyPress(int key, int, int)
{
    const float swingStep = 2.5f;   // degrees per key press
    const float yStep     = 0.35f;  // up/down amount

    switch (key)
    {
        case GLUT_KEY_LEFT:
            gunSwingAngle = clampf(gunSwingAngle - swingStep,
                                   gunSwingMin, gunSwingMax);
            break;

        case GLUT_KEY_RIGHT:
            gunSwingAngle = clampf(gunSwingAngle + swingStep,
                                   gunSwingMin, gunSwingMax);
            break;

        case GLUT_KEY_UP:
            gunY = clampf(gunY + yStep, gunYMin, gunYMax);
            break;

        case GLUT_KEY_DOWN:
            gunY = clampf(gunY - yStep, gunYMin, gunYMax);
            break;

        default:
            break;
    }

    glutPostRedisplay();
}


// -------------------------------------------------
// Simple colourful arcade gun model
// -------------------------------------------------
void drawGunModel()
{
    // BARREL (dark grey)
    glPushMatrix();
        glColor3f(0.25f, 0.25f, 0.30f);
        glScalef(2.6f, 0.28f, 0.28f);
        glutSolidCube(1.0);
    glPopMatrix();

    // BODY (yellow)
    glPushMatrix();
        glColor3f(1.0f, 0.90f, 0.15f);
        glTranslatef(-0.7f, -0.15f, 0.0f);
        glScalef(1.2f, 0.60f, 0.60f);
        glutSolidCube(1.0);
    glPopMatrix();

    // HANDLE (orange)
    glPushMatrix();
        glColor3f(1.0f, 0.55f, 0.15f);
        glTranslatef(-1.1f, -0.9f, 0.0f);
        glRotatef(-25.0f, 0, 0, 1);
        glScalef(0.55f, 1.4f, 0.45f);
        glutSolidCube(1.0);
    glPopMatrix();

    // FRONT MUZZLE RING (red)
    glPushMatrix();
        glColor3f(0.90f, 0.10f, 0.10f);
        glTranslatef(1.35f, 0.0f, 0.0f);
        glScalef(0.35f, 0.35f, 0.35f);
        glutSolidSphere(1.0, 18, 14);
    glPopMatrix();

    // TOP SIGHT (blue)
    glPushMatrix();
        glColor3f(0.20f, 0.45f, 0.95f);
        glTranslatef(0.5f, 0.25f, 0.0f);
        glScalef(0.45f, 0.18f, 0.30f);
        glutSolidCube(1.0);
    glPopMatrix();
}

// -------------------------------------------------
// Player gun: between camera and booth, pointing at targets
// -------------------------------------------------
void drawPlayerGun()
{
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_LIGHTING);
    glEnable(GL_DEPTH_TEST);

    glPushMatrix();

        // Imagine the "shoulder" / camera pivot point
        float pivotX = 0.0f;
        float pivotY = -18.0f + gunY;   // slightly below booth
        float pivotZ = 24.0f;           // between camera and booth

        float armLen = 10.0f;           // how far the gun is from the pivot

        float theta = gunSwingAngle * (float)M_PI / 180.0f;

        // Position of gun in world based on swing angle
        float gunWorldX = pivotX + sinf(theta) * armLen;
        float gunWorldZ = pivotZ - cosf(theta) * armLen;
        float gunWorldY = pivotY;

        glTranslatef(gunWorldX, gunWorldY, gunWorldZ);

        // Rotate so barrel points toward the booth following the swing
        glRotatef(90.0f, 0, 1, 0);           // base orientation (points -Z)
        glRotatef(gunSwingAngle, 0, 1, 0);   // swing left/right
        glRotatef(-5.0f, 1, 0, 0);           // slight downward tilt
        glRotatef(2.0f, 0, 0, 1);            // tiny roll for style

        glScalef(1.6f, 1.6f, 1.6f);
        drawGunModel();

    glPopMatrix();
    glPopAttrib();
}

// -------------------------------------------------
// Fire bullet from gun
// -------------------------------------------------
void fireBullet()
{
    if (gBulletActive) return; 
    float pivotX = 0.0f;
    float pivotY = -18.0f + gunY;
    float pivotZ = 24.0f;
    float armLen = 10.0f;

    float swingRad = gunSwingAngle * (float)M_PI / 180.0f;

   
    float gunWorldX = pivotX + sinf(swingRad) * armLen;
    float gunWorldZ = pivotZ - cosf(swingRad) * armLen;
    float gunWorldY = pivotY;

  
    float yawDeg = 90.0f + gunSwingAngle;
    float yawRad = yawDeg * (float)M_PI / 180.0f;

 
    gBulletDirX = cosf(yawRad);
    gBulletDirY = 0.0f;          
    gBulletDirZ = -sinf(yawRad);

    
    float muzzleOffset = 1.2f;  

    gBulletX = gunWorldX + gBulletDirX * muzzleOffset;
    gBulletY = gunWorldY + 0.3f; 
    gBulletZ = gunWorldZ + gBulletDirZ * muzzleOffset;

    gBulletActive = true;
}

void drawLaserSpot()
{
    if (!laserProg) return;

    // Same pivot and arm length as drawPlayerGun / fireBullet
    float pivotX = 0.0f;
    float pivotY = -18.0f + gunY;
    float pivotZ = 24.0f;
    float armLen = 10.0f;

    float swingRad = gunSwingAngle * (float)M_PI / 180.0f;

    // Gun center position in world (matches drawPlayerGun)
    float gunWorldX = pivotX + sinf(swingRad) * armLen;
    float gunWorldZ = pivotZ - cosf(swingRad) * armLen;
    float gunWorldY = pivotY;


    float yawDeg = 90.0f + gunSwingAngle;
    float yawRad = yawDeg * (float)M_PI / 180.0f;

    // Forward direction of barrel
    float dirX = cosf(yawRad);
    float dirY = 0.0f;
    float dirZ = -sinf(yawRad);


    float zPlane = -0.45f;

    
    if (fabsf(dirZ) < 1e-4f) return;               
    float t = (zPlane - gunWorldZ) / dirZ;
    if (t <= 0.0f) return;                        

    float hitX = gunWorldX + dirX * t;
    float hitY = gunWorldY + dirY * t;
    float hitZ = zPlane;

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT | GL_DEPTH_BUFFER_BIT);

    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glDisable(GL_DEPTH_TEST);

    glUseProgram(laserProg);

    glPushMatrix();
        // Slightly in front of plane to avoid z-fighting
        glTranslatef(hitX, hitY, hitZ + 0.01f);

        // Size of the spot
        glScalef(0.8f, 0.8f, 0.8f);

        // Quad in local XY with UVs 0..1 (used by shader)
        glBegin(GL_QUADS);
            glTexCoord2f(0.0f, 0.0f); glVertex3f(-0.5f, -0.5f, 0.0f);
            glTexCoord2f(1.0f, 0.0f); glVertex3f( 0.5f, -0.5f, 0.0f);
            glTexCoord2f(1.0f, 1.0f); glVertex3f( 0.5f,  0.5f, 0.0f);
            glTexCoord2f(0.0f, 1.0f); glVertex3f(-0.5f,  0.5f, 0.0f);
        glEnd();
    glPopMatrix();

    glUseProgram(0);
    glPopAttrib();
}

// -------------------------------------------------
// Scoreboard (bonus): show last digit using shader
// -------------------------------------------------
void drawScoreboard()
{
    if (!scoreProg) return;

    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LIGHTING_BIT | GL_DEPTH_BUFFER_BIT);

    glDisable(GL_LIGHTING);
    glEnable(GL_DEPTH_TEST);
    glUseProgram(scoreProg);

    // showing the last digit of the score (0–9)
    GLint digitLoc = glGetUniformLocation(scoreProg, "uDigit");
    glUniform1i(digitLoc, gScore % 10);

    glPushMatrix();
        // Higher above the roof and closer to camera
        glTranslatef(0.0f, boothTopY + 6.0f, 2.0f);
        glScalef(2.7f, 2.5f, 1.0f);

        // Scoreboard quad (shader uses uDigit + texcoords)
        glBegin(GL_QUADS);
            glTexCoord2f(0.0f, 0.0f); glVertex3f(-0.5f, -0.5f, 0.0f);
            glTexCoord2f(1.0f, 0.0f); glVertex3f( 0.5f, -0.5f, 0.0f);
            glTexCoord2f(1.0f, 1.0f); glVertex3f( 0.5f,  0.5f, 0.0f);
            glTexCoord2f(0.0f, 1.0f); glVertex3f(-0.5f,  0.5f, 0.0f);
        glEnd();
    glPopMatrix();

    glUseProgram(0);
    glPopAttrib();
}
