module;
#include <SDL3/SDL.h>
#include <cassert>

module core;
import :platform;
import :events;

static bool app_lifecycle_watcher(void *userdata, SDL_Event *event) {
	/* This callback may be on a different thread, so let's
	 * push these events as USER events so they appear
	 * in the main thread's event loop.
	 *
	 * That allows us to cancel drawing before/after we finish
	 * drawing a frame, rather than mid-draw (which can crash!).
	 */
	if (event->type == SDL_EVENT_DID_ENTER_BACKGROUND) {
		SDL_Event evt;
		evt.type = SDL_EVENT_USER;
		evt.user.code = 0;
		SDL_PushEvent(&evt);
	} else if (event->type == SDL_EVENT_WILL_ENTER_FOREGROUND) {
		SDL_Event evt;
		evt.type = SDL_EVENT_USER;
		evt.user.code = 1;
		SDL_PushEvent(&evt);
	}
	return false;
}

namespace core {

PlatformSubsystem::PlatformSubsystem(EventFnCallback callback) : m_EventCallback(callback) {
	SDL_Init(SDL_INIT_VIDEO);
	SDL_AddEventWatch(app_lifecycle_watcher, nullptr);
}

PlatformSubsystem::~PlatformSubsystem() { SDL_Quit(); }

static core::MouseButton map_sdl_button(u8 sdl_btn) {
	switch (sdl_btn) {
	case SDL_BUTTON_RIGHT:
		return core::MouseButton::RMB;
	case SDL_BUTTON_MIDDLE:
		return core::MouseButton::MMB;
	default:
		return core::MouseButton::LMB;
	}
}

stl::result<> PlatformSubsystem::pump_events() {
	assert(m_EventCallback);
	if (!m_EventCallback) {
		return stl::make_error("Event callback not registered.");
	}
	SDL_Event sev;
	while (SDL_PollEvent(&sev)) {
		switch (sev.type) {
		case SDL_EVENT_WINDOW_RESIZED:
		case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED: {
			// data1/data2 carry the new size per SDL3 docs.
			WindowResizeEvent e(static_cast<u64>(sev.window.data1), static_cast<u64>(sev.window.data2));
			m_EventCallback(e);
			break;
		}
		case SDL_EVENT_WINDOW_CLOSE_REQUESTED: {
			WindowCloseEvent e;
			m_EventCallback(e);
			break;
		}
		case SDL_EVENT_KEY_DOWN: {
			// use key.key (SDL_Keycode) or scancode, your choice.
			KeyPressedEvent e(static_cast<u64>(sev.key.key));
			m_EventCallback(e);
			break;
		}
		case SDL_EVENT_KEY_UP: {
			KeyReleasedEvent e(static_cast<u64>(sev.key.key));
			m_EventCallback(e);
			break;
		}
		case SDL_EVENT_MOUSE_MOTION: {
			// Your MouseMovedEvent currently takes (s32 new_x, s32 new_y).
			// decide whether you want absolute coords (motion.x/motion.y)
			// or deltas (motion.xrel/motion.yrel). Here I pass deltas:
			MouseMovedEvent e(static_cast<i32>(sev.motion.xrel), static_cast<i32>(sev.motion.yrel));
			m_EventCallback(e);
			break;
		}
		case SDL_EVENT_MOUSE_BUTTON_DOWN:
		case SDL_EVENT_MOUSE_BUTTON_UP: {
			bool isDown = (sev.type == SDL_EVENT_MOUSE_BUTTON_DOWN);
			MouseButton btn = map_sdl_button(sev.button.button);
			MouseButtonEvent e(btn, isDown);
			m_EventCallback(e);
			break;
		}
		default:
			// ignore/all other events
			break;
		}
	}
	return stl::result_success();
}

void PlatformSubsystem::register_event_watcher(EventFnCallback callback) { m_EventCallback = callback; }

} // namespace core
