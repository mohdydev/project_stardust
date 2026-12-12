/*
 *  ASTRONAUT ESCAPE - Level 1          CSC3224 | Section N | Group 10
 *  Topic 5: Space Exploration Scene
 *
 *  The astronaut comes out of a black hole, jumps from planet to planet,
 *  collects stars, plants the flag and flies home in his rocket.
 *
 *  Keys:  A / D  = walk left / right on the planet
 *         Mouse  = click to jump straight up from where he stands
 *                  (point him at another planet first)
 *         F      = plant the flag (on the rocket's planet)
 *         Space  = go to the rocket and launch
 *         R      = restart
 *
 *  Score: every star = 100 points, launching home = 200 points.
 *  If he jumps out of the screen it is GAME OVER (press R to play again).
 */
#include <GL/glut.h>
#include <math.h>

#define PI 3.1415926

// ---------------- planets (each one spins at its own speed) ----------------
float px[5]   = { 16,   38,   54,   70,   88   };   // centre x
float py[5]   = { 18,   36,   12,   38,   16   };   // centre y
float pr[5]   = { 5,    8,    4,    7.5,  6    };   // radius
float spin[5] = { 0.6, -1.2,  0.5,  1.3, -0.3  };   // turning speed (degrees per frame)
float ang[5]  = { 0,    0,    0,    0,    0    };   // how far each planet has turned
float colR[5] = { 0.95, 0.30, 0.60, 0.90, 0.25 };
float colG[5] = { 0.55, 0.75, 0.40, 0.25, 0.50 };
float colB[5] = { 0.20, 0.35, 0.85, 0.25, 0.95 };
int   GOAL = 4;                                     // the rocket is on planet 4

// ---------------- black hole ----------------
float HX = 12, HY = 46;                             // centre
float whirl = 0;                                    // its arms turn round

// ---------------- stars to collect ----------------
float starX[5] = { 27, 46, 62, 79, 54 };          // the last one is between green and red
float starY[5] = { 27, 24, 25, 27, 37 };
bool  starTaken[5];
int   points = 0;                                   // how many stars he has
int   score  = 0;                                   // star = 100, launching home = 200

// digits like a digital clock: which of the 7 bars are on
// order: top, top-right, bottom-right, bottom, bottom-left, top-left, middle
int seg[10][7] = {
    {1,1,1,1,1,1,0}, {0,1,1,0,0,0,0}, {1,1,0,1,1,0,1}, {1,1,1,1,0,0,1}, {0,1,1,0,0,1,1},   // 0-4
    {1,0,1,1,0,1,1}, {1,0,1,1,1,1,1}, {1,1,1,0,0,0,0}, {1,1,1,1,1,1,1}, {1,1,1,1,0,1,1} }; // 5-9

// ---------------- astronaut ----------------
const int INTRO = 0, STAND = 1, FLY = 2, WALK = 3, LAUNCH = 4, WIN = 5, GAMEOVER = 6;
int   state = INTRO;
int   onPlanet = 0;                                 // the planet he stands on
float astroAngle = 110;                             // where he stands on it (degrees)
float ax, ay;                                       // position of his feet
float jumpAngle;                                    // direction of the jump (where his head pointed)
float introT = 0;                                   // 0 to 1 while he comes out of the black hole

// ---------------- rocket and flag ----------------
bool  flagUp = false;
float rocketUp = 0, rocketSpeed = 0;


// ======================= BASIC SHAPES =======================
float toRad(float deg) { return deg * PI / 180; }

void drawCircle(float cx, float cy, float r)        // same as the car lab
{
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= 50; i++)
    {
        float a = 2 * PI * i / 50;
        glVertex2f(cx + r * cos(a), cy + r * sin(a));
    }
    glEnd();
}

void drawRect(float x1, float y1, float x2, float y2)
{
    glBegin(GL_QUADS);
    glVertex2f(x1, y1);  glVertex2f(x2, y1);  glVertex2f(x2, y2);  glVertex2f(x1, y2);
    glEnd();
}

void drawStar(float x, float y, float s)             // six-pointed star = two triangles
{
    glBegin(GL_TRIANGLES);
    glVertex2f(x, y + 1.4 * s);  glVertex2f(x - 1.2 * s, y - 0.7 * s);  glVertex2f(x + 1.2 * s, y - 0.7 * s);
    glVertex2f(x, y - 1.4 * s);  glVertex2f(x - 1.2 * s, y + 0.7 * s);  glVertex2f(x + 1.2 * s, y + 0.7 * s);
    glEnd();
}

