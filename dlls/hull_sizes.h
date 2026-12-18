#pragma once
#ifndef HULL_SIZES_H
#define HULL_SIZES_H

#define VEC_HULL_MIN		Vector(-16, -16, -36)
#define VEC_HULL_MAX		Vector( 16,  16,  36)
#define VEC_HUMAN_HULL_MIN	Vector( -16, -16, 0 )
#define VEC_HUMAN_HULL_MAX	Vector( 16, 16, 72 )
#define VEC_HUMAN_HULL_DUCK	Vector( 16, 16, 36 )

#define VEC_DUCK_HULL_MIN	Vector(-16, -16, -18 )
#define VEC_DUCK_HULL_MAX	Vector( 16,  16,  18)
#define VEC_DUCK_VIEW		Vector( 0, 0, 12 )

#define VEC_ITEM_HULL_MIN	Vector( -16, -16, 0 )
#define VEC_ITEM_HULL_MAX	Vector( 16, 16, 16 )

#define VEC_ITEM_HULL_MIN_FIXED	Vector( -6, -6, 0 )
#define VEC_ITEM_HULL_MAX_FIXED	Vector( 6, 6, 8 )

#endif
