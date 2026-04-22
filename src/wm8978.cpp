#include "wm8978.h"

static const uint16_t wm8978_defaults[] = {
    0x000, 0x000, 0x000, 0x000, 0x050, 0x000, 0x140, 0x000,
    0x000, 0x000, 0x000, 0x0FF, 0x0FF, 0x000, 0x100, 0x0FF,
    0x0FF, 0x000, 0x12C, 0x02C, 0x02C, 0x02C, 0x02C, 0x000,
    0x032, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000,
    0x038, 0x00B, 0x032, 0x000, 0x008, 0x00C, 0x093, 0x0E9,
    0x000, 0x000, 0x000, 0x000, 0x003, 0x010, 0x010, 0x100,
    0x100, 0x002, 0x001, 0x001, 0x039, 0x039, 0x039, 0x039,
    0x001, 0x001
};

void WM8978::initRegs() {
    memcpy(regs, wm8978_defaults, sizeof(wm8978_defaults));
}

bool WM8978::writeReg(uint8_t reg, uint16_t value) {
    regs[reg] = value;
    uint8_t data[2];
    data[0] = (reg << 1) | ((value >> 8) & 0x01);
    data[1] = value & 0xFF;
    Wire.beginTransmission(WM8978_ADDR);
    Wire.write(data, 2);
    return Wire.endTransmission() == 0;
}

uint16_t WM8978::readReg(uint8_t reg) {
    return regs[reg];
}

bool WM8978::begin(int sda, int scl) {
    Wire.begin(sda, scl);
    Wire.setClock(100000);
    initRegs();

    // Software reset
    if (!writeReg(0x00, 0x000)) return false;
    delay(50);
    initRegs();

    // Power management (matching original WM8978_Init)
    writeReg(0x01, 0x03B); // R1: MICEN, BIASEN, BUFIOEN, VMIDSEL=11
    writeReg(0x02, 0x1B0); // R2: ROUT1EN, LOUT1EN, BOOSTENR, BOOSTENL
    writeReg(0x03, 0x06C); // R3: LOUT2EN, ROUT2EN, RMIXEN, LMIXEN

    // Audio interface: I2S, 16-bit, slave mode
    writeReg(0x04, 0x010); // WL=00 (16bit), FMT=10 (I2S)

    // Clock: MCLK input, no divider
    writeReg(0x06, 0x000); // CLKSEL=0 (MCLK), MCLKDIV=0
    writeReg(0x07, 0x000); // BCLKDIV=0, MS=0 (slave)

    // DAC
    writeReg(0x0A, 0x008); // R10: SOFTMUTE off, 128x oversampling
    writeReg(0x0E, 0x008); // R14: ADC 128x oversampling
    writeReg(0x0B, 0x0FF); // Left DAC vol
    writeReg(0x0C, 0x1FF); // Right DAC vol + update

    // Speaker output: INVROUT2 for differential drive
    writeReg(0x2B, 0x010); // R43: INVROUT2
    writeReg(0x31, 0x002); // R49: TSDEN thermal shutdown

    // MIC PGA boost
    writeReg(0x2F, 0x100); // R47: PGABOOSTL
    writeReg(0x30, 0x100); // R48: PGABOOSTR

    // Enable DAC to mixer
    writeReg(0x32, 0x001); // R50: Left DAC → left mixer
    writeReg(0x33, 0x001); // R51: Right DAC → right mixer

    // Enable DAC + ADC
    uint16_t r3 = readReg(0x03);
    writeReg(0x03, r3 | 0x003); // DACL, DACR enable

    // Headphone volume max
    setHeadphoneVolume(63, 63);

    // Speaker volume max
    setSpeakerVolume(63);

    return true;
}

void WM8978::enableDAC(bool enable) {
    uint16_t val = readReg(0x03);
    if (enable) val |= 0x003;
    else val &= ~0x003;
    writeReg(0x03, val);
}

void WM8978::enableADC(bool enable) {
    uint16_t val = readReg(0x02);
    if (enable) val |= 0x003;
    else val &= ~0x003;
    writeReg(0x02, val);
}

void WM8978::setHeadphoneVolume(uint8_t left, uint8_t right) {
    if (left > 63) left = 63;
    if (right > 63) right = 63;
    writeReg(0x34, left);
    writeReg(0x35, 0x100 | right); // HPVU update
}

void WM8978::setSpeakerVolume(uint8_t vol) {
    if (vol > 63) vol = 63;
    writeReg(0x36, vol);
    writeReg(0x37, 0x100 | vol); // SPKVU update
}

void WM8978::setVolume(uint8_t left, uint8_t right) {
    setHeadphoneVolume(left, right);
    setSpeakerVolume(left > right ? left : right);
}

void WM8978::setMicGain(uint8_t gain) {
    if (gain > 63) gain = 63;
    writeReg(0x2D, gain);
    writeReg(0x2E, gain);
}

void WM8978::configEQ(uint8_t band, uint8_t freq, uint8_t gain) {
    if (band > 4 || gain > 24) return;
    uint8_t reg = 0x12 + band;
    uint16_t val = ((freq & 0x03) << 5) | (gain & 0x1F);
    if (band == 0) val |= 0x100; // EQ3DMODE for band 0
    writeReg(reg, val);
}

void WM8978::mute(bool enable) {
    uint16_t val = readReg(0x0A);
    if (enable) val |= 0x040;
    else val &= ~0x040;
    writeReg(0x0A, val);
}
