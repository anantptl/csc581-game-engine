#include <SDL3/SDL.h>
#include <iostream>
#include "EventManagerWithQueue.h" 

// Global event manager
EventManagerQueued eventManager; 
SDL_Renderer* renderer = nullptr;

// Define Handlers

void onPlayerDamaged() {
    // Limiting the console logs 
    static int callCount = 0;
    if (callCount < 20) {
        std::cout << "  [Player] Enemy has hit me\n";
        std::cout << "  [Player] Reflecting the damage back to the enemy!\n";
        callCount++;
    }
    
    // This adds "EnemyDamaged" to the back of the queue.
    // It will be processed later, after this handler finishes.
    eventManager.queueEvent("EnemyDamaged");
}

void onEnemyDamaged() {
    // Limiting the console logs 
    static int callCount = 0;
    if (callCount < 20) {
         std::cout << "  [Enemy] Player has hit me!\n";
         std::cout << "  [Enemy] I'm striking the player back!\n";
         callCount++;
    }

    // This adds "PlayerDamaged" to the back of the queue.
    eventManager.queueEvent("PlayerDamaged");
}


int main(int argc, char* argv[]) {
    // SDL3 Initialization
    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window* window = SDL_CreateWindow("StackOverflow", 500, 500, 0);
    renderer = SDL_CreateRenderer(window, nullptr);

    // Event Setup
    eventManager.subscribe("PlayerDamaged", onPlayerDamaged);
    eventManager.subscribe("EnemyDamaged", onEnemyDamaged);

    std::cout << "********************************************************\n";
    std::cout << "Press SPACE to trigger the (safe) infinite loop.\n";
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
                    std::cout << "\n--- SPACEBAR PRESSED: Queuing 'PlayerDamaged' ---\n"; 
                    
                    // This one call just adds an event to the queue.
                    eventManager.queueEvent("PlayerDamaged"); 
                    
                    std::cout << "--- Event queuing finished ---" << std::endl;
                }
            }
        }

        // Event Processing
        // After gathering all input, we process all events that
        // were queued this frame (or by other handlers).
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