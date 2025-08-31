module;
#include "SDL3/SDL_video.h"
#include <SDL3/SDL.h>

module core;

import :window;

namespace core {
Window::Window(WindowConfig config) : m_Window(SDL_CreateWindow(config.title, config.width, config.height, SDL_WINDOW_RESIZABLE)) {}

Window::~Window() {
	if (m_Window) {
		SDL_DestroyWindow(m_Window);
		m_Window = nullptr;
	}
}

Window::Window(Window &&other) noexcept : m_Window(other.m_Window) { other.m_Window = nullptr; }

Window &Window::operator=(Window &&other) noexcept {
	m_Window = other.m_Window;
	other.m_Window = nullptr;
	return *this;
}
} // namespace core
