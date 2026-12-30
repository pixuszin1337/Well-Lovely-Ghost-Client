#pragma once

#include "impl.h"
#include "../../module.h"
#include "../../../../sdk/minecraft/jvmti_util.h"
#include "../../../../sdk/minecraft/mappings.h"

#include <atomic>
#include <chrono>
#include <cstring>
#include <mutex>

class c_nickhider : public c_module {
public:
	c_nickhider() : c_module("Nick Hider", e_category::render) {}

	void on_tick(std::shared_ptr<c_context> ctx) override
	{
		const auto env = welllovely::instance->get_env();
		if (!env || !ctx->local || !ctx->local->get_object())
			return;

		jni::clear_exception(env);

		const auto player = ctx->local->get_object();
		const auto fake = fake_name();
		if (fake.empty())
			return;

		resolve(env, player);
		const auto error = hide_entity_name(env, player, fake);
		hide_tab_name(env, player, fake);
		m_status = m_entity_hidden ? active_status() : error;
	}

	void on_disable(std::shared_ptr<c_context> ctx) override
	{
		const auto env = welllovely::instance->get_env();
		if (!env || !ctx || !ctx->local || !ctx->local->get_object())
			return;

		restore(env, ctx->local->get_object());
		set_original_name({});
		m_status = "";
	}

	void on_render() override
	{
		char name[max_name] = {};
		strncpy_s(name, fake_name().c_str(), _TRUNCATE);
		if (ImGui::InputText("Fake Name", name, sizeof(name)))
			set_fake_name(name);

		const char* status = m_status;
		if (!*status)
			return;

		const bool active = std::strncmp(status, "Active", 6) == 0;
		ImGui::Dummy({ 1, 4 });
		ImGui::TextColored(active ? ImVec4(0.4f, 1.f, 0.4f, 1.f) : ImVec4(1.f, 0.7f, 0.3f, 1.f), "%s", status);

		if (const auto original = original_name(); !original.empty())
		{
			ImGui::SameLine();
			ImGui::TextColored(ImVec4(0.575f, 0.553f, 0.616f, 1.f), "(%s)", original.c_str());
		}
	}

	void save_config(config_data& d) override { d.set_str("nh_name", fake_name().c_str()); }
	void load_config(const config_data& d) override { set_fake_name(d.get_str("nh_name", default_name)); }

private:
	using clock = std::chrono::steady_clock;

	static constexpr size_t max_name = 32;
	static constexpr const char* default_name = "WellLovely";
	static constexpr const char* string_type = "Ljava/lang/String;";
	static constexpr const char* profile_type = "Lcom/mojang/authlib/GameProfile;";

	static jfieldID find_field_by_type(JNIEnv* env, jobject object, const char* type)
	{
		for (auto cls = jni::class_of(env, object); cls; cls = { env, env->GetSuperclass(cls) })
			for (const auto& field : jvmti::fields_of(cls))
				if (!field.is_static() && field.signature.find(type) != std::string::npos)
					return jni::find_field(env, cls, field.name.c_str(), field.signature.c_str());
		return nullptr;
	}

	static jfieldID find_field(JNIEnv* env, jobject object, std::initializer_list<const char*> names, const char* signature, const char* type)
	{
		const auto cls = jni::class_of(env, object);
		for (const auto name : names)
			if (const auto id = jni::find_field(env, cls, name, signature))
				return id;
		return find_field_by_type(env, object, type);
	}

	static jmethodID find_player_info(JNIEnv* env, jobject handler)
	{
		const auto cls = jni::class_of(env, handler);
		if (const auto id = jni::find_method(env, cls, CUSTOM_CLIENT ? "getPlayerInfo" : "func_175104_a",
			"(Ljava/lang/String;)Lnet/minecraft/client/network/NetworkPlayerInfo;"))
			return id;

		for (const auto& method : jvmti::methods_of(cls))
			if (method.signature.find("(Ljava/lang/String;)") != std::string::npos && method.signature.find("PlayerInfo") != std::string::npos)
				if (const auto id = jni::find_method(env, cls, method.name.c_str(), method.signature.c_str()))
					return id;
		return nullptr;
	}

	void resolve(JNIEnv* env, jobject player)
	{
		if (m_name && m_player_info)
			return;

		const auto now = clock::now();
		if (now < m_next_resolve)
			return;
		m_next_resolve = now + std::chrono::seconds(3);

		if (!m_profile)
			m_profile = find_field(env, player, { "gameProfile", "field_146106_i" }, profile_type, "GameProfile");
		if (m_profile && !m_name)
			if (const auto profile = jni::get_object(env, player, m_profile))
				m_name = find_field(env, profile, { "name" }, string_type, string_type);

		if (!m_handler)
			m_handler = find_field(env, player, { sdk::mapped_name{ "sendQueue", "g", "field_71174_a" } },
				"Lnet/minecraft/client/network/NetHandlerPlayClient;", "NetHandler");
		if (m_handler && !m_player_info)
			if (const auto handler = jni::get_object(env, player, m_handler))
				m_player_info = find_player_info(env, handler);
	}

