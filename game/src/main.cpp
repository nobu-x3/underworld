#include <iostream>
import core;

class App {
  public:
	App() : m_Window({"Game", 800, 600}), m_RenderContext(&m_Window) {}
	void exec() {
		while (!m_Platform.pump_events()) {
			if (!m_RenderContext.draw())
				return;
		}
	}

  private:
	core::PlatformSubsystem m_Platform{};
	core::Window m_Window;
	core::render::RenderContext m_RenderContext;
};

int main() {
	core::Logger::Trace("Initializing...");
	App app{};
	core::mem::Budgets mem_budget{};
	core::mem::MemoryManager mem_mgr{mem_budget};
	stl::tvector<int> vec = stl::make_vector<int>(mem_mgr, core::mem::MemTag::Logic);
	vec.reserve(1000);
	for (int i = 0; i < 1000; ++i) {
		vec.push_back(i);
	}
	std::cout << "Hello world " << core::PI << " " << vec.size() << std::endl;
	mem_mgr.report(std::cout);
	app.exec();

	return 0;
}
