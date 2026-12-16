#include <iostream>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <string>
#include <Windows.h>
using namespace std;

#define BLACK 0
#define BROWN 6
#define WHITE 15
#define GREEN 2
#define RED 4
#define LBLUE 9
#define CYAN 11

void SetClr(int textColor, int backColor)
{
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE),
        textColor + backColor * 16);
}

void gotoRowCol(int row, int col)
{
    COORD position;
    position.X = col;
    position.Y = row;
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), position);
}

const int HIDDEN = 0;
const int REVEALED = 1;
const int FLAGGED = 2;

int rows, cols, mines;
int flags = 0;
int moves = 0;
int level = 0;

bool firstMove = true;
string message = "";

int firstCellLine = 5;
int topRow = 0;
int leftCol = 0;
int shownRows = 0;
int shownCols = 0;

const int FIRST_CELL_COL = 4;
const int CELL_WIDTH = 4;
const int CELL_HEIGHT = 2;

char** board = nullptr;
char** state = nullptr;

char** makeGrid(char fill)
{
    char** grid = new char* [rows];

    for (int r = 0; r < rows; r++)
    {
        grid[r] = new char[cols];

        for (int c = 0; c < cols; c++)
            grid[r][c] = fill;
    }

    return grid;
}

void delGrid(char** grid)
{
    if (grid == nullptr)
        return;

    for (int r = 0; r < rows; r++)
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

bool readInt(const char* prompt, int& number)
{
    while (true)
    {
        cout << prompt;

        if (cin >> number && cin.get() == '\n')
            return true;

        cin.clear();
        cin.ignore(10000, '\n');
        cout << "Please enter a whole number.\n";
    }
}

bool readSettings()
{
    while (true)
    {
        readInt("Rows (2-30): ", rows);
        readInt("Columns (2-30): ", cols);

        if (!validSize(rows, cols))
        {
            cout << "Rows and columns must be between 2 and 30.\n";
            continue;
        }

        readInt("Number of mines: ", mines);

        if (!validMines(rows, cols, mines))
        {
            cout << "Mines must be between 1 and "
                << rows * cols - 1 << ".\n";
            continue;
        }

        return true;
    }
}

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

int colorFor(char ch)
{
    if (ch == 'H') return LBLUE;
    if (ch == 'F') return BROWN;
    if (ch == 'M') return RED;

    if (ch >= '1' && ch <= '3')
        return GREEN;

    return CYAN;
}

void printBoardPart(int top, int left, int nRows, int nCols)
{
    cout << "\nMines left: " << mines - flags;
    cout << "    Moves: " << moves << "\n\n";
    cout << "    ";

    for (int c = left; c < left + nCols; c++)
    {
        if (c < 10)
            cout << " ";

        cout << " " << c << " ";
    }

    cout << "\n    ";

    for (int c = left; c < left + nCols; c++)
        cout << " ---";

    cout << "\n";

    for (int r = top; r < top + nRows; r++)
    {
        if (r < 10)
            cout << " ";

        cout << " " << r << " ";

        for (int c = left; c < left + nCols; c++)
        {
            char ch;

            if (state[r][c] == HIDDEN)
                ch = 'H';
            else if (state[r][c] == FLAGGED)
                ch = 'F';
            else
                ch = board[r][c];

            cout << "| ";
            SetClr(colorFor(ch), BLACK);

            if (ch == 'H')
                cout << "~";
            else if (ch == '#')
                cout << " ";
            else
                cout << ch;

            SetClr(WHITE, BLACK);
            cout << " ";
        }

        cout << "|\n    ";

        for (int c = left; c < left + nCols; c++)
            cout << "|---";

        cout << "|\n";
    }

    cout << "\n";
}

void printBoard()
{
    printBoardPart(0, 0, rows, cols);
}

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

void giveHint()
{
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
                return;
            }

            if (number - flagCount == hiddenCount)
            {
                message = "Hint: (" + to_string(hintRow) + ", " +
                    to_string(hintCol) + ") is probably a MINE. All "
                    "remaining hidden cells around (" + to_string(r) +
                    ", " + to_string(c) + ") must be mines.";
                return;
            }
        }
    }

    message = "No hint available right now.";
}

void saveGame(bool won, int seconds)
{
    ofstream file("stats.txt", ios::app);

    if (!file)
    {
        cout << "Could not save statistics.\n";
        return;
    }

    file << level << " " << won << " " << seconds << "\n";
}

void showStats()
{
    int played[4] = { 0, 0, 0, 0 };
    int wins[4] = { 0, 0, 0, 0 };
    int bestTime[4] = { 0, 0, 0, 0 };

    const char* names[4] = { "Easy", "Medium", "Hard", "Custom" };

    ifstream file("stats.txt");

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

            if (bestTime[savedLevel] == 0 ||
                seconds < bestTime[savedLevel])
            {
                bestTime[savedLevel] = seconds;
            }
        }
    }

    cout << "\n      Statistics      \n";

    for (int i = 0; i < 4; i++)
    {
        cout << names[i] << ": Played " << played[i]
            << ", Won " << wins[i] << ", Best time: ";

        if (bestTime[i] == 0)
            cout << "--\n";
        else
            cout << bestTime[i] << " seconds\n";
    }

    if (played[0] + played[1] + played[2] + played[3] == 0)
        cout << "No completed games recorded yet.\n";
}

