# Arena Game - Windows GDI Version

This is a graphical version of the Arena algorithmic challenge game using Windows GDI (Graphics Device Interface).

## Features

The game includes 4 challenges for 3 players:
1. **Le Compte Est Bon Simple** (10 points) - Create an arithmetic expression to reach a target number
2. **Mastermind Algorithmique** (30 points) - Guess a secret 4-digit code in 3 attempts
3. **Course de Robots** (50 points) - Find the shortest path through a 4x4 grid
4. **Tri Ultimate** (20 points) - Identify the optimal sorting algorithm

## Compilation

### Prerequisites
- Windows operating system
- GCC compiler (MinGW or similar)
- GDI32 library (included with Windows)

### Using Make
```bash
make
```

### Manual Compilation
```bash
gcc -Wall -O2 main_gui.c -o arena_game.exe -lgdi32 -mwindows
```

## Running the Game

After compilation, run:
```bash
./arena_game.exe
```

Or using Make:
```bash
make run
```

## How to Play

### Controls
- **Type** to enter text in input fields
- **ENTER** to submit input and advance through screens
- **BACKSPACE** to delete characters
- **ESC** to quit the game at any time

### Game Flow

1. **Welcome Screen**: Press ENTER to start
2. **Player Names**: Each of 3 players enters their name (max 5 characters)
3. **Game 1**: Enter 6 numbers and a target, then create an expression
4. **Game 2**: Guess the 4-digit secret code (1-6) in 3 attempts
5. **Game 3**: Build a 4x4 grid, then find the shortest path (N/S/E/O)
6. **Game 4**: Identify the optimal sorting algorithm (bulles/selection/insertion)
7. **Results**: View all scores
8. **Final Ranking**: See the winner!

### Input Formats

- **Game 1 Numbers**: `1 2 3 4 5 6 100` (6 numbers + target)
- **Game 1 Expression**: `10+20-5*2` (using +, -, *, /)
- **Game 2 Code**: `1234` (4 digits from 1-6)
- **Game 3 Grid**: Single character (`.`, `#`, `D`, `A`)
- **Game 3 Path**: `SSNNNEEE` (N=North, S=South, E=East, O=West)
- **Game 4 Algorithm**: `bulles`, `selection`, or `insertion`

## Notes

- The original terminal version is still available in `main.c`
- The GUI version provides visual feedback and colored displays
- All game logic remains identical to the original version
- Grid visualization is color-coded in Game 3

## Clean Up

To remove compiled files:
```bash
make clean
```
