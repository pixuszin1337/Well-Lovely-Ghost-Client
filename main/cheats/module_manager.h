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

		/// Agenda uma mudança de estado para a thread de tick.
		void post(command_queue::command cmd) { _commands.post(std::move(cmd)); }

		/// Chamar apenas na thread de tick, inclusive fora de um mundo (o menu funciona lá).
		void process_commands() { _commands.drain(); }

		/// Os módulos vivem até o fim do processo, então o ponteiro continua válido na fila.
		void toggle(c_module* m) { post([m] { flip(*m); }); }

		void on_tick(std::shared_ptr<c_context> ctx)
		{
			for (auto& m : _modules)
			{
				if (m->enabled)
					m->on_tick(ctx);
				else if (m->was_enabled) /// acabou de desligar
					m->on_disable(ctx);

				m->was_enabled = m->enabled;
			}
		}

		/// Toggle no(s) módulo(s) cujo keybind == vk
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

		/// Começa a capturar uma nova tecla para o módulo m (chamado pelo botão do menu)
		void begin_bind(c_module* m) { _binding = m; }

		/// Há alguém esperando uma tecla?
		bool is_binding() const { return _binding != nullptr; }

		/// Qual módulo está capturando (pro menu destacar o botão)
		const c_module* binding() const { return _binding; }

		/// Recebe uma tecla do wndproc. Se estamos capturando, grava o bind (Esc = remover);
		/// senão, faz o toggle normal.
		void feed_key(int vk)
		{
			if (c_module* m = _binding.exchange(nullptr))
			{
				post([m, vk] { m->keybind = (vk == VK_ESCAPE) ? 0 : vk; });
				return;
			}

			on_key(vk);
		}

		/// Lista completa (pro menu iterar)
		const std::vector<std::shared_ptr<c_module>>& get() const { return _modules; }
	};

	inline std::unique_ptr<c_manager> instance = nullptr;
}
