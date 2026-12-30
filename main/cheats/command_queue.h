#pragma once

#include <functional>
#include <mutex>
#include <utility>
#include <vector>

class command_queue {
public:
    using command = std::function<void()>;

    void post(command cmd) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pending.push_back(std::move(cmd));
    }

    void drain() {
        std::vector<command> batch;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            batch.swap(m_pending);
        }
        for (auto& cmd : batch) cmd();
    }

private:
    std::mutex m_mutex;
    std::vector<command> m_pending;
};
