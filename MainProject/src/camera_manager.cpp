#include "camera_manager.h"
#include <SDL3/SDL.h>

static float linearInterp(float a, float b, float t) {
    return a + t * (b - a);
}

CameraManager::CameraManager(int screenWidth, int screenHeight):
    m_CameraX(0.0f),
    m_CameraY(0.0f),
    m_ScreenWidth(screenWidth),
    m_ScreenHeight(screenHeight),
    m_SmoothSpeed(5.0f)
{}

CameraManager::~CameraManager() {}

void CameraManager::update(float targetWorldX, float targetWorldY, float deltaTime) {
    float targetX = targetWorldX - (m_ScreenWidth / 2.0f);
    float targetY = targetWorldY - (m_ScreenHeight / 2.0f);

    m_CameraX = linearInterp(m_CameraX, targetX, m_SmoothSpeed * deltaTime);
    m_CameraY = linearInterp(m_CameraY, targetY, m_SmoothSpeed * deltaTime);
}

// void CameraManager::apply(SDL_Renderer* renderer) {
//     // SDL_Rect viewport = { -static_cast<int>(m_CameraX), -static_cast<int>(m_CameraY), m_ScreenWidth, m_ScreenHeight };
//     // SDL_SetRenderViewport(renderer, &viewport);
// }

// void CameraManager::reset(SDL_Renderer* renderer) {
//     // SDL_Rect viewport = { 0, 0, m_ScreenWidth, m_ScreenHeight };
//     // SDL_SetRenderViewport(renderer, &viewport);
// }

// void CameraManager::renderTexture(SDL_Renderer* renderer, SDL_Texture* texture, float worldX, float worldY, const SDL_FRect* srcRect) {
//     SDL_FPoint screenPos = worldToScreen(worldX, worldY);
//     SDL_FRect destRect = {
//         screenPos.x,
//         screenPos.y,
//         m_ScreenWidth,
//         m_ScreenHeight
//     };
//     SDL_RenderTexture(renderer, texture, srcRect, &destRect);
// }

// void CameraManager::renderTextureTwo(SDL_Renderer* renderer, SDL_Texture* texture, float worldX, float worldY, int width, int height, const SDL_FRect* srcRect) {
//     SDL_FPoint screenPos = worldToScreen(worldX, worldY);
//     SDL_FRect destRect = {
//         screenPos.x,
//         screenPos.y,
//         width,
//         height
//     };
//     SDL_RenderTexture(renderer, texture, srcRect, &destRect);
// }


SDL_FPoint CameraManager::screenToWorld(int screenX, int screenY) {
    return {
        static_cast<float>(screenX) + m_CameraX,
        static_cast<float>(screenY) + m_CameraY
    };
}

SDL_FPoint CameraManager::worldToScreen(float worldX, float worldY) {
    return {
        worldX - m_CameraX,
        worldY - m_CameraY
    };
}