// weather_sim.cpp
// Simple 2D weather simulation (Win32 + OpenGL)
// Compile in Visual Studio (link opengl32.lib and glu32.lib)

#include <windows.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <cmath>
#include <vector>
#include <cstdlib>
#include <ctime>

#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "glu32.lib")

// Window
static HDC hDC;
static HGLRC hRC;
static HWND hWnd;
static RECT clientRect;

// Simulation state
bool running = true;
bool raining = false;
bool showWind = true;
float wind = 0.5f;          // positive -> right, negative -> left
float cloudSpeed = 0.2f;
int windowW = 800, windowH = 600;
int timerId = 1;
const int fpsMs = 16;       // ~60 FPS

// Cloud struct
struct Cloud {
    float x, y;
    float scale;
};
std::vector<Cloud> clouds;

// Rain drop
struct Drop {
    float x, y;
    float vy;
};
std::vector<Drop> drops;

// Utility: map coordinates (we'll use orthographic coords equal to pixels)
void setupOrtho(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    // left, right, bottom, top
    gluOrtho2D(0.0, (GLdouble)w, 0.0, (GLdouble)h);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// Draw filled circle (used for sun)
void drawCircle(float cx, float cy, float r, int segments = 40) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= segments; ++i) {
        float a = (float)i / (float)segments * 2.0f * 3.1415926f;
        glVertex2f(cx + cosf(a) * r, cy + sinf(a) * r);
    }
    glEnd();
}

void drawSun() {
    float cx = windowW * 0.85f;
    float cy = windowH * 0.80f;
    float r = 40.0f;

    glColor3f(1.0f, 0.9f, 0.0f);
    drawCircle(cx, cy, r);
}

// Draw a stylized cloud (a few overlapping circles)
void drawCloud(const Cloud& c) {
    float x = c.x;
    float y = c.y;
    float s = c.scale;

    glColor3f(0.95f, 0.95f, 0.95f);
    drawCircle(x, y, 25.0f * s);
    drawCircle(x + 25.0f * s, y + 8.0f * s, 22.0f * s);
    drawCircle(x + 50.0f * s, y, 20.0f * s);
    drawCircle(x + 30.0f * s, y - 10.0f * s, 26.0f * s);
}

// Draw rain drops
void drawDrops() {
    glLineWidth(1.2f);
    glBegin(GL_LINES);
    glColor3f(0.6f, 0.7f, 1.0f);
    for (const Drop& d : drops) {
        glVertex2f(d.x, d.y);
        glVertex2f(d.x + wind * 0.5f, d.y - 8.0f); // slanted line according to wind
    }
    glEnd();
}

// Sky background depending on rain
void drawBackground() {
    glBegin(GL_QUADS);
    if (raining) {
        // darker, gray sky
        glColor3f(0.45f, 0.55f, 0.65f);
        glVertex2f(0, 0);
        glVertex2f(windowW, 0);
        glVertex2f(windowW, windowH);
        glVertex2f(0, windowH);
    } else {
        // gradient sky (top light, bottom slightly darker)
        glColor3f(0.53f, 0.81f, 0.98f); glVertex2f(0, windowH);
        glColor3f(0.53f, 0.81f, 0.98f); glVertex2f(windowW, windowH);
        glColor3f(0.70f, 0.92f, 0.98f); glVertex2f(windowW, 0);
        glColor3f(0.70f, 0.92f, 0.98f); glVertex2f(0, 0);
    }
    glEnd();
}

// Initialize clouds and drops
void initScene() {
    clouds.clear();
    drops.clear();
    srand((unsigned)time(nullptr));

    // Create clouds at random y positions
    for (int i = 0; i < 5; ++i) {
        Cloud c;
        c.x = (float)(i * 160 + rand()%80);
        c.y = (float)(windowH * 0.65f + (rand()%80 - 40));
        c.scale = 0.8f + (rand()%30)/100.0f;
        clouds.push_back(c);
    }
}

// Create rain drops randomly across the window
void spawnDrops(int count = 150) {
    for (int i = 0; i < count; ++i) {
        Drop d;
        d.x = (float)(rand() % windowW);
        d.y = (float)(rand() % windowH + windowH);
        d.vy = 4.0f + (rand()%6)/2.0f;
        drops.push_back(d);
    }
}

void updateScene() {
    // Move clouds horizontally (wind affects speed and direction)
    for (Cloud& c : clouds) {
        c.x += cloudSpeed * wind;
        if (wind > 0 && c.x - 100.0f > windowW) {
            c.x = -120.0f;
            c.y = (float)(windowH * 0.55f + (rand()%120 - 60));
        } else if (wind < 0 && c.x + 120.0f < 0) {
            c.x = (float)(windowW + 120.0f);
            c.y = (float)(windowH * 0.55f + (rand()%120 - 60));
        }
    }

    // Rain updates
    if (raining) {
        // spawn some drops intermittently
        if (drops.size() < 400) spawnDrops(30);

        for (size_t i = 0; i < drops.size(); ++i) {
            drops[i].x += wind * 0.7f;
            drops[i].y -= drops[i].vy;
            drops[i].vy += 0.02f; // slight acceleration

            if (drops[i].y < 0) {
                // reset to top
                drops[i].y = (float)(windowH + rand() % windowH);
                drops[i].x = (float)(rand() % windowW);
                drops[i].vy = 4.0f + (rand()%6)/2.0f;
            }
        }
    } else {
        // If not raining, gently clear drops
        if (!drops.empty()) {
            drops.erase(drops.begin(), drops.begin() + (drops.size() / 3));
        }
    }
}

