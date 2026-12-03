#include "game_app.h"
#include <SDL3/SDL_main.h>

int main(int argc,char** argv){
    GameApplication app;
    return app.run(argc,argv);
}
