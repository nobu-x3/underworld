#include "SDL3/SDL_gpu.h"
#include <iostream>

import core;

class App {
  public:
	App() : m_Window({"Game", 800, 600}), m_RenderContext(&m_Window), m_Platform(core::BIND_EVENT_FN(this, &App::on_event)) {}
	void exec() {
		stl::result<core::gameplay::Scene> scene_res = core::gameplay::Scene::deserialize("assets/scenes/test_scene.scene");
		if (!scene_res)
			core::Logger::Fatal(scene_res.error());
		stl::result<core::render::SceneRenderData> scene_renderdata_res = core::render::SceneRenderData::load(
			m_RenderContext.device(), m_Window.handle(), "assets/shaders/SPIRV/pull_sprite_batch.vert.spv", "assets/shaders/SPIRV/textured_quad.frag.spv", *scene_res);
		if (!scene_renderdata_res)
			core::Logger::Fatal(scene_renderdata_res.error());
		while (m_Running) {
			stl::result ev_res = m_Platform.pump_events();
			if (!ev_res) {
				core::Logger::Fatal(ev_res.error());
				return;
			}

			if (!m_RenderContext.draw(*scene_renderdata_res))
				return;

			core::mem::MemoryManager::get()->reset(core::mem::MemTag::Temp);
		}
		core::mem::MemoryManager::get()->report(std::cout);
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
	app.exec();

	return 0;
}
