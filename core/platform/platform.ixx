export module core:platform;

export namespace core {
class PlatformSubsystem {
  public:
	PlatformSubsystem();
	~PlatformSubsystem();

	// returns true if should quit
	// @TODO: obv temporary until I set up an event system;
	bool pump_events();
};
} // namespace core
