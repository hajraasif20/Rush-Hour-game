//Member 1
//Name: Hajra Asif 
//Roll no. :260201014

//Member 2
//Name: Aroosh Aamir
//Roll no. :260201055

#include "util.h"    // drawing helpers (DrawCircle, DrawSquare, etc.)
#include <iostream>  // for cout / cin
#include <string>    // for string
#include <cmath>     // for cos, sin, sqrt, etc.
#include <ctime>    
#include <cstdlib>
#include <fstream>
using namespace std;

// constant variables

const int ROWS = 20;            // board is 20 x 20
const int COLS = 20;
const int CELL = 40;            // 1 board square = 40 x 40 pixels
const int BOARD_X = 20;         // board is 20 pixels away from left side of the screen
const int BOARD_Y = 20;         // board is 20 pixels up from bottom of the screen


const int NUM_OBSTACLES = 8;    // total random trees / boxes on the roads
const int MAX_CARS = 12;        // most cars that can be on the board
const int START_CARS = 4;       
const int MIN_CAR_DELAY = 3;    // fastest the other cars can become
const int NUM_PASSENGERS = 5;   // waiting passengers (taxi carries 1, so 4 or 5 wait)
const int GAME_SECONDS = 180;   // 3 minutes
const int WIN_SCORE = 100;
const int MAX_SCORES = 5;       // leaderboard size
const int MAX_NAME = 10;        // longest player name

// what a board square can be
const int ROAD = 0;
const int BUILDING = 1;
const int TREE = 2; 
const int BOX = 3;

//  types of taxi
const int TAXI_YELLOW = 0;
const int TAXI_RED = 1;

// all screens in the game 
const int SCR_MENU = 0;
const int SCR_BOARD = 1;        // leaderboard's screen  
const int SCR_COLOR = 2;        // choose taxi colour
const int SCR_NAME = 3;         // type your name
const int SCR_PLAY = 4;
const int SCR_OVER = 5;

// direction tables:   0 = up,   1 = right,   2 = down,   3 = left
const int dirRow[4] = { -1, 0, 1, 0 };
const int dirCol[4] = { 0, 1, 0, -1 };

// colors for the other cars (can't be red or yellow)
const int carColors[4] = { ORCHID , TEAL , PINK , DEEP_SKY_BLUE };

// ============================================================
//  GLOBAL VARIABLES

int screen = SCR_MENU;

int** board;                    // 2D array (ROWS x COLS): ROAD, BUILDING, TREE or BOX

// taxi
int taxiRow = 0, taxiCol = 0;
int taxiType = TAXI_YELLOW;
int taxiDelay = 2;              // timer ticks between taxi moves (smaller = faster)
int taxiWait = 0;               // ticks left before the taxi may move again

// the passenger inside the taxi (taxi carries only ONE at a time)
bool hasPassenger = false;
int destRow = 0, destCol = 0;   // where that passenger wants to go

// waiting passengers (-1 means that slot is empty because it is in the taxi)
int* passRow;
int* passCol;

// other cars
int numCars = 0;
int* carRow;
int* carCol;
int* carDir;
int* carColor;
bool* carOvertaken;             // true while this car was already overtaken
int carDelay = 8;               // timer ticks between car moves (smaller = faster)
int carTick = 0;

// game info
int score = 0;
int totalDrops = 0;
int startTime = 0;
int secondsLeft = GAME_SECONDS;
bool won = false;
string playerName = "";

// leaderboard
string* hsNames;
int* hsScores;
int hsCount = 0;

// taxi collision: the square the taxi last bumped into (so we punish only once)
int hitRow = -1, hitCol = -1;


// ============================================================
//  DYNAMIC MEMORY
//  Everything is created once with new and released with delete.
// ============================================================
void createMemory() {
    board = new int*[ROWS];
    for (int r = 0; r < ROWS; r++) {
        *(board+r) = new int[COLS];
    }
    passRow = new int[NUM_PASSENGERS];
    passCol = new int[NUM_PASSENGERS];

    carRow = new int[MAX_CARS];
    carCol = new int[MAX_CARS];
    carDir = new int[MAX_CARS];
    carColor = new int[MAX_CARS];
    carOvertaken = new bool[MAX_CARS];

    hsNames = new string[MAX_SCORES];
    hsScores = new int[MAX_SCORES];
}