	std::string read_name(JNIEnv* env, jobject profile) const
	{
		return jni::to_string(env, jni::get_object(env, profile, m_name));
	}

	bool write_name(JNIEnv* env, jobject profile, const std::string& name) const
	{
		const jni::local_ref<> value(env, env->NewStringUTF(name.c_str()));
		if (value)
			env->SetObjectField(profile, m_name, value);

		const bool written = value && !env->ExceptionCheck();
		jni::clear_exception(env);
		return written;
	}

	const char* hide_entity_name(JNIEnv* env, jobject player, const std::string& fake)
	{
		if (!m_profile)
			return "Profile FID null";
		if (!m_name)
			return "Name FID null";

		const auto profile = jni::get_object(env, player, m_profile);
		if (!profile)
			return "GP object null";

		auto current = jni::to_string(env, jni::call_object(env, profile, "getName", "()Ljava/lang/String;"));
		if (current.empty())
			current = read_name(env, profile);
		if (current.empty())
			return "GP name empty";

		if (original_name().empty())
			set_original_name(current);

		if (current != fake && !write_name(env, profile, fake))
			return "SetField threw";

		m_entity_hidden = true;
		return "";
	}

	jni::local_ref<> tab_profile(JNIEnv* env, jobject player, std::initializer_list<std::string> names)
	{
		if (!m_handler || !m_player_info || !m_name)
			return {};

		const auto handler = jni::get_object(env, player, m_handler);
		if (!handler)
			return {};

		for (const auto& name : names)
		{
			if (name.empty())
				continue;

			const jni::local_ref<> text(env, env->NewStringUTF(name.c_str()));
			const jni::local_ref<> info(env, env->CallObjectMethod(handler, m_player_info, static_cast<jobject>(text)));
			jni::clear_exception(env);
			if (!info)
				continue;

			if (!m_info_profile)
				m_info_profile = find_field(env, info, { "gameProfile", "field_178863_b" }, profile_type, "GameProfile");
			return m_info_profile ? jni::get_object(env, info, m_info_profile) : jni::local_ref<>();
		}
		return {};
	}

	void hide_tab_name(JNIEnv* env, jobject player, const std::string& fake)
	{
		const auto now = clock::now();
		if (!m_tab_name.empty() && now < m_next_tab_check)
			return;
		m_next_tab_check = now + std::chrono::milliseconds(500);

		const auto profile = tab_profile(env, player, { original_name(), m_tab_name });
		if (profile && read_name(env, profile) != fake && write_name(env, profile, fake))
			m_tab_name = fake;
	}

	void restore(JNIEnv* env, jobject player)
	{
		const auto original = original_name();
		if (original.empty())
			return;

		if (m_entity_hidden)
			if (const auto profile = jni::get_object(env, player, m_profile))
				write_name(env, profile, original);
		m_entity_hidden = false;

		if (!m_tab_name.empty())
			if (const auto profile = tab_profile(env, player, { m_tab_name, original }))
				write_name(env, profile, original);
		m_tab_name.clear();
	}

	const char* active_status() const
	{
		return !m_tab_name.empty() ? "Active + Tab" : m_player_info ? "Active" : "Active (tab: resolving)";
	}

	std::string fake_name() const
	{
		std::lock_guard lock(m_mutex);
		return m_fake_name;
	}

	void set_fake_name(const std::string& name)
	{
		std::lock_guard lock(m_mutex);
		m_fake_name = name.substr(0, max_name - 1);
	}

	std::string original_name() const
	{
		std::lock_guard lock(m_mutex);
		return m_original_name;
	}

	void set_original_name(const std::string& name)
	{
		std::lock_guard lock(m_mutex);
		m_original_name = name;
	}

	mutable std::mutex m_mutex;
	std::string m_fake_name = default_name;
	std::string m_original_name;

	std::atomic<const char*> m_status{ "" };
	std::string m_tab_name;
	bool m_entity_hidden = false;

	jfieldID m_profile = nullptr;
	jfieldID m_name = nullptr;
	jfieldID m_handler = nullptr;
	jfieldID m_info_profile = nullptr;
	jmethodID m_player_info = nullptr;
	clock::time_point m_next_resolve{};
	clock::time_point m_next_tab_check{};
};
