#pragma once

#include "command_queue.h"
#include "module.h"

namespace modules {
	class c_manager {
		std::vector<std::shared_ptr<c_module>> _modules;

		std::atomic<c_module*> _binding{ nullptr };
		command_queue _commands;

		static void flip(c_module& m) { m.enabled = !m.enabled; }

	public:
		template<class T, class... A>
		void add(A&&... args)
		{
			_modules.push_back(std::make_shared<T>(std::forward<A>(args)...));
		}

		void post(command_queue::command cmd) { _commands.post(std::move(cmd)); }

		void process_commands() { _commands.drain(); }

		void toggle(c_module* m) { post([m] { flip(*m); }); }

		void on_tick(std::shared_ptr<c_context> ctx)
		{
			for (auto& m : _modules)
			{
				if (m->enabled)
					m->on_tick(ctx);
				else if (m->was_enabled)
					m->on_disable(ctx);

				m->was_enabled = m->enabled;
			}
		}

		void on_key(int vk)
		{
			if (!vk)
				return;

			post([this, vk] {
				for (auto& m : _modules)
					if (m->keybind == vk)
						flip(*m);
			});
		}

		void begin_bind(c_module* m) { _binding = m; }

		bool is_binding() const { return _binding != nullptr; }

		const c_module* binding() const { return _binding; }

		void feed_key(int vk)
		{
			if (c_module* m = _binding.exchange(nullptr))
			{
				post([m, vk] { m->keybind = (vk == VK_ESCAPE) ? 0 : vk; });
				return;
			}

			on_key(vk);
		}

		const std::vector<std::shared_ptr<c_module>>& get() const { return _modules; }
	};

	inline std::unique_ptr<c_manager> instance = nullptr;
}
