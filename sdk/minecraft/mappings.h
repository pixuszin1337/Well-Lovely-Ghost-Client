#pragma once

#include "jni_ref.h"
#include "../../main/welllovely.h"

namespace sdk {
	struct mapped_name {
		const char* mcp;
		const char* notch;
		const char* srg;

		operator const char*() const { return CUSTOM_CLIENT ? mcp : BADLION_CLIENT ? notch : srg; }
	};

	struct mapped_class {
		const char* name;
		const char* notch;

		operator const char*() const { return BADLION_CLIENT ? notch : name; }
	};

	inline jni::local_ref<jclass> find_class(JNIEnv* env, const char* name)
	{
		return { env, welllovely::instance->find_class_quiet(name) };
	}
}
