#include "SDL3/SDL_gpu.h"
#include <iostream>

import core;

class App {
  public:
	App() : m_Window({"Game", 800, 600}), m_RenderContext(&m_Window), m_Platform(core::BIND_EVENT_FN(this, &App::on_event)) {}
	void exec() {
		core::render::ShaderInputConfig cfg{"assets/shaders/SPIRV/pull_sprite_batch.vert.spv", SDL_GPU_SHADERSTAGE_VERTEX, SDL_GPU_SHADERFORMAT_SPIRV, 0, 1, 1, 0};
		stl::result<core::render::Shader> shader_res = core::render::Shader::load(m_RenderContext.device(), cfg);
		if (!shader_res) {
			core::Logger::Error(shader_res.error());
		}
		stl::result<core::gameplay::Scene> scene_res = core::gameplay::Scene::deserialize("assets/scenes/test_scene.scene");
		if (!scene_res)
			core::Logger::Error(scene_res.error());
		while (m_Running) {
			stl::result ev_res = m_Platform.pump_events();
			if (!ev_res) {
				core::Logger::Fatal(ev_res.error());
				return;
			}

			if (!m_RenderContext.draw())
				return;

			core::mem::MemoryManager::get()->reset(core::mem::MemTag::Temp);
		}
	}

	void on_event(core::Event &e) {
		core::EventDispatcher dispatcher(e);
		dispatcher.dispatch<core::WindowCloseEvent>(BIND_EVENT_FN(this, &App::on_window_close));
		dispatcher.dispatch<core::WindowResizeEvent>(BIND_EVENT_FN(this, &App::on_window_resize));
		dispatcher.dispatch<core::WindowResizeFinishedEvent>(BIND_EVENT_FN(this, &App::on_window_resize_finished));
		dispatcher.dispatch<core::MouseMovedEvent>(BIND_EVENT_FN(this, &App::on_mouse_moved));
		dispatcher.dispatch<core::MouseButtonEvent>(BIND_EVENT_FN(this, &App::on_mouse_button));
		dispatcher.dispatch<core::KeyPressedEvent>(BIND_EVENT_FN(this, &App::on_key_pressed));
		dispatcher.dispatch<core::KeyReleasedEvent>(BIND_EVENT_FN(this, &App::on_key_released));
	}

  private:
	bool on_window_close(core::WindowCloseEvent &e) {
		m_Running = false;
		return true;
	}
	bool on_window_resize(core::WindowResizeEvent &e) { return true; }
	bool on_window_resize_finished(core::WindowResizeFinishedEvent &e) { return true; }
	bool on_mouse_button(core::MouseButtonEvent &e) { return true; }
	bool on_mouse_moved(core::MouseMovedEvent &e) { return true; }
	bool on_key_pressed(core::KeyPressedEvent &e) { return true; }
	bool on_key_released(core::KeyReleasedEvent &e) { return true; }

  private:
	core::PlatformSubsystem m_Platform;
	core::Window m_Window;
	core::render::RenderContext m_RenderContext;
	bool m_Running = true;
};

int main() {
	core::Logger::Trace("Initializing...");
	App app;
	core::mem::Budgets mem_budget;
	core::mem::MemoryManager mem_mgr{mem_budget};
	core::fs::Filesystem fs;
	stl::tvector<int> vec = stl::make_vector<int>(core::mem::MemTag::Logic);
	vec.reserve(1000);
	for (int i = 0; i < 1000; ++i) {
		vec.push_back(i);
	}
	std::cout << "Hello world " << core::PI << " " << vec.size() << std::endl;
	mem_mgr.report(std::cout);
	app.exec();

	return 0;
}
