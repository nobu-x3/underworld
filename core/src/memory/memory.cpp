module;
#include <cassert>
#include <iostream>

module core;

import :memory;

namespace core::mem {

MemoryManager::MemoryManager(Budgets budgets) {
	backing_.resize(budgets.total());
	byte *base = backing_.data();
	arenas_[static_cast<i32>(MemTag::Render)].reset_to(base, budgets.render);
	base += budgets.render;
	arenas_[static_cast<i32>(MemTag::Logic)].reset_to(base, budgets.logic);
	base += budgets.logic;
	arenas_[static_cast<i32>(MemTag::Physics)].reset_to(base, budgets.physics);
	base += budgets.physics;
	arenas_[static_cast<int>(MemTag::Temp)].reset_to(base, budgets.temp);
	base += budgets.temp;
	arenas_[static_cast<int>(MemTag::Strings)].reset_to(base, budgets.strings);
	base += budgets.strings;
	arenas_[static_cast<int>(MemTag::Filesystem)].reset_to(base, budgets.fs);
	g_instance = this;
}

void MemoryManager::report(std::ostream &os) const {
	auto print = [&](MemTag t, const char *name) {
		auto &a = arenas_[static_cast<i32>(t)];
		os << name << " cap=" << a.capacity() << " used=" << a.used() << " peak=" << a.peak() << " alloc_calls=" << a.alloc_calls() << '\n';
	};
	print(MemTag::Render, "Render\t\t");
	print(MemTag::Logic, "Logic\t\t");
	print(MemTag::Physics, "Physics\t\t");
	print(MemTag::Temp, "Temp\t\t");
	print(MemTag::Strings, "Strings\t\t");
	print(MemTag::Filesystem, "FS\t\t");
}

void MemoryManager::reset(MemTag tag) {
	const auto idx = static_cast<size_t>(tag);
	assert(idx < static_cast<size_t>(MemTag::Count));
	arenas_[idx].reset();
}

void MemoryManager::reset_all() {
	for (auto &a : arenas_)
		a.reset();
}

} // namespace core::mem
