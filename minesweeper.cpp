// Minesweeper with a raylib GUI.
// The game logic (grid, mines, flood fill, hint, stats.txt, mines.txt) is the
// same as in the console version. Only the drawing and the input are new.

#define _CRT_SECURE_NO_WARNINGS
#include "raylib.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <string>
#include <vector>
using namespace std;

// ------------------------------------------------------------------
// Colours (soft pink and lavender theme)
// ------------------------------------------------------------------
const Color C_BG_TOP = { 255, 232, 242, 255 };
const Color C_BG_BOTTOM = { 234, 222, 252, 255 };
const Color C_PINK = { 255, 105, 160, 255 };
const Color C_PINK_DARK = { 214, 62, 120, 255 };
const Color C_PINK_SOFT = { 247, 160, 196, 255 };     // hidden cells
const Color C_LAVENDER = { 177, 156, 230, 255 };
const Color C_LAV_DARK = { 120, 94, 190, 255 };
const Color C_CREAM = { 255, 245, 249, 255 };         // revealed cells
const Color C_INK = { 96, 54, 92, 255 };              // normal text
const Color C_GOLD = { 255, 206, 100, 255 };
const Color C_ORANGE = { 255, 150, 80, 255 };
const Color C_MINT = { 150, 224, 196, 255 };
const Color C_MINT_DARK = { 30, 158, 120, 255 };
const Color C_BOMB = { 58, 38, 78, 255 };
const Color C_WHITE = { 255, 255, 255, 255 };

// Colours of the numbers 1 to 8
const Color NUMBER_COLORS[9] = {
    { 0, 0, 0, 255 },
    { 110, 100, 225, 255 }, { 40, 170, 140, 255 }, { 240, 80, 130, 255 },
    { 150, 70, 180, 255 }, { 230, 130, 40, 255 }, { 30, 160, 190, 255 },
    { 100, 70, 100, 255 }, { 120, 120, 120, 255 }
};

// ------------------------------------------------------------------
// Game data (same names as the console version)
// ------------------------------------------------------------------
const int HIDDEN = 0;
const int REVEALED = 1;
const int FLAGGED = 2;

int rows = 9, cols = 9, mines = 10;
int flags = 0;
int moves = 0;
int level = 0;          // 0 = Easy, 1 = Medium, 2 = Hard, 3 = Custom

bool firstMove = true;
string message = "";

char** board = nullptr;
char** state = nullptr;
int gridRows = 0;       // number of rows the grids were created with

// ------------------------------------------------------------------
// Screen data
// ------------------------------------------------------------------
enum Screen { MENU, CUSTOM, STATS, GAME };
Screen screen = MENU;
bool quitProgram = false;

bool useFile = false;           // "load mines from mines.txt" tick box
bool gameOver = false;
bool youWon = false;
bool saveFailed = false;
double startTime = 0;
int finalSeconds = 0;
int hitR = -1, hitC = -1;       // the mine that was clicked
int hintR = -1, hintC = -1;     // the cell shown by the hint

string field[3] = { "9", "9", "10" };   // custom game text boxes
int focus = 0;
string customError = "";

int played[4], wins[4], bestTime[4];    // numbers for the statistics screen

float cell = 40, boardX = 0, boardY = 0;    // board position on the window

Font gFont;

// ------------------------------------------------------------------
// Game logic (copied from the console version)
// ------------------------------------------------------------------

// Creates a dynamic 2D array and fills it with one character.
char** makeGrid(char fill)
{
    char** grid = new char* [rows];
    gridRows = rows;

    for (int r = 0; r < rows; r++)
    {
        grid[r] = new char[cols];

        for (int c = 0; c < cols; c++)
            grid[r][c] = fill;
    }

    return grid;
}

// Deletes a dynamic 2D array.
void delGrid(char** grid)
{
    if (grid == nullptr)
        return;

    for (int r = 0; r < gridRows; r++)
        delete[] grid[r];

    delete[] grid;
}

bool inside(int r, int c)
{
    return (r >= 0 && r < rows && c >= 0 && c < cols);
}

bool validSize(int r, int c)
{
    return (r >= 2 && r <= 30 && c >= 2 && c <= 30);
}

bool validMines(int r, int c, int m)
{
    return (m >= 1 && m <= r * c - 1);
}

// Places mines at random positions.
void placeMines()
{
    int placed = 0;

    while (placed < mines)
    {
        int r = rand() % rows;
        int c = rand() % cols;

        if (board[r][c] != 'M')
        {
            board[r][c] = 'M';
            placed++;
        }
    }
}

void clearBoard()
{
    for (int r = 0; r < rows; r++)
    {
        for (int c = 0; c < cols; c++)
            board[r][c] = '#';
    }
}

// Reads exactly the required number of mine positions from mines.txt.
// Each line must contain: row column
bool loadMinesFromFile()
{
    ifstream file("mines.txt");

    if (!file)
        return false;

    clearBoard();

    for (int i = 0; i < mines; i++)
    {
        int r, c;

        if (!(file >> r >> c))
        {
            clearBoard();
            return false;
        }

        if (!inside(r, c) || board[r][c] == 'M')
        {
            clearBoard();
            return false;
        }

        board[r][c] = 'M';
    }

    string extra;

    if (file >> extra)
    {
        clearBoard();
        return false;
    }

    return true;
}

