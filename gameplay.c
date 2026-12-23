#include "gameplay.h"
#include "interface.h"
#include "tetromino.h"

#include <time.h>

#define GRAVITY_START_MS         ( 1000u )
#define GRAVITY_MIN_MS           (   50u )
#define GRAVITY_NUMERATOR        (    8u )
#define GRAVITY_DENOMINATOR      (   10u )
#define SOFT_DROP_MS             (   50u )
#define LOCK_DELAY_MS            (  500u )
#define LINES_PER_LEVEL          (   10u )
#define SOFT_DROP_POINTS         (    1u )
#define SONIC_DROP_POINTS        (    2u )
#define MAX_LINES_PER_PIECE      (    4u )
#define SPAWN_Y                  (    0  )
#define SRS_KICK_TEST_COUNT      (    5  )
#define ROTATION_DIRECTION_COUNT (    2  )
#define CLOCKWISE_INDEX          (    0  )
#define COUNTERCLOCKWISE_INDEX   (    1  )
#define SCORE_SINGLE             (   40u )
#define SCORE_DOUBLE             (  100u )
#define SCORE_TRIPLE             (  300u )
#define SCORE_TETRIS             ( 1200u )

/* Offset for the I Tetromino in the Y direction to account for its spawn position. */
#define TETROMINO_I_OFFSET_Y     (   -1  )

typedef struct
{
    int x;
    int y;
} Offset;

typedef Offset KickTable[ROTATION_DIRECTION_COUNT][SRS_KICK_TEST_COUNT];

/* SRS test offsets, ordered by initial orientation and rotation direction.
   The standard's upward-positive Y coordinates are inverted for our board. */
static const KickTable k_NormalKicks[TETROMINO_ROTATION_COUNT] =
{
    { { { 0, 0 }, { -1, 0 }, { -1,-1 }, { 0, 2}, { -1, 2 } }, { { 0,0 }, {  1,0 }, {  1, -1}, { 0,  2}, {  1,  2 } } },
    { { { 0, 0 }, {  1, 0 }, {  1, 1 }, { 0,-2}, {  1,-2 } }, { { 0,0 }, {  1,0 }, {  1,  1}, { 0, -2}, {  1, -2 } } },
    { { { 0, 0 }, {  1, 0 }, {  1,-1 }, { 0, 2}, {  1, 2 } }, { { 0,0 }, { -1,0 }, { -1, -1}, { 0,  2}, { -1,  2 } } },
    { { { 0, 0 }, { -1, 0 }, { -1, 1 }, { 0,-2}, { -1,-2 } }, { { 0,0 }, { -1,0 }, { -1,  1}, { 0, -2}, { -1, -2 } } }
};

static const KickTable k_IKicks[TETROMINO_ROTATION_COUNT] =
{
    { { { 0, 0 }, { -2, 0 }, {  1, 0 }, { -2,  1 }, {  1, -2 } }, { { 0, 0 }, { -1, 0 }, {  2, 0 }, { -1, -2 }, {  2,  1 } } },
    { { { 0, 0 }, { -1, 0 }, {  2, 0 }, { -1, -2 }, {  2,  1 } }, { { 0, 0 }, {  2, 0 }, { -1, 0 }, {  2, -1 }, { -1,  2 } } },
    { { { 0, 0 }, {  2, 0 }, { -1, 0 }, {  2, -1 }, { -1,  2 } }, { { 0, 0 }, {  1, 0 }, { -2, 0 }, {  1,  2 }, { -2, -1 } } },
    { { { 0, 0 }, {  1, 0 }, { -2, 0 }, {  1,  2 }, { -2, -1 } }, { { 0, 0 }, { -2, 0 }, {  1, 0 }, { -2,  1 }, {  1, -2 } } }
};


static const unsigned int k_LineScores[MAX_LINES_PER_PIECE + 1] =
{ 
    0u, 
    SCORE_SINGLE,
    SCORE_DOUBLE, 
    SCORE_TRIPLE, 
    SCORE_TETRIS 
};