// Render everything
void render() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    // Background
    drawBackground();

    // Sun (only if not heavy rain)
    if (!raining) drawSun();

    // Clouds
    for (const Cloud& c : clouds) {
        drawCloud(c);
    }

    // Rain
    if (raining) {
        drawDrops();
    }

    // HUD: info text using simple bitmap font (GDI text overlay is simpler for Win32; but we'll draw using glRaster)
    // We'll use glColor + glRasterPos, and draw characters with GLUT would be easier but we don't have GLUT.
    // Simple alternative: use Win32 DrawText overlay after SwapBuffers (skip for simplicity).

    SwapBuffers(hDC);
}

// Win32 + OpenGL initialization and cleanup
bool createPixelFormat(HDC hdc) {
    PIXELFORMATDESCRIPTOR pfd = {
        sizeof(PIXELFORMATDESCRIPTOR), // nSize
        1,                             // nVersion
        PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, // dwFlags
        PFD_TYPE_RGBA,                 // iPixelType
        24,                            // cColorBits
        0, 0, 0, 0, 0, 0,              // cRedBits...cBlueShift
        0,                             // cAlphaBits
        0,                             // cAlphaShift
        0,                             // cAccumBits
        0, 0, 0, 0,                    // cAccumRedBits...cAccumBlueBits
        32,                            // cDepthBits
        0,                             // cStencilBits
        0,                             // cAuxBuffers
        PFD_MAIN_PLANE,                // iLayerType
        0,                             // bReserved
        0, 0, 0                        // layer masks (ignored)
    };

    int pf = ChoosePixelFormat(hdc, &pfd);
    if (pf == 0) return false;
    if (!SetPixelFormat(hdc, pf, &pfd)) return false;
    return true;
}

bool initOpenGL() {
    hDC = GetDC(hWnd);
    if (!createPixelFormat(hDC)) return false;
    hRC = wglCreateContext(hDC);
    if (!hRC) return false;
    if (!wglMakeCurrent(hDC, hRC)) return false;

    glDisable(GL_DEPTH_TEST);
    glShadeModel(GL_SMOOTH);
    glClearColor(0.7f, 0.92f, 0.98f, 1.0f);

    GetClientRect(hWnd, &clientRect);
    windowW = clientRect.right - clientRect.left;
    windowH = clientRect.bottom - clientRect.top;
    setupOrtho(windowW, windowH);

    initScene();
    return true;
}

void cleanupOpenGL() {
    if (hRC) {
        wglMakeCurrent(NULL, NULL);
        wglDeleteContext(hRC);
        hRC = NULL;
    }
    if (hDC) {
        ReleaseDC(hWnd, hDC);
        hDC = NULL;
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_CREATE:
            return 0;

        case WM_SIZE:
            windowW = LOWORD(lParam);
            windowH = HIWORD(lParam);
            setupOrtho(windowW, windowH);
            return 0;

        case WM_KEYDOWN:
            switch (wParam) {
                case 'R': // toggle rain
                    raining = !raining;
                    if (raining) spawnDrops(200);
                    break;
                case 'W': // toggle wind visualization (and invert wind)
                    wind = -wind;
                    break;
                case VK_UP:
                    wind += 0.2f;
                    break;
                case VK_DOWN:
                    wind -= 0.2f;
                    break;
                case VK_ESCAPE:
                    running = false;
                    PostQuitMessage(0);
                    break;
            }
            return 0;

        case WM_TIMER:
            if (wParam == timerId) {
                updateScene();
                render();
            }
            return 0;

        case WM_CLOSE:
            running = false;
            DestroyWindow(hwnd);
            return 0;

        case WM_DESTROY:
            cleanupOpenGL();
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProc(hwnd, message, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    WNDCLASS wc = {0};
    wc.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "WeatherSimClass";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);

    if (!RegisterClass(&wc)) {
        MessageBox(NULL, "Failed to register window class.", "Error", MB_OK);
        return -1;
    }

    int x = CW_USEDEFAULT, y = CW_USEDEFAULT;
    hWnd = CreateWindow(
        wc.lpszClassName,
        "2D Weather Simulation - Win32 + OpenGL",
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        x, y, windowW, windowH,
        NULL, NULL, hInstance, NULL
    );

    if (!hWnd) {
        MessageBox(NULL, "Failed to create window.", "Error", MB_OK);
        return -1;
    }

    if (!initOpenGL()) {
        MessageBox(NULL, "Failed to initialize OpenGL.", "Error", MB_OK);
        return -1;
    }

    // Start timer for main loop
    SetTimer(hWnd, timerId, fpsMs, NULL);

    // Message loop (we rely on WM_TIMER to render)
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    cleanupOpenGL();
    return (int)msg.wParam;
}
