#include "interface.h"

#include <inttypes.h>
#include <stdio.h>
#include <SDL3/SDL.h>

#define WINDOW_TITLE          "Tetris"
#define WINDOW_WIDTH          (                                640    )
#define WINDOW_HEIGHT         (                                720    )
#define CELL_SIZE             (                                 32    )
#define BOARD_LEFT            (                                 32    )
#define BOARD_TOP             (                                 32    )
#define BORDER_WIDTH          (                                  3    )
#define CELL_GAP              (                                  1    )
#define INFO_LEFT             (                                395    )
#define INFO_TOP              (                                 48    )
#define INFO_LINE_HEIGHT      (                                 32    )
#define PREVIEW_TOP           (                                180    )
#define GAME_OVER_TOP         (                                400    )
#define TEXT_SCALE            (                                  2.0f )
#define DEBUG_GLYPH_WIDTH     (                                  8.0f )
#define DEBUG_GLYPH_HEIGHT    (                                  8    )
#define INFO_RIGHT_MARGIN     (                                 16    )
#define TEXT_BUFFER_SIZE      (                                 64    )
#define TEXT_TEXTURE_WIDTH    ( TEXT_BUFFER_SIZE * DEBUG_GLYPH_HEIGHT )
#define COLOR_TRANSPARENT     (                                 0    )
#define FRAME_DELAY_MS        (                                16    )
#define COLOR_OPAQUE          (                               255    )
#define BACKGROUND_RED        (                                25    )
#define BACKGROUND_GREEN      (                                28    )
#define BACKGROUND_BLUE       (                                35    )
#define BOARD_BACKGROUND      (                                10    )

typedef struct
{
    Uint8 red;
    Uint8 green;
    Uint8 blue;
} Color;

/* Colors follow the conventional colors for I, O, T, J, L, S and Z. */
static const Color m_PieceColors[TETROMINO_TYPE_COUNT + 1] =
{
    {   0,   0,   0 },
    {   0, 240, 240 }, 
    { 240, 240,   0 }, 
    { 160,   0, 240 },
    {   0,   0, 240 }, 
    { 240, 160,   0 }, 
    {   0, 240,   0 }, 
    { 240,   0,   0 }
};

static SDL_Window   *m_pWindow;
static SDL_Renderer *m_pRenderer;
static SDL_Texture  *m_pTextTexture;

bool interface_Init( void )
{
    bool isOk = false;

    do
    {
        if( false == SDL_Init( SDL_INIT_VIDEO ) )
        {
            fprintf( stderr, "SDL initialization failed: %s\n", SDL_GetError() );
            break;
        }

        if( false == SDL_CreateWindowAndRenderer( WINDOW_TITLE, WINDOW_WIDTH, WINDOW_HEIGHT,
                                                  SDL_WINDOW_RESIZABLE, &m_pWindow, &m_pRenderer ) )
        {
            fprintf( stderr, "Window creation failed: %s\n", SDL_GetError() );
            SDL_Quit();
            break;
        }

        /* A fixed logical canvas scales the board and text together when resized. */
        if( false == SDL_SetRenderLogicalPresentation( m_pRenderer, WINDOW_WIDTH, WINDOW_HEIGHT,
                                                        SDL_LOGICAL_PRESENTATION_LETTERBOX ) )
        {
            fprintf( stderr, "Unable to set rendering scale: %s\n", SDL_GetError() );
            interface_Shutdown();
            break;
        }

        m_pTextTexture = SDL_CreateTexture( m_pRenderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET,
                                            TEXT_TEXTURE_WIDTH, DEBUG_GLYPH_HEIGHT );
        if( NULL == m_pTextTexture || false == SDL_SetTextureBlendMode( m_pTextTexture, SDL_BLENDMODE_BLEND ) )
        {
            fprintf( stderr, "Unable to initialize text rendering: %s\n", SDL_GetError() );
            interface_Shutdown();
            break;
        }

        isOk = true;
    } while( 0 );
    return isOk;
}

bool interface_PollEvent( InterfaceEvent *pEvent )
{
    bool      isEvent;
    SDL_Event event;

    isEvent = SDL_PollEvent( &event );
    if( true == isEvent )
    {
        *pEvent = INTERFACE_NONE;
        if( SDL_EVENT_QUIT == event.type )
        {
            *pEvent = INTERFACE_QUIT;
        }
        else if( SDL_EVENT_KEY_DOWN == event.type )
        {
            switch( event.key.scancode )
            {
                case SDL_SCANCODE_ESCAPE: { *pEvent = INTERFACE_QUIT;  break; }
                case SDL_SCANCODE_LEFT  : { *pEvent = INTERFACE_LEFT;  break; }
                case SDL_SCANCODE_RIGHT : { *pEvent = INTERFACE_RIGHT; break; }

                case SDL_SCANCODE_UP:
                case SDL_SCANCODE_X:
                {   
                    if( false == event.key.repeat ) { *pEvent = INTERFACE_ROTATE_RIGHT; }
                    break;
                }

                case SDL_SCANCODE_Z:
                {
                    if( false == event.key.repeat ) { *pEvent = INTERFACE_ROTATE_LEFT; }
                    break;
                }

                case SDL_SCANCODE_SPACE:
                {
                    if( false == event.key.repeat ) { *pEvent = INTERFACE_SONIC_DROP; }
                    break;
                }

                default: break;
            }
        }
    }
    return isEvent;
}