// Counts the mines around every cell.
void countNumbers()
{
    for (int r = 0; r < rows; r++)
    {
        for (int c = 0; c < cols; c++)
        {
            if (board[r][c] == 'M')
                continue;

            int count = 0;

            for (int dr = -1; dr <= 1; dr++)
            {
                for (int dc = -1; dc <= 1; dc++)
                {
                    if (dr == 0 && dc == 0)
                        continue;

                    int nr = r + dr;
                    int nc = c + dc;

                    if (inside(nr, nc) && board[nr][nc] == 'M')
                        count++;
                }
            }

            if (count == 0)
                board[r][c] = '#';
            else
                board[r][c] = '0' + count;
        }
    }
}

// Moves the first mine clicked to the first free cell in reading order.
void moveMine(int r, int c)
{
    board[r][c] = '#';

    for (int i = 0; i < rows; i++)
    {
        for (int j = 0; j < cols; j++)
        {
            if (board[i][j] != 'M' && !(i == r && j == c))
            {
                board[i][j] = 'M';
                countNumbers();
                return;
            }
        }
    }
}

// Reveals a cell. Returns true if the cell contains a mine.
bool revealCell(int r, int c)
{
    if (state[r][c] == FLAGGED)
    {
        message = "This cell is flagged. Unflag it first.";
        return false;
    }

    if (state[r][c] == REVEALED)
    {
        message = "This cell is already revealed.";
        return false;
    }

    if (firstMove)
    {
        firstMove = false;

        if (board[r][c] == 'M')
            moveMine(r, c);
    }

    state[r][c] = REVEALED;
    moves++;

    return (board[r][c] == 'M');
}

// Places or removes a flag.
void flagCell(int r, int c)
{
    if (state[r][c] == REVEALED)
    {
        message = "You cannot flag a revealed cell.";
        return;
    }

    if (state[r][c] == FLAGGED)
    {
        state[r][c] = HIDDEN;
        flags--;
        message = "Flag removed.";
    }
    else
    {
        state[r][c] = FLAGGED;
        flags++;
        message = "Cell flagged.";
    }

    moves++;
}

// Opens connected empty cells and their numbered borders.
void floodFill(int r, int c)
{
    for (int dr = -1; dr <= 1; dr++)
    {
        for (int dc = -1; dc <= 1; dc++)
        {
            int nr = r + dr;
            int nc = c + dc;

            if (inside(nr, nc) && state[nr][nc] == HIDDEN)
            {
                state[nr][nc] = REVEALED;

                if (board[nr][nc] == '#')
                    floodFill(nr, nc);
            }
        }
    }
}

// Checks whether every cell without a mine has been revealed.
bool checkWin()
{
    int revealed = 0;

    for (int r = 0; r < rows; r++)
    {
        for (int c = 0; c < cols; c++)
        {
            if (state[r][c] == REVEALED)
                revealed++;
        }
    }

    return (revealed == rows * cols - mines);
}

// Shows all mines (used after a win).
void showAllMines()
{
    for (int r = 0; r < rows; r++)
    {
        for (int c = 0; c < cols; c++)
        {
            if (board[r][c] == 'M')
                state[r][c] = REVEALED;
        }
    }
}

// Finds one cell that is probably safe or probably a mine.
// The cell is also saved in hintR and hintC so the GUI can highlight it.
void giveHint()
{
    hintR = -1;
    hintC = -1;

    for (int r = 0; r < rows; r++)
    {
        for (int c = 0; c < cols; c++)
        {
            if (state[r][c] != REVEALED)
                continue;

            if (board[r][c] < '1' || board[r][c] > '8')
                continue;

            int number = board[r][c] - '0';
            int flagCount = 0;
            int hiddenCount = 0;
            int hintRow = -1;
            int hintCol = -1;

            for (int dr = -1; dr <= 1; dr++)
            {
                for (int dc = -1; dc <= 1; dc++)
                {
                    int nr = r + dr;
                    int nc = c + dc;

                    if (!inside(nr, nc))
                        continue;

                    if (state[nr][nc] == FLAGGED)
                        flagCount++;
                    else if (state[nr][nc] == HIDDEN)
                    {
                        hiddenCount++;
                        hintRow = nr;
                        hintCol = nc;
                    }
                }
            }

            if (hiddenCount == 0)
                continue;

            if (number == flagCount)
            {
                message = "Hint: (" + to_string(hintRow) + ", " +
                    to_string(hintCol) + ") is probably SAFE. All mines "
                    "around (" + to_string(r) + ", " + to_string(c) +
                    ") are flagged.";
                hintR = hintRow;
                hintC = hintCol;
                return;
            }

            if (number - flagCount == hiddenCount)
            {
                message = "Hint: (" + to_string(hintRow) + ", " +
                    to_string(hintCol) + ") is probably a MINE. All "
                    "remaining hidden cells around (" + to_string(r) +
                    ", " + to_string(c) + ") must be mines.";
                hintR = hintRow;
                hintC = hintCol;
                return;
            }
        }
    }

    message = "No hint available right now.";
}

// ------------------------------------------------------------------
// Statistics (same file format: level won seconds)
// ------------------------------------------------------------------

// Backup place, used only if stats.txt cannot be written.
string backupStatsPath()
{
    const char* folder = getenv("LOCALAPPDATA");

    if (folder == nullptr)
        return "minesweeper_stats.txt";

    return string(folder) + "/minesweeper_stats.txt";
}

