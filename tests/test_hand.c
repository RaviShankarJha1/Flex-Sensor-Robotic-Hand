#include <assert.h>
#include "../firmware/stm32/flex_map.h"
#include "../firmware/8051/protocol.h"

int main(void)
{
    unsigned char i = 0, angles[5];
    assert(!receive_angle_byte(42, &i, angles) && i == 0);
    for (int a = 0; a <= 180; ++a) {
        assert(Map_Flex_To_Angle(1200 + a*10,1200,3000) == a);
        assert(Map_Flex_To_Angle(3000 - a*10,3000,1200) == a);
        assert(!receive_angle_byte(0xAA, &i, angles));
        for (int k = 0; k < 5; ++k) {
            unsigned char v = (a + k) % 181;
            assert(receive_angle_byte(v, &i, angles) == (k == 4));
            assert(angles[k] == v);
        }
        assert(i == 0);
    }
    assert(!receive_angle_byte(0xAA, &i, angles));
    assert(!receive_angle_byte(181, &i, angles) && i == 0);
    assert(Map_Flex_To_Angle(4095,1200,3000) == 180);
    assert(Map_Flex_To_Angle(0,1200,3000) == 0);
    assert(Map_Flex_To_Angle(500,500,500) == 0);
    assert(pulse_counts(0)==205 && pulse_counts(90)==307 && pulse_counts(180)==410);
    return 0;
}