bool interface_SoftDrop( void )
{
    bool        isSoftDropping;
    const bool *pKeys;

    pKeys          = SDL_GetKeyboardState( NULL );
    isSoftDropping = pKeys[SDL_SCANCODE_DOWN];

    return isSoftDropping;
}

static bool interface_DrawCell( TetrominoType type, int x, int y )
{
    bool         isOk;
    const Color *pColor = &m_PieceColors[type];
    SDL_FRect    rect =
    {
        (float)( x + CELL_GAP ), (float)( y + CELL_GAP ),
        (float)( CELL_SIZE - CELL_GAP * 2 ), (float)( CELL_SIZE - CELL_GAP * 2 )
    };

    isOk = SDL_SetRenderDrawColor( m_pRenderer, pColor->red, pColor->green, pColor->blue, COLOR_OPAQUE ) &&
           SDL_RenderFillRect( m_pRenderer, &rect );

    return isOk;
}

static bool interface_DrawTetromino( const Tetromino *pPiece, int left, int top, bool clipAbove )
{
    bool isOk = true;

    for( int y = 0; y < TETROMINO_SIZE; ++y )
    {
        for( int x = 0; x < TETROMINO_SIZE; ++x )
        {
            if( true == tetromino_HasCell( pPiece, x, y ) && ( false == clipAbove || pPiece->y + y >= 0 ) )
            {
                if( false == interface_DrawCell( pPiece->type, left + ( pPiece->x + x ) * CELL_SIZE,
                                                top + ( pPiece->y + y ) * CELL_SIZE ) )
                {
                    isOk = false;
                    break;
                }
            }
        }

        if( false == isOk )
        {
            break;
        }
    }

    return isOk;
}

static bool interface_DrawBoard( const Gameplay *pGame )
{
    bool          isDrawable   = true;
    TetrominoType type;
    SDL_FRect     background   = { BOARD_LEFT                          , BOARD_TOP, BOARD_WIDTH * CELL_SIZE, BOARD_HEIGHT * CELL_SIZE };
    SDL_FRect     leftBorder   = { BOARD_LEFT - BORDER_WIDTH           , BOARD_TOP, BORDER_WIDTH, BOARD_HEIGHT * CELL_SIZE + BORDER_WIDTH };
    SDL_FRect     rightBorder  = { BOARD_LEFT + BOARD_WIDTH * CELL_SIZE, BOARD_TOP, BORDER_WIDTH, BOARD_HEIGHT * CELL_SIZE + BORDER_WIDTH };
    SDL_FRect     bottomBorder = { BOARD_LEFT - BORDER_WIDTH, BOARD_TOP + BOARD_HEIGHT * CELL_SIZE,
                               BOARD_WIDTH * CELL_SIZE + BORDER_WIDTH * 2, BORDER_WIDTH };

    if( false == SDL_SetRenderDrawColor( m_pRenderer, BOARD_BACKGROUND, BOARD_BACKGROUND, BOARD_BACKGROUND, COLOR_OPAQUE ) ||
        false == SDL_RenderFillRect( m_pRenderer, &background ) ||
        false == SDL_SetRenderDrawColor( m_pRenderer, COLOR_OPAQUE, COLOR_OPAQUE, COLOR_OPAQUE, COLOR_OPAQUE ) ||
        false == SDL_RenderFillRect( m_pRenderer, &leftBorder ) ||
        false == SDL_RenderFillRect( m_pRenderer, &rightBorder ) ||
        false == SDL_RenderFillRect( m_pRenderer, &bottomBorder ) )
    {
        isDrawable = false;
    }

    if( true == isDrawable )
    {
        for( int y = 0; y < BOARD_HEIGHT; ++y )
        {
            for( int x = 0; x < BOARD_WIDTH; ++x )
            {
                type = pGame->board[y][x];
                if( TETROMINO_EMPTY != type &&
                    false == interface_DrawCell( type, BOARD_LEFT + x * CELL_SIZE, BOARD_TOP + y * CELL_SIZE ) )
                {
                    isDrawable = false;
                    break;
                }
            }

            if( false == isDrawable )
            {
                break;
            }
        }

        if( true == isDrawable )
        {
            isDrawable = pGame->gameOver || interface_DrawTetromino( &pGame->current, BOARD_LEFT, BOARD_TOP, true );
        }
    }

    return isDrawable;
}

