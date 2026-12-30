#pragma once

#include "../../module_manager.h"
#include "../../config.h"
#include "../../../../sdk/minecraft/minecraft.h"

#include <mutex>

class c_configs : public c_module {
	char m_name_buf[64] = {};
	std::atomic<bool> m_server_profile{ false };

	/// Escrita pelo tick, lida pelo menu.
	std::mutex m_server_mutex;
	std::string m_current_server;

	std::string current_server() {
		std::lock_guard<std::mutex> lock(m_server_mutex);
		return m_current_server;
	}

	void set_current_server(const std::string& ip) {
		std::lock_guard<std::mutex> lock(m_server_mutex);
		m_current_server = ip;
	}

	std::string detect_server() {
		auto mc = sdk::instance->get_minecraft();
		if (!mc) return "";
		auto ip = sdk::instance->get_server_ip(mc);
		welllovely::instance->get_env()->DeleteLocalRef(mc);
		return ip;
	}

public:
	c_configs() : c_module("Configs", e_category::misc) { show_toggle = false; }

	void on_tick(std::shared_ptr<c_context> ctx) override {
		if (m_server_profile && ctx->ingame) {
			auto ip = detect_server();
			const auto current = current_server();
			if (!ip.empty() && ip != current) {
				set_current_server(ip);
				auto cfgs = config::list(ip);
				if (!cfgs.empty())
					config::load(cfgs[0], ip);
			}
			else if (ip.empty() && !current.empty()) {
				set_current_server("");
			}
		}
	}

	void on_render() override
	{
		bool server_profile = m_server_profile;
		ui::toggle(xorstr_("Server profile"), &server_profile);
		m_server_profile = server_profile;

		const std::string profile = server_profile ? current_server() : std::string();

		if (!profile.empty()) {
			ImGui::SameLine(0, 8);
			ImGui::TextColored(ImVec4(0.575f, 0.553f, 0.616f, 0.8f), "(%s)", profile.c_str());
		}

		ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x - 120);
		ImGui::InputText("##cfgname", m_name_buf, sizeof(m_name_buf));
		ImGui::PopItemWidth();
		ImGui::SameLine(0, 8);
		if (ImGui::Button("Save", ImVec2(100, 0)) && m_name_buf[0]) {
			modules::instance->post([name = std::string(m_name_buf), profile] {
				if (config::save(name, profile))
					config::save_last(name);
			});
		}

		ImGui::Dummy(ImVec2(1, 8));
		ImGui::TextColored(ImVec4(0.575f, 0.553f, 0.616f, 1.0f), "Saved Configs");
		ImGui::Dummy(ImVec2(1, 4));

		auto cfgs = config::list(profile);
		if (cfgs.empty())
			ImGui::TextColored(ImVec4(0.575f, 0.553f, 0.616f, 0.6f), "No configs saved yet.");

		for (const auto& cfg : cfgs) {
			ImGui::PushID(cfg.c_str());
			ImGui::TextColored(ImVec4(0.953f, 0.941f, 0.953f, 1.0f), "%s", cfg.c_str());
			ImGui::SameLine(0, 16);
			if (ImGui::Button("Load", ImVec2(60, 0))) {
				modules::instance->post([cfg, profile] {
					if (config::load(cfg, profile))
						config::save_last(cfg);
				});
			}
			ImGui::SameLine(0, 8);
			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.35f, 0.12f, 0.12f, 1.0f));
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.55f, 0.15f, 0.15f, 1.0f));
			ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.7f, 0.2f, 0.2f, 1.0f));
			if (ImGui::Button("Delete", ImVec2(60, 0)))
				modules::instance->post([cfg, profile] { config::remove(cfg, profile); });
			ImGui::PopStyleColor(3);
			ImGui::PopID();
			ImGui::Dummy(ImVec2(1, 2));
		}
	}
};