// Saves one completed game: difficulty, win/loss and time in seconds.
void saveGame(bool won, int seconds)
{
    string paths[2] = { "stats.txt", backupStatsPath() };

    for (int i = 0; i < 2; i++)
    {
        ofstream file(paths[i].c_str(), ios::app);

        if (file)
        {
            file << level << " " << won << " " << seconds << "\n";
            return;
        }
    }

    saveFailed = true;
}

// Adds the games of one statistics file to the totals.
void readStatsFile(const string& name)
{
    ifstream file(name.c_str());

    int savedLevel, won, seconds;

    while (file >> savedLevel >> won >> seconds)
    {
        if (savedLevel < 0 || savedLevel > 3 ||
            (won != 0 && won != 1) || seconds < 0)
            continue;

        played[savedLevel]++;

        if (won == 1)
        {
            wins[savedLevel]++;

            if (bestTime[savedLevel] == 0 || seconds < bestTime[savedLevel])
                bestTime[savedLevel] = seconds;
        }
    }
}

void loadStats()
{
    for (int i = 0; i < 4; i++)
    {
        played[i] = 0;
        wins[i] = 0;
        bestTime[i] = 0;
    }

    readStatsFile("stats.txt");
    readStatsFile(backupStatsPath());
}

// ------------------------------------------------------------------
// Small drawing helpers
// ------------------------------------------------------------------

void Txt(const char* text, float x, float y, float size, Color color)
{
    DrawTextEx(gFont, text, { x, y }, size, 1, color);
}

float TxtW(const char* text, float size)
{
    return MeasureTextEx(gFont, text, size, 1).x;
}

// Text centered on x.
void TxtC(const char* text, float cx, float y, float size, Color color)
{
    Txt(text, cx - TxtW(text, size) / 2, y, size, color);
}

// Makes the text smaller until it fits in maxW.
float fitSize(const char* text, float size, float maxW)
{
    while (size > 12 && TxtW(text, size) > maxW)
        size -= 1;

    return size;
}

Color shade(Color c, float f)
{
    return { (unsigned char)(c.r * f), (unsigned char)(c.g * f),
        (unsigned char)(c.b * f), c.a };
}

Color lighter(Color c)
{
    return { (unsigned char)(c.r + (255 - c.r) * 0.25f),
        (unsigned char)(c.g + (255 - c.g) * 0.25f),
        (unsigned char)(c.b + (255 - c.b) * 0.25f), c.a };
}

// Draws a triangle in any point order.
void tri(Vector2 a, Vector2 b, Vector2 c, Color color)
{
    float cross = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);

    if (cross < 0)
        DrawTriangle(a, b, c, color);
    else
        DrawTriangle(a, c, b, color);
}

void drawHeart(Vector2 p, float s, Color color)
{
    DrawCircleV({ p.x - s * 0.5f, p.y - s * 0.3f }, s * 0.55f, color);
    DrawCircleV({ p.x + s * 0.5f, p.y - s * 0.3f }, s * 0.55f, color);
    tri({ p.x - s * 1.0f, p.y - s * 0.1f }, { p.x + s * 1.0f, p.y - s * 0.1f },
        { p.x, p.y + s * 1.0f }, color);
}

