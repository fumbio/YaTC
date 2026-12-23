#include "interface.h"
#include "tetromino.h"

#include <inttypes.h>
#include <stdio.h>
#include <SDL3/SDL.h>

#define WINDOW_TITLE          "YaTC (Yet another Tetris Clone)"
#define WINDOW_WIDTH          (                                760    )
#define WINDOW_HEIGHT         (                                720    )
#define CELL_SIZE             (                                 32    )
#define BOARD_LEFT            (                                 32    )
#define BOARD_TOP             (                                 32    )
#define BORDER_WIDTH          (                                  3    )
#define CELL_GAP              (                                  1    )
#define INFO_LEFT             (                                395    )
#define INFO_TOP              (                                 48    )
#define INFO_LINE_HEIGHT      (                                 32    )
#define PREVIEW_TOP           (                                244    )
#define GAME_OVER_TOP         (                                400    )
#define CMD_INFO_TOP          (                                496    )
#define TEXT_SCALE            (                                  2.0f )
#define DEBUG_GLYPH_WIDTH     (                                  8.0f )
#define DEBUG_GLYPH_HEIGHT    (                                  8    )
#define INFO_RIGHT_MARGIN     (                                 16    )
#define TEXT_BUFFER_SIZE      (                                 64    )
#define TEXT_TEXTURE_WIDTH    ( TEXT_BUFFER_SIZE * DEBUG_GLYPH_HEIGHT )
#define COLOR_TRANSPARENT     (                                  0    )
#define FRAME_DELAY_MS        (                                 16    )
#define COLOR_OPAQUE          (                                255    )

static SDL_Window   *m_pWindow;
static SDL_Renderer *m_pRenderer;
static SDL_Texture  *m_pTextTexture;

static const Color k_White = { COLOR_OPAQUE, COLOR_OPAQUE, COLOR_OPAQUE };
static const Color k_Red   = { COLOR_OPAQUE, 0, 0 };

static bool  interface_DrawCell( const Color *pColor, int x, int y );
static bool  interface_DrawTetromino( const Tetromino *pPiece, int left, int top, bool clipAbove );
static bool  interface_DrawBoard( const GameSession *pSession );
static bool  interface_DrawText( const char *pText, int x, int y, float scale, const Color *pColor );
static bool  interface_DrawInfo( const GameSession *pSession );
static bool  interface_DrawPausedSession( const GameSession *pSession );
static bool  interface_DrawCommandInfo( const GameSession *pSession );
static float interface_TextScale( const char *text, const float maxWidth );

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
        if( NULL == m_pTextTexture || 
            false == SDL_SetTextureBlendMode( m_pTextTexture, SDL_BLENDMODE_BLEND ) ||
            false == SDL_SetTextureScaleMode( m_pTextTexture, SDL_SCALEMODE_NEAREST ) )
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
                case SDL_SCANCODE_LEFT : { *pEvent = INTERFACE_LEFT;  break; }
                case SDL_SCANCODE_RIGHT: { *pEvent = INTERFACE_RIGHT; break; }

                case SDL_SCANCODE_M:
                {
                    if( false == event.key.repeat ) { *pEvent = INTERFACE_NEXT_PALETTE; }
                    break;
                }

                case SDL_SCANCODE_N:
                {
                    if( false == event.key.repeat ) { *pEvent = INTERFACE_PREV_PALETTE; }
                    break;
                }

                case SDL_SCANCODE_ESCAPE:
                {
                    if( false == event.key.repeat ) { *pEvent = INTERFACE_ESCAPE; }
                    break;
                }
                case SDL_SCANCODE_RETURN  :
                case SDL_SCANCODE_KP_ENTER:
                {
                    if( false == event.key.repeat ) { *pEvent = INTERFACE_ENTER; }
                    break;
                }

                case SDL_SCANCODE_UP:
                case SDL_SCANCODE_X :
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

                default: 
                {
                    break;
                }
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

