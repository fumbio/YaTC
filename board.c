#include "board.h"
#include "tetromino.h"

#include <string.h>

void board_Init( Board *pBoard )
{
    memset( *pBoard, TETROMINO_EMPTY, sizeof( *pBoard ) );
}

bool board_CanPlace( const Board *pBoard, const Tetromino *pTetromino )
{
    bool canPlace = true;
    int  boardX;
    int  boardY;

    for( int y = 0; y < TETROMINO_SIZE; ++y )
    {
        for( int x = 0; x < TETROMINO_SIZE; ++x )
        {
            if( true == tetromino_HasCell( pTetromino, x, y ) )
            {
                boardX = pTetromino->x + x;
                boardY = pTetromino->y + y;

                /* Cells above the visible board are allowed until the piece locks. */
                if( boardX < 0 || boardX >= BOARD_WIDTH || boardY >= BOARD_HEIGHT ||
                  ( boardY >= 0 && TETROMINO_EMPTY != ( *pBoard )[boardY][boardX] ) )
                {
                    canPlace = false;
                    break;
                }
            }
        }

        if( false == canPlace )
        {
            break;
        }
    }

    return canPlace;
}

bool board_Lock( Board *pBoard, const Tetromino *pTetromino )
{
    bool isInside = true;
    int  boardY;

    for( int y = 0; y < TETROMINO_SIZE; ++y )
    {
        for( int x = 0; x < TETROMINO_SIZE; ++x )
        {
            if( true == tetromino_HasCell( pTetromino, x, y ) )
            {
                boardY = pTetromino->y + y;

                if( boardY < 0 )
                {
                    isInside = false;
                }
                else
                {
                    ( *pBoard )[boardY][pTetromino->x + x] = pTetromino->type;
                }
            }
        }
    }

    return isInside;
}

int board_ClearLines( Board *pBoard )
{
    bool isFull;
    int  cleared = 0;
    int  target = BOARD_HEIGHT - 1;

    /* Copy surviving rows downward, including rows above multiple clears. */
    for( int y = BOARD_HEIGHT - 1; y >= 0; --y )
    {
        isFull = true;

        for( int x = 0; x < BOARD_WIDTH; ++x )
        {
            if( TETROMINO_EMPTY == ( *pBoard )[y][x] )
            {
                isFull = false;
                break;
            }
        }

        if( true == isFull )
        {
            ++cleared;
        }
        else
        {
            if( target != y )
            {
                memcpy( ( *pBoard )[target], ( *pBoard )[y], sizeof( ( *pBoard )[y] ) );
            }
            --target;
        }
    }

    while( target >= 0 )
    {
        memset( ( *pBoard )[target], TETROMINO_EMPTY, sizeof( ( *pBoard )[0] ) );
        --target;
    }

    return cleared;
}