// Comments generated using Google Gemini 2.5 Pro
#pragma once
#include <SDL3/SDL.h>

/**
 * @class CameraManager
 * @brief Manages the camera's position and applies it to the renderer
 * * The camera will follow the player and uses SDL3's render translation to 
 * move the "view" of the world, rather than moving all objects. This creates
 * a 2D scrolling effect.
 */
class CameraManager {
    public:
        /**
         * @brief Constructs a new CameraManager instance.
         * @param screenWidth The width of the game window in pixels.
         * @param screenHeight The height of the game window in pixels.
         */
        CameraManager(int screenWidth, int screenHeight);

        /**
         * @brief Destructor for the CameraManager.
         */
        ~CameraManager();

        // /**
        //  * @brief Gets the singleton instance of the CameraManager.
        //  * //  * This is a common pattern, but it's commented out. If you re-enable it,
        //  * you'd also make the constructor private.
        //  * @return Reference to the static CameraManager instance.
        //  */
        // static CameraManager &getInstance() {
        //     static CameraManager instance; // Needs constructor parameters if re-enabled
        //     return instance;
        // }

        /**
         * @brief Updates the camera's position, typically to follow a target.
         * * This function should be called each frame to smoothly move (interpolate)
         * the camera towards the target's position.
         * @param targetWorldX The target's X position in world coordinates.
         * @param targetWorldY The target's Y position in world coordinates.
         * @param deltaTime The time elapsed since the last frame, used for smooth, frame-independent movement.
         */
        void update(float targetWorldX, float targetWorldY, float deltaTime);

        // /**
        //  * @brief Applies the camera's translation to the renderer.
        //  * * This should be called *before* rendering any world objects (like players,
        //  * tiles, enemies). It sets the renderer's translation so that all
        //  * subsequent draw calls are offset by the camera's position.
        //  * @param renderer The SDL renderer to apply the translation to.
        //  */
        // void apply(SDL_Renderer* renderer);

        // void renderTexture(SDL_Renderer* renderer, SDL_Texture* texture, float worldX, float worldY, const SDL_FRect* srcRect = nullptr);

        // void renderTextureTwo(SDL_Renderer* renderer, SDL_Texture* texture, float worldX, float worldY, int width, int height, const SDL_FRect* srcRect = nullptr);

        /**
         * @brief Resets the renderer's translation back to (0,0).
         * * This should be called *after* rendering all world objects but *before*
         * rendering UI elements (like health bars, score, menus) that should
         * remain fixed on the screen.
         * @param renderer The SDL renderer to reset.
         */
        void reset(SDL_Renderer* renderer);

        /**
         * @brief Converts screen coordinates (e.g., mouse click) to world coordinates.
         * * This is useful for interacting with the game world, such as clicking on
         * an object or an enemy.
         * @param screenX The X position on the screen (e.g., event.motion.x).
         * @param screenY The Y position on the screen (e.g., event.motion.y).
         * @return An SDL_FPoint containing the corresponding world (x, y) coordinates.
         */
        SDL_FPoint screenToWorld(int screenX, int screenY);

        /**
         * @brief Converts world coordinates (e.g., an object's position) to screen coordinates.
         * * This is useful for drawing UI elements relative to a world object,
         * like a nameplate over a player.
         * @param worldX The X position in the game world.
         * @param worldY The Y position in the game world.
         * @return An SDL_FPoint containing the corresponding screen (x, y) coordinates.
         */
        SDL_FPoint worldToScreen(float worldX, float worldY);

    private:
        // Is camera locked to an entity? (This variable seems unused in the public interface)
        bool locked;
        // How fast should the camera move? (This variable seems unused in the public interface)
        int step;

        /// The camera's current X position in world coordinates.
        /// This represents the top-left corner of the camera's view.
        float m_CameraX;
        
        /// The camera's current Y position in world coordinates.
        /// This represents the top-left corner of the camera's view.
        float m_CameraY;

        /// The width of the screen/window in pixels. Cached for calculations.
        int m_ScreenWidth;
        
        /// The height of the screen/window in pixels. Cached for calculations.
        int m_ScreenHeight;

        /// The interpolation factor for smooth camera movement.
        /// A smaller value (e.g., 0.1f) results in smoother, slower following.
        /// A value of 1.0f would make the camera snap instantly.
        float m_SmoothSpeed;
};