void drawDigit(int d, float x, float y, float s)   // one digit, s wide and 2s tall
{
    float t = 0.2 * s;                               // thickness of a bar
    if (seg[d][0]) drawRect(x, y + 2 * s - t, x + s, y + 2 * s);          // top
    if (seg[d][1]) drawRect(x + s - t, y + s, x + s, y + 2 * s);          // top right
    if (seg[d][2]) drawRect(x + s - t, y, x + s, y + s);                  // bottom right
    if (seg[d][3]) drawRect(x, y, x + s, y + t);                          // bottom
    if (seg[d][4]) drawRect(x, y, x + t, y + s);                          // bottom left
    if (seg[d][5]) drawRect(x, y + s, x + t, y + 2 * s);                  // top left
    if (seg[d][6]) drawRect(x, y + s - t / 2, x + s, y + s + t / 2);      // middle
}

void drawNumber(int n, float x, float y, float s)  // three digits, e.g. 0 -> 000, 300 -> 300
{
    for (int i = 2; i >= 0; i--)                     // last digit first
    {
        drawDigit(n % 10, x + i * 1.5 * s, y, s);
        n = n / 10;
    }
}

bool closeTo(float x1, float y1, float x2, float y2, float d)   // is the distance less than d?
{
    return (x1 - x2) * (x1 - x2) + (y1 - y2) * (y1 - y2) < d * d;
}


// ======================= SKY AND BLACK HOLE  [Member 1] =======================
void drawSky()                                      // 40 small stars spread over the screen
{
    glColor3f(1, 1, 1);
    for (int i = 0; i < 40; i++)
        drawCircle((i * 37) % 100 + 0.5, (i * 23) % 60 + 0.5, 0.18);
}

void drawBlackHole()
{
    glColor3f(0.22, 0.08, 0.32);  drawCircle(HX, HY, 10.5);     // purple glow
    for (int k = 0; k < 6; k++)                                 // six arms turning round
    {
        float a = toRad(whirl + k * 60);
        if (k % 2 == 0) glColor3f(0.95, 0.50, 0.15);
        else            glColor3f(0.70, 0.35, 0.95);
        glBegin(GL_TRIANGLES);
        glVertex2f(HX + 4.5 * cos(a), HY + 4.5 * sin(a));
        glVertex2f(HX + 4.5 * cos(a + 0.5), HY + 4.5 * sin(a + 0.5));
        glVertex2f(HX + 10 * cos(a - 0.4), HY + 10 * sin(a - 0.4));
        glEnd();
    }
    glColor3f(1.0, 0.75, 0.30);  drawCircle(HX, HY, 5.3);       // bright ring
    glColor3f(0.0, 0.0, 0.0);    drawCircle(HX, HY, 4.6);       // black centre
}


// ======================= PLANETS AND STARS  [Member 2] =======================
void drawPlanet(int p)
{
    glColor3f(colR[p], colG[p], colB[p]);
    drawCircle(px[p], py[p], pr[p]);
    glColor3f(colR[p] * 0.7, colG[p] * 0.7, colB[p] * 0.7);     // three darker spots
    for (int k = 0; k < 3; k++)                                 // they turn with the planet
    {
        float a = toRad(ang[p] + k * 120);
        drawCircle(px[p] + 0.55 * pr[p] * cos(a), py[p] + 0.55 * pr[p] * sin(a), 0.22 * pr[p]);
    }
}

void drawGoalRing()                                 // green ring marks the rocket's planet
{
    glColor3f(0.3, 1.0, 0.45);
    glLineWidth(2);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 50; i++)
    {
        float a = 2 * PI * i / 50;
        glVertex2f(px[GOAL] + (pr[GOAL] + 2.5) * cos(a), py[GOAL] + (pr[GOAL] + 2.5) * sin(a));
    }
    glEnd();
}

void drawStars()                                    // stars still to collect
{
    glColor3f(1.0, 0.85, 0.2);
    for (int i = 0; i < 5; i++)
        if (!starTaken[i]) drawStar(starX[i], starY[i], 1);
}


