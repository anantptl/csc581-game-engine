#include <SDL3/SDL.h>
#include <iostream>
#include "EventManager.h" 
EventManager eventManager; // Modify the event Manager inside EventManager.h


void onPlayerDamaged() {
    static int callCount = 0;
    if (callCount < 20) {
        std::cout << "  [Player] Ouch! I've been hit!\n";
        std::cout << "  [Player] I'm reflecting the damage back to the enemy!\n";
        callCount++;
    }

    // TODO: Change this from 'emit' to 'queueEvent'
    // This will fix the stack overflow crash!
    eventManager.queueEvent("EnemyDamaged"); 
}

void onEnemyDamaged() {
    static int callCount = 0;
    if (callCount < 20) {
         std::cout << "  [Enemy] Arrg! I've been hit!\n";
         std::cout << "  [Enemy] I'm striking the player back!\n";
         callCount++;
    }

    // TODO: Change this from 'emit' to 'queueEvent' as well
    eventManager.queueEvent("PlayerDamaged"); 
}


int main(int argc, char* argv[]) {
    // SDL Init, Window, and Renderer setup.
    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window* window = SDL_CreateWindow("Queued Events (Assignment)", 800, 600, 0);
    SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);

    // Event subscription
    std::cout << "Setting up recursive event handlers...\n";
    eventManager.subscribe("PlayerDamaged", onPlayerDamaged);
    eventManager.subscribe("EnemyDamaged", onEnemyDamaged);

    std::cout << "********************************************************\n";
    std::cout << "Setup complete. Press SPACE to trigger events.\n";
    std::cout << "Press Q to quit.\n";
    std::cout << "********************************************************\n";

    bool running = true;
    SDL_Event event;

    // Main Loop
    while (running) {
        
        // Event Polling (Input)
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
            
            if (event.type == SDL_EVENT_KEY_DOWN) {
                if (event.key.key == SDLK_Q) {
                    running = false;
                }
                
                if (event.key.key == SDLK_SPACE) {
                    std::cout << "\n--- SPACEBAR PRESSED ---\n";
                    
                    // TODO: Change this from 'emit' to 'queueEvent'
                    eventManager.queueEvent("PlayerDamaged"); 
                }
            }
        }

        // Event Processing (Logic)
        
        // TODO: Add a call to your new 'processEvents' function here.
        // This will process all the events that were queued up till this point
        // (eventManager.processEvents();)
        eventManager.processEvents();

        // Rendering 
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        SDL_RenderPresent(renderer);
    }

    // Cleanup
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}