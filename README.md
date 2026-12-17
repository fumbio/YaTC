# Tetris

This project uses C11, SDL3, CMake, and Ninja. The `tetromino` module
describes pieces and seven-piece bags; `board` owns the grid and line clears;
`gameplay` handles rules and timing; and `interface` handles SDL events and
rendering. The rules can be tested without opening a window.

## Playing

| Key | Action |
| --- | --- |
| Left / Right | Move |
| Down (hold) | Soft drop |
| Up or X | Rotate clockwise |
| Z | Rotate counterclockwise |
| Space | Sonic drop |
| Enter | Start; restart from the pause menu |
| Escape | Pause or resume |

Close the window to quit. You can restart the game session after a game over
or whenever you want in the pause menu.
Gravity and lock-delay timers do not advance while paused.
The board is 10 by 20 cells. Pieces use SRS rotations and wall kicks. A
grounded piece locks after 500 ms; each successful move or rotation resets
that delay without a reset limit. Sonic drop lands immediately but does not
lock immediately. A piece locking with any cell above the board ends the game.
Pieces spawn fully inside the board; if the spawn position is occupied, the
game ends.
The window can be resized; the board and text scale together.

Gravity starts at one cell per second. Every 10 cleared lines advances the
level and reduces the interval to 80% of the previous level, down to 50 ms.
Soft drop uses a 50 ms interval. Scoring uses Nintendo-style line scores
(40, 100, 300, or 1200 times the level plus one), plus the agreed house-rule
bonuses of one point per soft-dropped cell and two per sonic-dropped cell.
The level used for line scoring is the one before the clear. The information
panel displays the total number of lines cleared.

The information panel currently uses SDL's built-in debug font, scaled with
the window; it is a simple placeholder for a dedicated text renderer.

## Windows (MSYS2 UCRT64)

Install the required packages in the MSYS2 UCRT64 terminal:

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-sdl3 mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja
```

In that terminal, navigate to the project folder and build and run:

```sh
cmake -S . -B build -G Ninja
cmake --build build
build/tetris.exe
```

Run the gameplay tests with `ctest --test-dir build --output-on-failure`.

To use the VS Code build task, start VS Code from the same UCRT64 terminal
with `code .`, then press Ctrl+Shift+B. This gives the task access to the
compiler, build tools, and SDL3.

## Linux

Install a C compiler, CMake, Ninja, and the SDL3 development package using
your distribution's package manager. If SDL3 is not available there, install
it separately and make its CMake package discoverable via `CMAKE_PREFIX_PATH`.

From the project directory:

```sh
cmake -S . -B build -G Ninja
cmake --build build
build/tetris
```
