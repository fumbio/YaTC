#ifndef GAMEPLAY_H
#define GAMEPLAY_H

#include "board.h"

typedef enum
{
    GAMEPLAY_LEFT,
    GAMEPLAY_RIGHT,
    GAMEPLAY_ROTATE_LEFT,
    GAMEPLAY_ROTATE_RIGHT,
    GAMEPLAY_SONIC_DROP
} GameplayAction;

typedef struct
{
    Board         board;
    Tetromino     current;
    TetrominoType next;
    TetrominoBag  bag;
    uint64_t      score;
    unsigned int  lines;
    uint64_t      lastFall;
    uint64_t      lockStart;
    bool          grounded;
    bool          softDropping;
    bool          gameOver;
} Gameplay;

/* Times are elapsed milliseconds from the same monotonic clock. */
void gameplay_Init( Gameplay *pGame, uint32_t seed, uint64_t now );
void gameplay_Action( Gameplay *pGame, GameplayAction action, uint64_t now );
void gameplay_Update( Gameplay *pGame, uint64_t now, bool softDrop );
void gameplay_RunLoop( void );

#endif // GAMEPLAY_H
