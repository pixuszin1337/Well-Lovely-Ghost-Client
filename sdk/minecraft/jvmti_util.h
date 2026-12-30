#pragma once

#include "jni_ref.h"

#include <jvmti.h>

#include <string>
#include <vector>

extern jvmtiEnv* jvmti_env;

namespace jvmti {
	template<class T>
	struct buffer {
		T* data = nullptr;
		jint count = 0;

		buffer() = default;
		buffer(const buffer&) = delete;
		buffer& operator=(const buffer&) = delete;

		~buffer()
		{
			if (data)
				jvmti_env->Deallocate(reinterpret_cast<unsigned char*>(data));
		}

		T* begin() const { return data; }
		T* end() const { return data + count; }
	};

	class loaded_classes {
	public:
		explicit loaded_classes(JNIEnv* env) : m_env(env)
		{
			jvmti_env->GetLoadedClasses(&m_classes.count, &m_classes.data);
		}

		loaded_classes(const loaded_classes&) = delete;
		loaded_classes& operator=(const loaded_classes&) = delete;

		~loaded_classes()
		{
			for (const auto cls : m_classes)
				m_env->DeleteLocalRef(cls);
		}

		jclass* begin() const { return m_classes.begin(); }
		jclass* end() const { return m_classes.end(); }

	private:
		JNIEnv* m_env;
		buffer<jclass> m_classes;
	};

	struct member {
		std::string name;
		std::string signature;
		jint modifiers = 0;

		bool is_static() const { return modifiers & 0x0008; }
		bool is_final() const { return modifiers & 0x0010; }
	};

	inline std::string text_or_unknown(const buffer<char>& text)
	{
		return text.data ? text.data : "?";
	}

	inline std::string signature_of(jclass cls)
	{
		buffer<char> signature;
		jvmti_env->GetClassSignature(cls, &signature.data, nullptr);
		return signature.data ? signature.data : "";
	}

	inline std::vector<member> fields_of(jclass cls)
	{
		buffer<jfieldID> ids;
		jvmti_env->GetClassFields(cls, &ids.count, &ids.data);

		std::vector<member> fields;
		for (const auto id : ids)
		{
			buffer<char> name, signature;
			jint modifiers = 0;
			jvmti_env->GetFieldName(cls, id, &name.data, &signature.data, nullptr);
			jvmti_env->GetFieldModifiers(cls, id, &modifiers);
			fields.push_back({ text_or_unknown(name), text_or_unknown(signature), modifiers });
		}
		return fields;
	}

	inline std::vector<member> methods_of(jclass cls)
	{
		buffer<jmethodID> ids;
		jvmti_env->GetClassMethods(cls, &ids.count, &ids.data);

		std::vector<member> methods;
		for (const auto id : ids)
		{
			buffer<char> name, signature;
			jvmti_env->GetMethodName(id, &name.data, &signature.data, nullptr);
			methods.push_back({ text_or_unknown(name), text_or_unknown(signature) });
		}
		return methods;
	}

	template<class F>
	jni::local_ref<jclass> find_loaded_class(JNIEnv* env, F&& matches)
	{
		for (const auto cls : loaded_classes(env))
			if (matches(signature_of(cls)))
				return { env, env->NewLocalRef(cls) };
		return {};
	}
}
