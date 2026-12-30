#include "ini.h"

#include <charconv>
#include <istream>
#include <ostream>

namespace {
    bool is_single_line(const std::string& text) {
        return text.find_first_of("\r\n") == std::string::npos;
    }

    bool is_valid_key(const std::string& key) {
        /// "[a=b]" seria relido como cabeçalho de seção, por isso '[' inicial é proibido.
        return is_single_line(key)
            && key.find('=') == std::string::npos
            && (key.empty() || key.front() != '[');
    }

    bool is_representable(const ini::document& doc) {
        for (const auto& [name, values] : doc) {
            if (!is_single_line(name)) return false;
            for (const auto& [key, value] : values)
                if (!is_valid_key(key) || !is_single_line(value)) return false;
        }
        return true;
    }
}

ini::document ini::parse(std::istream& in) {
    document doc;
    std::string current;
    std::string line;

    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;

        if (line.size() >= 2 && line.front() == '[' && line.back() == ']') {
            current = line.substr(1, line.size() - 2);
            doc[current];
            continue;
        }

        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        doc[current][line.substr(0, eq)] = line.substr(eq + 1);
    }
    return doc;
}

bool ini::write(std::ostream& out, const document& doc) {
    if (!is_representable(doc)) return false;

    for (const auto& [name, values] : doc) {
        out << '[' << name << "]\n";
        for (const auto& [key, value] : values)
            out << key << '=' << value << '\n';
        out << '\n';
    }
    out.flush();
    return out.good();
}

std::optional<int> ini::parse_int(const std::string& text) {
    int value = 0;
    const char* end = text.data() + text.size();
    const auto [ptr, ec] = std::from_chars(text.data(), end, value);
    if (ec != std::errc{} || ptr != end) return std::nullopt;
    return value;
}