void freeMemory() {
    for (int r = 0; r < ROWS; r++) {
        delete[] board[r];  
        board[r]= NULL;
    }
    delete[] board;   
    board= NULL;

    delete[] passRow;
    passRow= NULL;

    delete[] passCol;
    passCol= NULL;


    delete[] carRow;   carRow=NULL;
    delete[] carCol;   carCol=NULL;
    delete[] carDir;   carDir=NULL;
    delete[] carColor; carColor=NULL;
    delete[] carOvertaken;  carOvertaken=NULL;

    delete[] hsNames;  hsNames=NULL;
    delete[] hsScores; hsScores=NULL;
}
// Added by Aroosh Aamir - 260201055
// Loads saved scores from the leaderboard file

void loadHighScores() {
    hsCount = 0;

    ifstream file("highscores.txt");

    if (!file.is_open()) {
        return;
    }

    while (hsCount < MAX_SCORES &&
           file >> hsNames[hsCount] >> hsScores[hsCount]) {
        hsCount++;
    }

    file.close();
}
// Added by Aroosh Aamir - 260201055
// Saves leaderboard scores into highscores.txt

void saveHighScores() {
    ofstream file("highscores.txt");

    if (!file.is_open()) {
        cout << "Error: could not save highscores.txt" << endl;
        return;
    }

    for (int i = 0; i < hsCount; i++) {
        file << hsNames[i] << " " << hsScores[i] << endl;
    }

    file.close();
}

// done by  260201014-Hajra Asif
// they receive the ADDRESSES of the two values (pointers).
//implement score and playername swaping ,updating the highscore.txt
void swapInts(int* a, int* b) {
    int temp = *a;
    *a = *b;
    *b = temp;
}

void swapNames(string* a, string* b) {
    string temp = *a;
    *a = *b;
    *b = temp;
}

