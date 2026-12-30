#pragma once

#include <iosfwd>
#include <map>
#include <optional>
#include <string>

namespace ini {
    using section  = std::map<std::string, std::string>;
    using document = std::map<std::string, section>;

    document parse(std::istream& in);

    bool write(std::ostream& out, const document& doc);

    std::optional<int> parse_int(const std::string& text);
}
