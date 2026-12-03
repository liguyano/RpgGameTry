#pragma once

// Owns the SDL initialization, scene loop, rendering and shutdown.
// The legacy feature modules still live in the implementation translation
// unit until their individual interfaces are extracted safely.
class GameApplication {
public:
    int run(int argc,char** argv);
};