static bool gameplay_IsGrounded( const Gameplay *pGame );
static void gameplay_UpdateGround( Gameplay *pGame, uint64_t now, bool reset );
static bool gameplay_Spawn( Gameplay *pGame, uint64_t now );
static void gameplay_Fall( Gameplay *pGame, bool softDrop, uint64_t now, uint64_t interval );

void gameplay_Init( Gameplay *pGame, uint32_t seed, uint64_t now )
{
    if( NULL != pGame )
    {
        board_Init( &pGame->board );
        tetromino_InitBag( &pGame->bag, seed );
        pGame->score        = 0;
        pGame->lines        = 0;
        pGame->softDropping = false;
        pGame->gameOver     = false;

        // Need to generate the first Tetromino in the game board
        pGame->next         = tetromino_Next( &pGame->bag );

        ( void ) gameplay_Spawn( pGame, now );
    }
}

void gameplay_Action( Gameplay *pGame, GameplayAction action, uint64_t now )
{
    bool             clockwise;
    int              direction;
    int              previousRotation;
    int              kickCount;
    int              distance;
    Tetromino        candidate;
    const KickTable *pKicks = NULL;

    if( false == pGame->gameOver )
    {
        candidate = pGame->current;

        switch( action )
        {
            case GAMEPLAY_LEFT:
            case GAMEPLAY_RIGHT:
            {
                candidate.x += ( GAMEPLAY_LEFT == action ) ? -1 : 1;
                if( true == board_CanPlace( &pGame->board, &candidate ) )
                {
                    pGame->current = candidate;
                    gameplay_UpdateGround( pGame, now, true );
                }

                break;
            }

            case GAMEPLAY_ROTATE_LEFT:
            case GAMEPLAY_ROTATE_RIGHT:
            {
                clockwise          = ( GAMEPLAY_ROTATE_RIGHT == action );
                direction          = clockwise ? CLOCKWISE_INDEX : COUNTERCLOCKWISE_INDEX;
                previousRotation   = candidate.rotation;
                pKicks             = ( TETROMINO_I == candidate.type ) ? k_IKicks : k_NormalKicks;
                candidate.rotation = ( candidate.rotation + ( clockwise ? 1 : TETROMINO_ROTATION_COUNT - 1 ) ) % TETROMINO_ROTATION_COUNT;

                /* O stays in place, but a successful rotation still resets lock delay. */
                kickCount = ( TETROMINO_O == candidate.type ) ? 1 : SRS_KICK_TEST_COUNT;
                for( int i = 0; i < kickCount; ++i )
                {
                    candidate.x = pGame->current.x + pKicks[previousRotation][direction][i].x;
                    candidate.y = pGame->current.y + pKicks[previousRotation][direction][i].y;
                    if( true == board_CanPlace( &pGame->board, &candidate ) )
                    {
                        pGame->current = candidate;
                        gameplay_UpdateGround( pGame, now, true );
                        break;
                    }
                }

                break;
            }

            case GAMEPLAY_SONIC_DROP:
            {
                distance = 0;
                ++candidate.y;

                while( true == board_CanPlace( &pGame->board, &candidate ) )
                {
                    pGame->current = candidate;
                    ++candidate.y;
                    ++distance;
                }
                pGame->score   += ( uint64_t ) distance * SONIC_DROP_POINTS;
                pGame->lastFall = now;
                gameplay_UpdateGround( pGame, now, false );

                break;
            }

            default:
            {
                break;
            }
        }
    }
}

