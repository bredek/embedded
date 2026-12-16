#pragma once

static inline int clamp_int(int value, int lo, int hi)
{
    if (value < lo) return lo;
    if (value > hi) return hi;
    return value;
}

// Лінійно переносить value з [in_min..in_max] у [out_min..out_max] (як Arduino map, але з обмеженням).
static inline int map_range(int value, int in_min, int in_max, int out_min, int out_max)
{
    if (in_min == in_max) return out_min;
    value = clamp_int(value, in_min, in_max);
    return out_min + (value - in_min) * (out_max - out_min) / (in_max - in_min);
}
