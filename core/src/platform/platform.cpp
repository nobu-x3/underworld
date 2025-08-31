module;
#include <SDL3/SDL.h>

module core;
import :platform;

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
PlatformSubsystem::PlatformSubsystem() {
	SDL_Init(SDL_INIT_VIDEO);
	SDL_AddEventWatch(app_lifecycle_watcher, nullptr);
}

bool PlatformSubsystem::pump_events() {
	SDL_Event evt;
	while (SDL_PollEvent(&evt)) {
		if (evt.type == SDL_EVENT_QUIT) {
			return true;
		}
	}
	return false;
}

PlatformSubsystem::~PlatformSubsystem() { SDL_Quit(); }
} // namespace core
