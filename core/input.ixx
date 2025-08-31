module;
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_scancode.h>
struct SDL_Window;

export module core:input;
import :types;

export namespace core::input {
// Remove ScanCode::TYPE enum and use SDL_Scancode directly
using ScanCode = SDL_Scancode;

struct MousePosition {
	f32 x = 0, y = 0;
};

struct MouseState {
	bool RMB = false, LMB = false;
};

struct PollResult {
	SDL_Event event;
	i32 result;
};

class InputSystem {
  public:
	static PollResult poll_events();
	static MousePosition mouse_position();
	static MouseState mouse_state();
	static void set_window_grab(SDL_Window *window, bool value);
	static void show_cursor(bool value);
};
} // namespace core::input
