#pragma once
#include "SceneLighting.h"
#include <algorithm>
#include <cmath>
#include <iterator>
namespace mu {
inline constexpr std::size_t kDynamicLightGridSize = 16;
struct GridUniform : DynamicLightsUniform {
    float grid[4];
    std::uint32_t gridCells[kDynamicLightGridSize*kDynamicLightGridSize/4][4];
};
static_assert(sizeof(GridUniform) == sizeof(DynamicLightsUniform) + 16 + 16*16*4);

// A point light that lights something: a finite place on the ground and a positive radius. A non-finite one would
// spoil the whole grid's box, not only itself.
inline bool LightsGround(const float* light)
{
    return std::isfinite(light[0]) && std::isfinite(light[1]) && std::isfinite(light[3]) && light[3] > 0.0f;
}

inline void FillDynamicLightGrid(GridUniform& lights)
{
    for (auto& cells : lights.gridCells)
    {
        std::fill(std::begin(cells), std::end(cells), 0u);
    }
    std::fill(std::begin(lights.grid), std::end(lights.grid), 0.0f);
    const std::size_t count = std::min<std::size_t>(lights.lightCount, kMaxDynamicLights);
    // A margin around each disc, so rounding at a cell's edge never leaves a light out.
    constexpr float Margin = 1.0f;
    float low[2] = {0.0f, 0.0f};
    float high[2] = {0.0f, 0.0f};
    bool any = false;
    for (std::size_t i = 0; i < count; ++i)
    {
        const float* light = lights.positionAndRadius[i];
        if (!LightsGround(light))
        {
            continue;
        }
        const float reach = light[3] + Margin;
        for (int axis = 0; axis < 2; ++axis)
        {
            low[axis] = any ? std::min(low[axis], light[axis] - reach) : light[axis] - reach;
            high[axis] = any ? std::max(high[axis], light[axis] + reach) : light[axis] + reach;
        }
        any = true;
    }
    if (!any)
    {
        return;
    }
    constexpr float Cells = static_cast<float>(kDynamicLightGridSize);
    const float cellSize[2] = {(high[0] - low[0]) / Cells, (high[1] - low[1]) / Cells};
    lights.grid[0] = low[0];
    lights.grid[1] = low[1];
    lights.grid[2] = 1.0f / cellSize[0];
    lights.grid[3] = 1.0f / cellSize[1];
    const auto cellOf = [&](float value, int axis)
    {
        return std::clamp(static_cast<int>(std::floor((value - low[axis]) / cellSize[axis])), 0,
                          static_cast<int>(kDynamicLightGridSize) - 1);
    };
    for (std::size_t i = 0; i < count; ++i)
    {
        const float* light = lights.positionAndRadius[i];
        if (!LightsGround(light))
        {
            continue;
        }
        const float reach = light[3] + Margin;
        for (int y = cellOf(light[1] - reach, 1); y <= cellOf(light[1] + reach, 1); ++y)
        {
            for (int x = cellOf(light[0] - reach, 0); x <= cellOf(light[0] + reach, 0); ++x)
            {
                // The disc overlaps the cell where the cell's nearest point to the light is within reach.
                const float nearX = std::clamp(light[0], low[0] + x * cellSize[0], low[0] + (x + 1) * cellSize[0]);
                const float nearY = std::clamp(light[1], low[1] + y * cellSize[1], low[1] + (y + 1) * cellSize[1]);
                const float dx = nearX - light[0];
                const float dy = nearY - light[1];
                if (dx * dx + dy * dy > reach * reach)
                {
                    continue;
                }
                const std::size_t index = static_cast<std::size_t>(y) * kDynamicLightGridSize + x;
                lights.gridCells[index / 4][index % 4] |= 1u << i;
            }
        }
    }
}

inline std::uint32_t DynamicLightsAt(const GridUniform& lights, float x, float y)
{
    const float cellX = std::floor((x - lights.grid[0]) * lights.grid[2]);
    const float cellY = std::floor((y - lights.grid[1]) * lights.grid[3]);
    constexpr float Cells = static_cast<float>(kDynamicLightGridSize);
    if (cellX < 0.0f || cellY < 0.0f || cellX >= Cells || cellY >= Cells)
    {
        return 0u;
    }
    const std::size_t index = static_cast<std::size_t>(cellY) * kDynamicLightGridSize + static_cast<std::size_t>(cellX);
    return lights.gridCells[index / 4][index % 4];
}

}
