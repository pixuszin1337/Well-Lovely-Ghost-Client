#include "check.h"
#include "config.h"
#include "ini.h"

#include <sstream>

static ini::document parse(const std::string& text) {
    std::istringstream in(text);
    return ini::parse(in);
}

static bool writes(const ini::document& doc) {
    std::ostringstream out;
    const bool ok = ini::write(out, doc);
    CHECK(ok || out.str().empty());
    return ok;
}

static void test_parse() {
    CHECK(parse("").empty());
    CHECK(parse("a=1\n[s]\nb=2\n") == (ini::document{ { "", { { "a", "1" } } }, { "s", { { "b", "2" } } } }));
    CHECK(parse("[s]\na=b=c\n")["s"]["a"] == "b=c");
    CHECK(parse("[s]\r\na=1\r\n")["s"]["a"] == "1");
    CHECK(parse("[s]\nlixo\na=1")["s"] == (ini::section{ { "a", "1" } }));
    CHECK(parse("[\n").empty());
}

static void test_round_trip() {
    const ini::document doc{
        { "", { { "solta", "1" } } },
        { "vazia", {} },
        { "Modulo X", { { "vazio", "" }, { "expr", "a=b" }, { "colchetes", "[x]" }, { "espacos", "  a  " } } },
    };
    std::stringstream stream;
    CHECK(ini::write(stream, doc));
    CHECK(ini::parse(stream) == doc);
}

static void test_write_rejects_ambiguous_text() {
    CHECK(!writes({ { "s", { { "k", "a\n[outra]" } } } }));
    CHECK(!writes({ { "s", { { "k", "a\r" } } } }));
    CHECK(!writes({ { "s", { { "a=b", "c" } } } }));
    CHECK(!writes({ { "s", { { "[a", "b]" } } } }));
    CHECK(!writes({ { "s\n", {} } }));
}

static void test_write_reports_stream_failure() {
    std::ostringstream out;
    out.setstate(std::ios::badbit);
    CHECK(!ini::write(out, { { "s", {} } }));
}

static void test_parse_int() {
    CHECK(ini::parse_int("70") == 70);
    CHECK(ini::parse_int("-5") == -5);
    CHECK(!ini::parse_int(""));
    CHECK(!ini::parse_int("70abc"));
    CHECK(!ini::parse_int("99999999999"));
}

static void test_valid_name() {
    CHECK(config::is_valid_name("minha config 1"));
    CHECK(!config::is_valid_name(""));
    CHECK(!config::is_valid_name("..\\fora"));
    CHECK(!config::is_valid_name("../fora"));
    CHECK(!config::is_valid_name("C:fora"));
}

int main() {
    test_parse();
    test_round_trip();
    test_write_rejects_ambiguous_text();
    test_write_reports_stream_failure();
    test_parse_int();
    test_valid_name();

    if (failures) return 1;
    std::cout << "all config tests passed\n";
    return 0;
}
