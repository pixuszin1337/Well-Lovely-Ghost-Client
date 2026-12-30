#pragma once

#include <jni.h>

#include <string>
#include <type_traits>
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

		T release() { return std::exchange(m_ref, nullptr); }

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

	template<class T>
	constexpr const char* getter_signature()
	{
		if constexpr (std::is_same_v<T, bool>) return "()Z";
		else if constexpr (std::is_same_v<T, int>) return "()I";
		else if constexpr (std::is_same_v<T, float>) return "()F";
		else
		{
			static_assert(std::is_same_v<T, double>, "unsupported JNI type");
			return "()D";
		}
	}

	template<class T>
	constexpr const char* field_signature() { return getter_signature<T>() + 2; }

	template<class T>
	T get(JNIEnv* env, jobject object, const char* name, T fallback = {})
	{
		if (!object)
			return fallback;

		const auto id = find_field(env, class_of(env, object), name, field_signature<T>());
		if (!id)
			return fallback;

		if constexpr (std::is_same_v<T, bool>) return env->GetBooleanField(object, id) != JNI_FALSE;
		else if constexpr (std::is_same_v<T, int>) return env->GetIntField(object, id);
		else if constexpr (std::is_same_v<T, float>) return env->GetFloatField(object, id);
		else return env->GetDoubleField(object, id);
	}

	template<class T>
	void set(JNIEnv* env, jobject object, const char* name, T value)
	{
		if (!object)
			return;

		const auto id = find_field(env, class_of(env, object), name, field_signature<T>());
		if (!id)
			return;

		if constexpr (std::is_same_v<T, bool>) env->SetBooleanField(object, id, value ? JNI_TRUE : JNI_FALSE);
		else if constexpr (std::is_same_v<T, int>) env->SetIntField(object, id, value);
		else if constexpr (std::is_same_v<T, float>) env->SetFloatField(object, id, value);
		else env->SetDoubleField(object, id, value);
	}

	template<class T>
	T call(JNIEnv* env, jobject object, const char* name, T fallback = {})
	{
		if (!object)
			return fallback;

		const auto id = find_method(env, class_of(env, object), name, getter_signature<T>());
		if (!id)
			return fallback;

		T value{};
		if constexpr (std::is_same_v<T, bool>) value = env->CallBooleanMethod(object, id) != JNI_FALSE;
		else if constexpr (std::is_same_v<T, int>) value = env->CallIntMethod(object, id);
		else if constexpr (std::is_same_v<T, float>) value = env->CallFloatMethod(object, id);
		else value = env->CallDoubleMethod(object, id);

		clear_exception(env);
		return value;
	}

	inline local_ref<> get_object(JNIEnv* env, jobject object, const char* name, const char* signature)
	{
		if (!object)
			return {};

		const auto id = find_field(env, class_of(env, object), name, signature);
		return id ? get_object(env, object, id) : local_ref<>();
	}

	inline local_ref<> call_object(JNIEnv* env, jobject object, const char* name, const char* signature)
	{
		if (!object)
			return {};

		const auto id = find_method(env, class_of(env, object), name, signature);
		if (!id)
			return {};

		local_ref<> result(env, env->CallObjectMethod(object, id));
		clear_exception(env);
		return result;
	}

	inline std::string to_string(JNIEnv* env, jobject object)
	{
		if (!object)
			return {};

		const auto text = static_cast<jstring>(object);
		const auto chars = env->GetStringUTFChars(text, nullptr);
		if (!chars)
		{
			clear_exception(env);
			return {};
		}

		std::string result(chars);
		env->ReleaseStringUTFChars(text, chars);
		return result;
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
