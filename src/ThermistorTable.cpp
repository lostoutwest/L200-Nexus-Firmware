#include "../include/ThermistorTable.h"

#include <math.h>

namespace
{
    struct CalibrationPoint
    {
        float temperatureC;
        float resistanceOhms;
    };

    constexpr CalibrationPoint TABLE[] = {
        {21.0f, 65400.0f},
        {35.0f, 37000.0f},
        {45.0f, 22500.0f},
        {50.0f, 18030.0f},
        {55.0f, 14980.0f},
        {61.0f, 11510.0f},
        {65.0f, 10120.0f},
        {80.0f, 5480.0f},
        {84.0f, 4830.0f},
        {97.0f, 3340.0f},
    };
    constexpr size_t TABLE_SIZE = sizeof(TABLE) / sizeof(TABLE[0]);
    constexpr float RAIL_MARGIN_RATIO = 0.01f;
}

const char* ntcStatusName(NtcStatus status)
{
    switch (status)
    {
        case NtcStatus::OK: return "ok";
        case NtcStatus::NO_DATA: return "no_data";
        case NtcStatus::OPEN_CIRCUIT: return "open_circuit";
        case NtcStatus::SHORT_CIRCUIT: return "short_circuit";
        case NtcStatus::BELOW_TABLE: return "below_range";
        case NtcStatus::ABOVE_TABLE: return "above_range";
    }
    return "unknown";
}

bool ntcResistanceFromVoltage(float sensorVoltage, float supplyVoltage,
                              float pullupOhms, float& resistanceOhms,
                              NtcStatus& status)
{
    if (!isfinite(sensorVoltage) || !isfinite(supplyVoltage) ||
        !isfinite(pullupOhms) || supplyVoltage <= 0.0f || pullupOhms <= 0.0f)
    {
        status = NtcStatus::NO_DATA;
        return false;
    }
    if (sensorVoltage >= supplyVoltage * (1.0f - RAIL_MARGIN_RATIO))
    {
        status = NtcStatus::OPEN_CIRCUIT;
        return false;
    }
    if (sensorVoltage <= supplyVoltage * RAIL_MARGIN_RATIO)
    {
        status = NtcStatus::SHORT_CIRCUIT;
        return false;
    }

    resistanceOhms = pullupOhms * sensorVoltage / (supplyVoltage - sensorVoltage);
    if (!isfinite(resistanceOhms) || resistanceOhms <= 0.0f)
    {
        status = NtcStatus::NO_DATA;
        return false;
    }
    status = NtcStatus::OK;
    return true;
}

bool ntcTemperatureFromResistance(float resistanceOhms, float& temperatureC,
                                  NtcStatus& status)
{
    if (!isfinite(resistanceOhms) || resistanceOhms <= 0.0f)
    {
        status = NtcStatus::SHORT_CIRCUIT;
        return false;
    }
    if (resistanceOhms > TABLE[0].resistanceOhms)
    {
        status = NtcStatus::BELOW_TABLE;
        return false;
    }
    if (resistanceOhms < TABLE[TABLE_SIZE - 1].resistanceOhms)
    {
        status = NtcStatus::ABOVE_TABLE;
        return false;
    }

    for (size_t i = 0; i + 1 < TABLE_SIZE; ++i)
    {
        const CalibrationPoint& colder = TABLE[i];
        const CalibrationPoint& warmer = TABLE[i + 1];
        if (resistanceOhms <= colder.resistanceOhms &&
            resistanceOhms >= warmer.resistanceOhms)
        {
            const float fraction =
                logf(resistanceOhms / colder.resistanceOhms) /
                logf(warmer.resistanceOhms / colder.resistanceOhms);
            temperatureC = colder.temperatureC +
                           fraction * (warmer.temperatureC - colder.temperatureC);
            status = NtcStatus::OK;
            return isfinite(temperatureC);
        }
    }

    status = NtcStatus::NO_DATA;
    return false;
}
