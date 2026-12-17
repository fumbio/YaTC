#ifndef BOARD_H
#define BOARD_H

#include "tetromino.h"

#define BOARD_WIDTH  ( 10 )
#define BOARD_HEIGHT ( 20 )

typedef struct
{
    TetrominoType cells[BOARD_HEIGHT][BOARD_WIDTH];
} Board;

void board_Init( Board *pBoard );
/* A piece may be partly above the board, but not through its sides, floor or stack. */
bool board_CanPlace( const Board *pBoard, const Tetromino *pTetromino );
/* Returns false when a locked cell lies above the board (game over). */
bool board_Lock( Board *pBoard, const Tetromino *pTetromino );
/* Remove complete rows, move surviving rows down, and return the number cleared. */
int board_ClearLines( Board *pBoard );

#endif // BOARD_H
