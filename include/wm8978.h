#pragma once
#include <Arduino.h>
#include <Wire.h>

#define WM8978_ADDR 0x1A

class WM8978 {
public:
    bool begin(int sda = 19, int scl = 18);
    void setVolume(uint8_t left, uint8_t right);
    void setMicGain(uint8_t gain);
    void setSpeakerVolume(uint8_t vol);
    void setHeadphoneVolume(uint8_t left, uint8_t right);
    void enableDAC(bool enable);
    void enableADC(bool enable);
    void configEQ(uint8_t band, uint8_t freq, uint8_t gain);
    void mute(bool enable);

private:
    uint16_t regs[58] = {0};
    bool writeReg(uint8_t reg, uint16_t value);
    uint16_t readReg(uint8_t reg);
    void initRegs();
};
