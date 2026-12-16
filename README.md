# minesweeper-project
# What the game can do
4 levels: Easy, Medium, Hard and Custom
Left click to reveal a cell and right click to put a flag
Opens all the empty cells around an empty cell (flood fill)
The first click is always safe, it is never a mine
Hint option (press H) that shows a cell which is probably safe or a mine
Saves statistics (games played, games won and best time) in stats.txt
Test mode that loads mine positions from mines.txt
Big boards can be scrolled with the mouse wheel or arrow keys
# How to play
Left click: reveal a cell
Right click: flag a cell
Press R and type row and column: reveal a cell with the keyboard
Press F and type row and column: flag a cell with the keyboard
Press H: get a hint
Press Q: quit the game
# How the code works
Two 2D arrays: board stores what is really in each cell (mine, number or empty) and state stores what the player can see (hidden, revealed or flagged).
Mines: they are placed at random positions using rand(). After that the code counts the mines around every cell to make the numbers.
Safe first move: if the first cell is a mine, the mine is moved to another cell and the numbers are counted again.
Flood fill: when an empty cell is opened, a  function opens the cells around it, and keeps going if they are empty too.
Win check: the player wins when the revealed cells are equal to total cells minus mines.
Hint: the code checks every revealed number and compares it with the flags and hidden cells around it to find a safe cell or a mine
Statistics: after every game one line is saved in stats.txt.
