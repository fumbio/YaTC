#include "gameplay.h"
#include "interface.h"

int main( int argc, char *argv[] )
{
    ( void ) argc;
    ( void ) argv;

    int result = 1;

    if ( true == interface_Init() ) 
    {
        gameplay_RunLoop();
        interface_Shutdown();
        result = 0;
    }

    return result;
}
