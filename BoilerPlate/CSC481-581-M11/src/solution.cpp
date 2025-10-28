// main.cpp
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <iostream>
#include <cstdlib>
#include <ctime>
#include <vector>
#include <algorithm>
#include "EventManager.h"

const int WINDOW_WIDTH = 800;
const int WINDOW_HEIGHT = 600;
const float SPEED = 200.0f; 

const float MIN_WIDTH = 50.0f;
const float MIN_HEIGHT = 25.0f;
const float SCALE_FACTOR = 0.95f; // I am reducing the size in the solution

struct Logo {
    SDL_FRect rect;
    float vx;
    float vy;
    SDL_Color color;
    SDL_Texture* texture;
};

// Helper to get random color for logo
SDL_Color getRandomColor() { 
    SDL_Color c; c.r = rand() % 256; 
    c.g = rand() % 256; 
    c.b = rand() % 256; 
    c.a = 255; 
    return c; 
}

int main(int argc, char* argv[]) {
    srand(static_cast<unsigned int>(time(nullptr)));

    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL Init failed: " << SDL_GetError() << "\n";
        return -1;
    }

    SDL_Window* window = SDL_CreateWindow("DVD Logo Screensaver",
                                          WINDOW_WIDTH, WINDOW_HEIGHT,
                                          SDL_WINDOW_RESIZABLE);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);

    // Load texture
    SDL_Surface* surface = IMG_Load("../assets/dvd_logo.png");
    if (!surface) {
        std::cerr << "Failed to load image: " << SDL_GetError() << "\n";
        return -1;
    }
    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_DestroySurface(surface);

    // Vector of logos
    std::vector<Logo> logos;

    // Initial logo setup
    Logo logo;
    logo.rect = { 100, 100, 200, 100 };
    logo.vx = SPEED;
    logo.vy = SPEED;
    logo.color = getRandomColor();
    logo.texture = texture;
    SDL_SetTextureBlendMode(logo.texture, SDL_BLENDMODE_BLEND);
    SDL_SetTextureColorMod(logo.texture, logo.color.r, logo.color.g, logo.color.b);
    logos.push_back(logo);

    // Event Manager
    EventManager eventManager;

    // Subscribe to collision event
    eventManager.subscribe("CollisionEvent", [&]() {
        // eventManager.emit("ChangeColorEvent");
        eventManager.emit("SpawnLogoEvent");
    });

    // Subscribe to change color event
    eventManager.subscribe("ChangeColorEvent", [&]() {
        for (auto& l : logos) {
            l.color = getRandomColor();
            SDL_SetTextureColorMod(l.texture, l.color.r, l.color.g, l.color.b);
        }
    });

    // Subscribe to spawn logo event
    eventManager.subscribe("SpawnLogoEvent", [&]() {
        const Logo& lastLogo = logos.back();
        float newW = std::max(lastLogo.rect.w * SCALE_FACTOR, MIN_WIDTH);
        float newH = std::max(lastLogo.rect.h * SCALE_FACTOR, MIN_HEIGHT);
        Logo newLogo;
        newLogo.rect.w = newW;
        newLogo.rect.h = newH;
        newLogo.rect.x = (WINDOW_WIDTH - newW) / 2.0f;
        newLogo.rect.y = (WINDOW_HEIGHT - newH) / 2.0f;
        newLogo.vx = (SDL_randf() * 2.0f - 1.0f) * SPEED;  // Range: -SPEED to +SPEED
        newLogo.vy = (SDL_randf() * 2.0f - 1.0f) * SPEED;
        newLogo.color = getRandomColor();
        newLogo.texture = texture;
        
        SDL_SetTextureBlendMode(newLogo.texture, SDL_BLENDMODE_BLEND);
        SDL_SetTextureColorMod(newLogo.texture, newLogo.color.r, newLogo.color.g, newLogo.color.b);
        
        logos.push_back(newLogo);
    });
        
    bool running = true;
    Uint64 lastTime = SDL_GetTicks();

    while (running) {
        Uint64 currentTime = SDL_GetTicks();
        float deltaTime = (currentTime - lastTime) / 1000.0f;
        lastTime = currentTime;

        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) {
                running = false;
            }
        }

        // Move logos and check collision
        for (auto& l : logos) {
            l.rect.x += l.vx * deltaTime;
            l.rect.y += l.vy * deltaTime;

            bool collided = false;
            if (l.rect.x <= 0) {
                l.rect.x = 0;
                l.vx *= -1;
                collided = true;
            }
            if (l.rect.x + l.rect.w >= WINDOW_WIDTH) {
                l.rect.x = WINDOW_WIDTH - l.rect.w;
                l.vx *= -1;
                collided = true;
            }
            if (l.rect.y <= 0) {
                l.rect.y = 0;
                l.vy *= -1;
                collided = true;
            }
            if (l.rect.y + l.rect.h >= WINDOW_HEIGHT) {
                l.rect.y = WINDOW_HEIGHT - l.rect.h;
                l.vy *= -1;
                collided = true;
            }

            if (collided) {
                eventManager.emit("CollisionEvent");
            }
        }

        // Render
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        for (auto& l : logos) {
            SDL_SetTextureColorMod(l.texture, l.color.r, l.color.g, l.color.b);
            SDL_RenderTexture(renderer, l.texture, nullptr, &l.rect);
        }

        SDL_RenderPresent(renderer);
    }

    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}