#pragma once

#include <Arduino.h>
#include <FastLED.h>
#include "../include/config.h"

class RGBManager
{
public:
    void begin();
    void update();
    void setScene(RGBScene scene);
    void setAuto();
    void setOff();
    void setColor(uint8_t red, uint8_t green, uint8_t blue);
    bool setEffect(const String& effect);
    void setSpeed(uint8_t speed);
    void setBrightness(uint8_t brightness);

private:
    void handleAnimation();
    void updateHeartbeat();

    // Animation primitives
    void sweep(CRGB color, bool leftToRight, float speed);
    void breathe(CRGB color, float speed);
    void pulse(CRGB color, float speed);
    void chase(CRGB color, float speed);

    RGBScene currentScene = RGBScene::OFF;
    uint8_t currentBrightness = RGB_DEFAULT_BRIGHTNESS;
    CRGB manualColor = CRGB::White;
    String manualEffect = "solid";
    uint8_t manualSpeed = 5;
    bool manualMode = false;

    unsigned long lastUpdate = 0;
    unsigned long lastShow = 0;
    float animationPhase = 0.0f;
    unsigned long heartbeatTimer = 0;
};

extern RGBManager Lighting;
