#pragma once

#include <algorithm>

// Remaining time of the AI power-up, measured in elapsed gameplay seconds.
class AiTimer {
public:
    static constexpr float Duration = 10.0f;

    // Starts the countdown, or resets it to the full duration if already running.
    void Activate() { m_remaining = Duration; }
    void Stop() { m_remaining = 0.0f; }
    // Called with the frame time only while the game is playing and not paused.
    void Tick(float seconds) { m_remaining = std::max(0.0f, m_remaining - seconds); }

    bool Active() const { return m_remaining > 0.0f; }
    float Remaining() const { return m_remaining; }

private:
    float m_remaining = 0.0f;
};
