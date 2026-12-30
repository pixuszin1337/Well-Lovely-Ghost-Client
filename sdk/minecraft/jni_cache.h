#pragma once

#include <jni.h>
#include <unordered_map>
#include <cstdint>

namespace jni_cache {
	jfieldID field(JNIEnv* env, jclass cls, const char* name, const char* sig);

	jmethodID method(JNIEnv* env, jclass cls, const char* name, const char* sig);
}
