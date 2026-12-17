#ifndef INTERFACE_H
#define INTERFACE_H

#include "gameplay.h"

typedef enum
{
    INTERFACE_NONE,
    INTERFACE_QUIT,
    INTERFACE_LEFT,
    INTERFACE_RIGHT,
    INTERFACE_ROTATE_LEFT,
    INTERFACE_ROTATE_RIGHT,
    INTERFACE_SONIC_DROP
} InterfaceEvent;

bool interface_Init( void );
bool interface_PollEvent( InterfaceEvent *pEvent );
bool interface_SoftDrop( void );
bool interface_Render( const Gameplay *pGame, uint64_t frameMs );
uint64_t interface_Time( void );
void interface_Wait( void );
void interface_Shutdown( void );

#endif // INTERFACE_H
