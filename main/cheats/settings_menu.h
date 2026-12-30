#pragma once

#include "module_manager.h"

class setting_widget {
public:
    explicit setting_widget(modules::c_manager& manager) : m_manager(manager) {}

    void operator()(setting<bool>* s) const {
        bool value = s->get();
        if (ui::toggle(s->label().c_str(), &value)) post(s, value);
    }

    void operator()(setting<int>* s) const {
        int value = s->get();
        if (ui::slider_int(s->label().c_str(), &value, s->range().min, s->range().max, s->format().c_str()))
            post(s, value);
    }

    void operator()(setting<float>* s) const {
        float value = s->get();
        if (ui::slider_float(s->label().c_str(), &value, s->range().min, s->range().max, s->format().c_str()))
            post(s, value);
    }

private:
    template<class T>
    void post(setting<T>* s, T value) const {
        m_manager.post([s, value] { s->set(value); });
    }

    modules::c_manager& m_manager;
};

inline void draw_settings(const c_module& module, modules::c_manager& manager) {
    for (const auto& item : module.settings.items())
        std::visit(setting_widget(manager), item);
}
