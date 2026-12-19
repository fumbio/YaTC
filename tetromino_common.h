#ifndef TETROMINO_COMMON_H
#define TETROMINO_COMMON_H

#include <stdbool.h>
#include <stdint.h>

#define TETROMINO_SIZE           (                              4 )
#define TETROMINO_TYPE_COUNT     (  TETROMINO_COUNT - TETROMINO_I )
#define TETROMINO_ROTATION_COUNT (                              4 )

typedef enum
{
    TETROMINO_EMPTY = 0u,

    TETROMINO_I,
    TETROMINO_O,
    TETROMINO_T,
    TETROMINO_J,
    TETROMINO_L,
    TETROMINO_S,
    TETROMINO_Z,

    TETROMINO_COUNT,

    TETROMINO_GAME_OVER
} TetrominoType;

typedef struct
{
    uint8_t red;
    uint8_t green;
    uint8_t blue;
} Color;

typedef struct
{
    TetrominoType type;
    const Color  *pColor;
    int           rotation;
    int           x;
    int           y;
} Tetromino;

typedef struct
{
    TetrominoType pieces[TETROMINO_TYPE_COUNT];
    int           next;
    uint32_t      randomState;
} TetrominoBag;

#endif // TETROMINO_COMMON_H