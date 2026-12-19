#ifndef GAMEPLAY_H
#define GAMEPLAY_H

#include "board.h"

#define LEVEL_NUM( gameplay ) ( ( ( gameplay ).lines / 10u ) + 1u )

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

typedef enum
{
    SESSION_START,
    SESSION_PLAYING,
    SESSION_PAUSED,
    SESSION_GAME_OVER
} SessionState;

typedef enum
{
    SESSION_ENTER,
    SESSION_ESCAPE
} SessionCommand;

typedef struct
{
    Gameplay     game;
    SessionState state;
    uint64_t     pausedAt;
} GameSession;

/* Times are elapsed milliseconds from the same monotonic clock. */
void gameplay_Init( Gameplay *pGame, uint32_t seed, uint64_t now );
void gameplay_Action( Gameplay *pGame, GameplayAction action, uint64_t now );
void gameplay_Update( Gameplay *pGame, uint64_t now, bool softDrop );
void gameplay_InitSession( GameSession *pSession, uint32_t seed, uint64_t now );
void gameplay_SessionCommand( GameSession *pSession, SessionCommand command, uint32_t seed, uint64_t now );
void gameplay_UpdateSession( GameSession *pSession, uint64_t now, bool softDrop );
void gameplay_RunLoop( void );

#endif // GAMEPLAY_H