// ======================= ASTRONAUT  [Member 3] =======================
void drawAstronaut(float x, float y, float a, float size)   // (x, y) = feet, a = way his head points
{
    float c = cos(toRad(a)) * size, s = sin(toRad(a)) * size;
    glColor3f(0.45, 0.45, 0.50);  drawCircle(x + 0.4 * c, y + 0.4 * s, 0.5 * size);    // boots
    glColor3f(0.95, 0.95, 0.97);  drawCircle(x + 1.4 * c, y + 1.4 * s, 1.0 * size);    // body
                                  drawCircle(x + 3.0 * c, y + 3.0 * s, 0.85 * size);   // helmet
    glColor3f(0.95, 0.70, 0.20);  drawCircle(x + 3.0 * c, y + 3.0 * s, 0.5 * size);    // gold visor
}

void drawPlayer()
{
    if (state == INTRO)                             // comes out of the black hole and grows
    {
        float tx = px[0] + pr[0] * cos(toRad(110));
        float ty = py[0] + pr[0] * sin(toRad(110));
        drawAstronaut(HX + (tx - HX) * introT, HY + (ty - HY) * introT, 110, introT);
    }
    if (state == STAND || state == WALK) drawAstronaut(ax, ay, astroAngle, 1);
    if (state == FLY)                    drawAstronaut(ax, ay, jumpAngle, 1);  // no turning in the air
}

void standOnPlanet()                                // put his feet on the edge of his planet
{
    ax = px[onPlanet] + pr[onPlanet] * cos(toRad(astroAngle));
    ay = py[onPlanet] + pr[onPlanet] * sin(toRad(astroAngle));
}

void mouse(int button, int st, int x, int y)        // click: jump the way his head points
{
    if (button == GLUT_LEFT_BUTTON && st == GLUT_DOWN && state == STAND)
    {
        jumpAngle = astroAngle;
        state = FLY;
    }
}


// ======================= ROCKET, FLAG, SCORE  [Member 4] =======================
void drawRocket()
{
    if (state == WIN) return;
    float x = px[GOAL], y = py[GOAL] + pr[GOAL] + rocketUp;     // bottom of the rocket
    glBegin(GL_TRIANGLES);
    if (state == LAUNCH)                                        // flame
    {
        glColor3f(1.0, 0.6, 0.1);
        glVertex2f(x - 0.8, y);  glVertex2f(x + 0.8, y);  glVertex2f(x, y - 3);
    }
    glColor3f(0.85, 0.20, 0.20);
    glVertex2f(x - 1, y);      glVertex2f(x - 1, y + 2.2);  glVertex2f(x - 2.2, y);      // left fin
    glVertex2f(x + 1, y);      glVertex2f(x + 1, y + 2.2);  glVertex2f(x + 2.2, y);      // right fin
    glVertex2f(x - 1, y + 5);  glVertex2f(x + 1, y + 5);    glVertex2f(x, y + 7.5);      // nose
    glEnd();
    glColor3f(0.92, 0.92, 0.96);  drawRect(x - 1, y, x + 1, y + 5);    // body
    glColor3f(0.30, 0.60, 0.95);  drawCircle(x, y + 3.2, 0.6);         // window
}

void drawFlag()                                     // Bangladesh flag next to the rocket
{
    if (!flagUp) return;
    float x = px[GOAL] + 3.5, y = py[GOAL] + 4.8;
    glColor3f(0.85, 0.85, 0.88);  drawRect(x - 0.1, y, x + 0.1, y + 5);         // pole
    glColor3f(0.00, 0.42, 0.31);  drawRect(x + 0.1, y + 3.2, x + 3, y + 5);     // green
    glColor3f(0.96, 0.16, 0.25);  drawCircle(x + 1.45, y + 4.1, 0.55);          // red circle
}

void drawScore()                                    // score at the top right
{
    glColor3f(0.08, 0.08, 0.16);  drawRect(82, 53, 98, 59);      // dark box
    glColor3f(1.0, 0.85, 0.2);
    drawStar(85, 56, 0.9);
    drawNumber(score, 88.5, 54.4, 1.6);
}

void drawWinPanel()                                 // final result: stars and score
{
    glColor3f(0.08, 0.08, 0.16);  drawRect(28, 18, 72, 42);
    for (int i = 0; i < 5; i++)                     // gold = collected, grey = missed
    {
        if (i < points) glColor3f(1.0, 0.85, 0.2);  else glColor3f(0.3, 0.3, 0.35);
        drawStar(35 + i * 7.5, 35, 2.2);
    }
    glColor3f(1.0, 0.85, 0.2);
    drawNumber(score, 45, 21, 2.5);                 // big score in the middle
}

