#include "gameplay.h"
#include "tetromino.h"

#include <stdio.h>
#include <stdlib.h>

#define TEST_SEED       ( 123u )
#define LOCK_DELAY_MS   ( 500u )
#define SOFT_DROP_MS    (  50u )
#define CHECK( condition ) do { \
    if( !( condition ) ) { \
        fprintf( stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition ); \
        exit( EXIT_FAILURE ); \
    } \
} while( 0 )

static void test_PiecesAndBags( void )
{
    TetrominoBag bag;
    tetromino_InitBag( &bag, TEST_SEED );

    for( int bagNumber = 0; bagNumber < 3; ++bagNumber )
    {
        bool seen[TETROMINO_TYPE_COUNT + 1] = { false };
        for( int i = 0; i < TETROMINO_TYPE_COUNT; ++i )
        {
            Tetromino piece;
            TetrominoType type = tetromino_Next( &bag );
            CHECK( type >= TETROMINO_I && type <= TETROMINO_Z );
            CHECK( false == seen[type] );
            seen[type] = true;
            tetromino_Init( &piece, type, 0, 0 );

            for( int rotation = 0; rotation < TETROMINO_ROTATION_COUNT; ++rotation )
            {
                int count = 0;
                piece.rotation = rotation;
                for( int y = 0; y < TETROMINO_SIZE; ++y )
                {
                    for( int x = 0; x < TETROMINO_SIZE; ++x )
                    {
                        count += tetromino_HasCell( &piece, x, y ) ? 1 : 0;
                    }
                }
                CHECK( count == TETROMINO_SIZE );
            }
        }
    }
}

static void check_SpawnInsideBoard( const Gameplay *pGame )
{
    CHECK( false == pGame->gameOver );
    for( int y = 0; y < TETROMINO_SIZE; ++y )
    {
        for( int x = 0; x < TETROMINO_SIZE; ++x )
        {
            if( true == tetromino_HasCell( &pGame->current, x, y ) )
            {
                CHECK( pGame->current.x + x >= 0 );
                CHECK( pGame->current.x + x < BOARD_WIDTH );
                CHECK( pGame->current.y + y >= 0 );
                CHECK( pGame->current.y + y < BOARD_HEIGHT );
            }
        }
    }
}

static void test_Spawn( void )
{
    Gameplay game;
    gameplay_Init( &game, TEST_SEED, 0 );
    check_SpawnInsideBoard( &game );

    for( TetrominoType type = TETROMINO_I; type <= TETROMINO_Z; ++type )
    {
        gameplay_Init( &game, TEST_SEED, 0 );
        tetromino_Init( &game.current, TETROMINO_O, 3, BOARD_HEIGHT - 2 );
        game.next = type;
        game.grounded = true;
        game.lockStart = 0;
        gameplay_Update( &game, LOCK_DELAY_MS, false );
        CHECK( type == game.current.type );
        check_SpawnInsideBoard( &game );
    }

    gameplay_Init( &game, TEST_SEED, 0 );
    tetromino_Init( &game.current, TETROMINO_O, 3, BOARD_HEIGHT - 2 );
    game.next = TETROMINO_O;
    game.board[0][4] = TETROMINO_J;
    game.grounded = true;
    game.lockStart = 0;
    gameplay_Update( &game, LOCK_DELAY_MS, false );
    CHECK( true == game.gameOver );
}

static void test_CollisionAndClearing( void )
{
    Board board;
    Tetromino piece;
    board_Init( &board );
    tetromino_Init( &piece, TETROMINO_O, -1, -1 );
    CHECK( true == board_CanPlace( &board, &piece ) );
    piece.x = -2;
    CHECK( false == board_CanPlace( &board, &piece ) );
    piece.x = 0;
    piece.y = BOARD_HEIGHT - 1;
    CHECK( false == board_CanPlace( &board, &piece ) );

    for( int x = 0; x < BOARD_WIDTH; ++x )
    {
        board[BOARD_HEIGHT - 1][x] = TETROMINO_I;
        board[BOARD_HEIGHT - 2][x] = TETROMINO_J;
    }
    board[BOARD_HEIGHT - 3][0] = TETROMINO_T;
    CHECK( 2 == board_ClearLines( &board ) );
    CHECK( TETROMINO_T == board[BOARD_HEIGHT - 1][0] );
    CHECK( TETROMINO_EMPTY == board[BOARD_HEIGHT - 2][0] );
}

