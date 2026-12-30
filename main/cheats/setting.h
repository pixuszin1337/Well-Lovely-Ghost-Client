#pragma once

#include "config.h"

#include <algorithm>
#include <atomic>
#include <cassert>
#include <cmath>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

template<class T>
class setting;

using setting_ref = std::variant<setting<bool>*, setting<int>*, setting<float>*>;

class setting_list {
public:
    setting_list() = default;
    setting_list(const setting_list&) = delete;
    setting_list& operator=(const setting_list&) = delete;

    void add(setting_ref item);

    void save(config_data& data) const;
    void load(const config_data& data);

    const std::vector<setting_ref>& items() const { return m_items; }

private:
    std::vector<setting_ref> m_items;
};

template<class T>
struct setting_range {
    T min;
    T max;
};

template<class T>
class setting {
    static_assert(std::is_same_v<T, bool> || std::is_same_v<T, int> || std::is_same_v<T, float>);

public:
    template<class U = T, std::enable_if_t<std::is_same_v<U, bool>, int> = 0>
    setting(setting_list& owner, std::string key, std::string label, T def)
        : setting(owner, std::move(key), std::move(label), def, { false, true }, "") {}

    template<class U = T, std::enable_if_t<!std::is_same_v<U, bool>, int> = 0>
    setting(setting_list& owner, std::string key, std::string label, T def, setting_range<T> range)
        : setting(owner, std::move(key), std::move(label), def, range,
            std::is_same_v<T, int> ? "%d" : "%.1f") {}

    setting(setting_list& owner, std::string key, std::string label, T def, setting_range<T> range, std::string format)
        : m_key(std::move(key)), m_label(std::move(label)), m_format(std::move(format)),
          m_default(def), m_range(range), m_value(def)
    {
        assert(range.min <= def && def <= range.max);
        owner.add(this);
    }

    setting(const setting&) = delete;
    setting& operator=(const setting&) = delete;

    T get() const { return m_value.load(std::memory_order_relaxed); }
    operator T() const { return get(); }

    void set(T value) { m_value.store(sanitize(value), std::memory_order_relaxed); }

    void save(config_data& data) const {
        if constexpr (std::is_same_v<T, float>) data.set_float(m_key.c_str(), get());
        else if constexpr (std::is_same_v<T, int>) data.set_int(m_key.c_str(), get());
        else data.set_bool(m_key.c_str(), get());
    }

    void load(const config_data& data) {
        if constexpr (std::is_same_v<T, float>) set(data.get_float(m_key.c_str(), m_default));
        else if constexpr (std::is_same_v<T, int>) set(data.get_int(m_key.c_str(), m_default));
        else set(data.get_int(m_key.c_str(), m_default) != 0);
    }

    const std::string& key() const { return m_key; }
    const std::string& label() const { return m_label; }
    const std::string& format() const { return m_format; }
    const setting_range<T>& range() const { return m_range; }

private:
    T sanitize(T value) const {
        if constexpr (std::is_same_v<T, float>)
            if (std::isnan(value)) return m_default;
        return std::clamp(value, m_range.min, m_range.max);
    }

    const std::string m_key;
    const std::string m_label;
    const std::string m_format;
    const T m_default;
    const setting_range<T> m_range;
    std::atomic<T> m_value;
};

inline void setting_list::add(setting_ref item) {
    const auto key_of = [](const setting_ref& ref) {
        return std::visit([](const auto* s) { return s->key(); }, ref);
    };
    assert(std::none_of(m_items.begin(), m_items.end(),
        [&](const setting_ref& other) { return key_of(other) == key_of(item); }));
    (void)key_of;
    m_items.push_back(item);
}

inline void setting_list::save(config_data& data) const {
    for (const auto& item : m_items)
        std::visit([&](const auto* s) { s->save(data); }, item);
}

inline void setting_list::load(const config_data& data) {
    for (const auto& item : m_items)
        std::visit([&](auto* s) { s->load(data); }, item);
}
