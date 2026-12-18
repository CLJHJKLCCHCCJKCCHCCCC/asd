#pragma once

#include <mutex>
#include <queue>
#include <chrono>
#include <cstdint>

struct InputEvent {
    enum class Button { Jump, Left, Right, None };

    Button button = Button::None;
    bool isPush = true;
    int player = 1;
    int64_t timestampNs = 0;  // nanoseconds precision timestamp

    InputEvent() = default;
    InputEvent(Button b, bool push, int p, int64_t ts)
        : button(b), isPush(push), player(p), timestampNs(ts) {}
};

class InputQueue {
public:
    InputQueue() = default;

    // Thread-safe push (from input hooks)
    void push(InputEvent ev) {
        std::lock_guard<std::mutex> l(m_mutex);
        m_queue.push(std::move(ev));
    }

    // Pop next event, returns false if empty
    bool pop(InputEvent& out) {
        std::lock_guard<std::mutex> l(m_mutex);
        if (m_queue.empty()) return false;
        out = std::move(m_queue.front());
        m_queue.pop();
        return true;
    }

    // Check if queue has events
    bool empty() const {
        std::lock_guard<std::mutex> l(m_mutex);
        return m_queue.empty();
    }

    size_t size() const {
        std::lock_guard<std::mutex> l(m_mutex);
        return m_queue.size();
    }

    // Clear all events (e.g. level change)
    void clear() {
        std::lock_guard<std::mutex> l(m_mutex);
        while (!m_queue.empty()) m_queue.pop();
    }

private:
    mutable std::mutex m_mutex;
    std::queue<InputEvent> m_queue;
};