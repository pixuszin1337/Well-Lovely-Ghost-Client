#pragma once

#include "module.h"

namespace modules {

	class c_manager {
		std::vector<std::shared_ptr<c_module>> _modules;

		c_module* _binding = nullptr;
	public:
		template<class T, class... A>
		void add(A&&... args)
		{
			_modules.push_back(std::make_shared<T>(std::forward<A>(args)...));
		}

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

			for (auto& m : _modules)
				if (m->keybind == vk)
					m->enabled = !m->enabled;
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
			if (_binding)
			{
				_binding->keybind = (vk == VK_ESCAPE) ? 0 : vk;
				_binding = nullptr;
				return;
			}

			on_key(vk);
		}

		/// Lista completa (pro menu iterar)
		const std::vector<std::shared_ptr<c_module>>& get() const { return _modules; }
	};

	inline std::unique_ptr<c_manager> instance = nullptr;
}