static bool interface_DrawText( const char *pText, int x, int y, float scale, Color color )
{
    bool      isOk;
    float     width       = ( float ) SDL_strlen( pText ) * DEBUG_GLYPH_WIDTH;
    SDL_FRect source      = { 0, 0, width, DEBUG_GLYPH_HEIGHT };
    SDL_FRect destination = { ( float ) x, ( float ) y, width * scale, DEBUG_GLYPH_HEIGHT * scale };

    /* Scale a text texture, not the renderer, so logical window scaling is preserved. */
    isOk = SDL_SetRenderTarget( m_pRenderer, m_pTextTexture );
    if( true == isOk )
    {
        isOk = SDL_SetRenderDrawColor( m_pRenderer, 0, 0, 0, COLOR_TRANSPARENT ) &&
               SDL_RenderClear( m_pRenderer ) &&
               SDL_SetRenderDrawColor( m_pRenderer, color.red, color.green, color.blue, COLOR_OPAQUE ) &&
               SDL_RenderDebugText( m_pRenderer, 0, 0, pText );

        /* Must be done separately to ensure the window render target is reset even if drawing fails. */
        if( true == SDL_SetRenderTarget( m_pRenderer, NULL ) )
        {
            isOk = isOk && SDL_RenderTexture( m_pRenderer, m_pTextTexture, &source, &destination );
        }
        else
        {
            isOk = false;
        }
    }

    return isOk;
}

static bool interface_DrawInfo( const Gameplay *pGame, uint64_t frameMs )
{
    bool        isOk = false;
    char        scoreText[TEXT_BUFFER_SIZE];
    char        frameText[TEXT_BUFFER_SIZE];
    float       scoreScale;
    float       scoreWidth;
    float       availableWidth;
    Tetromino   preview;
    const Color white = { COLOR_OPAQUE, COLOR_OPAQUE, COLOR_OPAQUE };
    const Color red   = { COLOR_OPAQUE,            0,            0 };

    tetromino_Init( &preview, pGame->next, 0, 0 );
    snprintf( scoreText, sizeof( scoreText ), "SCORE: %" PRIu64, pGame->score );
    snprintf( frameText, sizeof( frameText ), "FRAME: %" PRIu64 " MS", frameMs );

    /* Fit long scores without changing the layout of the rest of the panel. */
    scoreScale     = TEXT_SCALE;
    scoreWidth     = ( float ) SDL_strlen( scoreText ) * DEBUG_GLYPH_WIDTH * scoreScale;
    availableWidth = WINDOW_WIDTH - INFO_LEFT - INFO_RIGHT_MARGIN;

    if( scoreWidth > availableWidth )
    {
        scoreScale *= availableWidth / scoreWidth;
    }

    if( true == interface_DrawTetromino( &preview , INFO_LEFT, PREVIEW_TOP                   , false             ) &&
        true == interface_DrawText     ( scoreText, INFO_LEFT, INFO_TOP                      , scoreScale, white ) &&
        true == interface_DrawText     ( frameText, INFO_LEFT, INFO_TOP + INFO_LINE_HEIGHT   , TEXT_SCALE, white ) &&
        true == interface_DrawText     ( "NEXT:"  , INFO_LEFT, PREVIEW_TOP - INFO_LINE_HEIGHT, TEXT_SCALE, white )    )
    {
        if( false == pGame->gameOver                                                               ||
            true  == interface_DrawText( "GAME OVER!", INFO_LEFT, GAME_OVER_TOP, TEXT_SCALE, red )    )
        {
            isOk = true;
        }
    }

    return isOk;
}

bool interface_Render( const Gameplay *pGame, uint64_t frameMs )
{
    bool isOk = true;
    
    if( false == SDL_SetRenderDrawColor( m_pRenderer, BACKGROUND_RED, BACKGROUND_GREEN, BACKGROUND_BLUE, COLOR_OPAQUE ) ||
        false == SDL_RenderClear( m_pRenderer ) ||
        false == interface_DrawBoard( pGame ) ||
        false == interface_DrawInfo( pGame, frameMs ) ||
        false == SDL_RenderPresent( m_pRenderer ) )
    {
        fprintf( stderr, "Rendering failed: %s\n", SDL_GetError() );
        isOk = false;
    }

    return isOk;
}

uint64_t interface_Time( void )
{
    return SDL_GetTicks();
}

void interface_Wait( void )
{
    SDL_Delay( FRAME_DELAY_MS );
}

void interface_Shutdown( void )
{
    SDL_DestroyTexture( m_pTextTexture );
    SDL_DestroyRenderer( m_pRenderer );
    SDL_DestroyWindow( m_pWindow );
    SDL_Quit();
}
