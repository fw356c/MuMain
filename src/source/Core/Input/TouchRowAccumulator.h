// Turns a finger's travel over a list that scrolls by whole rows (a list that shows a window of its
// rows rather than a box that scrolls) into rows, keeping the part of a row not yet scrolled for the
// next move. Free of SDL and of the UI so it can be unit-tested.
#pragma once

namespace Core::Input::Touch
{
class RowAccumulator
{
public:
    // Adds `distance` (signed) of travel in a list whose rows are `rowHeight` tall, in the same units,
    // and returns the whole rows it completes, signed as the travel. Nothing for a row height <= 0.
    [[nodiscard]] int Add(float distance, float rowHeight);
    // Forgets the part of a row carried (the list could not scroll further that way).
    void Reset()
    {
        m_carry = 0.0f;
    }
    [[nodiscard]] float Carry() const
    {
        return m_carry;
    }

private:
    float m_carry = 0.0f;
};
} // namespace Core::Input::Touch
