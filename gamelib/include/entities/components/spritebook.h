#pragma once

#include "component_base.h"
#include "gamelib_defines.h"
#include "resources/atlas.h"
#include <sfstrings.h>
#include <stdio.h>
#include <types/result.h>

typedef struct {
	u64 atlas_hash;
	float rate;
	float accum;
} spritebook_t;

RESULT_TYPE(result_spritebook_t, spritebook_t, char *, NULL, string_free);
SF_DEF_COMPONENT_POOL(spritebook, spritebook_t);

/**
 * @brief Parses spritebook from the given file.
 * @param file File handle that is set to the position we should be parsing from.
 * @param uuid Uuid of the entity currently being parsed.
 * */
GAMEAPI result_spritebook_t spritebook_parse(FILE *file, u128 uuid, atlas_registry *reg);
