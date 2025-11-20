#include <SDL3/SDL.h>
#include <iostream>
#include "EventManager.h"
#include "InputManager.h"

const int WINDOW_WIDTH = 800;
const int WINDOW_HEIGHT = 600;

SDL_Renderer* renderer = nullptr;

/**
 * @brief Subscribes listeners to events
 */
void registerEvents(EventManager& eventManager) {
    eventManager.subscribe("MoveUp", [&]() {  std::cout << "Single Key Event: Move Forward\n"; });
    eventManager.subscribe("MoveDown", [&]() {  std::cout << "Single Key Event: Move Back\n"; });
    eventManager.subscribe("MoveLeft", [&]() {  std::cout << "Single Key Event: Move Left\n";});
    eventManager.subscribe("MoveRight", [&]() {  std::cout << "Single Key Event: Move Right\n";});
    eventManager.subscribe("OpenMap", [&]() {  std::cout << "Single Key Event: Open Map\n";});


    eventManager.subscribe("Fire", [&]() {
        std::cout << "Single Key Event: Fire bullet\n";
    });

    eventManager.subscribe("TurboFire", [&]() {
        std::cout << "Chord Event: TURBO FIRE (W + SPACE)\n";
    });
    
    eventManager.subscribe("SuperDash", [&]() {
        std::cout << "CHORD EVENT: W+A+D SUPER DASH!\n";
    });
}

/**
 * @brief NEW: Configures all input bindings.
 */
void setupInputBindings(InputManager& input) {
    // --- Bind Chords ---
    input.bindChord({SDL_SCANCODE_W, SDL_SCANCODE_SPACE}, "TurboFire");

    input.bindChord({SDL_SCANCODE_W, SDL_SCANCODE_A, SDL_SCANCODE_D}, "SuperDash");

    // --- Bind Keys ---
    input.bindKey(SDL_SCANCODE_M, "OpenMap", InputManager::InputType::Simple);


    // 'SingleComplex' keys are part of chords.
    // They fire on release/timeout ONLY if not consumed by a chord.
    input.bindKey(SDL_SCANCODE_A, "MoveLeft", InputManager::InputType::SingleComplex);
    input.bindKey(SDL_SCANCODE_S, "MoveDown", InputManager::InputType::SingleComplex);
    input.bindKey(SDL_SCANCODE_D, "MoveRight", InputManager::InputType::SingleComplex);
    input.bindKey(SDL_SCANCODE_W, "MoveUp", InputManager::InputType::SingleComplex);
    input.bindKey(SDL_SCANCODE_SPACE, "Fire", InputManager::InputType::SingleComplex);
}


int main(int, char**) {

    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window* window = SDL_CreateWindow(
        "Input Management System",
        WINDOW_WIDTH, WINDOW_HEIGHT,
        SDL_WINDOW_RESIZABLE
    );

    renderer = SDL_CreateRenderer(window, nullptr);

    EventManager eventManager;   
    InputManager input(eventManager);

    registerEvents(eventManager);
    setupInputBindings(input); 

    bool running = true;
    SDL_Event e;

    while (running) {

        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT)
                running = false;
        }

        input.update();
        eventManager.processEvents();

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        SDL_RenderPresent(renderer);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}