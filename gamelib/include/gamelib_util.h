#pragma once

#include <defines.h>
#include <endian.h>

SFINLINE double le64toh_double(double value) {
	union {
		double d;
		uint64_t u;
	} converter;
	converter.d = value;
	converter.u = le64toh(converter.u);
	return converter.d;
}
