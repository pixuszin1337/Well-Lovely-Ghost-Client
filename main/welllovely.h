#pragma once

#include "../sdk/includes.h"

namespace welllovely {
	class c_welllovely {
	private:
		JNIEnv* env;
		JavaVM* vm;

		jmethodID findclass_md;
		jobject classloader_obj;
	public:
		/// Se o cheat ainda está rodando (controla o loop principal).
		bool b_running;

		/// Se o menu está aberto.
		bool b_open;

		/// Tenta anexar na JVM.
		bool attach();

		/// Roda o loop principal do cheat.
		void run();

		/// Desmonta o cheat (desfaz hooks, solta refs, destrói contextos).
		void dispose();

		/// Pega o launchwrapper do Forge (necessário pra achar as classes do MC).
		void get_launchwrapper();

		/// Instala os hooks necessários.
		void hook();

		/// Retorna o JNIEnv DA THREAD QUE CHAMA (não o env fixo do attach).
		/// JNIEnv é por-thread; com isso a SDK funciona tanto na thread do cheat quanto
		/// na de render (o hook de SwapBuffers roda na thread principal do jogo, que é Java).
		JNIEnv* get_env() {
			JNIEnv* e = nullptr;
			if (vm)
				vm->GetEnv(reinterpret_cast<void**>(&e), JNI_VERSION_1_6);
			return e;
		}

		const auto get_vm() {
			return vm;
		}

		/// Acha uma classe do MC pelo classloader do Forge (loga via ODS se falhar).
		inline jclass find_class(const char* name) {
				jstring jname = get_env()->NewStringUTF(name);

				jclass cls = reinterpret_cast<jclass>(get_env()->CallObjectMethod(classloader_obj, findclass_md, jname));

				get_env()->DeleteLocalRef(jname);

				wrapper::handle_issue(name, cls);

				return cls;
		}

		/// Igual ao find_class, mas SEM log se falhar (retorna null e limpa exceção
		/// pendente). Pra código que roda todo tick e trata a falha sozinho (ex: ESP).
		inline jclass find_class_quiet(const char* name) {
			jstring jname = get_env()->NewStringUTF(name);

			jclass cls = reinterpret_cast<jclass>(get_env()->CallObjectMethod(classloader_obj, findclass_md, jname));

			get_env()->DeleteLocalRef(jname);

			if (get_env()->ExceptionCheck())
				get_env()->ExceptionClear();

			return cls;
		}
	};

	namespace hooks {
		/// Assinatura (tipo) da função SwapBuffers.
		using swap_buffers_fn = int(__stdcall*)(HDC);

		/// Ponteiro pra SwapBuffers original (o trampoline, pra chamar a de verdade).
		inline swap_buffers_fn oswap_buffers = nullptr;

		/// Wrapper simples do contexto OpenGL, pra facilitar a vida.
		extern std::shared_ptr<wrapper::c_context> gl_context;

		/// O hook em si.
		int __stdcall swap_buffers_hk(HDC);

		/// WndProc original da janela que a gente hooka.
		inline WNDPROC original_wndproc = nullptr;

		/// Janela pra qual o overlay está configurado (muda no fullscreen). Rastreada pra
		/// detectar a troca e pra restaurar o WndProc certo no dispose.
		inline HWND mc_hwnd = nullptr;

		/// O "hook" do WndProc (na real é um subclass da janela, mas tanto faz).
		LRESULT __stdcall wndproc_hk(HWND hwnd, UINT usermsg, WPARAM wparam, LPARAM lparam);
	}

	extern std::unique_ptr<c_welllovely> instance;
}
