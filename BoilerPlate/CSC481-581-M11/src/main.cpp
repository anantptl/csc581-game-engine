// main.cpp
#include <SDL3/SDL.h>          
#include <SDL3_image/SDL_image.h> // Includes SDL_image for loading image files like PNG
#include <iostream>           
#include <cstdlib>            
#include <ctime>               // For time functions, used to seed random number generator
#include <vector>             
#include <algorithm>          
#include "EventManager.h"      // Includes the custom EventManager header for event handling

const int WINDOW_WIDTH = 800;    // Width of the application window
const int WINDOW_HEIGHT = 600;   // Height of the application window
const float SPEED = 200.0f;      // Speed at which the logo moves (pixels per second)


// Structure to represent a DVD logo
struct Logo {
    SDL_FRect rect;     
    float vx;           // Velocity in the x-direction 
    float vy;           // Velocity in the y-direction
    SDL_Color color;    // Color tint for the logo (RGBA)
    SDL_Texture* texture; // Pointer to the SDL texture for the DVD logo image
};

// Helper function to generate a random color
// Returns an SDL_Color with random RGB values (0-255) and full alpha (255)
SDL_Color getRandomColor() { 
    SDL_Color c; 
    c.r = rand() % 256; 
    c.g = rand() % 256; 
    c.b = rand() % 256; 
    c.a = 255;         
    return c; 
}

// TODO: Implement this function to spawn a new logo
// It should create logo, with random velocity and color,
// and add it to the logos vector
// Ensure the new logo uses the same texture and sets color modulation.
void spawnNewLogo(std::vector<Logo>& logos, SDL_Texture* texture) {
    float logoWidth = 150.0f;
    float logoHeight = 75.0f;
    Logo logo;
    logo.rect = { 
        (WINDOW_WIDTH) / 2.0f - logoWidth / 2.0f, 
        (WINDOW_HEIGHT) / 2.0f - logoHeight / 2.0f,
        logoWidth, 
        logoHeight, 
    };
    logo.vx = (SDL_randf() * 2.0f - 1.0f) * SPEED;                    
    logo.vy = (SDL_randf() * 2.0f - 1.0f) * SPEED;                     
    logo.color = getRandomColor();      
    logo.texture = texture;
    logos.push_back(logo);
}

int main(int argc, char* argv[]) {
    // Seed the random number generator with current time for varied randomness
    srand(static_cast<unsigned int>(time(nullptr)));

    // Initialize SDL video subsystem
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL Init failed: " << SDL_GetError() << "\n";
        return -1;
    }

    // Create a resizable window with the title "DVD Logo Screensaver"
    SDL_Window* window = SDL_CreateWindow("DVD Logo Screensaver",
                                          WINDOW_WIDTH, WINDOW_HEIGHT,
                                          SDL_WINDOW_RESIZABLE);
    // Create a renderer for the window (uses default driver)
    SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);

    // Load the DVD logo image from file
    // This assumes the file "../assets/dvd_logo.png" exists relative to the executable
    SDL_Surface* surface = IMG_Load("../assets/dvd_logo.png");
    if (!surface) {
        std::cerr << "Failed to load image: " << SDL_GetError() << "\n";
        return -1;
    }
    // Convert the loaded surface to a texture for efficient rendering
    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
    // Free the surface as it's no longer needed after texture creation
    SDL_DestroySurface(surface);

    // Vector to hold all active logos (starts with one)
    std::vector<Logo> logos;

    // Setup the initial logo
    Logo logo;
    logo.rect = { 100, 100, 150, 75 }; // Initial position (x=100, y=100) and size (w=100, h=50)
    logo.vx = SPEED;                    
    logo.vy = SPEED;                     
    logo.color = getRandomColor();      
    logo.texture = texture;              // Use the loaded texture
    // Set blend mode for transparency support
    SDL_SetTextureBlendMode(logo.texture, SDL_BLENDMODE_BLEND);
    // Apply color modulation to tint the texture
    SDL_SetTextureColorMod(logo.texture, logo.color.r, logo.color.g, logo.color.b);
    // Add the initial logo to the vector
    logos.push_back(logo);

    // Create an instance of the EventManager
    // This manages subscriptions and emissions of events like collisions
    EventManager eventManager;

    // TODO: Students will add subscription to "CollisionEvent" here
    // It should subscribe a lambda or function that calls spawnNewLogo(logos, texture);
    // For example:
    // eventManager.subscribe("CollisionEvent", [&]() {
    //     spawnNewLogo(logos, texture);
    // });

    // Subscribe to "ChangeColorEvent"
    // When emitted, this changes the color of all logos to new random colors
    eventManager.subscribe("ChangeColorEvent", [&]() {
        for (auto& l : logos) { 
            l.color = getRandomColor();  
            // Apply the new color modulation to the texture
            SDL_SetTextureColorMod(l.texture, l.color.r, l.color.g, l.color.b);
        }
    });

    // Subscribe to "CollisionEvent" to change colors on collision (for demonstration)
    // This emits "ChangeColorEvent" when a collision happens, causing colors to update
    eventManager.subscribe("CollisionEvent", [&]() {
        // Todo: REPLACE ChangeColorEvent with Spawn New Logo 
        // Note: Spawning is not triggered here in the scaffold
        // eventManager.emit("ChangeColorEvent");
        spawnNewLogo(logos, texture);
    });

    // Main loop control variable
    bool running = true;
    Uint64 lastTime = SDL_GetTicks();

    // Main game loop: runs until user quits
    while (running) {
        // Get current time and calculate delta time (time since last frame in seconds)
        Uint64 currentTime = SDL_GetTicks();
        float deltaTime = (currentTime - lastTime) / 1000.0f;
        lastTime = currentTime;

        // Handle SDL events (e.g., window close)
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) {  
                running = false;
            }
        }

        // Update positions of all logos and check for wall collisions
        for (auto& l : logos) {  
            // Move the logo based on velocity and delta time
            l.rect.x += l.vx * deltaTime;
            l.rect.y += l.vy * deltaTime;

            bool collided = false;
            // Check left wall collision
            if (l.rect.x <= 0) {
                l.rect.x = 0;      // Clamp position to wall
                l.vx *= -1;        // Reverse horizontal velocity
                collided = true;
            }
            // Check right wall collision
            if (l.rect.x + l.rect.w >= WINDOW_WIDTH) {
                l.rect.x = WINDOW_WIDTH - l.rect.w;  
                l.vx *= -1;                         
                collided = true;
            }
            // Check top wall collision
            if (l.rect.y <= 0) {
                l.rect.y = 0;      
                l.vy *= -1;        
                collided = true;
            }
            // Check bottom wall collision
            if (l.rect.y + l.rect.h >= WINDOW_HEIGHT) {
                l.rect.y = WINDOW_HEIGHT - l.rect.h;  
                l.vy *= -1;                           
                collided = true;
            }

            // If a collision occurred, emit the "CollisionEvent"
            // This will trigger any subscribed handlers (e.g., color change)
            if (collided) {
                eventManager.emit("CollisionEvent");
            }
        }

        // Rendering section
        // Set draw color to black and clear the screen
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        // Render each logo
        for (auto& l : logos) {
            // Ensure color modulation is set (though already set earlier)
            SDL_SetTextureColorMod(l.texture, l.color.r, l.color.g, l.color.b);
            // Render the texture at the logo's position and size
            SDL_RenderTexture(renderer, l.texture, nullptr, &l.rect);
        }

        SDL_RenderPresent(renderer);
    }

    // Cleanup resources
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer); 
    SDL_DestroyWindow(window);    
    SDL_Quit();                   
    return 0;
}