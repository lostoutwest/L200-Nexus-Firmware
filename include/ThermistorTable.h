#pragma once

#include <Arduino.h>

enum class NtcStatus : uint8_t
{
    OK = 0,
    NO_DATA,
    OPEN_CIRCUIT,
    SHORT_CIRCUIT,
    BELOW_TABLE,
    ABOVE_TABLE
};

const char* ntcStatusName(NtcStatus status);
bool ntcResistanceFromVoltage(float sensorVoltage, float supplyVoltage,
                              float pullupOhms, float& resistanceOhms,
                              NtcStatus& status);
bool ntcTemperatureFromResistance(float resistanceOhms, float& temperatureC,
                                  NtcStatus& status);