static void test_WallKicks( void )
{
    Gameplay game;
    gameplay_Init( &game, TEST_SEED, 0 );
    tetromino_Init( &game.current, TETROMINO_T, -1, 2 );
    game.current.rotation = 1;
    CHECK( true == board_CanPlace( &game.board, &game.current ) );
    gameplay_Action( &game, GAMEPLAY_ROTATE_LEFT, 0 );
    CHECK( 0 == game.current.rotation );
    CHECK( 0 == game.current.x );

    tetromino_Init( &game.current, TETROMINO_I, -2, 2 );
    game.current.rotation = 1;
    CHECK( true == board_CanPlace( &game.board, &game.current ) );
    gameplay_Action( &game, GAMEPLAY_ROTATE_LEFT, 0 );
    CHECK( 0 == game.current.rotation );
    CHECK( 0 == game.current.x );
}

static void test_DropsAndLockDelay( void )
{
    Gameplay game;
    gameplay_Init( &game, TEST_SEED, 0 );
    tetromino_Init( &game.current, TETROMINO_O, 3, 0 );
    gameplay_Update( &game, 0, true );
    gameplay_Update( &game, SOFT_DROP_MS, true );
    CHECK( 1 == game.current.y );
    CHECK( 1 == game.score );

    gameplay_Action( &game, GAMEPLAY_SONIC_DROP, SOFT_DROP_MS );
    CHECK( BOARD_HEIGHT - 2 == game.current.y );
    CHECK( 35 == game.score );
    CHECK( true == game.grounded );
    gameplay_Update( &game, SOFT_DROP_MS + LOCK_DELAY_MS - 1, true );
    CHECK( TETROMINO_EMPTY == game.board[BOARD_HEIGHT - 1][4] );

    gameplay_Action( &game, GAMEPLAY_ROTATE_LEFT, SOFT_DROP_MS + LOCK_DELAY_MS - 1 );
    gameplay_Update( &game, SOFT_DROP_MS + LOCK_DELAY_MS, true );
    CHECK( TETROMINO_EMPTY == game.board[BOARD_HEIGHT - 1][4] );
    gameplay_Update( &game, SOFT_DROP_MS + LOCK_DELAY_MS * 2 - 1, true );
    CHECK( TETROMINO_O == game.board[BOARD_HEIGHT - 1][4] );
}

static void test_GravityAndBlockedMove( void )
{
    Gameplay game;
    gameplay_Init( &game, TEST_SEED, 0 );
    tetromino_Init( &game.current, TETROMINO_O, 3, 0 );
    gameplay_Update( &game, 999, false );
    CHECK( 0 == game.current.y );
    gameplay_Update( &game, 1000, false );
    CHECK( 1 == game.current.y );

    /* A blocked movement does not extend the lock delay. */
    tetromino_Init( &game.current, TETROMINO_O, -1, BOARD_HEIGHT - 2 );
    game.grounded = true;
    game.lockStart = 1000;
    gameplay_Action( &game, GAMEPLAY_LEFT, 1499 );
    gameplay_Update( &game, 1500, false );
    CHECK( TETROMINO_O == game.board[BOARD_HEIGHT - 1][0] );
}

static void test_ScoringAndTopOut( void )
{
    Gameplay game;
    gameplay_Init( &game, TEST_SEED, 0 );
    for( int x = 0; x < BOARD_WIDTH; ++x )
    {
        game.board[BOARD_HEIGHT - 1][x] = TETROMINO_J;
    }
    game.board[BOARD_HEIGHT - 1][4] = TETROMINO_EMPTY;
    game.board[BOARD_HEIGHT - 1][5] = TETROMINO_EMPTY;
    game.lines = 10;
    tetromino_Init( &game.current, TETROMINO_O, 3, BOARD_HEIGHT - 2 );
    game.grounded = true;
    game.lockStart = 0;
    gameplay_Update( &game, LOCK_DELAY_MS, false );
    CHECK( 80 == game.score );
    CHECK( 11 == game.lines );

    gameplay_Init( &game, TEST_SEED, 0 );
    tetromino_Init( &game.current, TETROMINO_O, 3, -1 );
    game.board[1][4] = TETROMINO_J;
    game.grounded = true;
    game.lockStart = 0;
    gameplay_Update( &game, LOCK_DELAY_MS, false );
    CHECK( true == game.gameOver );
    CHECK( TETROMINO_O == game.board[0][4] );
}

