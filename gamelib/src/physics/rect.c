#include "physics/rect.h"

static bool value_in_range(f32 value, f32 low_val, f32 hi_val) { return value >= low_val && value <= hi_val; }

bool intersect(rect a, rect b) {
	bool x_intersect = value_in_range(a.x, b.x, b.x + b.width) || value_in_range(b.x, a.x, a.x + a.width);
	bool y_intersect = value_in_range(a.y, b.y, b.y + b.height) || value_in_range(b.y, a.y, a.y + a.height);
	return x_intersect && y_intersect;
}