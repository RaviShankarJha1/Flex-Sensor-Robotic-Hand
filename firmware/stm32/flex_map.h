#ifndef FLEX_MAP_H
#define FLEX_MAP_H
#include <stdint.h>

static uint8_t Map_Flex_To_Angle(uint16_t value, uint16_t open_value,
                                 uint16_t closed_value)
{
    int32_t span = (int32_t)closed_value - open_value;
    if (!span) return 0;
    int32_t angle = ((int32_t)value - open_value) * 180 / span;
    if (angle < 0) return 0;
    if (angle > 180) return 180;
    return (uint8_t)angle;
}
#endif
