#include "check.h"
#include "setting.h"

#include <limits>
#include <string>

struct sample {
    setting_list list;
    setting<float> duration{ list, "duration", "Duration", 2.0f, { 1.0f, 5.0f }, "%.1fs" };
    setting<int> count{ list, "count", "Count", 3, { 0, 10 } };
    setting<bool> visible{ list, "visible", "Visible", true };
};

static config_data values(std::map<std::string, std::string> v) {
    config_data data;
    data.values() = std::move(v);
    return data;
}

static void test_declaration_order_and_defaults() {
    sample s;
    CHECK(s.list.items().size() == 3);
    CHECK(std::get<setting<float>*>(s.list.items()[0]) == &s.duration);
    CHECK(std::get<setting<int>*>(s.list.items()[1]) == &s.count);
    CHECK(std::get<setting<bool>*>(s.list.items()[2]) == &s.visible);
    CHECK(s.duration == 2.0f);
    CHECK(s.count == 3);
    CHECK(s.visible);
    CHECK(s.count.format() == "%d");
}

static void test_set_clamps() {
    sample s;
    s.duration.set(99.0f);
    CHECK(s.duration == 5.0f);
    s.duration.set(-std::numeric_limits<float>::infinity());
    CHECK(s.duration == 1.0f);
    s.duration.set(std::numeric_limits<float>::quiet_NaN());
    CHECK(s.duration == 2.0f);
    s.count.set(-1);
    CHECK(s.count == 0);
}

static void test_round_trip() {
    sample a;
    a.duration.set(3.5f);
    a.count.set(7);
    a.visible.set(false);

    config_data data;
    a.list.save(data);
    CHECK(data.values() == (std::map<std::string, std::string>{
        { "duration", "3.500000" }, { "count", "7" }, { "visible", "0" } }));

    sample b;
    b.list.load(data);
    CHECK(b.duration == 3.5f);
    CHECK(b.count == 7);
    CHECK(!b.visible);
}

static void test_load_bad_values() {
    sample s;
    s.duration.set(4.0f);
    s.count.set(9);
    s.visible.set(false);
    s.list.load(values({}));
    CHECK(s.duration == 2.0f);
    CHECK(s.count == 3);
    CHECK(s.visible);

    s.list.load(values({ { "duration", "abc" }, { "count", "7x" }, { "visible", "?" } }));
    CHECK(s.duration == 2.0f);
    CHECK(s.count == 3);
    CHECK(s.visible);

    s.list.load(values({ { "duration", "nan" }, { "count", "500" } }));
    CHECK(s.duration == 2.0f);
    CHECK(s.count == 10);
}

int main() {
    test_declaration_order_and_defaults();
    test_set_clamps();
    test_round_trip();
    test_load_bad_values();

    if (failures) return 1;
    std::cout << "all setting tests passed\n";
    return 0;
}
