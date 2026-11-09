#include "../include/AnalogManager.h"

#include <Wire.h>
#include <math.h>
#include <new>
#include <OneWireNg_CurrentPlatform.h>
#include <drivers/DSTherm.h>

#include "../include/Config.h"
#include "../include/Logger.h"
#include "../include/ThermistorTable.h"
#include "../include/VehicleController.h"

AnalogManager Analog;

namespace
{
    constexpr uint8_t ADS_REG_CONVERSION = 0x00;
    constexpr uint8_t ADS_REG_CONFIG = 0x01;
    constexpr float ADS_LSB_V = 4.096f / 32768.0f;
    constexpr unsigned long ADS_CONVERSION_MS = 10;
    constexpr unsigned long ADS_TIMEOUT_MS = 50;
    constexpr unsigned long ADS_RETRY_MS = 5000;
    constexpr unsigned long BATTERY_SAMPLE_MS = 500;
    constexpr unsigned long PROBE_CONVERSION_MS = 800;
    constexpr unsigned long PROBE_PERIOD_MS = 1000;
    constexpr float FILTER_ALPHA = 0.05f;
    constexpr float BATTERY_FILTER_ALPHA = 0.2f;
    constexpr float BATTERY_MIN_V = 5.0f;
    constexpr float BATTERY_MAX_V = 18.0f;
    constexpr float OIL_FAULT_MARGIN_V = 0.1f;

    OneWireNg_CurrentPlatform* referenceBus = nullptr;
    bool probePending = false;
    bool probeFailureLogged = false;
    unsigned long probeRequested = 0;
    alignas(DSTherm::Scratchpad) uint8_t scratchpadStorage[sizeof(DSTherm::Scratchpad)];

    void setReading(SensorReading& reading, bool valid, float value, NtcStatus status)
    {
        reading.valid = valid;
        reading.status = static_cast<uint8_t>(status);
        if (valid)
            reading.value = value;
    }

    void invalidateAdsReadings(VehicleState& state)
    {
        setReading(state.intakeCoolant, false, 0.0f, NtcStatus::NO_DATA);
        setReading(state.waterPumpCoolant, false, 0.0f, NtcStatus::NO_DATA);
        setReading(state.oilPressureSensor, false, 0.0f, NtcStatus::NO_DATA);
        state.oilPressure = 0.0f;
    }
}

void AnalogManager::begin()
{
    Wire.beginTransmission(ADS1115_ADDRESS);
    adsPresent = Wire.endTransmission() == 0;
    Vehicle.state().adsPresent = adsPresent;

    if (adsPresent)
        Log.info(String("[SENSOR] ADS1115 ready at 0x") + String(ADS1115_ADDRESS, HEX));
    else
        Log.warning("[SENSOR] ADS1115 not detected at 0x48");

    if (!WATERPUMP_NTC_CALIBRATED)
        Log.warning("[SENSOR] Water-pump NTC curve is provisional");

    referenceBus = new (std::nothrow) OneWireNg_CurrentPlatform(PIN_COOLANT_TEMP, false);
    if (referenceBus == nullptr)
        Log.error("[SENSOR] Unable to allocate coolant-reference OneWire bus");

    pinMode(PIN_BATTERY_SENSE, INPUT);
    analogSetPinAttenuation(PIN_BATTERY_SENSE, ADC_11db);
    lastBatterySample = millis() - BATTERY_SAMPLE_MS;
}

void AnalogManager::update()
{
    updateAds();
    updateReferenceProbe();
    updateBattery();
}

bool AnalogManager::adsWrite(uint8_t selectedChannel)
{
    // Single-shot, AINx-to-ground, +/-4.096V PGA, 128 SPS, comparator disabled.
    const uint16_t config = 0x8000 |
                            (uint16_t(0x4 + selectedChannel) << 12) |
                            0x0200 | 0x0100 | 0x0080 | 0x0003;
    Wire.beginTransmission(ADS1115_ADDRESS);
    Wire.write(ADS_REG_CONFIG);
    Wire.write(uint8_t(config >> 8));
    Wire.write(uint8_t(config & 0xFF));
    return Wire.endTransmission() == 0;
}

bool AnalogManager::adsReady()
{
    Wire.beginTransmission(ADS1115_ADDRESS);
    Wire.write(ADS_REG_CONFIG);
    if (Wire.endTransmission(false) != 0 ||
        Wire.requestFrom(uint8_t(ADS1115_ADDRESS), uint8_t(2)) != 2)
        return false;

    const uint16_t config = (uint16_t(Wire.read()) << 8) | Wire.read();
    return (config & 0x8000) != 0;
}

