#include "check.h"
#include "jni_ref.h"

#include <cstdint>
#include <type_traits>
#include <vector>

static std::vector<jobject> deleted;
static bool pending = false;

static jobject ref(std::uintptr_t id) { return reinterpret_cast<jobject>(id); }

static void JNICALL delete_local_ref(JNIEnv*, jobject object) { deleted.push_back(object); }
static jboolean JNICALL exception_check(JNIEnv*) { return pending ? JNI_TRUE : JNI_FALSE; }
static void JNICALL exception_clear(JNIEnv*) { pending = false; }
static jsize JNICALL get_array_length(JNIEnv*, jarray) { return 3; }

static jobject JNICALL get_object_array_element(JNIEnv*, jobjectArray, jsize i) {
    if (i == 1) {
        pending = true;
        return nullptr;
    }
    return ref(100 + i);
}

static jfieldID JNICALL get_field_id(JNIEnv*, jclass, const char*, const char*) {
    pending = true;
    return nullptr;
}

struct fake_env {
    JNINativeInterface_ table{};
    JNIEnv env{};

    fake_env() {
        deleted.clear();
        pending = false;
        table.DeleteLocalRef = delete_local_ref;
        table.ExceptionCheck = exception_check;
        table.ExceptionClear = exception_clear;
        table.GetArrayLength = get_array_length;
        table.GetObjectArrayElement = get_object_array_element;
        table.GetFieldID = get_field_id;
        env.functions = &table;
    }
};

static void test_deletes_once() {
    fake_env fake;
    {
        jni::local_ref<> a(&fake.env, ref(1));
        jni::local_ref<> b(std::move(a));
        CHECK(!a);
        CHECK(b == ref(1));
        CHECK(deleted.empty());
    }
    CHECK(deleted == std::vector<jobject>{ ref(1) });
}

static void test_null_and_empty_are_not_deleted() {
    fake_env fake;
    {
        jni::local_ref<> null(&fake.env, nullptr);
        jni::local_ref<> empty;
        CHECK(!null);
        CHECK(!empty);
    }
    CHECK(deleted.empty());
}

static void test_move_assignment_releases_both() {
    fake_env fake;
    {
        jni::local_ref<> a(&fake.env, ref(1));
        a = jni::local_ref<>(&fake.env, ref(2));
        CHECK(a == ref(2));
        CHECK(deleted == std::vector<jobject>{ ref(1) });
    }
    CHECK((deleted == std::vector<jobject>{ ref(1), ref(2) }));
}

static void test_for_each_skips_null_and_releases() {
    fake_env fake;
    std::vector<jobject> seen;
    jni::for_each(&fake.env, nullptr, [&](jobject item) { seen.push_back(item); });
    CHECK((seen == std::vector<jobject>{ ref(100), ref(102) }));
    CHECK(deleted == seen);
    CHECK(!pending);
}

static void test_missing_field_clears_exception() {
    fake_env fake;
    CHECK(!jni::find_field(&fake.env, nullptr, "x", "I"));
    CHECK(!pending);
}

static_assert(!std::is_copy_constructible_v<jni::local_ref<>>);

int main() {
    test_deletes_once();
    test_null_and_empty_are_not_deleted();
    test_move_assignment_releases_both();
    test_for_each_skips_null_and_releases();
    test_missing_field_clears_exception();

    if (failures) return 1;
    std::cout << "all jni_ref tests passed\n";
    return 0;
}
