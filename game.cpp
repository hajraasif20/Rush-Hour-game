#include "util.h"    // drawing helpers (DrawCircle, DrawSquare, etc.)
#include <iostream>  // for cout / cin
#include <string>    // for string
#include <cmath>     // for cos, sin, sqrt, etc.

using namespace std;


// ============================================================
//  GLOBAL VARIABLES
//  Variables declared here are accessible from every function.
// ============================================================

// The player's score (increases as the game progresses).
int score = 0;

// drawing board of the game
// Added by Aroosh Aamir - 260201055
// Board constants and global variables

const int ROWS = 20;
const int COLS = 20;
const int CELL = 40;

const int ROAD = 0;
const int BUILDING = 1;
const int TREE = 2;
const int BOX = 3;

const int NUM_OBSTACLES = 8;
const int NUM_PASSENGERS = 5;
const int MAX_CARS = 12;

int board[ROWS][COLS];

int taxiRow = 0, taxiCol = 0;
int passRow[NUM_PASSENGERS];
int passCol[NUM_PASSENGERS];

int numCars = 0;
int carRow[MAX_CARS];
int carCol[MAX_CARS];

const int dirRow[4] = {-1, 0, 1, 0};
const int dirCol[4] = {0, 1, 0, -1};

void Drawboard()
{
    for(int r=0;r<20;r++)
    {
        for(int c=0;c<20;c++)
        {
            int x=c*CELL;
            int y=(19-r)*CELL;
            if (board[r][c]==1)
            {
              DrawSquare(x,y,CELL,colors[BLACK]);
            }
            else
             DrawSquare(x,y,CELL,colors[WHITE]);

        }
    }

}
// ============================================================
//  SetCanvasSize
//
//  Sets up the coordinate system for the game window.
//  After this call, positions go from (0,0) at the
//  bottom-left to (width-1, height-1) at the top-right.
//
//  You do NOT need to change this function.
// ============================================================
void SetCanvasSize(int width, int height) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, 0, height, -1, 1);  // map pixels to screen coordinates
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// ============================================================
//  GameDisplay
//
//  This function is called automatically every frame to draw
//  everything on screen.
//
//  ORDER MATTERS: things drawn later appear on top of things
//  drawn earlier (like layers of paper).
//
//  To add new objects, call drawing functions from util.h here.
// ============================================================
// Added by Aroosh Aamir - 260201055
// Drawing the taxi and other cars

void drawCarShape(int x, int y, float* color, bool isTaxi) {
    DrawRectangle(x + 5, y + 9, 31, 20, color);
    DrawRectangle(x + 13, y + 29, 15, 7, color);
    DrawRectangle(x + 15, y + 30, 11, 5, colors[LIGHT_SKY_BLUE]);
    DrawCircle(x + 12, y + 9, 5, colors[BLACK]);
    DrawCircle(x + 29, y + 9, 5, colors[BLACK]);

    if (isTaxi) {
        DrawRectangle(x + 15, y + 17, 11, 6, colors[BLACK]);
    }
}
// Added by Aroosh Aamir - 260201055
// Drawing the passenger

void drawPerson(int x, int y) {
    DrawCircle(x + 20, y + 31, 5, colors[BLACK]);
    DrawLine(x + 20, y + 26, x + 20, y + 14, 2, colors[BLACK]);
    DrawLine(x + 12, y + 21, x + 28, y + 21, 2, colors[BLACK]);
    DrawLine(x + 20, y + 14, x + 13, y + 6, 2, colors[BLACK]);
    DrawLine(x + 20, y + 14, x + 27, y + 6, 2, colors[BLACK]);
}
// Added by Aroosh Aamir - 260201055
// Drawing tree obstacles

void drawTree(int x, int y) {
    DrawRectangle(x + 17, y + 4, 7, 14, colors[SADDLE_BROWN]);
    DrawCircle(x + 20, y + 24, 11, colors[FOREST_GREEN]);
}

// Added by Aroosh Aamir - 260201055
// Drawing box obstacles

void drawBox(int x, int y) {
    DrawSquare(x + 8, y + 8, 25, colors[PERU]);
    DrawLine(x + 20, y + 8, x + 20, y + 32, 2, colors[SADDLE_BROWN]);
}
// Added by Aroosh Aamir - 260201055
//  City generation and board logic

// Builds roads and buildings
void buildCity(int b[][COLS]) {
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            bool roadRow = (r % 3 == 0) || (r == ROWS - 1);
            bool roadCol = (c % 5 == 0) || (c % 5 == 4);
            bool gap = (r == 7 || r == 8) && (c == 6 || c == 7);

            if (roadRow || roadCol || gap) {
                b[r][c] = ROAD;
            } else {
                b[r][c] = BUILDING;
            }
        }
    }
}

