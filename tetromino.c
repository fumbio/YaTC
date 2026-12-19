#include "tetromino.h"

#include <string.h>

#define NORMAL_ROTATION_SIZE (  3  )
#define RANDOM_FALLBACK_SEED (  1u )
#define RANDOM_SHIFT_LEFT_A  ( 13  )
#define RANDOM_SHIFT_RIGHT   ( 17  )
#define RANDOM_SHIFT_LEFT_B  (  5  )

#define TETROMINO_COLOR_SIZE ( TETROMINO_TYPE_COUNT + 1 )

/* Each string is the spawn orientation, read left-to-right and top-to-bottom. */
static const char *k_pSpawnCells[TETROMINO_TYPE_COUNT] =
{
    "...." "####" "...." "....", /* I */
    ".##." ".##." "...." "....", /* O */
    ".#.." "###." "...." "....", /* T */
    "#..." "###." "...." "....", /* J */
    "..#." "###." "...." "....", /* L */
    ".##." "##.." "...." "....", /* S */
    "##.." ".##." "...." "...."  /* Z */
};

/* Colors follow the conventional colors for I, O, T, J, L, S and Z. */
static const Color k_PieceColors[TETROMINO_COLOR_SIZE] =
{
    {   0, 240, 240 }, 
    { 240, 240,   0 }, 
    { 160,   0, 240 },
    {   0,   0, 240 }, 
    { 240, 160,   0 }, 
    {   0, 240,   0 }, 
    { 240,   0,   0 },
    { 128, 128, 128 }
};

void tetromino_Init( Tetromino *pTetromino, TetrominoType type, int x, int y )
{
    if( type > TETROMINO_EMPTY && type < TETROMINO_COUNT )
    {
        pTetromino->type     = type;
        pTetromino->pColor   = &k_PieceColors[type - TETROMINO_I];
        pTetromino->rotation = 0;
        pTetromino->x        = x;
        pTetromino->y        = y;
    }
}

bool tetromino_HasCell( const Tetromino *pTetromino, int x, int y )
{
    bool hasCell = false;
    int  previousX;
    int  size;

    if( x >= 0 && x < TETROMINO_SIZE && y >= 0 && y < TETROMINO_SIZE )
    {
        if( TETROMINO_O != pTetromino->type )
        {
            size = ( TETROMINO_I == pTetromino->type ) ? TETROMINO_SIZE : NORMAL_ROTATION_SIZE;
            if( x < size && y < size )
            {
                /* Transform the requested cell back to its position in the spawn shape. */
                for( int i = 0; i < pTetromino->rotation; ++i )
                {
                    previousX = y;

                    y = size - 1 - x;
                    x = previousX;
                }
            }
        }
        
        hasCell = '#' == k_pSpawnCells[pTetromino->type - TETROMINO_I][y * TETROMINO_SIZE + x];
    }

    return hasCell;
}

void tetromino_InitBag( TetrominoBag *pBag, uint32_t seed )
{
    if( NULL != pBag )
    {
        pBag->next = TETROMINO_TYPE_COUNT;
        pBag->randomState = ( 0 != seed ) ? seed : RANDOM_FALLBACK_SEED;
    }
}

TetrominoType tetromino_Next( TetrominoBag *pBag )
{
    int           j;
    uint32_t      random;
    TetrominoType temp;

    if( TETROMINO_TYPE_COUNT == pBag->next )
    {
        for( int i = 0; i < TETROMINO_TYPE_COUNT; ++i )
        {
            pBag->pieces[i] = ( TetrominoType )( TETROMINO_I + i );
        }

        /* Fisher-Yates shuffle: each bag contains exactly one of each piece. */
        for( int i = TETROMINO_TYPE_COUNT - 1; i > 0; --i )
        {
            random            = pBag->randomState;
            random           ^= random << RANDOM_SHIFT_LEFT_A;
            random           ^= random >> RANDOM_SHIFT_RIGHT;
            random           ^= random << RANDOM_SHIFT_LEFT_B;
            pBag->randomState = random;

            j = ( int ) ( random % ( uint32_t ) ( i + 1 ) );
            temp = pBag->pieces[i];
            pBag->pieces[i] = pBag->pieces[j];
            pBag->pieces[j] = temp;
        }

        pBag->next = 0;
    }
    
    return pBag->pieces[pBag->next++];
}

bool tetromino_ColorType( TetrominoType type, Color *pColor )
{
    bool         isOk = false;
    unsigned int index;

    if( NULL != pColor && ( type > TETROMINO_EMPTY && type < TETROMINO_COUNT || TETROMINO_GAME_OVER == type ) )
    {
        index = ( TETROMINO_GAME_OVER != type ) ? ( unsigned int )( type - TETROMINO_I ) : ( unsigned int ) ( TETROMINO_COLOR_SIZE - 1 );
        ( void ) memcpy( pColor, &k_PieceColors[index], sizeof( *pColor ) );
        isOk = true;
    }

    return isOk;
}