void gameplay_Update( Gameplay *pGame, uint64_t now, bool softDrop )
{
    unsigned int level;
    int          cleared;
    uint64_t     interval;

    if( false == pGame->gameOver )
    {
        level = pGame->lines / LINES_PER_LEVEL;

        if( true == softDrop )
        {
            interval = SOFT_DROP_MS;
        }
        else
        {
            interval = GRAVITY_START_MS;

            for( unsigned int i = 0; i < level && interval > GRAVITY_MIN_MS; ++i )
            {
                interval = interval * GRAVITY_NUMERATOR / GRAVITY_DENOMINATOR;
            }

            if( interval < GRAVITY_MIN_MS )
            {
                interval = GRAVITY_MIN_MS;
            }
        }

        if( softDrop != pGame->softDropping )
        {
            /* Do not retroactively apply the new speed to previously elapsed time. */
            pGame->lastFall = now;
            pGame->softDropping = softDrop;
        }

        gameplay_Fall( pGame, softDrop, now, interval );

        if( true == pGame->grounded && now - pGame->lockStart >= LOCK_DELAY_MS )
        {
            if( false == board_Lock( &pGame->board, &pGame->current ) )
            {
                pGame->gameOver = true;
            }
            else
            {
                cleared         = board_ClearLines( &pGame->board );
                pGame->score   += ( uint64_t ) k_LineScores[cleared] * ( level + 1u );
                pGame->lines   += ( unsigned int ) cleared;
                pGame->gameOver = ( false == gameplay_Spawn( pGame, now ) );
            }
        }
    }
}

void gameplay_InitSession( GameSession *pSession, uint32_t seed, uint64_t now )
{
    gameplay_Init( &pSession->game, seed, now );
    pSession->state = SESSION_START;
    pSession->pausedAt = now;
}

void gameplay_SessionCommand( GameSession *pSession, SessionCommand command, uint32_t seed, uint64_t now )
{
    uint64_t pausedDuration;

    switch ( command )
    {
        case SESSION_ENTER:  
        {
            if( SESSION_START     == pSession->state || 
                SESSION_PAUSED    == pSession->state || 
                SESSION_GAME_OVER == pSession->state )
            {
                gameplay_Init( &pSession->game, seed, now );
                pSession->state = SESSION_PLAYING;
            }
            break;
        }

        case SESSION_ESCAPE:
        {
            if( SESSION_PLAYING == pSession->state )
            {
                pSession->pausedAt = now;
                pSession->state = SESSION_PAUSED;
            }
            else if( SESSION_PAUSED == pSession->state )
            {
                pausedDuration = now - pSession->pausedAt;

                /* Preserve the elapsed gravity and lock delays across the pause. */
                pSession->game.lastFall += pausedDuration;
                if( true == pSession->game.grounded )
                {
                    pSession->game.lockStart += pausedDuration;
                }
                pSession->state = SESSION_PLAYING;
            }
            break;
        }

        default:
        {
            break;
        }
    }
}

void gameplay_UpdateSession( GameSession *pSession, uint64_t now, bool softDrop )
{
    if( SESSION_PLAYING == pSession->state )
    {
        gameplay_Update( &pSession->game, now, softDrop );
        if( true == pSession->game.gameOver )
        {
            pSession->state = SESSION_GAME_OVER;
        }
    }
}

