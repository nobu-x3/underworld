#pragma once

#include "containers/darray.h"
#include "core.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
	f32 x;
	f32 y;
	f32 width;
	f32 height;
} rect;

DARRAY_TYPE(rect);

typedef struct {
	i32 x;
	i32 y;
	i32 width;
	i32 height;
} irect;

DARRAY_TYPE(irect);

COREAPI bool intersect(rect a, rect b);

#ifdef __cplusplus
}
#endif