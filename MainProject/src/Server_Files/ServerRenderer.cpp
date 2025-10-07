// this file was restructred from a file that had major AI assistance

#include "ServerRenderer.h"
#include "../Config.h"
#include <algorithm>
#include <iostream>

int ServerRenderer::WindowHeight = 1080;
int ServerRenderer::WindowWidth = 1920;

ServerRenderer::ServerRenderer()
    : window(nullptr), renderer(nullptr), currentMode(0) {}

ServerRenderer::~ServerRenderer() { cleanup(); }

ServerRenderer &ServerRenderer::getInstance() {
    static ServerRenderer instance;
    return instance;
}

void ServerRenderer::ServerInit() {
    SDL_Surface *dummy = SDL_CreateSurface(1, 1, SDL_PIXELFORMAT_ARGB32);
    // Adjust width, height, and pixel format as needed.
    renderer = SDL_CreateSoftwareRenderer(dummy);
    currentMode = (currentMode + 1) % 2;

    int numDisplays;
    GridPair windowSize = Config::getInstance().getWindowSize();

    // TODO: Make this machine agnostic
    WindowWidth = 1920;
    WindowHeight = 1080;
}

void ServerRenderer::cleanup() {
    if (renderer) {
        SDL_DestroyRenderer(renderer);
        renderer = nullptr;
    }
    if (window) {
        SDL_DestroyWindow(window);
        window = nullptr;
    }
}