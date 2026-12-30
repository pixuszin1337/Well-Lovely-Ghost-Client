#pragma once

#include <jni.h>

#include <utility>

namespace jni {
	template<class T = jobject>
	class local_ref {
	public:
		local_ref() = default;
		local_ref(JNIEnv* env, jobject ref) : m_env(env), m_ref(static_cast<T>(ref)) {}
		local_ref(local_ref&& other) noexcept
			: m_env(other.m_env), m_ref(std::exchange(other.m_ref, nullptr)) {}

		local_ref& operator=(local_ref&& other) noexcept
		{
			std::swap(m_env, other.m_env);
			std::swap(m_ref, other.m_ref);
			return *this;
		}

		~local_ref()
		{
			if (m_ref)
				m_env->DeleteLocalRef(m_ref);
		}

		operator T() const { return m_ref; }

	private:
		JNIEnv* m_env = nullptr;
		T m_ref = nullptr;
	};

	inline void clear_exception(JNIEnv* env)
	{
		if (env->ExceptionCheck())
			env->ExceptionClear();
	}

	inline local_ref<jclass> class_of(JNIEnv* env, jobject object)
	{
		return { env, env->GetObjectClass(object) };
	}

	inline local_ref<> get_object(JNIEnv* env, jobject object, jfieldID field)
	{
		return { env, env->GetObjectField(object, field) };
	}

	inline jfieldID find_field(JNIEnv* env, jclass cls, const char* name, const char* signature)
	{
		const auto id = env->GetFieldID(cls, name, signature);
		if (!id)
			clear_exception(env);
		return id;
	}

	inline jmethodID find_method(JNIEnv* env, jclass cls, const char* name, const char* signature)
	{
		const auto id = env->GetMethodID(cls, name, signature);
		if (!id)
			clear_exception(env);
		return id;
	}

	inline jfieldID find_static_field(JNIEnv* env, jclass cls, const char* name, const char* signature)
	{
		const auto id = env->GetStaticFieldID(cls, name, signature);
		if (!id)
			clear_exception(env);
		return id;
	}

	inline jmethodID find_static_method(JNIEnv* env, jclass cls, const char* name, const char* signature)
	{
		const auto id = env->GetStaticMethodID(cls, name, signature);
		if (!id)
			clear_exception(env);
		return id;
	}

	template<class F>
	void for_each(JNIEnv* env, jobjectArray array, F&& visit)
	{
		const jsize count = env->GetArrayLength(array);
		for (jsize i = 0; i < count; ++i)
		{
			const local_ref<> item(env, env->GetObjectArrayElement(array, i));
			if (item)
				visit(static_cast<jobject>(item));
			else
				clear_exception(env);
		}
	}

	inline local_ref<jobjectArray> list_to_array(JNIEnv* env, jobject list)
	{
		const auto cls = class_of(env, list);
		const auto to_array = find_method(env, cls, "toArray", "()[Ljava/lang/Object;");
		if (!to_array)
			return {};

		local_ref<jobjectArray> array(env, env->CallObjectMethod(list, to_array));
		clear_exception(env);
		return array;
	}
}
