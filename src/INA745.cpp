// INA745.cpp - see INA745.h for description.

#include "INA745.h"

INA745::INA745() : _addr(INA745_ADDR_DEFAULT), _wire(&Wire) {}

bool INA745::begin(uint8_t address, TwoWire *wire) {
    _addr = address;
    _wire = wire;

    uint16_t mfg;
    if (!readRegister16(INA745_REG_MANUFACTURER_ID, mfg)) return false;
    return mfg == INA745_MANUFACTURER_ID;
}

// ----- I2C primitives -----------------------------------------------------

bool INA745::writeRegister16(uint8_t reg, uint16_t value) {
    _wire->beginTransmission(_addr);
    _wire->write(reg);
    _wire->write(uint8_t(value >> 8));
    _wire->write(uint8_t(value & 0xFF));
    return _wire->endTransmission() == 0;
}

bool INA745::readRegister16(uint8_t reg, uint16_t &value) {
    _wire->beginTransmission(_addr);
    _wire->write(reg);
    if (_wire->endTransmission(false) != 0) return false;

    if (_wire->requestFrom(_addr, (uint8_t)2) != 2) return false;
    uint8_t hi = _wire->read();
    uint8_t lo = _wire->read();
    value = (uint16_t(hi) << 8) | lo;
    return true;
}

bool INA745::readRegister24(uint8_t reg, uint32_t &value) {
    _wire->beginTransmission(_addr);
    _wire->write(reg);
    if (_wire->endTransmission(false) != 0) return false;

    if (_wire->requestFrom(_addr, (uint8_t)3) != 3) return false;
    uint32_t b2 = _wire->read();
    uint32_t b1 = _wire->read();
    uint32_t b0 = _wire->read();
    value = (b2 << 16) | (b1 << 8) | b0;
    return true;
}

bool INA745::readRegister40(uint8_t reg, uint8_t bytes[5]) {
    _wire->beginTransmission(_addr);
    _wire->write(reg);
    if (_wire->endTransmission(false) != 0) return false;

    if (_wire->requestFrom(_addr, (uint8_t)5) != 5) return false;
    for (uint8_t i = 0; i < 5; ++i) bytes[i] = _wire->read(); // MSB first
    return true;
}

bool INA745::updateBits(uint8_t reg, uint16_t mask, uint16_t value) {
    uint16_t v;
    if (!readRegister16(reg, v)) return false;
    v = (v & ~mask) | (value & mask);
    return writeRegister16(reg, v);
}

// ----- Reset / accumulator --------------------------------------------------

bool INA745::reset() {
    // RST is bit 15 of CONFIG; the bit self-clears. Reserved bits in CONFIG
    // (5:4) read as 1, but writing the whole word with just RST set is
    // explicitly the documented reset sequence used by similar TI parts.
    return writeRegister16(INA745_REG_CONFIG, 0x8000);
}

bool INA745::resetAccumulators() {
    // Set RSTACC (bit 14); preserve other CONFIG bits.
    return updateBits(INA745_REG_CONFIG, 0x4000, 0x4000);
}

// ----- Configuration --------------------------------------------------------

bool INA745::setConvDelay(uint8_t steps2ms) {
    // CONVDLY is CONFIG bits [13:6].
    uint16_t v = (uint16_t(steps2ms) << 6) & 0x3FC0;
    return updateBits(INA745_REG_CONFIG, 0x3FC0, v);
}

bool INA745::setMode(INA745_Mode mode) {
    return updateBits(INA745_REG_ADC_CONFIG, 0xF000, uint16_t(mode) << 12);
}

bool INA745::setBusConvTime(INA745_ConvTime ct) {
    return updateBits(INA745_REG_ADC_CONFIG, 0x0E00, uint16_t(ct) << 9);
}

bool INA745::setShuntConvTime(INA745_ConvTime ct) {
    return updateBits(INA745_REG_ADC_CONFIG, 0x01C0, uint16_t(ct) << 6);
}

bool INA745::setTempConvTime(INA745_ConvTime ct) {
    return updateBits(INA745_REG_ADC_CONFIG, 0x0038, uint16_t(ct) << 3);
}

bool INA745::setAveraging(INA745_Avg avg) {
    return updateBits(INA745_REG_ADC_CONFIG, 0x0007, uint16_t(avg));
}

// ----- Raw measurement reads -----------------------------------------------

int16_t INA745::busVoltageRaw() {
    uint16_t raw = 0;
    readRegister16(INA745_REG_VBUS, raw);
    return int16_t(raw); // datasheet: signed but always positive
}

int16_t INA745::currentRaw() {
    uint16_t raw = 0;
    readRegister16(INA745_REG_CURRENT, raw);
    return int16_t(raw);
}

uint32_t INA745::powerRaw() {
    uint32_t raw = 0;
    readRegister24(INA745_REG_POWER, raw);
    return raw;
}

int16_t INA745::dieTemperatureRaw() {
    uint16_t raw = 0;
    readRegister16(INA745_REG_DIETEMP, raw);
    // DIETEMP is bits 15:4 (12-bit signed, two's complement).
    // Arithmetic right-shift on a signed int16 sign-extends on common
    // Arduino targets; cast first, then shift.
    return int16_t(raw) >> 4;
}

