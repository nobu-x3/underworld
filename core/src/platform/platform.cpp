module;
#include <SDL3/SDL.h>

module core;
import :platform;

PlatformSubsystem::PlatformSubsystem() { SDL_Init(SDL_INIT_VIDEO); }

PlatformSubsystem::~PlatformSubsystem() { SDL_Quit(); }