# YaTC (Yet another Tetris Clone)

<img width="754" height="712" alt="image" src="https://github.com/user-attachments/assets/6e060203-00d2-45c7-8a68-bf365da7f2ed" />

This project is just a(nother) Tetris clone written in C.

It uses C11, SDL3, CMake and Ninja.

## Why?

I was bored and wanted to check out for the first time out of curiosity
the SDL library with the help of AI, which was used to teach me how to use it.

The code is not probably the best (the interface module is calling directly the
functions from the SDL without making a proper panel management, for example),
but it has been a fun experience and SDL is easier to use than I expected (and I like it too!).

## Playing

| Key | Action |
| --- | --- |
| Left / Right | Move |
| Down (hold) | Soft drop |
| Up or X | Rotate clockwise |
| Z | Rotate counterclockwise |
| Space | Sonic drop |
| Enter | Start or restart when paused |
| Escape | Pause or resume the game session |

Close the window to quit the game. You can restart the game session after a game over
or whenever you want in the pause menu.

I tried to follow the rules that I found in https://tetris.wiki (infinite lock delay, 
Nintendo scoring rules, sonic drop (it scores), soft drop (it scores), wall kicks and SRS) 
and the board is composed of 10x20 cells.

The Tetromino drops down after an interval of time of 1 second at the beginning and, 
for every 10 cleared lines, the level advances and the interval is reduced by the 
80% of the previous interval, down to a minimum of 50 ms.

That's basically all you need to know to play. 

## Windows (used MinGW 64 bit)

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

Install a C compiler, CMake, Ninja and the SDL3 development package using
your distribution's package manager. If SDL3 is not available there, install
it separately and make its CMake package discoverable via `CMAKE_PREFIX_PATH`.

From the project directory:

```sh
cmake -S . -B build -G Ninja
cmake --build build
build/tetris
```
