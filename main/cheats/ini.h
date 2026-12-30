#pragma once

#include <iosfwd>
#include <map>
#include <optional>
#include <string>

namespace ini {
    using section  = std::map<std::string, std::string>;
    using document = std::map<std::string, section>;

    /// Chaves antes de qualquer [seção] ficam na seção "".
    document parse(std::istream& in);

    /// Falha, sem escrever nada, se algum texto não sobreviveria a um parse() posterior.
    bool write(std::ostream& out, const document& doc);

    /// Exige que o texto inteiro seja um número ("70abc" é rejeitado).
    std::optional<int> parse_int(const std::string& text);
}
