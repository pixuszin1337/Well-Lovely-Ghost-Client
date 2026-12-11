#pragma once

#include "../../module.h"
#include "../../config.h"
#include "../../../../sdk/minecraft/minecraft.h"

class c_configs : public c_module {
	char m_name_buf[64] = {};
	bool m_server_profile = false;
	std::string m_current_server;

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
			if (!ip.empty() && ip != m_current_server) {
				m_current_server = ip;
				auto cfgs = config::list(ip);
				if (!cfgs.empty())
					config::load(cfgs[0], ip);
			}
			else if (ip.empty() && !m_current_server.empty()) {
				m_current_server.clear();
			}
		}
	}

	void on_render() override
	{
		ui::toggle(xorstr_("Server profile"), &m_server_profile);

		if (m_server_profile && !m_current_server.empty()) {
			ImGui::SameLine(0, 8);
			ImGui::TextColored(ImVec4(0.575f, 0.553f, 0.616f, 0.8f), "(%s)", m_current_server.c_str());
		}

		ImGui::PushItemWidth(ImGui::GetContentRegionAvail().x - 120);
		ImGui::InputText("##cfgname", m_name_buf, sizeof(m_name_buf));
		ImGui::PopItemWidth();
		ImGui::SameLine(0, 8);
		if (ImGui::Button("Save", ImVec2(100, 0)) && m_name_buf[0]) {
			if (m_server_profile && !m_current_server.empty()) {
				config::save(m_name_buf, m_current_server);
			}
			else {
				config::save(m_name_buf);
			}
			config::save_last(m_name_buf);
		}

		ImGui::Dummy(ImVec2(1, 8));
		ImGui::TextColored(ImVec4(0.575f, 0.553f, 0.616f, 1.0f), "Saved Configs");
		ImGui::Dummy(ImVec2(1, 4));

		auto cfgs = (m_server_profile && !m_current_server.empty())
			? config::list(m_current_server) : config::list();
		if (cfgs.empty())
			ImGui::TextColored(ImVec4(0.575f, 0.553f, 0.616f, 0.6f), "No configs saved yet.");

		for (const auto& cfg : cfgs) {
			ImGui::PushID(cfg.c_str());
			ImGui::TextColored(ImVec4(0.953f, 0.941f, 0.953f, 1.0f), "%s", cfg.c_str());
			ImGui::SameLine(0, 16);
			if (ImGui::Button("Load", ImVec2(60, 0))) {
				if (m_server_profile && !m_current_server.empty())
					config::load(cfg, m_current_server);
				else
					config::load(cfg);
				config::save_last(cfg);
			}
			ImGui::SameLine(0, 8);
			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.35f, 0.12f, 0.12f, 1.0f));
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.55f, 0.15f, 0.15f, 1.0f));
			ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.7f, 0.2f, 0.2f, 1.0f));
			if (ImGui::Button("Delete", ImVec2(60, 0)))
				config::remove(cfg);
			ImGui::PopStyleColor(3);
			ImGui::PopID();
			ImGui::Dummy(ImVec2(1, 2));
		}
	}
};