char waitForInput(int& x, int& y)
{
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    DWORD oldMode, events;
    INPUT_RECORD record;
    char result = ' ';

    GetConsoleMode(input, &oldMode);
    SetConsoleMode(input, ENABLE_PROCESSED_INPUT |
        ENABLE_MOUSE_INPUT | ENABLE_EXTENDED_FLAGS | ENABLE_WINDOW_INPUT);

    while (result == ' ')
    {
        ReadConsoleInput(input, &record, 1, &events);

        if (record.EventType == MOUSE_EVENT &&
            record.Event.MouseEvent.dwEventFlags != MOUSE_MOVED)
        {
            x = record.Event.MouseEvent.dwMousePosition.X;
            y = record.Event.MouseEvent.dwMousePosition.Y;

            short wheel = (short)(record.Event.MouseEvent.dwButtonState >> 16);

            if (record.Event.MouseEvent.dwEventFlags == MOUSE_WHEELED)
                result = (wheel > 0) ? 'u' : 'd';
            else if (record.Event.MouseEvent.dwEventFlags == MOUSE_HWHEELED)
                result = (wheel > 0) ? '>' : '<';
            else if (record.Event.MouseEvent.dwButtonState == RIGHTMOST_BUTTON_PRESSED)
                result = 'f';
            else if (record.Event.MouseEvent.dwButtonState == FROM_LEFT_1ST_BUTTON_PRESSED)
                result = 'r';
        }
        else if (record.EventType == KEY_EVENT &&
            record.Event.KeyEvent.bKeyDown)
        {
            if (record.Event.KeyEvent.wVirtualKeyCode == 'H')
                result = 'h';
            else if (record.Event.KeyEvent.wVirtualKeyCode == 'Q')
                result = 'q';
            else if (record.Event.KeyEvent.wVirtualKeyCode == 'R')
                result = 'R';
            else if (record.Event.KeyEvent.wVirtualKeyCode == 'F')
                result = 'F';
            else if (record.Event.KeyEvent.wVirtualKeyCode == VK_UP)
                result = 'u';
            else if (record.Event.KeyEvent.wVirtualKeyCode == VK_DOWN)
                result = 'd';
            else if (record.Event.KeyEvent.wVirtualKeyCode == VK_LEFT)
                result = '<';
            else if (record.Event.KeyEvent.wVirtualKeyCode == VK_RIGHT)
                result = '>';
        }
        else if (record.EventType == WINDOW_BUFFER_SIZE_EVENT)
            result = 'z';
    }

    SetConsoleMode(input, oldMode | ENABLE_EXTENDED_FLAGS);
    return result;
}

bool clickToCell(int x, int y, int& r, int& c)
{
    int line = y - firstCellLine;
    int col = x - FIRST_CELL_COL;

    if (line < 0 || col < 0)
        return false;

    if (line % CELL_HEIGHT != 0)
        return false;

    r = topRow + line / CELL_HEIGHT;
    c = leftCol + col / CELL_WIDTH;

    if (r >= topRow + shownRows || c >= leftCol + shownCols)
        return false;

    return inside(r, c);
}

char getCommand(int& r, int& c)
{
    while (true)
    {
        int x = 0, y = 0;
        char command = waitForInput(x, y);

        if (command == 'h' || command == 'q' || command == 'u' ||
            command == 'd' || command == '<' || command == '>' || command == 'z')
            return command;

        if (command == 'R' || command == 'F')
        {
            cout << "Enter row and column: ";

            if (!(cin >> r >> c))
            {
                cin.clear();
                cin.ignore(10000, '\n');
                message = "Enter two valid numbers: row and column.";
                continue;
            }

            cin.ignore(10000, '\n');

            if (!inside(r, c))
            {
                message = "Invalid position. Row must be 0-" +
                    to_string(rows - 1) + " and column 0-" +
                    to_string(cols - 1) + ".";
                continue;
            }

            if (command == 'R')
                return 'r';
            else
                return 'f';
        }

        if (clickToCell(x, y, r, c))
            return command;
    }
}