// added by 260201014-Hajra Asif
// Puts the current score in the leaderboard if it is good enough.
void addHighScore() {
    if (score <= 0) {
        return;
    }
    if (hsCount == MAX_SCORES && score <= hsScores[MAX_SCORES - 1]) {
        return;                 // not better than the lowest score
    }
    if (hsCount < MAX_SCORES) {
        hsCount++;              // there is a free slot
    }

    hsNames[hsCount - 1] = playerName;
    hsScores[hsCount - 1] = score;

    // move the new score up until the list is sorted (highest first)
    // calling swapInt an swapNames to sort the highscores
    for (int i = hsCount - 1; i > 0 && hsScores[i] > hsScores[i - 1]; i--) {
        swapInts(&hsScores[i], &hsScores[i - 1]);
        swapNames(&hsNames[i], &hsNames[i - 1]);
    }

    //calling the saveHighScores() to save changes in the file
    saveHighScores();
}
// Added by Aroosh Aamir - 260201055
// Builds roads and buildings
void buildCity(int** b) {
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
// Added by Aroosh Aamir - 260201055
// Counts reachable roads using recursion
int countReachable(int** b, bool seen[][COLS], int r, int c) {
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
// Added by Aroosh Aamir - 260201055
// Checks road connectivity
bool roadsConnected(int** b) {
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
// Added by Aroosh Aamir - 260201055
// Places random trees and boxes
void placeObstacles(int** b) {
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
// Added by Aroosh Aamir - 260201055
// Finds a car at a given position
int carAt(int r, int c) {
    for (int i = 0; i < numCars; i++) {
        if (carRow[i] == r && carCol[i] == c) {
            return i;
        }
    }

    return -1;
}
// Added by Aroosh Aamir - 260201055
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
// Added by Aroosh Aamir - 260201055
// Finds a random empty road square
void randomFreeCell(int* r, int* c) {
    do {
        *r = GetRandInRange(0, ROWS);
        *c = GetRandInRange(0, COLS);
    } while (!cellFree(*r, *c));
}


void fillPassengers() {
    for (int i = 0; i < NUM_PASSENGERS; i++) {
        if (passRow[i] == -1) {
            int r, c;
            randomFreeCell(&r, &c);
            passRow[i] = r;
            passCol[i] = c;
        }
    }
}
// Added by Aroosh Aamir - 260201055
// Created a new car on a free road square

void addCar() {
    if (numCars >= MAX_CARS) {
        return;
    }

    int r, c;

    do {
        randomFreeCell(&r, &c);
    } while (ABS(r - taxiRow) + ABS(c - taxiCol) < 4);

    carRow[numCars] = r;
    carCol[numCars] = c;
    carDir[numCars] = GetRandInRange(0, 4);
    carColor[numCars] = carColors[numCars % 4];
    carOvertaken[numCars] = false;

    numCars++;
}
// Based on startDemo() by Aroosh Aamir - 260201055
// Expanded by the team
void startGame() {
    buildCity(board);          // fixed roads + buildings
    placeObstacles(board);      // random trees / boxes

    // taxi starts in the top left corner
    taxiRow = 0;
    taxiCol = 0;
    taxiWait = 0;
    if (taxiType == TAXI_YELLOW) {
        taxiDelay = 2;          // yellow is faster
    } else {
        taxiDelay = 4;
    }
    hasPassenger = false;
    hitRow = -1;
    hitCol = -1;

    // empty all passenger slots, then fill them
    for (int i = 0; i < NUM_PASSENGERS; i++) {
        passRow[i] = -1;
        passCol[i] = -1;
    }
  // Reset old cars before placing passengers
numCars = 0;
fillPassengers();

// Added by Aroosh Aamir - 260201055
// Create the starting cars
for (int i = 0; i < START_CARS; i++) {
    addCar();
}

    score = 0;
    totalDrops = 0;
    carDelay = 8;
    carTick = 0;
    won = false;
    startTime = (int)time(0);
    secondsLeft = GAME_SECONDS;
    screen = SCR_PLAY;
}

//  GAME LOGIC
// ============================================================
// Points lost when the taxi hits a tree or box

// Added by Aroosh Aamir - 260201055
// Decides whether the player wins or loses

void endGame() {
    won = (score >= WIN_SCORE);
    addHighScore();
    screen = SCR_OVER;
}
int obstaclePenalty() {
    if (taxiType == TAXI_RED) {
        return 2;
    }
    return 4;
}

// Points lost when the taxi hits another car
int carPenalty() {
    if (taxiType == TAXI_RED) {
        return 3;
    }
    return 2;
}

// Moves the taxi one square. dr = row change, dc = column change.
void moveTaxi(int dr, int dc) {
    taxiWait = taxiDelay;       // taxi must wait before it can move again

    int nr = taxiRow + dr;
    int nc = taxiCol + dc;

    // edge of the board or a building: just can't move
    if (nr < 0 || nr >= ROWS || nc < 0 || nc >= COLS || board[nr][nc] == BUILDING) {
        return;
    }
    
    int penalty = 0;
    if (board[nr][nc] == TREE || board[nr][nc] == BOX) {
        penalty = obstaclePenalty();
    } else if (passengerAt(nr, nc) != -1) {
        penalty = 5;
    } else if (carAt(nr, nc) != -1) {
        penalty = carPenalty();
    }

    if (penalty > 0) {
        // punish only ONCE per collision (not again while pushing on the same square)
        if (nr != hitRow || nc != hitCol) {
            score = score - penalty;
            hitRow = nr;
            hitCol = nc;
        }
        return;
    }

    // Overtake: a car right beside the taxi gets passed (+1 point).
    // Each car counts once until it is far away from the taxi again.
    for (int i = 0; i < numCars; i++) {
        bool beside = false;
        if (dr != 0 && carRow[i] == taxiRow && ABS(carCol[i] - taxiCol) == 1) {
            beside = true;
        }
        if (dc != 0 && carCol[i] == taxiCol && ABS(carRow[i] - taxiRow) == 1) {
            beside = true;
        }
        if (beside && !carOvertaken[i]) {
            score = score + 1;
            carOvertaken[i] = true;
        }
    }

    taxiRow = nr;
    taxiCol = nc;
    hitRow = -1;                // moved freely, so the next hit is a new collision
    hitCol = -1;
}

// Spacebar: drop the passenger (only at their destination) or pick one up.
void pressSpace() {
    if (hasPassenger) {
        if (taxiRow == destRow && taxiCol == destCol) {
            score = score + 10;
            totalDrops++;
            hasPassenger = false;
            fillPassengers();   // a new passenger appears

        
        }
        return;
    }

    // pick up a waiting passenger standing next to the taxi
    for (int i = 0; i < NUM_PASSENGERS; i++) {
        if (ABS(passRow[i] - taxiRow) + ABS(passCol[i] - taxiCol) == 1) {
            int pickupRow = passRow[i];
            int pickupCol = passCol[i];
            passRow[i] = -1;            // passenger is now inside the taxi
            passCol[i] = -1;
            hasPassenger = true;

            // random destination: a road square that is not the pickup square
            do {
                destRow = GetRandInRange(0, ROWS);
                destCol = GetRandInRange(0, COLS);
            } while (board[destRow][destCol] != ROAD ||
                     (destRow == pickupRow && destCol == pickupCol) ||
                     (destRow == taxiRow && destCol == taxiCol));
            return;
        }
    }
}
// Added by Aroosh Aamir - 260201055
// Moved every other car one square

void moveCars() {
    for (int i = 0; i < numCars; i++) {

        // Sometimes turn randomly
        if (GetRandInRange(0, 6) == 0) {
            carDir[i] = GetRandInRange(0, 4);
        }

        // Try different directions if blocked
        for (int tries = 0; tries < 8; tries++) {
            int nr = carRow[i] + dirRow[carDir[i]];
            int nc = carCol[i] + dirCol[carDir[i]];

            if (nr == taxiRow && nc == taxiCol) {
                score = score - carPenalty();
            } else if (cellFree(nr, nc)) {
                carRow[i] = nr;
                carCol[i] = nc;
                break;
            }

            carDir[i] = GetRandInRange(0, 4);
        }

        // Allow the car to be overtaken again
        if (ABS(carRow[i] - taxiRow) +
            ABS(carCol[i] - taxiCol) >= 3) {
            carOvertaken[i] = false;
        }
    }
}
// ============================================================
//  SetCanvasSize

void SetCanvasSize(int width, int height) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, 0, height, -1, 1);  // map pixels to screen coordinates
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

int cellX(int c) {
    return BOARD_X + c * CELL;
}
int cellY(int r) {
    return BOARD_Y + (ROWS - (r+1)) * CELL;
}
// Original drawing contribution by Aroosh Aamir - 260201055
// Subsequently updated by the team
// A car = rectangle + window + two wheels (x, y = bottom-left positions  of its square)
void drawCarShape(int x, int y, float* color, bool isTaxi) {
    DrawRectangle(x + 5, y + 9, 31, 20, color);                  // body
    DrawRectangle(x + 13, y + 29, 15, 7, color);                 // roof
    DrawRectangle(x + 15, y + 30, 11, 5, colors[DARK_OLIVE_GREEN]);// window on roof
    DrawCircle(x + 12, y + 9, 5, colors[BLACK]); // wheels: left=> x+12-5=x+7  right=> x+12+5= x+17   up=> y+9+5 = y+14 down=>y+9-5 = y+4     
    DrawCircle(x + 29, y + 9, 5, colors[BLACK]); // second wheel: left=> x+29-5= x+24  right=> x+29+5= x+34   up=> y+9+5 = y+14 down=>y+9-5 = y+4 
    if (isTaxi) {
        DrawRectangle(x + 15, y + 17, 11, 6, colors[BLACK]);     // taxi sign
    }
}
// Original drawing contribution by Aroosh Aamir - 260201055
// Subsequently updated by the team
// A passenger = stick figure
void drawPerson(int x, int y) {
    DrawCircle(x + 20, y + 31, 5, colors[BLACK]);                  // head
    DrawLine(x + 20, y + 26, x + 20, y + 14, 3, colors[BLACK]);    // body
    DrawLine(x + 12, y + 21, x + 28, y + 21, 3, colors[BLACK]);    // arms
    DrawLine(x + 20, y + 14, x + 13, y + 6, 3, colors[BLACK]);     // legs
    DrawLine(x + 20, y + 14, x + 27, y + 6, 3, colors[BLACK]);
}
// Original drawing contribution by Aroosh Aamir - 260201055
// Subsequently updated by the team
void drawTree(int x, int y) {
   
    DrawLine(x + 20, y + 17, x + 20, y + 4, 10, colors[BROWN]);
     DrawCircle(x + 20, y + 26, 11, colors[DARK_GREEN]);  
         
}
// Original drawing contribution by Aroosh Aamir - 260201055
// Subsequently updated by the team
void drawBox(int x, int y) {
    DrawSquare(x + 6, y + 6, 28, colors[SADDLE_BROWN]);
    DrawSquare(x + 12, y + 12, 16, colors[PERU]);
    DrawLine(x + 8, y + 32, x + 32, y + 8, 5, colors[BLACK]);
    DrawLine(x + 32, y + 32, x + 8, y + 8, 5, colors[BLACK]);
    

}

void drawBoard(int** b) {
    // dark background so the gaps between squares look like grid lines
    DrawRectangle(BOARD_X - 2, BOARD_Y - 2, COLS * CELL + 4, ROWS * CELL + 4, colors[DIM_GRAY]);

    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            int x = cellX(c); 
            int y = cellY(r);

            if (b[r][c] == BUILDING) {
                DrawSquare(x, y, CELL, colors[BLACK]);
            } else {
                DrawSquare(x, y, CELL, colors[WHITE]);      // road (also under trees/boxes)
                if (b[r][c] == TREE) {
                    drawTree(x, y);
                } else if (b[r][c] == BOX) {
                    drawBox(x, y);
                }
            }
        }
    }
}

void drawSidePanel() {
    int x = 840;
    DrawString(x, 780, "RUSH HOUR", colors[GOLD]);
    DrawString(x, 730, "Player:", colors[WHITE]);
    DrawString(x, 700, playerName, colors[LIGHT_GREEN]);
    DrawString(x, 640, "Score: " + Num2Str(score), colors[WHITE]);
    DrawString(x, 600, "Time: " + Num2Str(secondsLeft), colors[WHITE]);
    DrawString(x, 520, "Goal: " + Num2Str(WIN_SCORE) + " pts", colors[WHITE]);
    if (hasPassenger) {
        DrawString(x, 560, "Passenger: Yes", colors[LIGHT_GREEN]);
    } else {
        DrawString(x, 560, "Passenger: No", colors[WHITE]);
    }
    if (taxiType == TAXI_YELLOW) {
        DrawString(x, 480, "Taxi: Yellow", colors[YELLOW]);
    } else {
        DrawString(x, 480, "Taxi: Red", colors[RED]);
    }
    DrawString(x, 120, "Arrows=Move", colors[SILVER]);
    DrawString(x, 90, "Space=Pick/Drop", colors[SILVER]);
}

void drawGame() {
    drawBoard(board);

    // green destination square of the passenger inside the taxi
    if (hasPassenger) {
        DrawSquare(cellX(destCol), cellY(destRow), CELL, colors[GREEN]);
    }
    // waiting passengers
    for (int i = 0; i < NUM_PASSENGERS; i++) {
        if (passRow[i] != -1) {
            drawPerson(cellX(passCol[i]), cellY(passRow[i]));
        }
    }
    // other cars
    for (int i = 0; i < numCars; i++) {
        drawCarShape(cellX(carCol[i]), cellY(carRow[i]), colors[carColor[i]], false);
    }
    // the player's taxi
    if (taxiType == TAXI_YELLOW) {
        drawCarShape(cellX(taxiCol), cellY(taxiRow), colors[YELLOW], true);
    } else {
        drawCarShape(cellX(taxiCol), cellY(taxiRow), colors[RED], true);
    }

    drawSidePanel();
}

void drawMenu() {
    DrawString(400, 650, "RUSH HOUR", colors[GOLD]);
    DrawString(350, 550, "1.  Play Game", colors[WHITE]);
    DrawString(350, 500, "2.  View Leaderboard", colors[WHITE]);
    DrawString(350, 450, "Esc.  Exit", colors[WHITE]);
    drawCarShape(300, 300, colors[YELLOW], true);
    drawCarShape(400, 300, colors[RED], true);
}

void drawLeaderboard() {
    DrawString(380, 700, "TOP 5 SCORES", colors[GOLD]);
    if (hsCount == 0) {
        DrawString(380, 600, "No scores yet", colors[WHITE]);
    }
    for (int i = 0; i < hsCount; i++) {
        DrawString(330, 620 - i * 50, Num2Str(i + 1) + ".  " + hsNames[i], colors[WHITE]);
        DrawString(650, 620 - i * 50, Num2Str(hsScores[i]), colors[WHITE]);
    }
    DrawString(330, 250, "Press M for menu", colors[SILVER]);
}

void drawColorChoice() {
    DrawString(330, 700, "CHOOSE YOUR TAXI", colors[GOLD]);
    DrawString(330, 600, "1.  Yellow  (faster, obstacles cost more)", colors[YELLOW]);
    DrawString(330, 550, "2.  Red  (slower, obstacles cost less)", colors[RED]);
    DrawString(330, 500, "3.  Random", colors[WHITE]);
    drawCarShape(300, 350, colors[YELLOW], true);
    drawCarShape(400, 350, colors[RED], true);
}

void drawNameEntry() {
    DrawString(330, 650, "ENTER YOUR NAME", colors[GOLD]);
    DrawString(330, 550, playerName + "_", colors[WHITE]);
    DrawString(330, 450, "Press Enter to start", colors[SILVER]);
}

void drawGameOver() {
    if (won) {
        DrawString(400, 650, "YOU WIN!", colors[LIME]);
    } else {
        DrawString(400, 650, "GAME OVER", colors[RED]);
    }
    DrawString(380, 560, "Final score: " + Num2Str(score), colors[WHITE]);
    DrawString(330, 460, "Press M for menu", colors[SILVER]);
}

// ============================================================
//  GameDisplay


void GameDisplay() {
    glClearColor(0.1, 0.1, 0.15, 1.0);
    glClear(GL_COLOR_BUFFER_BIT);

    if (screen == SCR_MENU) {
        drawMenu();
    } else if (screen == SCR_BOARD) {
        drawLeaderboard();
    } else if (screen == SCR_COLOR) {
        drawColorChoice();
    } else if (screen == SCR_NAME) {
        drawNameEntry();
    } else if (screen == SCR_PLAY) {
        drawGame();
    } else if (screen == SCR_OVER) {
        drawGameOver();
    }
    glutSwapBuffers();
    }

void NonPrintableKeys(int key, int x, int y) {
    if (screen == SCR_PLAY && taxiWait == 0) {
        if (key == GLUT_KEY_LEFT) {
            moveTaxi(0, -1);
        } else if (key == GLUT_KEY_RIGHT) {
            moveTaxi(0, 1);
        } else if (key == GLUT_KEY_UP) {
            moveTaxi(-1, 0);
        } else if (key == GLUT_KEY_DOWN) {
            moveTaxi(1, 0);
        }
    }
    glutPostRedisplay();
}

// ============================================================
//  PrintableKeys

void PrintableKeys(unsigned char key, int x, int y) {
    if (key == KEY_ESC) {
        freeMemory();           // release everything we created with new
        exit(0);
    }
    
    if (screen == SCR_MENU) {
        if (key == '1') {
            screen = SCR_COLOR;
        } else if (key == '2') {
            screen = SCR_BOARD;
        }
    }
    else if (screen == SCR_BOARD || screen == SCR_OVER) {
        if (key == 'm' || key == 'M') {
            screen = SCR_MENU;
        }
    }
    else if (screen == SCR_COLOR) {
        if (key == '1' || key == '2' || key == '3') {
            if (key == '1') {
                taxiType = TAXI_YELLOW;
            } else if (key == '2') {
                taxiType = TAXI_RED;
            } else {
                taxiType = GetRandInRange(0, 2);    // random colour
            }
            playerName = "";
            screen = SCR_NAME;
        }
    }
    else if (screen == SCR_NAME) {
        bool isLetter = (key >= 'a' && key <= 'z') || (key >= 'A' && key <= 'Z');
        bool isDigit = (key >= '0' && key <= '9');

        if ((isLetter || isDigit) && (int)playerName.size() < MAX_NAME) {
            playerName = playerName + (char)key;
        } else if ((key == 8 || key == 127) && playerName.size() > 0) {
    playerName.erase(playerName.size() - 1);    // backspace

} else if (key == 13 && !playerName.empty()) {
    // Based on startDemo() by Aroosh Aamir - 260201055
    // Expanded by the team
    // Initialize the city and start the game
    startGame();   
    screen = SCR_PLAY;
}
    }
     else if (screen == SCR_PLAY) {
    if (key == ' ') {
        pressSpace();
    }
}
    glutPostRedisplay();
}


// ============================================================
//  Timer

// Updated by Aroosh Aamir - 260201055
// Updated remaining time and ends the game

// Updated by Aroosh Aamir - 260201055
// Updated game time and controls car movement

void Timer(int unused) {
    if (screen == SCR_PLAY) {
        secondsLeft = GAME_SECONDS - ((int)time(0) - startTime);

        if (secondsLeft <= 0) {
            secondsLeft = 0;
            endGame();
        } else {
            if (taxiWait > 0) {
                taxiWait--;
            }

            carTick++;
            if (carTick >= carDelay) {
                carTick = 0;
                moveCars();
            }
        }
    }

    glutTimerFunc(50, Timer, 0);
    glutPostRedisplay();
}
// Restored by Aroosh Aamir - 260201055
// Refreshes the screen when the mouse moves

void MouseMoved(int x, int y) {
    glutPostRedisplay();
}
// Restored by Aroosh Aamir - 260201055
// Refreshes the screen when the mouse is dragged

void MousePressedAndMoved(int x, int y) {
    glutPostRedisplay();
}
// Restored by Aroosh Aamir - 260201055
// Refreshes the screen when the mouse is clicked

void MouseClicked(int button, int state, int x, int y) {
    glutPostRedisplay();
}
// Main function
int main(int argc, char* argv[]) {

    int windowWidth  = 1020;
    int windowHeight = 840;

    InitRandomizer();                              // seed the random number generator
    createMemory();
    loadHighScores();
    
    glutInit(&argc, argv);                         // initialize the graphics library
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);  // use double-buffering for smooth animation
    glutInitWindowPosition(50, 50);                // position of the window on screen
    glutInitWindowSize(windowWidth, windowHeight); // size of the window in pixels
    glutCreateWindow("---Rush-Hour_Taxi-Driver---"); // window title bar text
    SetCanvasSize(windowWidth, windowHeight);      // set up the coordinate system

    glutDisplayFunc(GameDisplay);
    glutSpecialFunc(NonPrintableKeys);
    glutKeyboardFunc(PrintableKeys);
    glutPassiveMotionFunc(MouseMoved);
    glutMotionFunc(MousePressedAndMoved);
    glutMouseFunc(MouseClicked);
    glutTimerFunc(50, Timer, 0);
   
    glutMainLoop();
    freeMemory();
    return 0;
}