static void test_SessionMenusAndGravity( void )
{
    GameSession session;
    gameplay_InitSession( &session, TEST_SEED, 0 );
    CHECK( SESSION_START == session.state );
    int startY = session.game.current.y;
    gameplay_UpdateSession( &session, 5000, false );
    CHECK( startY == session.game.current.y );
    gameplay_SessionCommand( &session, SESSION_ESCAPE, TEST_SEED, 5000 );
    CHECK( SESSION_START == session.state );

    gameplay_SessionCommand( &session, SESSION_ENTER, TEST_SEED, 5000 );
    CHECK( SESSION_PLAYING == session.state );
    startY = session.game.current.y;
    gameplay_UpdateSession( &session, 5400, false );
    gameplay_SessionCommand( &session, SESSION_ESCAPE, TEST_SEED, 5400 );
    CHECK( SESSION_PAUSED == session.state );
    gameplay_UpdateSession( &session, 15400, false );
    CHECK( startY == session.game.current.y );
    gameplay_SessionCommand( &session, SESSION_ESCAPE, TEST_SEED, 15400 );
    gameplay_UpdateSession( &session, 15999, false );
    CHECK( startY == session.game.current.y );
    gameplay_UpdateSession( &session, 16000, false );
    CHECK( startY + 1 == session.game.current.y );

    session.game.score = 100;
    session.game.lines = 5;
    session.game.board[BOARD_HEIGHT - 1][0] = TETROMINO_I;
    gameplay_SessionCommand( &session, SESSION_ESCAPE, TEST_SEED, 16000 );
    gameplay_SessionCommand( &session, SESSION_ENTER, TEST_SEED, 17000 );
    CHECK( SESSION_PLAYING == session.state );
    CHECK( 0 == session.game.score );
    CHECK( 0 == session.game.lines );
    CHECK( TETROMINO_EMPTY == session.game.board[BOARD_HEIGHT - 1][0] );
    CHECK( 17000 == session.game.lastFall );

    session.game.gameOver = true;
    gameplay_SessionCommand( &session, SESSION_ESCAPE, TEST_SEED, 18000 );
    CHECK( SESSION_PAUSED == session.state );
    gameplay_SessionCommand( &session, SESSION_ENTER, TEST_SEED, 19000 );
    CHECK( SESSION_PLAYING == session.state );
    CHECK( false == session.game.gameOver );
}

static void test_PausedLockDelay( void )
{
    GameSession session;
    gameplay_InitSession( &session, TEST_SEED, 0 );
    gameplay_SessionCommand( &session, SESSION_ENTER, TEST_SEED, 0 );
    tetromino_Init( &session.game.current, TETROMINO_O, 3, BOARD_HEIGHT - 2 );
    session.game.grounded = true;
    session.game.lockStart = 0;
    gameplay_SessionCommand( &session, SESSION_ESCAPE, TEST_SEED, 200 );
    gameplay_UpdateSession( &session, 5200, false );
    CHECK( TETROMINO_EMPTY == session.game.board[BOARD_HEIGHT - 1][4] );
    gameplay_SessionCommand( &session, SESSION_ESCAPE, TEST_SEED, 5200 );
    gameplay_UpdateSession( &session, 5499, false );
    CHECK( TETROMINO_EMPTY == session.game.board[BOARD_HEIGHT - 1][4] );
    gameplay_UpdateSession( &session, 5500, false );
    CHECK( TETROMINO_O == session.game.board[BOARD_HEIGHT - 1][4] );
}

int main( void )
{
    test_PiecesAndBags();
    test_Spawn();
    test_CollisionAndClearing();
    test_WallKicks();
    test_DropsAndLockDelay();
    test_GravityAndBlockedMove();
    test_ScoringAndTopOut();
    test_SessionMenusAndGravity();
    test_PausedLockDelay();
    puts( "All gameplay tests passed." );
    return EXIT_SUCCESS;
}
