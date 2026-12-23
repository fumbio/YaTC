#ifndef INTERFACE_H
#define INTERFACE_H

#include "gameplay.h"

typedef enum
{
    INTERFACE_NONE,
    INTERFACE_QUIT,
    INTERFACE_ENTER,
    INTERFACE_ESCAPE,
    INTERFACE_NEXT_PALETTE,
    INTERFACE_PREV_PALETTE,
    INTERFACE_LEFT,
    INTERFACE_RIGHT,
    INTERFACE_ROTATE_LEFT,
    INTERFACE_ROTATE_RIGHT,
    INTERFACE_SONIC_DROP
} InterfaceEvent;

bool interface_Init( void );
bool interface_PollEvent( InterfaceEvent *pEvent );
bool interface_SoftDrop( void );
bool interface_Render( const GameSession *pSession );
uint64_t interface_Time( void );
void interface_Wait( void );
void interface_Shutdown( void );

#endif // INTERFACE_H
