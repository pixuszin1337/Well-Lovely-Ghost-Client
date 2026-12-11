#include "jni_cache.h"
#include <string>

static std::unordered_map<uint64_t, jfieldID>  s_fields;
static std::unordered_map<uint64_t, jmethodID> s_methods;
static std::once_flag s_init_flag;
static bool s_initialized = false;

static uint64_t fnv1a(const char* a, const char* b, const char* c)
{
	uint64_t h = 14695981039346656037ULL;
	for (const char* s = a; *s; ++s) { h ^= (uint8_t)*s; h *= 1099511628211ULL; }
	h ^= 0; h *= 1099511628211ULL;
	for (const char* s = b; *s; ++s) { h ^= (uint8_t)*s; h *= 1099511628211ULL; }
	h ^= 0; h *= 1099511628211ULL;
	for (const char* s = c; *s; ++s) { h ^= (uint8_t)*s; h *= 1099511628211ULL; }
	return h;
}

static uint64_t make_key(jclass cls, const char* name, const char* sig, bool is_static)
{
	uint64_t base = fnv1a(name, sig, is_static ? "s" : "i");
	base ^= reinterpret_cast<uintptr_t>(cls) * 2654435761ULL;
	return base;
}

void jni_cache::init(JNIEnv* env)
{
	s_initialized = true;
}

jfieldID jni_cache::field(JNIEnv* env, jclass cls, const char* name, const char* sig)
{
	uint64_t key = make_key(cls, name, sig, false);

	auto it = s_fields.find(key);
	if (it != s_fields.end())
		return it->second;

	jfieldID fid = env->GetFieldID(cls, name, sig);
	if (fid)
		s_fields[key] = fid;

	return fid;
}

jmethodID jni_cache::method(JNIEnv* env, jclass cls, const char* name, const char* sig)
{
	uint64_t key = make_key(cls, name, sig, false);

	auto it = s_methods.find(key);
	if (it != s_methods.end())
		return it->second;

	jmethodID mid = env->GetMethodID(cls, name, sig);
	if (mid)
		s_methods[key] = mid;

	return mid;
}

jfieldID jni_cache::static_field(JNIEnv* env, jclass cls, const char* name, const char* sig)
{
	uint64_t key = make_key(cls, name, sig, true);

	auto it = s_fields.find(key);
	if (it != s_fields.end())
		return it->second;

	jfieldID fid = env->GetStaticFieldID(cls, name, sig);
	if (fid)
		s_fields[key] = fid;

	return fid;
}

jmethodID jni_cache::static_method(JNIEnv* env, jclass cls, const char* name, const char* sig)
{
	uint64_t key = make_key(cls, name, sig, true);

	auto it = s_methods.find(key);
	if (it != s_methods.end())
		return it->second;

	jmethodID mid = env->GetStaticMethodID(cls, name, sig);
	if (mid)
		s_methods[key] = mid;

	return mid;
}
