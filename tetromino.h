#ifndef TETROMINO_H
#define TETROMINO_H

#include <stdbool.h>
#include <stdint.h>

#define TETROMINO_SIZE           (                             4 )
#define TETROMINO_TYPE_COUNT     ( TETROMINO_COUNT - TETROMINO_I )
#define TETROMINO_ROTATION_COUNT (                             4 )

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
} TetrominoType;

typedef struct
{
    TetrominoType type;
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

/* A piece stores its type, orientation and position; its shape stays in this module. */
void tetromino_Init( Tetromino *pTetromino, TetrominoType type, int x, int y );
bool tetromino_HasCell( const Tetromino *pTetromino, int x, int y );
/* A shuffled bag returns each of the seven types once before being reshuffled. */
void tetromino_InitBag( TetrominoBag *pBag, uint32_t seed );
TetrominoType tetromino_Next( TetrominoBag *pBag );

#endif // TETROMINO_H