uint64_t INA745::energyRaw() {
    uint8_t b[5];
    if (!readRegister40(INA745_REG_ENERGY, b)) return 0;
    return  (uint64_t(b[0]) << 32) |
            (uint64_t(b[1]) << 24) |
            (uint64_t(b[2]) << 16) |
            (uint64_t(b[3]) <<  8) |
             uint64_t(b[4]);
}

int64_t INA745::chargeRaw() {
    uint8_t b[5];
    if (!readRegister40(INA745_REG_CHARGE, b)) return 0;
    uint64_t u =  (uint64_t(b[0]) << 32) |
                  (uint64_t(b[1]) << 24) |
                  (uint64_t(b[2]) << 16) |
                  (uint64_t(b[3]) <<  8) |
                   uint64_t(b[4]);
    // Sign-extend from 40-bit two's complement.
    if (u & (uint64_t(1) << 39)) u |= 0xFFFFFF0000000000ULL;
    return int64_t(u);
}

// ----- Engineering-unit measurements ---------------------------------------

float  INA745::busVoltage()     { return busVoltageRaw()     * INA745_VBUS_LSB_V; }
float  INA745::current()        { return currentRaw()        * INA745_CURRENT_LSB_A; }
float  INA745::power()          { return powerRaw()          * INA745_POWER_LSB_W; }
float  INA745::dieTemperature() { return dieTemperatureRaw() * INA745_DIETEMP_LSB_C; }
double INA745::energy()         { return double(energyRaw()) * INA745_ENERGY_LSB_J; }
double INA745::charge()         { return double(chargeRaw()) * INA745_CHARGE_LSB_C; }

// ----- Alert thresholds ----------------------------------------------------

static int16_t clampToInt16(long v) {
    if (v >  32767) v =  32767;
    if (v < -32768) v = -32768;
    return int16_t(v);
}

bool INA745::setCurrentOverLimit(float amps) {
    long counts = lroundf(amps / INA745_CURRENT_LSB_A);
    return writeRegister16(INA745_REG_COL, uint16_t(clampToInt16(counts)));
}

bool INA745::setCurrentUnderLimit(float amps) {
    long counts = lroundf(amps / INA745_CURRENT_LSB_A);
    return writeRegister16(INA745_REG_CUL, uint16_t(clampToInt16(counts)));
}

bool INA745::setBusOverVoltage(float volts) {
    if (volts < 0) volts = 0;
    long counts = lroundf(volts / INA745_VBUS_LSB_V);
    if (counts > 0x7FFF) counts = 0x7FFF; // BOVL is 15-bit unsigned
    return writeRegister16(INA745_REG_BOVL, uint16_t(counts));
}

bool INA745::setBusUnderVoltage(float volts) {
    if (volts < 0) volts = 0;
    long counts = lroundf(volts / INA745_VBUS_LSB_V);
    if (counts > 0x7FFF) counts = 0x7FFF;
    return writeRegister16(INA745_REG_BUVL, uint16_t(counts));
}

bool INA745::setTemperatureOverLimit(float celsius) {
    long counts = lroundf(celsius / INA745_DIETEMP_LSB_C);
    if (counts >  2047) counts =  2047; // 12-bit signed
    if (counts < -2048) counts = -2048;
    // TOL occupies bits 15:4; low nibble is reserved (reads 0).
    uint16_t reg = uint16_t(counts & 0x0FFF) << 4;
    return writeRegister16(INA745_REG_TEMP_LIMIT, reg);
}

bool INA745::setPowerOverLimit(float watts) {
    if (watts < 0) watts = 0;
    long counts = lroundf(watts / INA745_PWR_LIMIT_LSB_W);
    if (counts > 0xFFFF) counts = 0xFFFF;
    return writeRegister16(INA745_REG_PWR_LIMIT, uint16_t(counts));
}

// ----- Alert configuration -------------------------------------------------

bool INA745::setAlertLatched(bool latched) {
    return updateBits(INA745_REG_DIAG_ALRT, INA745_DIAG_ALATCH,
                      latched ? INA745_DIAG_ALATCH : 0);
}

bool INA745::setAlertPolarityInverted(bool inverted) {
    return updateBits(INA745_REG_DIAG_ALRT, INA745_DIAG_APOL,
                      inverted ? INA745_DIAG_APOL : 0);
}

bool INA745::setAlertOnAveraged(bool onAveraged) {
    return updateBits(INA745_REG_DIAG_ALRT, INA745_DIAG_SLOWALERT,
                      onAveraged ? INA745_DIAG_SLOWALERT : 0);
}

bool INA745::enableConversionReadyAlert(bool enable) {
    return updateBits(INA745_REG_DIAG_ALRT, INA745_DIAG_CNVR,
                      enable ? INA745_DIAG_CNVR : 0);
}

uint16_t INA745::readDiagAlert() {
    uint16_t v = 0;
    readRegister16(INA745_REG_DIAG_ALRT, v);
    return v;
}

bool INA745::conversionReady() {
    return (readDiagAlert() & INA745_DIAG_CNVRF) != 0;
}

uint16_t INA745::manufacturerID() {
    uint16_t v = 0;
    readRegister16(INA745_REG_MANUFACTURER_ID, v);
    return v;
}
