#include <iostream>
import core;

int main() {
	Logger::Trace("Initializing...");
	PlatformSubsystem platform{};
	Window window{{"Game", 800, 600}};
	mem::Budgets mem_budget{};
	mem::MemoryManager mem_mgr{mem_budget};
	stl::tvector<int> vec = stl::make_vector<int>(mem_mgr, mem::MemTag::Logic);
	vec.reserve(1000);
	for (int i = 0; i < 1000; ++i) {
		vec.push_back(i);
	}
	std::cout << "Hello world " << PI << " " << vec.size() << std::endl;
	mem_mgr.report(std::cout);
	return 0;
}