// Counts reachable road squares using recursion
int countReachable(int b[][COLS], bool seen[][COLS], int r, int c) {
    if (r < 0 || r >= ROWS || c < 0 || c >= COLS ||
        seen[r][c] || b[r][c] != ROAD) {
        return 0;
    }

    seen[r][c] = true;
    int count = 1;

    for (int d = 0; d < 4; d++) {
        count += countReachable(b, seen,
                    r + dirRow[d], c + dirCol[d]);
    }

    return count;
}

// Checks whether all roads are connected
bool roadsConnected(int b[][COLS]) {
    int roads = 0;

    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            if (b[r][c] == ROAD) {
                roads++;
            }
        }
    }

    bool seen[ROWS][COLS] = {};
    return countReachable(b, seen, 0, 0) == roads;
}

// Places random trees and boxes
void placeObstacles(int b[][COLS]) {
    int placed = 0;

    while (placed < NUM_OBSTACLES) {
        int r = GetRandInRange(0, ROWS);
        int c = GetRandInRange(0, COLS);

        if (b[r][c] != ROAD || (r == 0 && c == 0)) {
            continue;
        }

        b[r][c] = TREE + placed % 2;

        if (roadsConnected(b)) {
            placed++;
        } else {
            b[r][c] = ROAD;
        }
    }
}

// Finds a car at a given position
int carAt(int r, int c) {
    for (int i = 0; i < numCars; i++) {
        if (carRow[i] == r && carCol[i] == c) {
            return i;
        }
    }

    return -1;
}

// Finds a passenger at a given position
int passengerAt(int r, int c) {
    for (int i = 0; i < NUM_PASSENGERS; i++) {
        if (passRow[i] == r && passCol[i] == c) {
            return i;
        }
    }

    return -1;
}

// Checks whether a road square is empty
bool cellFree(int r, int c) {
    if (r < 0 || r >= ROWS || c < 0 || c >= COLS) {
        return false;
    }

    if (board[r][c] != ROAD) {
        return false;
    }

    if (r == taxiRow && c == taxiCol) {
        return false;
    }

    if (carAt(r, c) != -1 || passengerAt(r, c) != -1) {
        return false;
    }

    return true;
}

// Finds a random empty road square
void randomFreeCell(int* r, int* c) {
    do {
        *r = GetRandInRange(0, ROWS);
        *c = GetRandInRange(0, COLS);
    } while (!cellFree(*r, *c));
}

// Initializes the game demonstration
void startDemo() {
    buildCity(board);
    placeObstacles(board);

    taxiRow = 0;
    taxiCol = 0;
    numCars = 0;

    for (int i = 0; i < NUM_PASSENGERS; i++) {
        passRow[i] = -1;
        passCol[i] = -1;
    }

    int r, c;
    randomFreeCell(&r, &c);

    passRow[0] = r;
    passCol[0] = c;

    randomFreeCell(&carRow[0], &carCol[0]);
    numCars = 1;
}

void GameDisplay() {

    // --- Set background color (Red, Green, Blue, Alpha) ---
    // All values are between 0.0 (dark) and 1.0 (bright).
    // Currently set to solid black.
    glClearColor(0.0, 0.0, 0.0, 1.0);
    glClear(GL_COLOR_BUFFER_BIT);   // apply the background color

    Drawboard();   //calling Drawboard
    // Added by Aroosh Aamir - 260201055
     //  Display obstacles, passengers and cars

for (int r = 0; r < ROWS; r++) {
    for (int c = 0; c < COLS; c++) {
        int x = c * CELL;
        int y = (ROWS - 1 - r) * CELL;

        if (board[r][c] == TREE) {
            drawTree(x, y);
        } else if (board[r][c] == BOX) {
            drawBox(x, y);
        }
    }
}

for (int i = 0; i < NUM_PASSENGERS; i++) {
    if (passRow[i] >= 0) {
        drawPerson(passCol[i] * CELL,
                   (ROWS - 1 - passRow[i]) * CELL);
    }
}

for (int i = 0; i < numCars; i++) {
    drawCarShape(carCol[i] * CELL,
                 (ROWS - 1 - carRow[i]) * CELL,
                 colors[BLUE], false);
}

drawCarShape(taxiCol * CELL,
             (ROWS - 1 - taxiRow) * CELL,
             colors[YELLOW], true);

    // Show everything on screen (do not remove this line)
    glutSwapBuffers();
}