void drawGameOver()                                 // dark red panel with a big red X
{
    glColor3f(0.25, 0.05, 0.05);  drawRect(28, 20, 72, 40);
    glColor3f(0.95, 0.20, 0.20);
    glBegin(GL_QUADS);
    glVertex2f(43, 25);  glVertex2f(45, 23);  glVertex2f(57, 35);  glVertex2f(55, 37);
    glVertex2f(55, 23);  glVertex2f(57, 25);  glVertex2f(45, 37);  glVertex2f(43, 35);
    glEnd();
}

void restart()
{
    state = INTRO;  introT = 0;  points = 0;  score = 0;
    for (int i = 0; i < 5; i++) starTaken[i] = false;
    flagUp = false;  rocketUp = 0;  rocketSpeed = 0;
}

void keyboard(unsigned char key, int x, int y)
{
    float step = 30 / pr[onPlanet];                 // same walking distance on every planet
    if ((key == 'a' || key == 'A') && state == STAND) astroAngle += step;
    if ((key == 'd' || key == 'D') && state == STAND) astroAngle -= step;
    if ((key == 'f' || key == 'F') && state == STAND && onPlanet == GOAL) flagUp = true;
    if (key == ' ' && state == STAND && onPlanet == GOAL && flagUp) state = WALK;
    if (key == 'r' || key == 'R') restart();
}


// ======================= ANIMATION (timer)  [Member 4] =======================
void update(int value)
{
    whirl -= 4;                                     // black hole turns
    for (int p = 0; p < 5; p++) ang[p] += spin[p];  // every planet turns at its own speed

    if (state == INTRO)
    {
        introT += 0.012;
        if (introT >= 1) { state = STAND;  onPlanet = 0;  astroAngle = 110; }
    }
    if (state == STAND)
    {
        astroAngle += spin[onPlanet];               // he turns with his planet
        standOnPlanet();
    }
    if (state == FLY)                               // straight line, 0.5 units every frame
    {
        ax += 0.5 * cos(toRad(jumpAngle));
        ay += 0.5 * sin(toRad(jumpAngle));
        for (int i = 0; i < 5; i++)                 // collect stars
            if (!starTaken[i] && closeTo(ax, ay, starX[i], starY[i], 3))
            {
                starTaken[i] = true;  points++;  score += 100;
            }
        for (int p = 0; p < 5; p++)                 // reached another planet?
            if (p != onPlanet && state == FLY && closeTo(ax, ay, px[p], py[p], pr[p] + 3))
            {
                onPlanet = p;
                astroAngle = jumpAngle + 180;       // flip over: feet towards the new planet
                state = STAND;
            }
        if (state == FLY && (ax < 0 || ax > 100 || ay < 0 || ay > 60))
            state = GAMEOVER;                       // he left the screen: game over
    }
    if (state == WALK)                              // walk to the top, where the rocket is
    {
        while (astroAngle >= 360) astroAngle -= 360;   // keep the angle between 0 and 360
        while (astroAngle < 0)    astroAngle += 360;
        if (astroAngle > 91 && astroAngle < 270) astroAngle -= 1;
        else if (astroAngle < 89 || astroAngle >= 270) astroAngle += 1;
        else state = LAUNCH;                        // he is in: launch
        standOnPlanet();
    }
    if (state == LAUNCH)                            // rocket goes up faster and faster
    {
        rocketSpeed += 0.01;
        rocketUp += rocketSpeed;
        if (rocketUp > 50) { state = WIN;  score += 200; }   // bonus for getting home
    }

    glutPostRedisplay();
    glutTimerFunc(16, update, 0);                   // run again after 16 ms
}


// ======================= DISPLAY AND MAIN =======================
void display()
{
    glClear(GL_COLOR_BUFFER_BIT);
    drawSky();                                      // back to front
    drawBlackHole();
    drawGoalRing();
    for (int p = 0; p < 5; p++) drawPlanet(p);
    drawFlag();
    drawRocket();
    drawStars();
    drawPlayer();
    drawScore();
    if (state == WIN)      drawWinPanel();
    if (state == GAMEOVER) drawGameOver();
    glutSwapBuffers();
}

void init()
{
    glClearColor(0.02, 0.02, 0.08, 1.0);            // dark space
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, 100, 0, 60);                      // 100 x 60 units
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(1000, 600);
    glutCreateWindow("Astronaut Escape - Level 1");
    init();
    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutMouseFunc(mouse);
    glutTimerFunc(16, update, 0);
    glutMainLoop();
    return 0;
}
