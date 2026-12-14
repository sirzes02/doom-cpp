// Ported from linuxdoom-1.10/tables.h and tables.c
// Copyright (C) 1993-1996 by id Software, Inc. Licensed under the GNU GPL v2 (see LICENSE).
#pragma once

#include "math/Angle.h"
#include "math/Fixed.h"

namespace doom::math {

// finesine and finecosine
Fixed sine(Angle angle);
Fixed cosine(Angle angle);

// finetangent. Only for angles from -90 to 90 degrees, 90 not included: the table has no more.
Fixed tangent(Angle angle);

// tantoangle and SlopeDiv: the angle, from 0 to 45 degrees, of a line that goes `rise` up and `run` to the right.
// Needs 0 <= rise <= run; the caller turns the other directions into this one.
Angle slopeToAngle(Fixed rise, Fixed run);

// The direction of the point (x, y) from (0, 0), in the whole turn (R_PointToAngle). For (0, 0) it is 0.
Angle directionOf(Fixed x, Fixed y);

// The same table for a slope that is already divided, from 0 to 1. R_PointToDist reads it like this, and the two ways
// of dividing do not always round the same.
Angle arcTangent(Fixed slope);

} // namespace doom::math
