module;
#include <sstream>
#include <string>

export module core:events;

export import :utils;
export import :types;

export namespace core {
enum class EventType {
	None = 0,
	WindowClose,
	WindowResize,
	WindowResizeFinished,
	WindowFocus,
	WindowLostFocus,
	WindowMoved,
	KeyPressed,
	KeyReleased,
	KeyTyped,
	MouseButton,
	MouseMoved,
	MouseScrolled,
};

namespace EventCategory {
enum ENUM {
	None = 0,
	EventCategoryApplication = BIT(0),
	EventCategoryInput = BIT(1),
	EventCategoryKeyboard = BIT(2),
	EventCategoryMouse = BIT(3),
	EventCategoryMouseButton = BIT(4),
};
}

#define EVENT_CLASS_TYPE(type)                                                                                                                                                     \
	static EventType get_static_type() { return EventType::type; }                                                                                                                 \
	virtual EventType get_event_type() const override { return get_static_type(); }                                                                                                \
	virtual const char *get_name() const override { return #type; }

#define EVENT_CLASS_CATEGORY(category)                                                                                                                                             \
	virtual int get_category_flags() const override { return category; }

class Event {
  public:
	virtual ~Event() = default;
	bool Handled = false;
	virtual EventType get_event_type() const = 0;
	virtual const char *get_name() const = 0;
	virtual int get_category_flags() const = 0;
	virtual std::string to_string() const { return get_name(); }
	inline bool is_in_category(EventCategory::ENUM category) { return get_category_flags() & category; }
};

class EventDispatcher {
  public:
	EventDispatcher(Event &event) : m_Event(event) {}
	template <typename T, typename F> bool dispatch(const F &func) {
		if (m_Event.get_event_type() == T::get_static_type()) {
			m_Event.Handled |= func(static_cast<T &>(m_Event));
			return true;
		}
		return false;
	}

  private:
	Event &m_Event;
};

class WindowResizeEvent final : public Event {
  public:
	WindowResizeEvent(u64 width, u64 height) : m_Width(width), m_Height(height) {}
	u64 width() const { return m_Width; }
	u64 height() const { return m_Height; }
	std::string to_string() const final {
		std::stringstream ss;
		ss << "WindowResizeEvent: " << m_Width << ", " << m_Height;
		return ss.str();
	}
	EVENT_CLASS_TYPE(WindowResize)
	EVENT_CLASS_CATEGORY(EventCategory::EventCategoryApplication)
  private:
	u64 m_Width, m_Height;
};

class WindowResizeFinishedEvent final : public Event {
  public:
	WindowResizeFinishedEvent() = default;
	EVENT_CLASS_TYPE(WindowResizeFinished);
	EVENT_CLASS_CATEGORY(EventCategory::EventCategoryApplication)
};

class WindowCloseEvent final : public Event {
  public:
	WindowCloseEvent() = default;
	EVENT_CLASS_TYPE(WindowClose);
	EVENT_CLASS_CATEGORY(EventCategory::EventCategoryApplication)
};

enum class MouseButton { LMB, RMB, MMB };

class MouseButtonEvent final : public Event {
  public:
	MouseButtonEvent(MouseButton button, bool isDown) : m_Button(button), m_IsDown(isDown) {}
	bool is_down() const { return m_IsDown; }
	MouseButton button() const { return m_Button; }
	std::string to_string() const final {
		std::stringstream ss;
		ss << "MouseButtonEvent: ";
		switch (m_Button) {
		case MouseButton::RMB:
			ss << "RMB";
			break;
		case MouseButton::MMB:
			ss << "MMB";
			break;
		default:
			ss << "LMB";
			break;
		}
		ss << ", is down: " << m_IsDown;
		return ss.str();
	}

	EVENT_CLASS_TYPE(MouseButton)
	EVENT_CLASS_CATEGORY(EventCategory::EventCategoryMouseButton)
  private:
	MouseButton m_Button;
	bool m_IsDown;
};

class MouseMovedEvent final : public Event {
  public:
	MouseMovedEvent(i32 new_x, i32 new_y) : m_X(new_x), m_Y(new_y) {}
	i32 x() const { return m_X; }
	i32 y() const { return m_Y; }
	std::string to_string() const final {
		std::stringstream ss;
		ss << "MouseMovedEvent: delta x: " << m_X << ", delta y: " << m_Y;
		return ss.str();
	}

	EVENT_CLASS_TYPE(MouseMoved)
	EVENT_CLASS_CATEGORY(EventCategory::EventCategoryMouse)
  private:
	i32 m_X;
	i32 m_Y;
};

class KeyPressedEvent final : public Event {
  public:
	KeyPressedEvent(u64 param) : m_State(param) {}
	u64 state() const { return m_State; }
	EVENT_CLASS_TYPE(KeyPressed)
	EVENT_CLASS_CATEGORY(EventCategory::EventCategoryKeyboard)
  private:
	u64 m_State;
};

class KeyReleasedEvent final : public Event {
  public:
	KeyReleasedEvent(u64 param) : m_State(param) {}
	u64 state() const { return m_State; }
	EVENT_CLASS_TYPE(KeyReleased)
	EVENT_CLASS_CATEGORY(EventCategory::EventCategoryKeyboard)
  private:
	u64 m_State;
};
} // namespace core