void gameplay_RunLoop( void )
{
    bool           running = true;
    bool           softDrop;
    uint32_t       seed;
    uint64_t       now;
    GameSession    session;
    InterfaceEvent event;

    // Using time as seed for getting random Tetrominoes
    seed = ( uint32_t ) time( NULL );
    now  = interface_Time();
    gameplay_InitSession( &session, seed, now );

    while( true )
    {
        now      = interface_Time();
        softDrop = interface_SoftDrop();
        gameplay_UpdateSession( &session, now, softDrop );

        while( true == interface_PollEvent( &event ) )
        {
            switch( event )
            {
                case INTERFACE_ENTER:
                {
                    seed = ( uint32_t ) time( NULL );
                    gameplay_SessionCommand( &session, SESSION_ENTER, seed, now );
                    break;
                }

                case INTERFACE_ESCAPE:
                {
                    gameplay_SessionCommand( &session, SESSION_ESCAPE, seed, now );
                    break;
                }

                case INTERFACE_NEXT_PALETTE:
                {
                    tetromino_SetColorPalette( true );
                    break;
                }
                
                case INTERFACE_PREV_PALETTE:
                {
                    tetromino_SetColorPalette( false );
                    break;
                }

                case INTERFACE_LEFT:
                {
                    if( SESSION_PLAYING == session.state ) { gameplay_Action( &session.game, GAMEPLAY_LEFT, now ); }
                    break;
                }
                case INTERFACE_RIGHT:
                {
                    if( SESSION_PLAYING == session.state ) { gameplay_Action( &session.game, GAMEPLAY_RIGHT, now ); }
                    break;
                }
                case INTERFACE_ROTATE_LEFT:
                {
                    if( SESSION_PLAYING == session.state ) { gameplay_Action( &session.game, GAMEPLAY_ROTATE_LEFT, now ); }
                    break;
                }
                case INTERFACE_ROTATE_RIGHT:
                {
                    if( SESSION_PLAYING == session.state ) { gameplay_Action( &session.game, GAMEPLAY_ROTATE_RIGHT, now ); }
                    break;
                }
                case INTERFACE_SONIC_DROP:
                {
                    if( SESSION_PLAYING == session.state ) { gameplay_Action( &session.game, GAMEPLAY_SONIC_DROP, now ); }
                    break;
                }
                
                case INTERFACE_QUIT: 
                { 
                    running = false; 
                    break; 
                }

                default: 
                {
                    break;
                }
            }
        }

        if( false == running || false == interface_Render( &session ) )
        {
            break;
        }

        interface_Wait();
    }
}


static bool gameplay_IsGrounded( const Gameplay *pGame )
{
    bool      isGrounded;
    Tetromino candidate;

    candidate = pGame->current;
    ++candidate.y;

    isGrounded = ( false == board_CanPlace( &pGame->board, &candidate ) ) ? true : false;

    return isGrounded;
}

static void gameplay_UpdateGround( Gameplay *pGame, uint64_t now, bool reset )
{
    bool wasGrounded;
    bool grounded;

    wasGrounded = pGame->grounded;
    grounded    = gameplay_IsGrounded( pGame );

    /* Successful moves and rotations reset the 500 ms infinity lock delay. */
    if( true == grounded && ( false == wasGrounded || true == reset ) )
    {
        pGame->lockStart = now;
    }

    if( true == wasGrounded && false == grounded )
    {
        pGame->lastFall = now;
    }

    pGame->grounded = grounded;
}

static bool gameplay_Spawn( Gameplay *pGame, uint64_t now )
{
    int  y;
    bool canPlace;

    y = ( TETROMINO_I == pGame->next ) ? SPAWN_Y + TETROMINO_I_OFFSET_Y : SPAWN_Y;

    tetromino_Init( &pGame->current, pGame->next, ( BOARD_WIDTH - TETROMINO_SIZE ) / 2, y );
 
    pGame->next = tetromino_Next( &pGame->bag );
    pGame->lastFall = now;
    pGame->grounded = false;

    canPlace = board_CanPlace( &pGame->board, &pGame->current );

    if( true == canPlace )
    {
        gameplay_UpdateGround( pGame, now, false );
    }

    return canPlace;
}

static void gameplay_Fall( Gameplay *pGame, bool softDrop, uint64_t now, uint64_t interval )
{
    Tetromino candidate;

    /*
     * If the piece isn’t grounded and at least one fall interval has elapsed, 
     * move the tetromino down one cell and account for that interval.
     */
    if( false == pGame->grounded && now - pGame->lastFall >= interval )
    {
        candidate = pGame->current;
        ++candidate.y;
        pGame->lastFall = now;

        if( true == board_CanPlace( &pGame->board, &candidate ) )
        {
            pGame->current = candidate;

            if( true == softDrop )
            {
                pGame->score += SOFT_DROP_POINTS;
            }
        }

        gameplay_UpdateGround( pGame, now, false );
    }
}