bool AnalogManager::adsRead(int16_t& raw)
{
    Wire.beginTransmission(ADS1115_ADDRESS);
    Wire.write(ADS_REG_CONVERSION);
    if (Wire.endTransmission(false) != 0 ||
        Wire.requestFrom(uint8_t(ADS1115_ADDRESS), uint8_t(2)) != 2)
        return false;

    raw = static_cast<int16_t>((uint16_t(Wire.read()) << 8) | Wire.read());
    return true;
}

void AnalogManager::updateAds()
{
    VehicleState& state = Vehicle.state();
    const unsigned long now = millis();

    if (!adsPresent)
    {
        if (now - lastAdsRetry < ADS_RETRY_MS)
            return;

        lastAdsRetry = now;
        Wire.beginTransmission(ADS1115_ADDRESS);
        adsPresent = Wire.endTransmission() == 0;
        state.adsPresent = adsPresent;
        if (!adsPresent)
        {
            invalidateAdsReadings(state);
            return;
        }
        for (bool& sampled : haveSample)
            sampled = false;
    }

    if (!converting)
    {
        if (!adsWrite(channel))
        {
            adsPresent = false;
            state.adsPresent = false;
            lastAdsRetry = now;
            invalidateAdsReadings(state);
            return;
        }
        converting = true;
        conversionStart = now;
        return;
    }

    if (now - conversionStart < ADS_CONVERSION_MS)
        return;

    if (!adsReady())
    {
        if (now - conversionStart > ADS_TIMEOUT_MS)
        {
            converting = false;
            adsPresent = false;
            state.adsPresent = false;
            lastAdsRetry = now;
            invalidateAdsReadings(state);
        }
        return;
    }

    int16_t raw = 0;
    if (adsRead(raw))
    {
        const float volts = fmaxf(static_cast<float>(raw), 0.0f) * ADS_LSB_V;
        processChannel(channel, volts);
        const bool valid = channel == ADS1115_CH_INTAKE ? state.intakeCoolant.valid :
                           channel == ADS1115_CH_WATERPUMP ? state.waterPumpCoolant.valid :
                           state.oilPressureSensor.valid;
        if (!valid)
        {
            haveSample[channel] = false;
        }
        else
        {
            filtered[channel] = haveSample[channel]
                                    ? filtered[channel] + FILTER_ALPHA * (volts - filtered[channel])
                                    : volts;
            haveSample[channel] = true;
            processChannel(channel, filtered[channel]);
        }
    }
    else
    {
        adsPresent = false;
        state.adsPresent = false;
        lastAdsRetry = now;
        invalidateAdsReadings(state);
    }

    converting = false;
    channel = (channel + 1) % 3;
}

void AnalogManager::processChannel(uint8_t selectedChannel, float volts)
{
    VehicleState& state = Vehicle.state();

    if (selectedChannel == ADS1115_CH_INTAKE ||
        selectedChannel == ADS1115_CH_WATERPUMP)
    {
        SensorReading& reading = selectedChannel == ADS1115_CH_INTAKE
                                     ? state.intakeCoolant
                                     : state.waterPumpCoolant;
        float resistanceOhms = 0.0f;
        float temperatureC = 0.0f;
        NtcStatus status = NtcStatus::NO_DATA;
        const bool valid =
            ntcResistanceFromVoltage(volts, ADS_SUPPLY_V, NTC_PULLUP_OHMS,
                                     resistanceOhms, status) &&
            ntcTemperatureFromResistance(resistanceOhms, temperatureC, status);
        setReading(reading, valid, temperatureC, status);

        if (selectedChannel == ADS1115_CH_INTAKE && valid)
            state.coolantTemperature = temperatureC;
        return;
    }

    const float senderVolts =
        volts * (OIL_DIVIDER_TOP_OHMS + OIL_DIVIDER_BOTTOM_OHMS) /
        OIL_DIVIDER_BOTTOM_OHMS;
    SensorReading& oil = state.oilPressureSensor;

    if (senderVolts < OIL_SENDER_MIN_V - OIL_FAULT_MARGIN_V)
    {
        setReading(oil, false, 0.0f, NtcStatus::SHORT_CIRCUIT);
        state.oilPressure = 0.0f;
    }
    else if (senderVolts > OIL_SENDER_MAX_V + OIL_FAULT_MARGIN_V)
    {
        setReading(oil, false, 0.0f, NtcStatus::OPEN_CIRCUIT);
        state.oilPressure = 0.0f;
    }
    else
    {
        const float clampedVolts =
            constrain(senderVolts, OIL_SENDER_MIN_V, OIL_SENDER_MAX_V);
        const float pressure =
            (clampedVolts - OIL_SENDER_MIN_V) /
            (OIL_SENDER_MAX_V - OIL_SENDER_MIN_V) *
            OIL_PRESSURE_FULL_SCALE_PSI;
        setReading(oil, true, pressure, NtcStatus::OK);
        state.oilPressure = pressure;
    }
}

