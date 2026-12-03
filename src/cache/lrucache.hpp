#pragma once

#include <algorithm>
#include <cstddef>
#include <list>
#include <functional>
#include <optional>
#include <concepts>
#include <type_traits>
#include <utility>

namespace ExtraClasses {

namespace detail {

// Check if argument can be converted to target type
template <typename T, typename BaseT>
concept IsAcceptableArg = []() consteval {
    using sourceType_t = std::decay_t<T>;
    return std::same_as<BaseT, sourceType_t> || std::convertible_to<BaseT, sourceType_t>;
}();

}

// TODO: Make using std::array for list and map
/**
 * @brief The LRUCache class    Last Recently Used cache
 * @param KeyT          Key type to search for values
 * @param ValueT        Value type for accessing
 * @param CacheSize     Maximum size of a cache
 */
template <typename KeyT, typename ValueT, std::size_t CacheSize>
class LRUCache
{    
public:
    /**
     * @brief get   Try to get value from cache
     * @param k     Key to search for
     * @return      std::nullopt if value not found
     */
    template <typename SearchKeyT>
        requires detail::IsAcceptableArg<SearchKeyT, KeyT>
    std::optional<ValueT> get(SearchKeyT&& key) & {
        auto targetIt = m_keys.find(key);
        if (m_keys.end() == targetIt) {
            return {};
        }

        auto&& listIt = targetIt->second;
        m_values.splice(m_values.begin(), m_values, listIt);
        return listIt->second;
    }

    /**
     * @brief put   Add value into cache
     * @param key   Key or convertible object
     * @param value Value or convertible object to associate with key
     */
    template <typename SearchKeyT, typename InputValueT>
        requires detail::IsAcceptableArg<SearchKeyT, KeyT> && detail::IsAcceptableArg<InputValueT, ValueT>
    void put(SearchKeyT&& key, InputValueT&& value) & {
        auto isExceed = m_values.size() >= CacheSize;

        if (isExceed) [[likely]] {
            auto tgtIt = std::prev(m_values.end());
            m_keys.erase(tgtIt->first);
            m_values.erase(tgtIt);
        }

        auto&& it = m_values.emplace_front(std::forward<SearchKeyT>(key), std::forward<InputValueT>(value));
        m_keys.emplace(it.first, m_values.begin());
    }

    /**
     * @brief contains  Check if cache contain value for a key
     * @param key       Key or convertible object
     * @return          true if value exist
     */
    template <typename SearchKeyT>
        requires detail::IsAcceptableArg<SearchKeyT, KeyT>
    bool contains(SearchKeyT&& key) const & {
        return m_keys.contains(key);
    }

    /**
     * @brief erase Erase item from cache
     * @param key   Key to search for
     * @return      true if value erased
     */
    template <typename SearchKeyT>
        requires detail::IsAcceptableArg<SearchKeyT, KeyT>
    bool erase(SearchKeyT&& key) & {
        auto targetIt = m_keys.find(key);
        if (m_keys.end() == targetIt) {
            return false;
        }
        m_values.erase(targetIt->second);
        m_keys.erase(targetIt);
        return true;
    }

    /**
     * @brief clear Clear cache
     */
    void clear() & noexcept { m_keys.clear(); m_values.clear(); }

    /**
     * @brief size  Get size of cache
     * @return
     */
    size_t size() const & noexcept { return m_keys.size(); }

    /**
     * @brief capacity  Get capacity of a cache
     * @return
     */
    size_t capacity() const noexcept { return CacheSize; }

    /**
     * @brief empty Check if cache is empty
     * @return
     */
    bool empty() const & noexcept { return m_keys.empty(); }

private:
    std::list<std::pair<KeyT, ValueT>> m_values {CacheSize};
    std::unordered_map<
        KeyT, typename decltype(m_values)::iterator,
        std::hash<KeyT>, std::equal_to<KeyT>> m_keys {CacheSize};
};

}  // namespace ExtraClasses