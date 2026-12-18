#ifndef HAND_PROTOCOL_H
#define HAND_PROTOCOL_H

#define FINGER_COUNT 5
#define FRAME_HEADER 0xAA
#define FRAME_LENGTH (1 + FINGER_COUNT)

/* Index zero waits for sync. Inside a frame 0xAA means 170 degrees. */
static unsigned char receive_angle_byte(unsigned char value,
                                       unsigned char *index,
                                       unsigned char *angles)
{
    if (*index == 0) {
        if (value == FRAME_HEADER) *index = 1;
        return 0;
    }
    if (value > 180) {
        *index = 0;
        return 0;
    }
    angles[*index - 1] = value;
    ++(*index);
    if (*index < FRAME_LENGTH) return 0;
    *index = 0;
    return 1;
}

static unsigned int pulse_counts(unsigned char angle)
{
    if (angle > 180) angle = 180;
    return 205U + ((unsigned int)angle * 205U) / 180U;
}
#endif
