#ifndef TETROMINO_H
#define TETROMINO_H

#include "tetromino_common.h"

/* A piece stores its type, orientation and position; its shape stays in this module. */
void tetromino_Init( Tetromino *pTetromino, TetrominoType type, int x, int y );
bool tetromino_HasCell( const Tetromino *pTetromino, int x, int y );
/* A shuffled bag returns each of the seven types once before being reshuffled. */
void tetromino_InitBag( TetrominoBag *pBag, uint32_t seed );
TetrominoType tetromino_Next( TetrominoBag *pBag );
bool tetromino_ColorType( TetrominoType type, Color *pColor );
void tetromino_SetColorPalette( bool next );
const char *tetromino_GetColorPaletteName( void );

#endif // TETROMINO_H