// ============================================================
//  NonPrintableKeys
//
//  Called automatically when an arrow key (or similar
//  non-letter key) is pressed.
//
//  key  -> which key was pressed (e.g. GLUT_KEY_LEFT)
//  x, y -> mouse position when the key was pressed (pixels)
// ============================================================
void NonPrintableKeys(int key, int x, int y) {
    glutPostRedisplay();    // redraw the screen after the key press
}


// ============================================================
//  PrintableKeys
//
//  Called automatically when a regular key (a letter, number,
//  Enter, Escape, etc.) is pressed.
//
//  key  -> ASCII code of the key pressed
//  x, y -> mouse position when the key was pressed (pixels)
// ============================================================
void PrintableKeys(unsigned char key, int x, int y) {
    if (key == 27) {
        exit(0);
    }

    glutPostRedisplay();    // redraw the screen after the key press
}


// ============================================================
//  Timer
//
//  Called automatically at a regular interval (every 100 ms
//  by default, which is about 10 times per second).
//
//  Use this function to:
//    - Move objects automatically
//    - Check for collisions
//    - Update the score
//    - Spawn enemies
//
//  Do NOT remove the glutTimerFunc call at the bottom –
//  it schedules the next Timer call.
// ============================================================
void Timer(int unused) {

    // Schedule the next Timer call (100 ms = 0.1 seconds from now)
    glutTimerFunc(100, Timer, 0);

    glutPostRedisplay();    // redraw the screen after each timer tick
}


// ============================================================
//  MouseMoved
//
//  Called automatically when the mouse moves inside the window
//  WITHOUT any button being held down.
//
//  x, y -> current mouse position in window pixels
//  Note: y = 0 is the TOP of the window (opposite of drawing coords)
// ============================================================
void MouseMoved(int x, int y) {
    
    glutPostRedisplay();
}


// ============================================================
//  MousePressedAndMoved
//
//  Called automatically when the mouse moves inside the window
//  WITH a button held down (i.e. click-and-drag).
//
//  x, y -> current mouse position in window pixels
// ============================================================
void MousePressedAndMoved(int x, int y) {
    // Uncomment the line below to print mouse position to the terminal:
    // cout << "Dragging at (" << x << ", " << y << ")" << endl;
    glutPostRedisplay();
}


// ============================================================
//  MouseClicked
//
//  Called automatically when a mouse button is pressed or
//  released inside the game window.
//
//  button -> which button: GLUT_LEFT_BUTTON or GLUT_RIGHT_BUTTON
//  state  -> GLUT_DOWN (pressed) or GLUT_UP (released)
//  x, y   -> mouse position when the click happened (pixels)
// ============================================================
void MouseClicked(int button, int state, int x, int y) {

    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        cout << "Left click at (" << x << ", " << y << ")" << endl;
    }
    else if (button == GLUT_RIGHT_BUTTON && state == GLUT_DOWN) {
        cout << "Right click at (" << x << ", " << y << ")" << endl;
    }

    glutPostRedisplay();
}


// ============================================================
//  main
//
//  This is where the program starts.
//  It sets up the window and registers all the callback
//  functions above so the library knows which function to call
//  for drawing, key presses, mouse events, and the timer.
//
//  You generally do NOT need to change this function.
// ============================================================
int main(int argc, char* argv[]) {

    int windowWidth  = 1020;
    int windowHeight = 840;

    InitRandomizer();    
    // Added by Aroosh Aamir - 260201055
// Initialize the city and game objects
startDemo();                          // seed the random number generator

    glutInit(&argc, argv);                         // initialize the graphics library
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);  // use double-buffering for smooth animation
    glutInitWindowPosition(50, 50);                // position of the window on screen
    glutInitWindowSize(windowWidth, windowHeight); // size of the window in pixels
    glutCreateWindow("---Rush-Hour_Taxi-Driver---"); // window title bar text
    SetCanvasSize(windowWidth, windowHeight);      // set up the coordinate system

    // Tell the library which functions to call for each event:
    glutDisplayFunc(GameDisplay);           // draw the scene
    glutSpecialFunc(NonPrintableKeys);      // arrow keys, F-keys, etc.
    glutKeyboardFunc(PrintableKeys);        // letters, numbers, Escape, etc.
    glutMouseFunc(MouseClicked);            // mouse button clicks
    glutPassiveMotionFunc(MouseMoved);      // mouse movement (no button held)
    glutMotionFunc(MousePressedAndMoved);   // mouse movement (button held down)
    glutTimerFunc(100, Timer, 0);           // start the timer (fires every 100 ms)

    // Hand control to the library – it will call our functions as needed.
    // This line never returns.
    glutMainLoop();

    return 0;
}
