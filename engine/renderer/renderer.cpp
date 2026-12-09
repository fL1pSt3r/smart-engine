#include "renderer.hpp"
#include "snapshots.hpp"

#include "platform/platform.hpp"

#include <SDL3/SDL.h>
#include <stdexcept>
#include <string>
#include <algorithm>
#include <cmath>

namespace engine {

Renderer::Renderer(const Platform& platform) {
    // передаем nullptr, для выбора api рендера самим SDL
    renderer = SDL_CreateRenderer(platform.getWindow(), nullptr);
    if (!renderer) {
        throw std::runtime_error(std::string("SDL_CreateRenderer: ") + SDL_GetError());
    }
    vsyncEnabled = SDL_SetRenderVSync(renderer, 1);
}

Renderer::~Renderer() {
    SDL_DestroyRenderer(renderer);
}

// Подготовка фона
void Renderer::clear() const {
    SDL_SetRenderDrawColor(renderer, 20, 40, 80, 255);
    SDL_RenderClear(renderer); // заполняет фон
}

// Отрисовка мира в бекбуфере
void Renderer::drawSnapshot(const RenderSnapshot& snapshot) const {
    int width = 0;
    int height = 0;
    // получаем размеры окна
    SDL_GetRenderOutputSize(renderer, &width, &height);

    // Начало координат в центре окна, Y мира направлена вверх.
    // Одна единица мира 200 пикселей
    constexpr float pixelsPerUnit = 200.0f;
    // центр окна
    const float originX = static_cast<float>(width) / 2.0f;
    const float originY = static_cast<float>(height) / 2.0f;

    // Рисуем прямоугольники
    for (const auto [x, y, halfWidth, halfHeight, color] : snapshot.boxes) {
        SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
        const SDL_FRect rect{
            .x = originX + (x - halfWidth) * pixelsPerUnit,
            .y = originY - (y + halfHeight) * pixelsPerUnit,
            .w = 2.0f * halfWidth * pixelsPerUnit,
            .h = 2.0f * halfHeight * pixelsPerUnit
        };
        SDL_RenderFillRect(renderer, &rect);
    }

    // Рисуем точки
    for (const auto [x, y, color] : snapshot.points) {
        SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
        // Фактически эта точка, но для наглядности делаем ее больше.
        const SDL_FRect marker{
            .x = originX + x * pixelsPerUnit - 4.0f,
            .y = originY - y * pixelsPerUnit - 4.0f,
            .w = 4.0f, .h = 4.0f
        };
        SDL_RenderFillRect(renderer, &marker);
    }

    for (const auto [x, y, radius, color] : snapshot.circles) {
        SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
        const float centerX = originX + x * pixelsPerUnit;
        const float centerY = originY - y * pixelsPerUnit;
        const float pixelRadius = radius * pixelsPerUnit;

        const int firstRow = static_cast<int>(std::ceil(-pixelRadius));
        const int lastRow = static_cast<int>(std::floor(pixelRadius));

        for (int row = firstRow; row <= lastRow; ++row) {
            const float dy = static_cast<float>(row);
            const float halfWidth = std::sqrt(std::max(0.0f, pixelRadius * pixelRadius - dy * dy));

            SDL_RenderLine(renderer, centerX - halfWidth, centerY + dy, centerX + halfWidth, centerY + dy);
        }
    }

    for (const auto [x1, y1, x2, y2, color] : snapshot.lines) {
        SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
        SDL_RenderLine(renderer,
            originX + x1 * pixelsPerUnit, originY - y1 * pixelsPerUnit,
            originX + x2 * pixelsPerUnit, originY - y2 * pixelsPerUnit);
    }

    float scaleX = 1.0f;
    float scaleY = 1.0f;
    SDL_GetRenderScale(renderer, &scaleX, &scaleY);

    for (const auto& text : snapshot.texts) {
        if (!std::isfinite(text.scale) || text.scale <= 0.0f) continue;

        SDL_SetRenderDrawColor(renderer, text.color.r, text.color.g, text.color.b, text.color.a);
        SDL_SetRenderScale(renderer, scaleX * text.scale, scaleY * text.scale);
        SDL_RenderDebugText(renderer, text.x / text.scale, text.y / text.scale, text.text.c_str());
    }

    SDL_SetRenderScale(renderer, scaleX, scaleY);
}

// Выводим из бекбуфера в графику
void Renderer::present() const {
    SDL_RenderPresent(renderer);
    if (!vsyncEnabled) {
        // Даём процессору передышку, если драйвер не поддерживает VSync.
        SDL_Delay(1);
    }
}

}
