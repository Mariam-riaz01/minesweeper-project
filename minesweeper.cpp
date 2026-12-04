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

    return g;
}