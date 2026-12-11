#pragma once

#include <jni.h>
#include <unordered_map>
#include <mutex>
#include <cstdint>

namespace jni_cache {

	void init(JNIEnv* env);

	jfieldID field(JNIEnv* env, jclass cls, const char* name, const char* sig);

	jmethodID method(JNIEnv* env, jclass cls, const char* name, const char* sig);

	jfieldID static_field(JNIEnv* env, jclass cls, const char* name, const char* sig);

	jmethodID static_method(JNIEnv* env, jclass cls, const char* name, const char* sig);
}
