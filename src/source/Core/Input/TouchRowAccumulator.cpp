#include "Core/Input/TouchRowAccumulator.h"

#include <cmath>

namespace Core::Input::Touch
{
int RowAccumulator::Add(float distance, float rowHeight)
{
    if (rowHeight <= 0.0f)
        return 0;
    m_carry += distance;
    // Towards zero, so the carry keeps the sign of the travel and a row turns over at a full height.
    const float rows = std::trunc(m_carry / rowHeight);
    m_carry -= rows * rowHeight;
    return static_cast<int>(rows);
}
} // namespace Core::Input::Touch
