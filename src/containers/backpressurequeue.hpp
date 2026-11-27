#pragma once

#include <deque>
#include <memory>
#include <mutex>
#include <concepts>

namespace ExtraClasses {

/**
 * @brief The BackpressureQueue class   Queue for backpressure workaround
 */
template <typename ValueT,
         uint64_t limitSize,    // Maximum element size to block / reject inserting
         bool blockOnLimit      // For push policy editing
         >
class BackpressureQueue
{
public:
    BackpressureQueue() {
        if constexpr (blockOnLimit) {
            m_insertBlock = std::make_unique<std::mutex>();
        }
    }

    bool canPush() const & noexcept {
        std::lock_guard<std::mutex> lock(m_accessMx);
        return limitSize < m_queue.size();
    }

    bool pushFront(ValueT&& val) & {
        if (m_queue.size() >= limitSize) {
            if constexpr (blockOnLimit) {
                std::lock_guard<std::mutex> lock(*m_insertBlock);
                return push(std::forward<ValueT>(val));
            } else {
                return false;
            }
        }
        std::lock_guard<std::mutex> lock(m_accessMx);
        m_queue.emplace_back(std::move(val));
        return true;
    }

    bool hasNext() const & noexcept {
        std::lock_guard<std::mutex> lock(m_accessMx);
        return m_queue.size() > 0;
    }

    ValueT takeFront() & {
        std::lock_guard<std::mutex> lock(m_accessMx);
        auto res = std::move(m_queue.front());
        m_queue.pop_front();
        return res;
    }

private:
    std::unique_ptr<std::mutex> m_insertBlock;
    mutable std::mutex m_accessMx;
    std::deque<ValueT> m_queue;
};

} // namespace ExtraClasses