void drawScreen()
{
    CONSOLE_SCREEN_BUFFER_INFO info;
    GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info);

    int winRows = info.srWindow.Bottom - info.srWindow.Top + 1;
    int winCols = info.srWindow.Right - info.srWindow.Left + 1;
    int wrapAt = info.dwSize.X;

    int msgLines = 0;

    if (message != "")
        msgLines = ((int)message.size() - 1) / wrapAt + 1;

    int fixedLines = 5 + 1 + 3 + msgLines;
    int fitRows = (winRows - 1 - fixedLines) / CELL_HEIGHT;
    int fitCols = (winCols - 1 - FIRST_CELL_COL - 1) / CELL_WIDTH;

    int viewRows = fitRows < 1 ? 1 : fitRows;
    int viewCols = fitCols < 1 ? 1 : fitCols;

    if (viewRows > rows)
        viewRows = rows;
    if (viewCols > cols)
        viewCols = cols;

    if (topRow > rows - viewRows)
        topRow = rows - viewRows;
    if (topRow < 0)
        topRow = 0;
    if (leftCol > cols - viewCols)
        leftCol = cols - viewCols;
    if (leftCol < 0)
        leftCol = 0;

    shownRows = viewRows;
    shownCols = viewCols;

    system("cls");
    printBoardPart(topRow, leftCol, viewRows, viewCols);

    cout << "Mouse: Left click = reveal, Right click = flag\n";
    cout << "Keyboard: r row col = reveal, f row col = flag\n";
    cout << "H = hint   Q = quit\n";

    int linesAfterBoard = 3;

    if (message != "")
    {
        cout << message << "\n";
        linesAfterBoard += msgLines;
        message = "";
    }

    cout.flush();
    GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info);

    firstCellLine = info.dwCursorPosition.Y -
        (viewRows * CELL_HEIGHT + 1 + linesAfterBoard);
}

void finishGame(bool won, time_t startTime)
{
    int seconds = (int)(time(0) - startTime);

    if (seconds < 1)
        seconds = 1;

    system("cls");
    showAllMines();
    printBoard();

    if (won)
    {
        SetClr(GREEN, BLACK);
        cout << "YOU WIN! All safe cells are revealed.\n";
    }
    else
    {
        SetClr(RED, BLACK);
        cout << "BOOM! You hit a mine. Game over.\n";
    }

    SetClr(WHITE, BLACK);

    saveGame(won, seconds);

    cout << "Moves: " << moves
        << "    Time: " << seconds << " seconds\n";
}

void playGame()
{
    flags = 0;
    moves = 0;
    firstMove = true;
    message = "";
    topRow = 0;
    leftCol = 0;

    board = makeGrid('#');
    state = makeGrid(HIDDEN);

    char testChoice;

    cout << "Load mine positions from mines.txt? (y/n): ";
    cin >> testChoice;

    if (testChoice == 'y' || testChoice == 'Y')
    {
        if (!loadMinesFromFile())
        {
            cout << "Test file is missing or invalid. Using random mines.\n";
            placeMines();
        }
        else
            cout << "Mine positions loaded from file.\n";
    }
    else
        placeMines();

    countNumbers();

    time_t startTime = time(0);

    while (true)
    {
        drawScreen();

        int r = 0, c = 0;
        char command = getCommand(r, c);

        if (command == 'q')
        {
            int seconds = (int)(time(0) - startTime);

            system("cls");
            showAllMines();
            printBoard();

            cout << "Game ended by the player.\n";
            cout << "Moves: " << moves
                << "    Time: " << seconds << " seconds\n";

            if (moves > 0)
            {
                saveGame(false, seconds);
                cout << "This game was recorded as not won.\n";
            }

            break;
        }

        if (command == 'h')
        {
            giveHint();
            continue;
        }

        if (command == 'u')
        {
            topRow -= 2;
            continue;
        }

        if (command == 'd')
        {
            topRow += 2;
            continue;
        }

        if (command == '<')
        {
            leftCol -= 2;
            continue;
        }

        if (command == '>')
        {
            leftCol += 2;
            continue;
        }

        if (command == 'z')
            continue;

        if (command == 'f')
        {
            flagCell(r, c);
            continue;
        }

        int oldMoves = moves;
        bool hitMine = revealCell(r, c);

        if (moves == oldMoves)
            continue;

        if (hitMine)
        {
            finishGame(false, startTime);
            break;
        }

        if (board[r][c] == '#')
            floodFill(r, c);

        if (checkWin())
        {
            finishGame(true, startTime);
            break;
        }
    }

    delGrid(board);
    delGrid(state);

    board = nullptr;
    state = nullptr;
}

int main()
{
    srand((unsigned int)time(0));

    while (true)
    {
        cout << "\n      MINESWEEPER      \n";
        cout << "1. Easy   (9x9, 10 mines)\n";
        cout << "2. Medium (16x16, 40 mines)\n";
        cout << "3. Hard   (16x30, 99 mines)\n";
        cout << "4. Custom\n";
        cout << "5. Statistics\n";
        cout << "6. Quit\n";

        int choice;
        readInt("Choose 1-6: ", choice);

        if (choice == 1)
        {
            level = 0;
            rows = 9;
            cols = 9;
            mines = 10;
            playGame();
        }
        else if (choice == 2)
        {
            level = 1;
            rows = 16;
            cols = 16;
            mines = 40;
            playGame();
        }
        else if (choice == 3)
        {
            level = 2;
            rows = 16;
            cols = 30;
            mines = 99;
            playGame();
        }
        else if (choice == 4)
        {
            level = 3;
            readSettings();
            playGame();
        }
        else if (choice == 5)
        {
            showStats();
        }
        else if (choice == 6)
        {
            cout << "Goodbye!\n";
            break;
        }
        else
            cout << "Invalid choice. Please choose 1-6.\n";
    }

    return 0;
}
