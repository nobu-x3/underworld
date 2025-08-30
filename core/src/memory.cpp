module;
#include <iostream>

module core;

import :memory;

namespace mem {

MemoryManager::MemoryManager(Budgets budgets) {
	const size_t sum = budgets.render + budgets.logic + budgets.physics;
	backing_.resize(sum);
	byte *base = backing_.data();
	arenas_[static_cast<int>(MemTag::Render)].reset_to(base, budgets.render);
	base += budgets.render;
	arenas_[static_cast<int>(MemTag::Logic)].reset_to(base, budgets.logic);
	base += budgets.logic;
	arenas_[static_cast<int>(MemTag::Physics)].reset_to(base, budgets.physics);
}

void MemoryManager::report(std::ostream &os) const {
	auto print = [&](MemTag t, const char *name) {
		auto &a = arenas_[static_cast<int>(t)];
		os << name << " cap=" << a.capacity() << " used=" << a.used() << " peak=" << a.peak() << " alloc_calls=" << a.alloc_calls() << '\n';
	};
	print(MemTag::Render, "Render ");
	print(MemTag::Logic, "Logic  ");
	print(MemTag::Physics, "Physics");
}

void MemoryManager::reset(MemTag tag) { arenas_[static_cast<int>(tag)].reset(); }

void MemoryManager::reset_all() {
	for (auto &a : arenas_)
		a.reset();
}

} // namespace mem