// A button. Returns true when it is clicked.
bool Button(Rectangle r, const char* label, Color color)
{
    bool hover = CheckCollisionPointRec(GetMousePosition(), r);
    bool down = hover && IsMouseButtonDown(MOUSE_BUTTON_LEFT);

    Rectangle shadow = { r.x, r.y + 5, r.width, r.height };
    DrawRectangleRounded(shadow, 0.5f, 10, shade(color, 0.78f));

    Rectangle face = r;

    if (down)
        face.y += 3;

    DrawRectangleRounded(face, 0.5f, 10, hover ? lighter(color) : color);

    float size = fitSize(label, 24, r.width - 24);
    TxtC(label, face.x + face.width / 2, face.y + (face.height - size) / 2, size, C_WHITE);

    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

// A white rounded panel.
void Panel(Rectangle r, Color border)
{
    DrawRectangleRounded({ r.x - 3, r.y - 3, r.width + 6, r.height + 6 }, 0.12f, 10, border);
    DrawRectangleRounded(r, 0.12f, 10, Fade(C_WHITE, 0.92f));
}

// Soft gradient with slowly floating hearts.
void drawBackground()
{
    int W = GetScreenWidth();
    int H = GetScreenHeight();
    double t = GetTime();

    DrawRectangleGradientV(0, 0, W, H, C_BG_TOP, C_BG_BOTTOM);

    for (int i = 0; i < 14; i++)
    {
        float speed = 14.0f + (i % 4) * 7.0f;
        float x = fmodf(i * 137.0f + 40.0f, (float)W) + sinf((float)t * 0.8f + i) * 15.0f;
        float y = H + 40.0f - fmodf((float)t * speed + i * 83.0f, H + 80.0f);
        float s = 10.0f + (i % 3) * 6.0f;

        drawHeart({ x, y }, s, (i % 2) ? Color{ 252, 212, 229, 255 } : Color{ 226, 212, 248, 255 });
    }
}

// A cute bomb. p is the centre of the round part.
void drawBomb(Vector2 p, float r, bool lit)
{
    DrawCircleV(p, r, C_BOMB);
    DrawCircleV({ p.x - r * 0.35f, p.y - r * 0.35f }, r * 0.22f, Fade(C_WHITE, 0.75f));
    DrawRectangleRounded({ p.x - r * 0.28f, p.y - r * 1.3f, r * 0.56f, r * 0.5f }, 0.3f, 4, { 120, 100, 140, 255 });

    Vector2 a = { p.x, p.y - r * 1.25f };
    Vector2 b = { p.x + r * 0.55f, p.y - r * 1.7f };
    DrawLineEx(a, b, max(1.5f, r * 0.12f), { 150, 100, 70, 255 });

    if (lit)
    {
        float flicker = 0.25f + 0.1f * sinf((float)GetTime() * 40.0f);
        DrawCircleV(b, r * (flicker + 0.15f), C_ORANGE);
        DrawCircleV(b, r * flicker * 0.6f, C_GOLD);
    }
}

void drawFlag(Vector2 p, float s)
{
    float px = p.x - s * 0.08f;

    DrawLineEx({ px, p.y - s * 0.3f }, { px, p.y + s * 0.3f }, max(2.0f, s * 0.07f), C_INK);
    tri({ px, p.y - s * 0.3f }, { px + s * 0.34f, p.y - s * 0.15f }, { px, p.y }, { 232, 50, 110, 255 });
    DrawRectangleV({ p.x - s * 0.25f, p.y + s * 0.28f }, { s * 0.34f, s * 0.07f }, C_INK);
}

// ------------------------------------------------------------------
// Effects: sparks, particles and the bomb animation
// ------------------------------------------------------------------
struct Particle
{
    Vector2 pos, vel;
    float life, maxLife, size;
    Color color;
    bool square;        // confetti is square, other particles are round
};

struct Spark
{
    int r, c;           // the mine cell this spark flies to
    float delay, dur, t;
    bool landed;
};

vector<Particle> parts;
vector<Spark> sparks;

int animPhase = 0;      // 0 none, 1 bomb falls, 2 explosion, 3 sparks fly, 4 finished
float animT = 0;
float shake = 0;
float winTimer = 0;
Vector2 bombStart = { 0, 0 };

float frand()
{
    return (rand() % 1000) / 1000.0f;
}

void addParticle(Vector2 pos, float speed, float life, float size, Color color, bool square)
{
    Particle p;
    float angle = frand() * 6.2832f;
    float sp = speed * (0.4f + frand() * 0.6f);

    p.pos = pos;
    p.vel = { cosf(angle) * sp, sinf(angle) * sp };
    p.life = life * (0.6f + frand() * 0.4f);
    p.maxLife = p.life;
    p.size = size * (0.6f + frand() * 0.6f);
    p.color = color;
    p.square = square;
    parts.push_back(p);
}

Color sparkColor()
{
    int k = rand() % 4;

    if (k == 0) return C_GOLD;
    if (k == 1) return C_ORANGE;
    if (k == 2) return C_PINK;

    return C_WHITE;
}

void updateParticles(float dt)
{
    for (size_t i = 0; i < parts.size(); i++)
    {
        parts[i].pos.x += parts[i].vel.x * dt;
        parts[i].pos.y += parts[i].vel.y * dt;
        parts[i].life -= dt;
    }

    // remove finished particles
    for (size_t i = parts.size(); i > 0; i--)
    {
        if (parts[i - 1].life <= 0)
            parts.erase(parts.begin() + (i - 1));
    }
}

void drawParticles()
{
    for (size_t i = 0; i < parts.size(); i++)
    {
        float k = parts[i].life / parts[i].maxLife;
        float s = parts[i].size * (parts[i].square ? 1.0f : k);

        if (parts[i].square)
            DrawRectangleV(parts[i].pos, { s, s }, Fade(parts[i].color, min(1.0f, k * 2)));
        else
            DrawCircleV(parts[i].pos, s, Fade(parts[i].color, k));
    }
}

// ------------------------------------------------------------------
// Board layout and drawing
// ------------------------------------------------------------------

// Fits the board in the window and centres it.
void computeLayout()
{
    float W = (float)GetScreenWidth();
    float H = (float)GetScreenHeight();
    float top = 95, bottom = 75;
    float availW = W - 40;
    float availH = H - top - bottom;

    cell = min(availW / cols, availH / rows);

    if (cell > 52)
        cell = 52;

    boardX = (W - cell * cols) / 2;
    boardY = top + (availH - cell * rows) / 2;
}

Vector2 cellCenter(int r, int c)
{
    return { boardX + c * cell + cell / 2, boardY + r * cell + cell / 2 };
}

void drawCell(int r, int c)
{
    Rectangle full = { boardX + c * cell, boardY + r * cell, cell, cell };
    Rectangle in = { full.x + 1.5f, full.y + 1.5f, cell - 3, cell - 3 };
    Vector2 mid = cellCenter(r, c);

    // while the bomb is still falling, the clicked cell looks hidden
    bool shown = (state[r][c] == REVEALED) && !(animPhase == 1 && r == hitR && c == hitC);

    // gold glow behind the hint cell
    if (r == hintR && c == hintC)
    {
        float pulse = 0.6f + 0.4f * sinf((float)GetTime() * 6.0f);
        DrawRectangleRounded({ in.x - 3, in.y - 3, in.width + 6, in.height + 6 }, 0.3f, 6, Fade(C_GOLD, pulse));
    }

    if (shown)
    {
        char ch = board[r][c];

        if (ch == 'M')
        {
            Color bg = (r == hitR && c == hitC) ? Color{ 255, 92, 122, 255 } : Color{ 255, 205, 218, 255 };
            DrawRectangleRounded(in, 0.25f, 6, bg);
            drawBomb({ mid.x, mid.y + cell * 0.08f }, cell * 0.2f, false);
        }
        else
        {
            DrawRectangleRounded(in, 0.25f, 6, C_CREAM);

            if (ch >= '1' && ch <= '8')
            {
                char text[2] = { ch, 0 };
                float size = max(10.0f, cell * 0.6f);
                TxtC(text, mid.x, mid.y - size / 2 - 1, size, NUMBER_COLORS[ch - '0']);
            }
        }
    }
    else
    {
        bool hover = !gameOver && animPhase == 0 && CheckCollisionPointRec(GetMousePosition(), full);
        float lift = max(1.0f, cell * 0.07f);

        DrawRectangleRounded({ in.x, in.y + lift, in.width, in.height }, 0.25f, 6, shade(C_PINK_SOFT, 0.8f));
        DrawRectangleRounded({ in.x, in.y, in.width, in.height - lift * 0.5f }, 0.25f, 6, hover ? lighter(C_PINK_SOFT) : C_PINK_SOFT);

        if (state[r][c] == FLAGGED)
            drawFlag(mid, cell);
    }
}

// ------------------------------------------------------------------
// Starting and ending a game
// ------------------------------------------------------------------

void startGame()
{
    // remove the old board (rows and cols are still the old values here)
    delGrid(board);
    delGrid(state);

    flags = 0;
    moves = 0;
    firstMove = true;
    message = "";
    gameOver = false;
    youWon = false;
    saveFailed = false;
    hitR = hitC = hintR = hintC = -1;
    animPhase = 0;
    shake = 0;
    winTimer = 0;
    sparks.clear();
    parts.clear();

    board = makeGrid('#');
    state = makeGrid(HIDDEN);

    // The player can use a test layout (mines.txt) or random mine positions.
    if (useFile)
    {
        if (!loadMinesFromFile())
        {
            message = "Test file is missing or invalid. Using random mines.";
            placeMines();
        }
        else
            message = "Mine positions loaded from file.";
    }
    else
        placeMines();

    countNumbers();

    startTime = GetTime();
    screen = GAME;
}

// Goes back to the menu. A game that was left after some moves counts as lost.
void leaveGame()
{
    if (!gameOver && moves > 0)
    {
        int seconds = (int)(GetTime() - startTime);
        saveGame(false, seconds);
    }

    delGrid(board);
    delGrid(state);
    board = nullptr;
    state = nullptr;

    parts.clear();
    sparks.clear();
    animPhase = 0;
    screen = MENU;
}

// The player clicked a mine: the bomb animation starts.
void hitMine(int r, int c)
{
    gameOver = true;
    youWon = false;
    finalSeconds = max(1, (int)(GetTime() - startTime));
    saveGame(false, finalSeconds);

    hitR = r;
    hitC = c;

    // the bomb comes from a random side of the window
    int W = GetScreenWidth();
    int H = GetScreenHeight();
    int side = rand() % 3;

    if (side == 0)
        bombStart = { (float)(rand() % W), -80.0f };
    else if (side == 1)
        bombStart = { -80.0f, (float)(rand() % H) };
    else
        bombStart = { W + 80.0f, (float)(rand() % H) };

    animPhase = 1;
    animT = 0;
}

void winGame()
{
    showAllMines();

    gameOver = true;
    youWon = true;
    finalSeconds = max(1, (int)(GetTime() - startTime));
    saveGame(true, finalSeconds);

    winTimer = 0;
}

// The bomb lands and explodes.
void explode()
{
    Vector2 p = cellCenter(hitR, hitC);

    state[hitR][hitC] = REVEALED;
    shake = 0.5f;
    animPhase = 2;
    animT = 0;

    for (int i = 0; i < 45; i++)
        addParticle(p, 420, 0.9f, 7, sparkColor(), false);
}

// The sparks start flying to every other mine.
void launchSparks()
{
    sparks.clear();

    for (int r = 0; r < rows; r++)
    {
        for (int c = 0; c < cols; c++)
        {
            if (board[r][c] == 'M' && state[r][c] != REVEALED)
            {
                Spark s;
                s.r = r;
                s.c = c;
                s.delay = frand() * 0.5f;
                s.dur = 0.6f + frand() * 0.4f;
                s.t = 0;
                s.landed = false;
                sparks.push_back(s);
            }
        }
    }

    animPhase = 3;
    animT = 0;
}

Vector2 sparkPosition(const Spark& s)
{
    Vector2 from = cellCenter(hitR, hitC);
    Vector2 to = cellCenter(s.r, s.c);
    float u = (s.t - s.delay) / s.dur;

    if (u < 0) u = 0;
    if (u > 1) u = 1;

    float dist = sqrtf((to.x - from.x) * (to.x - from.x) + (to.y - from.y) * (to.y - from.y));
    float ease = 1 - (1 - u) * (1 - u);

    return { from.x + (to.x - from.x) * ease,
        from.y + (to.y - from.y) * ease - sinf(u * 3.1416f) * dist * 0.3f };
}

void updateAnimation(float dt)
{
    if (animPhase == 1)
    {
        animT += dt;

        if (animT >= 0.75f)
            explode();
    }
    else if (animPhase == 2)
    {
        animT += dt;

        if (animT >= 0.5f)
            launchSparks();
    }
    else if (animPhase == 3)
    {
        bool allLanded = true;

        for (size_t i = 0; i < sparks.size(); i++)
        {
            Spark& s = sparks[i];

            if (s.landed)
                continue;

            s.t += dt;

            if (s.t >= s.delay + s.dur)
            {
                // the spark lands: the mine is revealed
                s.landed = true;
                state[s.r][s.c] = REVEALED;

                for (int k = 0; k < 10; k++)
                    addParticle(cellCenter(s.r, s.c), 140, 0.5f, 4, sparkColor(), false);
            }
            else
            {
                allLanded = false;

                if (s.t > s.delay)
                    addParticle(sparkPosition(s), 25, 0.35f, 4, sparkColor(), false);
            }
        }

        if (allLanded)
        {
            animT += dt;

            if (animT > 0.6f)
                animPhase = 4;
        }
    }

    // falling confetti after a win
    if (youWon && winTimer < 4.0f)
    {
        winTimer += dt;

        for (int i = 0; i < 2; i++)
        {
            Particle p;
            p.pos = { frand() * GetScreenWidth(), -10 };
            p.vel = { (frand() - 0.5f) * 80, 120 + frand() * 160 };
            p.life = 4.0f;
            p.maxLife = 4.0f;
            p.size = 6 + frand() * 6;
            p.color = (rand() % 3 == 0) ? C_PINK : ((rand() % 2) ? C_LAVENDER : C_GOLD);
            p.square = true;
            parts.push_back(p);
        }
    }

    if (shake > 0)
        shake -= dt;

    updateParticles(dt);
}

// Draws the falling bomb and the explosion on top of the board.
void drawEffects()
{
    if (animPhase == 1)
    {
        float u = animT / 0.75f;
        float e = u * u;
        Vector2 target = cellCenter(hitR, hitC);
        Vector2 p = { bombStart.x + (target.x - bombStart.x) * e,
            bombStart.y + (target.y - bombStart.y) * e };

        // a shadow grows on the target cell while the bomb comes closer
        DrawCircleV(target, cell * 0.45f * e, Fade(C_BOMB, 0.3f * e));
        drawBomb(p, cell * 0.38f * (1 + 2 * (1 - e)), true);
    }

    if (animPhase == 2)
    {
        float u = animT / 0.5f;
        Vector2 p = cellCenter(hitR, hitC);

        BeginBlendMode(BLEND_ADDITIVE);
        DrawCircleV(p, cell * 1.6f * (1 - u), Fade(C_GOLD, 0.8f));
        DrawCircleV(p, cell * 0.9f * (1 - u), Fade(C_WHITE, 0.9f));
        EndBlendMode();

        DrawRing(p, cell * (0.5f + 3.5f * u), cell * (0.7f + 3.6f * u), 0, 360, 40, Fade(C_ORANGE, 1 - u));
    }

    // flying sparks
    for (size_t i = 0; i < sparks.size(); i++)
    {
        if (sparks[i].landed || sparks[i].t < sparks[i].delay)
            continue;

        Vector2 p = sparkPosition(sparks[i]);

        BeginBlendMode(BLEND_ADDITIVE);
        DrawCircleV(p, 13, Fade(C_ORANGE, 0.4f));
        EndBlendMode();
        DrawCircleV(p, 6, C_GOLD);
        DrawCircleV(p, 3, C_WHITE);
    }

    drawParticles();
}

// ------------------------------------------------------------------
// Screens
// ------------------------------------------------------------------

void menuScreen()
{
    float W = (float)GetScreenWidth();
    float H = (float)GetScreenHeight();
    float cx = W / 2;
    float y = max(20.0f, H / 2 - 330);

    TxtC("Minesweeper", cx, y, 68, C_PINK_DARK);
    drawHeart({ cx - 250, y + 38 }, 18, C_PINK);
    drawHeart({ cx + 250, y + 38 }, 18, C_PINK);
    TxtC("Choose your level", cx, y + 84, 26, C_INK);

    float bw = 360, bh = 58;
    float bx = cx - bw / 2;
    float by = y + 140;

    if (Button({ bx, by, bw, bh }, "Easy    9 x 9    10 mines", { 255, 141, 181, 255 }))
    {
        level = 0; rows = 9; cols = 9; mines = 10;
        startGame();
        return;
    }

    if (Button({ bx, by + 72, bw, bh }, "Medium    16 x 16    40 mines", C_PINK))
    {
        level = 1; rows = 16; cols = 16; mines = 40;
        startGame();
        return;
    }

    if (Button({ bx, by + 144, bw, bh }, "Hard    16 x 30    99 mines", C_PINK_DARK))
    {
        level = 2; rows = 16; cols = 30; mines = 99;
        startGame();
        return;
    }

    if (Button({ bx, by + 216, bw, bh }, "Custom", C_LAVENDER))
    {
        customError = "";
        screen = CUSTOM;
        return;
    }

    if (Button({ bx, by + 288, bw, bh }, "Statistics", C_LAV_DARK))
    {
        loadStats();
        screen = STATS;
        return;
    }

    if (Button({ bx, by + 360, bw, bh }, "Quit", { 183, 160, 184, 255 }))
    {
        quitProgram = true;
        return;
    }

    // tick box for the test file
    Rectangle box = { bx + 20, by + 440, 30, 30 };

    if (CheckCollisionPointRec(GetMousePosition(), { box.x, box.y, 330, 30 }) &&
        IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        useFile = !useFile;

    DrawRectangleRounded({ box.x - 2, box.y - 2, 34, 34 }, 0.3f, 6, C_LAVENDER);
    DrawRectangleRounded(box, 0.3f, 6, C_CREAM);

    if (useFile)
    {
        DrawLineEx({ box.x + 6, box.y + 16 }, { box.x + 13, box.y + 23 }, 4, C_PINK_DARK);
        DrawLineEx({ box.x + 13, box.y + 23 }, { box.x + 25, box.y + 7 }, 4, C_PINK_DARK);
    }

    Txt("Load mines from mines.txt", box.x + 44, box.y + 3, 22, C_INK);
}

// Checks the custom values and starts the game.
void startCustom()
{
    if (field[0] == "" || field[1] == "" || field[2] == "")
    {
        customError = "Please enter a whole number in every box.";
        return;
    }

    int r = atoi(field[0].c_str());
    int c = atoi(field[1].c_str());
    int m = atoi(field[2].c_str());

    if (!validSize(r, c))
    {
        customError = "Rows and columns must be between 2 and 30.";
        return;
    }

    if (!validMines(r, c, m))
    {
        customError = "Mines must be between 1 and " + to_string(r * c - 1) + ".";
        return;
    }

    level = 3;
    rows = r;
    cols = c;
    mines = m;
    startGame();
}

void customScreen()
{
    float W = (float)GetScreenWidth();
    float H = (float)GetScreenHeight();
    float cx = W / 2;
    float top = max(20.0f, H / 2 - 270);

    Panel({ cx - 290, top, 580, 540 }, C_LAVENDER);
    TxtC("Custom Game", cx, top + 28, 48, C_PINK_DARK);

    const char* labels[3] = { "Rows (2 - 30)", "Columns (2 - 30)", "Number of mines" };

    for (int i = 0; i < 3; i++)
    {
        float y = top + 120 + i * 85;
        Rectangle box = { cx + 20, y, 200, 52 };

        Txt(labels[i], cx - 250, y + 12, 26, C_INK);

        if (CheckCollisionPointRec(GetMousePosition(), box) &&
            IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            focus = i;

        DrawRectangleRounded({ box.x - 3, box.y - 3, box.width + 6, box.height + 6 }, 0.3f, 8,
            (focus == i) ? C_PINK : C_LAVENDER);
        DrawRectangleRounded(box, 0.3f, 8, C_CREAM);

        string text = field[i];

        if (focus == i && fmod(GetTime(), 1.0) < 0.5)
            text += "|";

        Txt(text.c_str(), box.x + 16, box.y + 11, 30, C_INK);
    }

    // typing: only digits
    int key = GetCharPressed();

    while (key > 0)
    {
        if (key >= '0' && key <= '9' && field[focus].size() < 3)
            field[focus] += (char)key;

        key = GetCharPressed();
    }

    if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && !field[focus].empty())
        field[focus].pop_back();

    if (IsKeyPressed(KEY_TAB))
        focus = (focus + 1) % 3;

    if (customError != "")
    {
        float size = fitSize(customError.c_str(), 22, 540);
        TxtC(customError.c_str(), cx, top + 380, size, C_PINK_DARK);
    }

    if (Button({ cx - 250, top + 430, 230, 58 }, "Back", { 183, 160, 184, 255 }) ||
        IsKeyPressed(KEY_ESCAPE))
    {
        screen = MENU;
        return;
    }

    if (Button({ cx + 20, top + 430, 230, 58 }, "Start", C_PINK) || IsKeyPressed(KEY_ENTER))
        startCustom();
}

void statsScreen()
{
    float W = (float)GetScreenWidth();
    float H = (float)GetScreenHeight();
    float cx = W / 2;
    float top = max(20.0f, H / 2 - 250);

    Panel({ cx - 330, top, 660, 500 }, C_LAVENDER);
    TxtC("Statistics", cx, top + 28, 48, C_PINK_DARK);

    const char* names[4] = { "Easy", "Medium", "Hard", "Custom" };
    float colX[4] = { cx - 290, cx - 110, cx + 10, cx + 120 };

    Txt("Level", colX[0], top + 110, 24, C_LAV_DARK);
    Txt("Played", colX[1], top + 110, 24, C_LAV_DARK);
    Txt("Won", colX[2], top + 110, 24, C_LAV_DARK);
    Txt("Best time", colX[3], top + 110, 24, C_LAV_DARK);

    int total = 0;

    for (int i = 0; i < 4; i++)
    {
        float y = top + 155 + i * 58;
        total += played[i];

        DrawRectangleRounded({ cx - 300, y - 8, 600, 50 }, 0.4f, 8, (i % 2) ? Fade(C_PINK_SOFT, 0.25f) : Fade(C_LAVENDER, 0.25f));

        Txt(names[i], colX[0], y, 26, C_INK);
        Txt(to_string(played[i]).c_str(), colX[1], y, 26, C_INK);
        Txt(to_string(wins[i]).c_str(), colX[2], y, 26, C_INK);

        if (bestTime[i] == 0)
            Txt("--", colX[3], y, 26, C_INK);
        else
            Txt((to_string(bestTime[i]) + " seconds").c_str(), colX[3], y, 26, C_INK);
    }

    if (total == 0)
        TxtC("No completed games recorded yet.", cx, top + 400, 22, C_PINK_DARK);

    if (Button({ cx - 115, top + 430, 230, 58 }, "Back", C_PINK) || IsKeyPressed(KEY_ESCAPE))
        screen = MENU;
}

void gameScreen()
{
    float W = (float)GetScreenWidth();
    float H = (float)GetScreenHeight();
    float dt = GetFrameTime();

    computeLayout();

    bool busy = (animPhase >= 1 && animPhase <= 3);
    bool ended = gameOver && !busy;
    int seconds = gameOver ? finalSeconds : (int)(GetTime() - startTime);

    // ----- top bar: numbers on the left, buttons on the right -----
    string chip[3] = { "Mines left: " + to_string(mines - flags),
        "Moves: " + to_string(moves), "Time: " + to_string(seconds) + " s" };
    float chipW[3] = { 190, 150, 150 };
    float x = 20;

    for (int i = 0; i < 3; i++)
    {
        DrawRectangleRounded({ x, 22, chipW[i], 46 }, 0.5f, 10, Fade(C_WHITE, 0.9f));
        TxtC(chip[i].c_str(), x + chipW[i] / 2, 33, 23, C_INK);
        x += chipW[i] + 10;
    }

    if (Button({ W - 120, 20, 100, 48 }, "Back", { 183, 160, 184, 255 }) || IsKeyPressed(KEY_ESCAPE))
    {
        leaveGame();
        return;
    }

    if (ended)
    {
        if (Button({ W - 290, 20, 160, 48 }, "Play Again", C_PINK))
        {
            startGame();
            return;
        }
    }
    else if (!gameOver)
    {
        if (Button({ W - 250, 20, 120, 48 }, "Hint", C_LAV_DARK) || IsKeyPressed(KEY_H))
        {
            message = "";
            giveHint();
        }
    }

    // ----- mouse clicks on the board -----
    if (!gameOver && animPhase == 0)
    {
        bool left = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        bool right = IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);

        if (left || right)
        {
            Vector2 m = GetMousePosition();
            int c = (int)floorf((m.x - boardX) / cell);
            int r = (int)floorf((m.y - boardY) / cell);

            if (inside(r, c) && m.x >= boardX && m.y >= boardY)
            {
                message = "";
                hintR = -1;
                hintC = -1;

                if (right)
                    flagCell(r, c);
                else
                {
                    int oldMoves = moves;
                    bool hit = revealCell(r, c);

                    if (moves != oldMoves)
                    {
                        if (hit)
                            hitMine(r, c);
                        else
                        {
                            if (board[r][c] == '#')
                                floodFill(r, c);

                            if (checkWin())
                                winGame();
                        }
                    }
                }
            }
        }
    }

    updateAnimation(dt);

    // ----- board and effects (they shake a little when the bomb explodes) -----
    Camera2D cam = { { 0, 0 }, { 0, 0 }, 0, 1 };

    if (shake > 0)
    {
        cam.offset.x = (frand() - 0.5f) * shake * 30;
        cam.offset.y = (frand() - 0.5f) * shake * 30;
    }

    BeginMode2D(cam);

    DrawRectangleRounded({ boardX - 8, boardY - 8, cell * cols + 16, cell * rows + 16 }, 0.03f, 8, Fade(C_WHITE, 0.55f));

    for (int r = 0; r < rows; r++)
    {
        for (int c = 0; c < cols; c++)
            drawCell(r, c);
    }

    drawEffects();

    EndMode2D();

    // ----- bottom bar: message -----
    string text = message;
    Color textColor = C_INK;

    if (ended && youWon)
    {
        text = "YOU WIN! All safe cells are revealed.   Moves: " + to_string(moves) +
            "   Time: " + to_string(finalSeconds) + " seconds";
        textColor = C_MINT_DARK;
    }
    else if (ended)
    {
        text = "BOOM! You hit a mine. Game over.   Moves: " + to_string(moves) +
            "   Time: " + to_string(finalSeconds) + " seconds";
        textColor = C_PINK_DARK;
    }
    else if (busy)
        text = "";
    else if (text == "")
        text = "Left click = reveal     Right click = flag     H = hint";

    if (ended && saveFailed)
        text += "   (Could not save statistics.)";

    DrawRectangleRounded({ 20, H - 62, W - 40, 46 }, 0.5f, 10, Fade(C_WHITE, 0.9f));

    float size = fitSize(text.c_str(), 22, W - 80);
    TxtC(text.c_str(), W / 2, H - 62 + (46 - size) / 2, size, textColor);
}

// ------------------------------------------------------------------
// main
// ------------------------------------------------------------------
int main()
{
    srand((unsigned int)time(0));

    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1000, 760, "Minesweeper");
    SetWindowMinSize(820, 700);
    SetExitKey(KEY_NULL);           // Escape must not close the window
    SetTargetFPS(60);

    // A nicer font if Windows has it, otherwise the raylib font
    gFont = GetFontDefault();
    bool ownFont = false;
    const char* fontFiles[2] = { "C:/Windows/Fonts/segoeuib.ttf", "C:/Windows/Fonts/arialbd.ttf" };

    for (int i = 0; i < 2 && !ownFont; i++)
    {
        if (FileExists(fontFiles[i]))
        {
            gFont = LoadFontEx(fontFiles[i], 64, 0, 0);
            SetTextureFilter(gFont.texture, TEXTURE_FILTER_BILINEAR);
            ownFont = true;
        }
    }

    while (!WindowShouldClose() && !quitProgram)
    {
        BeginDrawing();
        drawBackground();

        if (screen == MENU)
            menuScreen();
        else if (screen == CUSTOM)
            customScreen();
        else if (screen == STATS)
            statsScreen();
        else
            gameScreen();

        EndDrawing();
    }

    delGrid(board);
    delGrid(state);

    if (ownFont)
        UnloadFont(gFont);

    CloseWindow();
    return 0;
}