void AnalogManager::updateReferenceProbe()
{
    if (referenceBus == nullptr)
        return;

    const unsigned long now = millis();
    DSTherm sensor(*referenceBus);

    if (probePending && now - probeRequested >= PROBE_CONVERSION_MS)
    {
        auto* scratchpad =
            reinterpret_cast<DSTherm::Scratchpad*>(scratchpadStorage);
        const bool readOk =
            sensor.readScratchpadSingle(scratchpad, false) == OneWireNg::EC_SUCCESS;
        const float temperatureC =
            readOk ? scratchpad->getTemp() / 1000.0f : 0.0f;
        const bool valid =
            readOk && isfinite(temperatureC) &&
            temperatureC >= -55.0f && temperatureC <= 125.0f;
        setReading(Vehicle.state().coolantReference, valid, temperatureC,
                   valid ? NtcStatus::OK : NtcStatus::NO_DATA);
        probePending = false;

        if (!valid && !probeFailureLogged)
        {
            Log.warning("[SENSOR] Coolant reference DS18B20 read failed");
            probeFailureLogged = true;
        }
        else if (valid)
        {
            probeFailureLogged = false;
        }
    }

    if (!probePending && now - probeRequested >= PROBE_PERIOD_MS)
    {
        probePending = sensor.convertTempAll(0) == OneWireNg::EC_SUCCESS;
        probeRequested = now;
        if (!probePending)
        {
            setReading(Vehicle.state().coolantReference, false, 0.0f,
                       NtcStatus::NO_DATA);
            if (!probeFailureLogged)
            {
                Log.warning("[SENSOR] Coolant reference DS18B20 not responding");
                probeFailureLogged = true;
            }
        }
    }
}

void AnalogManager::updateBattery()
{
    const unsigned long now = millis();
    if (now - lastBatterySample < BATTERY_SAMPLE_MS)
        return;
    lastBatterySample = now;

    constexpr float dividerRatio =
        (BATTERY_DIVIDER_TOP_OHMS + BATTERY_DIVIDER_BOTTOM_OHMS) /
        BATTERY_DIVIDER_BOTTOM_OHMS;
    const float adcVoltage = analogReadMilliVolts(PIN_BATTERY_SENSE) / 1000.0f;
    const float batteryVoltage = adcVoltage * dividerRatio;
    const bool valid = isfinite(batteryVoltage) &&
                       batteryVoltage >= BATTERY_MIN_V &&
                       batteryVoltage <= BATTERY_MAX_V;
    VehicleState& state = Vehicle.state();
    state.batteryVoltageValid = valid;
    if (!valid)
        return;

    state.batteryVoltage = haveBatterySample
                               ? state.batteryVoltage +
                                     BATTERY_FILTER_ALPHA *
                                         (batteryVoltage - state.batteryVoltage)
                               : batteryVoltage;
    haveBatterySample = true;
}

void AnalogManager::appendJson(JsonDocument& doc, bool full) const
{
    const VehicleState& state = Vehicle.state();

    doc["batteryValid"] = state.batteryVoltageValid;
    if (state.batteryVoltageValid)
        doc["battery"] = state.batteryVoltage;
    else
        doc["battery"] = nullptr;

    if (state.waterPumpCoolant.valid)
        doc["water_temp"] = state.waterPumpCoolant.value;
    else
        doc["water_temp"] = nullptr;
    doc["waterPumpValid"] = state.waterPumpCoolant.valid;
    doc["waterPumpCalibrated"] = WATERPUMP_NTC_CALIBRATED;

    if (state.intakeCoolant.valid)
        doc["temp"] = state.intakeCoolant.value;
    else
        doc["temp"] = nullptr;
    doc["intakeValid"] = state.intakeCoolant.valid;

    doc["oilPressureValid"] = state.oilPressureSensor.valid;
    if (state.oilPressureSensor.valid)
        doc["oilPressure"] = state.oilPressureSensor.value;
    else
        doc["oilPressure"] = nullptr;

    if (state.coolantReference.valid)
        doc["coolantReference"] = state.coolantReference.value;
    else
        doc["coolantReference"] = nullptr;
    doc["coolantReferenceValid"] = state.coolantReference.valid;

    if (!full)
        return;

    doc["adsPresent"] = state.adsPresent;
    JsonObject sensors = doc["sensorStatus"].to<JsonObject>();
    sensors["intake"] =
        ntcStatusName(static_cast<NtcStatus>(state.intakeCoolant.status));
    sensors["waterPump"] =
        ntcStatusName(static_cast<NtcStatus>(state.waterPumpCoolant.status));
    sensors["oil"] =
        ntcStatusName(static_cast<NtcStatus>(state.oilPressureSensor.status));
    sensors["coolantReference"] =
        state.coolantReference.valid ? "ok" : "no_data";
}
