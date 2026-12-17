# YaTC (Yet another Tetris Clone)

This project is just a(nother) Tetris clone using SDL3.

It uses C11, SDL3, CMake, and Ninja. The `tetromino` module
describes pieces and seven-piece bags; `board` owns the grid and line clears;
`gameplay` handles rules and timing; and `interface` handles SDL events and
rendering. The rules can be tested without opening a window.

## Why?

I was bored and wanted to check out for the first time the SDL (SDL3) library with 
the help of AI, which was used for teaching me in how to use it.

The code is not probably the best (the interface module is calling directly the
function from the SDL without making a proper panel management, for example), but it has been a fun experience and SDL is kind of awesome!

## Playing

| Key | Action |
| --- | --- |
| Left / Right | Move |
| Down (hold) | Soft drop |
| Up or X | Rotate clockwise |
| Z | Rotate counterclockwise |
| Space | Sonic drop |
| Enter | Start; restart from the pause menu |
| Escape | Pause or resume the game session |

Close the window to quit. You can restart the game session after a game over
or whenever you want in the pause menu.

I tried to follow the rules written in https://tetris.wiki (infinite lock delay
with the ground, Nintendo scoring rules, sonic drop (it scores), soft drop (it scores), 
wall kick and SRS) and the board is composed of 10 by 20 cells (classic board).

The cells drop down after interval of time of 1 second at the beginning and,
for every 10 cleared lines, the level advances and the interval is reduced by
the 80% of the previous interval, down to a minimum of 50 ms.

## Windows (used MSYS2 UCRT64)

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
