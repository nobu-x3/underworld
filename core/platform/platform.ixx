module;
#include <functional>

export module core:platform;

import :events;
import :functional;
export import :result;

export namespace core {

using EventFnCallback = stl::function<void(Event &e)>;

class PlatformSubsystem {
  public:
	PlatformSubsystem(EventFnCallback callback);
	~PlatformSubsystem();

	void register_event_watcher(EventFnCallback callback);

	stl::result<> pump_events();

  private:
	EventFnCallback m_EventCallback;
};
} // namespace core
