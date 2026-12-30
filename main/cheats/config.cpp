#include "config.h"
#include "module_manager.h"
#include "visuals_config.h"
#include "../../sdk/includes.h"
#include <algorithm>
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

namespace {
    constexpr const char* visuals_section = "__visuals__";

    uint32_t fnv1a_32(const std::string& s) {
        uint32_t h = 2166136261u;
        for (auto c : s) { h ^= (uint8_t)c; h *= 16777619u; }
        return h;
    }

    fs::path get_root() {
        char appdata[MAX_PATH]{};
        if (GetEnvironmentVariableA("APPDATA", appdata, MAX_PATH) == 0) return {};
        return fs::path(appdata) / "WellLovely";
    }

    fs::path get_dir(const std::string& server_ip) {
        auto dir = get_root();
        if (dir.empty()) return {};
        dir /= "configs";

        if (!server_ip.empty()) {
            char hex[9];
            snprintf(hex, sizeof(hex), "%08x", fnv1a_32(server_ip));
            dir /= hex;
        }

        std::error_code ec;
        fs::create_directories(dir, ec);
        return ec ? fs::path{} : dir;
    }

    fs::path get_file(const std::string& name, const std::string& server_ip) {
        if (!config::is_valid_name(name)) return {};
        const auto dir = get_dir(server_ip);
        return dir.empty() ? fs::path{} : dir / (name + ".cfg");
    }

    ini::document capture_state() {
        ini::document doc;

        for (const auto& m : modules::instance->get()) {
            config_data data;
            m->save_config(data);

            auto& section = doc[m->name];
            section = data.values();
            section["enabled"] = m->enabled ? "1" : "0";
            section["keybind"] = std::to_string(m->keybind.load());
        }

        config_data visuals_data;
        visuals_data.set_color("esp_color", visuals::esp_color);
        doc[visuals_section] = visuals_data.values();
        return doc;
    }

    void apply_state(const ini::document& doc) {
        for (const auto& m : modules::instance->get()) {
            const auto it = doc.find(m->name);
            if (it == doc.end()) continue;

            config_data data;
            data.values() = it->second;
            m->enabled = data.get_bool("enabled", m->enabled);
            m->keybind = data.get_int("keybind", m->keybind);

            data.values().erase("enabled");
            data.values().erase("keybind");
            m->load_config(data);
        }

        const auto it = doc.find(visuals_section);
        if (it == doc.end()) return;

        config_data data;
        data.values() = it->second;
        float color[4];
        data.get_color("esp_color", color, visuals::esp_color);
        std::copy(std::begin(color), std::end(color), visuals::esp_color);
    }
}

bool config::save(const std::string& name, const std::string& server_ip) {
    if (!modules::instance) return false;
    const auto path = get_file(name, server_ip);
    if (path.empty()) return false;

    /// Grava ao lado e renomeia: se a escrita falhar, a config anterior continua intacta.
    auto temp = path;
    temp += ".tmp";

    bool written = false;
    {
        std::ofstream file(temp);
        written = file && ini::write(file, capture_state());
        file.close();
        written = written && !file.fail();
    }

    std::error_code ec;
    if (written) fs::rename(temp, path, ec);
    if (written && !ec) return true;

    std::error_code ignored;
    fs::remove(temp, ignored);
    return false;
}

bool config::load(const std::string& name, const std::string& server_ip) {
    if (!modules::instance) return false;
    const auto path = get_file(name, server_ip);
    if (path.empty()) return false;

    std::ifstream file(path);
    if (!file) return false;

    apply_state(ini::parse(file));
    return true;
}

bool config::remove(const std::string& name, const std::string& server_ip) {
    const auto path = get_file(name, server_ip);
    if (path.empty()) return false;

    std::error_code ec;
    return fs::remove(path, ec);
}

std::vector<std::string> config::list(const std::string& server_ip) {
    std::vector<std::string> result;
    const auto dir = get_dir(server_ip);
    if (dir.empty()) return result;

    std::error_code ec;
    for (const auto& entry : fs::directory_iterator(dir, ec)) {
        if (entry.path().extension() == ".cfg")
            result.push_back(entry.path().stem().string());
    }
    std::sort(result.begin(), result.end());
    return result;
}

void config::save_last(const std::string& name) {
    const auto root = get_root();
    if (root.empty()) return;
    std::ofstream file(root / "last_config.txt");
    if (file) file << name;
}

bool config::load_last() {
    const auto root = get_root();
    if (root.empty()) return false;
    std::ifstream file(root / "last_config.txt");
    std::string name;
    if (!std::getline(file, name)) return false;
    return load(name);
}
