#include <iostream>
#include <cstdlib>
#include <ctime>
using namespace std;

const int HIDDEN = 0;
const int REVEALED = 1;
const int FLAGGED = 2;

int rows, cols, mines;
int flags = 0;
int moves = 0;

bool firstMove = true;

char** board = nullptr;
char** state = nullptr;
bool inside(int r, int c)
{
    if (r >= 0 && r < rows && c >= 0 && c < cols) {
        return true;
    }
    else
        return false;
}
bool validSize(int r, int c)
{
    if (r >= 2 && r <= 30 && c >= 2 && c <= 30)
        return true;
    else
        return false;
}
bool validMines(int r, int c, int m)
{
    if (m >= 1 && m <= r * c - 1) {
        return true;
    }
    else
        return false;
}
bool readInt(const char* prompt, int& x)
{
    while (true)
    {
        cout << prompt;
        if (cin >> x && cin.get() == '\n')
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
        if (!readInt("Rows (2-30): ", rows))
            return false;

        if (!readInt("Columns (2-30): ", cols))
            return false;

        if (!validSize(rows, cols))
        {
            cout << "Rows and columns must be between 2 and 30.\n";
            continue;
        }

        if (!readInt("Number of mines: ", mines))
            return false;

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

                    if (inside(nr, nc) &&
                        board[nr][nc] == 'M')
                    {
                        count++;
                    }
                }
            }

            if (count == 0)
                board[r][c] = '#';
            else
                board[r][c] = '0' + count;
        }
    }
}
void printBoard()
{
    cout << "\nMines left: " << mines - flags;
    cout << "    Moves: " << moves << "\n\n";
    cout << "    ";

    for (int c = 0; c < cols; c++)
    {
        if (c < 10)
            cout << " ";

        cout << " " << c << " ";
    }

    cout << "\n";
    cout << "    ";

    for (int c = 0; c < cols; c++)
    {
        cout << " ---";
    }

    cout << "\n";

    for (int r = 0; r < rows; r++)
    {
        if (r < 10)
            cout << " ";

        cout << " " << r << " ";
        for (int c = 0; c < cols; c++)
        {
            char ch;

            if (state[r][c] == HIDDEN)
                ch = 'H';

            else if (state[r][c] == FLAGGED)
                ch = 'F';

            else
                ch = board[r][c];

            if (ch == 'H')
                cout << "| ~ ";
            else if (ch == '#')
                cout << "|   ";
            else
                cout << "| " << ch << " ";
        }

        cout << "|\n";

        cout << "    ";

        for (int c = 0; c < cols; c++)
        {
            cout << "|---";
        }

        cout << "|\n";
    }

    cout << "\n";
}
void moveMine(int r, int c)
{
    board[r][c] = '#';

    for (int i = 0; i < rows; i++)
    {
        for (int j = 0; j < cols; j++)
        {
            if (board[i][j] != 'M' &&
                !(i == r && j == c))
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
        cout << "This cell is flagged. Unflag it first.\n";
        return false;
    }

    if (state[r][c] == REVEALED)
    {
        cout << "This cell is already revealed.\n";
        return false;
    }
    if (firstMove)
    {
        firstMove = false;

        if (board[r][c] == 'M')
        {
            moveMine(r, c);
        }
    }

    moves++;

    state[r][c] = REVEALED;

    if (board[r][c] == 'M')
    {
        return true;
    }

    return false;
}

void flagCell(int r, int c)
{
    if (state[r][c] == REVEALED)
    {
        cout << "You cannot flag a revealed cell.\n";
        return;
    }

    if (state[r][c] == FLAGGED)
    {
        state[r][c] = HIDDEN;
        flags--;

        cout << "Flag removed.\n";
    }
    else
    {
        state[r][c] = FLAGGED;
        flags++;

        cout << "Cell flagged.\n";
    }

    moves++;
}
char** makeGrid(char fill)
{
    char** g = new char* [rows];

    for (int i = 0; i < rows; i++)
    {
        g[i] = new char[cols];

        for (int j = 0; j < cols; j++)
        {
            g[i][j] = fill;
        }
    }
    void delGrid(char** g)
    {
        if (g == nullptr)
            return;

        for (int i = 0; i < rows; i++)
        {
            delete[] g[i];
        }

        delete[] g;
    }

    return g;
}