bool interface_Render( const GameSession *pSession )
{
    bool isOk = true;
    
    if( false == SDL_SetRenderDrawColor( m_pRenderer, 0, 0, 0, COLOR_OPAQUE ) ||
        false == SDL_RenderClear( m_pRenderer ) ||
        false == interface_DrawBoard( pSession ) ||
        false == interface_DrawInfo( pSession ) ||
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

static bool interface_DrawCell( const Color *pColor, int x, int y )
{
    bool      isOk;
    SDL_FRect rect =
    {
        ( float ) ( x + CELL_GAP ), ( float ) ( y + CELL_GAP ),
        ( float ) ( CELL_SIZE - CELL_GAP * 2 ), ( float ) ( CELL_SIZE - CELL_GAP * 2 )
    };

    isOk = SDL_SetRenderDrawColor( m_pRenderer, pColor->red, pColor->green, pColor->blue, COLOR_OPAQUE ) &&
           SDL_RenderFillRect( m_pRenderer, &rect );

    return isOk;
}

static bool interface_DrawTetromino( const Tetromino *pPiece, int left, int top, bool clipAbove )
{
    bool  isOk = true;
    Color color;

    for( int y = 0; y < TETROMINO_SIZE; ++y )
    {
        for( int x = 0; x < TETROMINO_SIZE; ++x )
        {
            if( true == tetromino_HasCell( pPiece, x, y ) && ( false == clipAbove || pPiece->y + y >= 0 ) )
            {
                if( false == tetromino_ColorType( pPiece->type, &color ) ||
                    false == interface_DrawCell( &color, left + ( pPiece->x + x ) * CELL_SIZE,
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

static bool interface_DrawBoard( const GameSession *pSession )
{
    bool            isDrawable   = true;
    const Gameplay *pGame      = &pSession->game;
    Color           color;
    TetrominoType   type;
    SDL_FRect       background   = { BOARD_LEFT                          , BOARD_TOP                           , BOARD_WIDTH * CELL_SIZE                   , BOARD_HEIGHT * CELL_SIZE                };
    SDL_FRect       leftBorder   = { BOARD_LEFT - BORDER_WIDTH           , BOARD_TOP                           , BORDER_WIDTH                              , BOARD_HEIGHT * CELL_SIZE + BORDER_WIDTH };
    SDL_FRect       rightBorder  = { BOARD_LEFT + BOARD_WIDTH * CELL_SIZE, BOARD_TOP                           , BORDER_WIDTH                              , BOARD_HEIGHT * CELL_SIZE + BORDER_WIDTH };
    SDL_FRect       bottomBorder = { BOARD_LEFT - BORDER_WIDTH           , BOARD_TOP + BOARD_HEIGHT * CELL_SIZE, BOARD_WIDTH * CELL_SIZE + BORDER_WIDTH * 2, BORDER_WIDTH                            };

    if( false == SDL_SetRenderDrawColor( m_pRenderer, 0, 0, 0, COLOR_OPAQUE ) ||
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
                if( TETROMINO_EMPTY != type )
                {
                    if( SESSION_GAME_OVER == pSession->state )
                    {
                        type = TETROMINO_GAME_OVER;
                    }

                    if( false == tetromino_ColorType( type, &color ) ||
                        false == interface_DrawCell( &color, BOARD_LEFT + x * CELL_SIZE, BOARD_TOP + y * CELL_SIZE ) )
                    {
                        isDrawable = false;
                        break;
                    }
                }
            }

            if( false == isDrawable )
            {
                break;
            }
        }

        if( true == isDrawable )
        {
            isDrawable = SESSION_START == pSession->state || interface_DrawTetromino( &pGame->current, BOARD_LEFT, BOARD_TOP, true );
        }
    }

    return isDrawable;
}

static bool interface_DrawText( const char *pText, int x, int y, float scale, const Color *pColor )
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
               SDL_SetRenderDrawColor( m_pRenderer, pColor->red, pColor->green, pColor->blue, COLOR_OPAQUE ) &&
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

static bool interface_DrawInfo( const GameSession *pSession )
{
    bool            isOk       = false;
    char            scoreText  [TEXT_BUFFER_SIZE];
    char            linesText  [TEXT_BUFFER_SIZE];
    char            levelText  [TEXT_BUFFER_SIZE];
    char            paletteName[TEXT_BUFFER_SIZE];
    float           scoreScale;
    float           linesScale;
    float           levelScale;
    float           paletteNameScale;
    float           availableWidth;
    Tetromino       preview;
    const Gameplay *pGame      = &pSession->game;

    tetromino_Init( &preview, pGame->next, 0, 0 );
    snprintf( scoreText  , sizeof( scoreText )  , "SCORE: %llu", pGame->score                    );
    snprintf( linesText  , sizeof( linesText )  , "LINES: %u"  , pGame->lines                    );
    snprintf( levelText  , sizeof( levelText )  , "LEVEL: %u"  , LEVEL_NUM( *pGame )             );
    snprintf( paletteName, sizeof( paletteName ), "PALETTE: %s", tetromino_GetColorPaletteName() );

    availableWidth = WINDOW_WIDTH - INFO_LEFT - INFO_RIGHT_MARGIN;

    scoreScale       = interface_TextScale( scoreText  , availableWidth );
    linesScale       = interface_TextScale( linesText  , availableWidth );
    levelScale       = interface_TextScale( levelText  , availableWidth );
    paletteNameScale = interface_TextScale( paletteName, availableWidth );

    if( true == interface_DrawText( scoreText  , INFO_LEFT, INFO_TOP, scoreScale, &k_White ) &&
        true == interface_DrawText( linesText  , INFO_LEFT, INFO_TOP + INFO_LINE_HEIGHT, linesScale, &k_White ) &&
        true == interface_DrawText( levelText  , INFO_LEFT, INFO_TOP + 2 * INFO_LINE_HEIGHT, levelScale, &k_White ) &&
        true == interface_DrawText( paletteName, INFO_LEFT, INFO_TOP + 3 * INFO_LINE_HEIGHT, paletteNameScale, &k_White ) )
    {
        isOk = true;
        if( SESSION_START == pSession->state )
        {
            isOk = interface_DrawText( "Press Enter", INFO_LEFT, PREVIEW_TOP, TEXT_SCALE, &k_White ) &&
                   interface_DrawText( "key to start", INFO_LEFT, PREVIEW_TOP + INFO_LINE_HEIGHT, TEXT_SCALE, &k_White );
        }
        else
        {
            isOk = interface_DrawTetromino( &preview, INFO_LEFT, PREVIEW_TOP, false ) &&
                   interface_DrawText( "NEXT:", INFO_LEFT, PREVIEW_TOP - INFO_LINE_HEIGHT, TEXT_SCALE, &k_White );
            if( true == isOk )
            {
                isOk = interface_DrawPausedSession( pSession ) && 
                       interface_DrawCommandInfo  ( pSession );
            }
        }
    }

    return isOk;
}

static bool interface_DrawPausedSession( const GameSession *pSession )
{
    bool isOk  = true;
    int  line  = 0;

    if( SESSION_GAME_OVER == pSession->state || SESSION_PAUSED == pSession->state )
    {
        if( SESSION_GAME_OVER == pSession->state )
        {
            isOk = interface_DrawText( "GAME OVER!", INFO_LEFT, GAME_OVER_TOP + ( line++ ) * INFO_LINE_HEIGHT, TEXT_SCALE, &k_Red );
        }
        else
        {
            isOk = interface_DrawText( "PAUSED", INFO_LEFT, GAME_OVER_TOP + ( line++ ) * INFO_LINE_HEIGHT, TEXT_SCALE, &k_White );
        }

        if( true == isOk )
        {
            isOk = interface_DrawText( "Enter: restart", INFO_LEFT, GAME_OVER_TOP + ( line++ ) * INFO_LINE_HEIGHT, TEXT_SCALE, &k_White );
        }
    }

    return isOk;
}

static bool interface_DrawCommandInfo( const GameSession *pSession )
{
    bool isOk;
    int  line = 0;

    isOk = interface_DrawText( ( pSession->state != SESSION_PAUSED ) ? "Esc: pause" : "Esc: resume", INFO_LEFT, CMD_INFO_TOP + ( line++ ) * INFO_LINE_HEIGHT, TEXT_SCALE, &k_White ) &&
           interface_DrawText( "Left / Right: move", INFO_LEFT, CMD_INFO_TOP + ( line++ ) * INFO_LINE_HEIGHT, TEXT_SCALE, &k_White ) &&
           interface_DrawText( "Down: soft drop", INFO_LEFT, CMD_INFO_TOP + ( line++ ) * INFO_LINE_HEIGHT, TEXT_SCALE, &k_White ) &&
           interface_DrawText( "Up / X: rotate CW", INFO_LEFT, CMD_INFO_TOP + ( line++ ) * INFO_LINE_HEIGHT, TEXT_SCALE, &k_White ) &&
           interface_DrawText( "Z: rotate CCW", INFO_LEFT, CMD_INFO_TOP + ( line++ ) * INFO_LINE_HEIGHT, TEXT_SCALE, &k_White ) &&
           interface_DrawText( "Space: sonic drop", INFO_LEFT, CMD_INFO_TOP + ( line++ ) * INFO_LINE_HEIGHT, TEXT_SCALE, &k_White );

    return isOk;
}

static float interface_TextScale( const char *text, const float maxWidth )
{
    float width;
    float scale = TEXT_SCALE;
    
    /* Fit long text without changing the layout of the rest of the panel. */
    width = ( float ) SDL_strlen( text ) * DEBUG_GLYPH_WIDTH * scale;
    if( width > maxWidth )
    {
        scale *= maxWidth / width;
    }

    return scale;
}