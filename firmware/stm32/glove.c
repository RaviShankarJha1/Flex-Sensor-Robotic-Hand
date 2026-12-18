#include "glove.h"
#include "flex_map.h"

/* CubeMX owns the two handles and peripheral initialization. */
extern ADC_HandleTypeDef hadc1;
extern UART_HandleTypeDef huart1;

#define FINGER_COUNT 5
#define PACKET_HEADER 0xAA

/* Replace these examples with measured thumb-to-little-finger endpoints. */
static const uint16_t flex_open[FINGER_COUNT] = {1200,1200,1200,1200,1200};
static const uint16_t flex_closed[FINGER_COUNT] = {3000,3000,3000,3000,3000};
static const uint32_t adc_channels[FINGER_COUNT] = {
    ADC_CHANNEL_0, ADC_CHANNEL_1, ADC_CHANNEL_2, ADC_CHANNEL_3, ADC_CHANNEL_4
};

static HAL_StatusTypeDef Read_Flex(uint32_t channel, uint16_t *value)
{
    ADC_ChannelConfTypeDef config = {0};
    config.Channel = channel;
    config.Rank = 1;
    config.SamplingTime = ADC_SAMPLETIME_84CYCLES;
    HAL_StatusTypeDef status = HAL_ADC_ConfigChannel(&hadc1, &config);
    if (status != HAL_OK) return status;
    status = HAL_ADC_Start(&hadc1);
    if (status != HAL_OK) return status;
    status = HAL_ADC_PollForConversion(&hadc1, 20);
    if (status == HAL_OK) *value = (uint16_t)HAL_ADC_GetValue(&hadc1);
    HAL_StatusTypeDef stopped = HAL_ADC_Stop(&hadc1);
    return status == HAL_OK ? stopped : status;
}

HAL_StatusTypeDef Send_Finger_Packet(void)
{
    uint8_t packet[FINGER_COUNT + 1] = {PACKET_HEADER};
    for (uint8_t i = 0; i < FINGER_COUNT; ++i) {
        uint16_t raw;
        HAL_StatusTypeDef status = Read_Flex(adc_channels[i], &raw);
        if (status != HAL_OK) return status;
        packet[i + 1] = Map_Flex_To_Angle(raw, flex_open[i], flex_closed[i]);
    }
    return HAL_UART_Transmit(&huart1, packet, sizeof packet, 100);
}
