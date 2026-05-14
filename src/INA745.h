// INA745.h - Arduino library for the Texas Instruments INA745A-Q1 / INA745B-Q1
// 40 V, 16-bit precision I2C digital power monitor with integrated 800 µΩ EZShunt.
//
// Datasheet: SBOSAK9A (May 2025, revised October 2025)

#ifndef INA745_H
#define INA745_H

#include <Arduino.h>
#include <Wire.h>

// ----- I2C addresses (A1, A0 pin matrix, datasheet Table 6-2) -----
// 7-bit base address is 0b1000000 (0x40); the low 4 bits depend on A1/A0.
#define INA745_ADDR_DEFAULT   0x40  // A1=GND, A0=GND

// ----- Register addresses (datasheet Table 7-1) -----
#define INA745_REG_CONFIG           0x00
#define INA745_REG_ADC_CONFIG       0x01
#define INA745_REG_VBUS             0x05
#define INA745_REG_DIETEMP          0x06
#define INA745_REG_CURRENT          0x07
#define INA745_REG_POWER            0x08  // 24-bit
#define INA745_REG_ENERGY           0x09  // 40-bit
#define INA745_REG_CHARGE           0x0A  // 40-bit
#define INA745_REG_DIAG_ALRT        0x0B
#define INA745_REG_COL              0x0C
#define INA745_REG_CUL              0x0D
#define INA745_REG_BOVL             0x0E
#define INA745_REG_BUVL             0x0F
#define INA745_REG_TEMP_LIMIT       0x10
#define INA745_REG_PWR_LIMIT        0x11
#define INA745_REG_MANUFACTURER_ID  0x3E

#define INA745_MANUFACTURER_ID      0x5449  // "TI" in ASCII

// ----- Fixed LSB values (EZShunt has an integrated 800 µΩ shunt, so no
//       SHUNT_CAL register and no user calibration is required). -----
#define INA745_CURRENT_LSB_A        0.0012     // 1.2 mA / LSB
#define INA745_VBUS_LSB_V           0.003125   // 3.125 mV / LSB
#define INA745_POWER_LSB_W          0.000240   // 240 µW / LSB
#define INA745_ENERGY_LSB_J         0.00384    // 3.84 mJ / LSB
#define INA745_CHARGE_LSB_C         0.000075   // 75 µC / LSB
#define INA745_DIETEMP_LSB_C        0.125      // 125 m°C / LSB
#define INA745_PWR_LIMIT_LSB_W      0.06144    // 256 × power LSB

// ----- ADC_CONFIG enums -----
enum INA745_Mode : uint8_t {
    INA745_MODE_SHUTDOWN              = 0x0,
    INA745_MODE_TRIG_BUS              = 0x1,
    INA745_MODE_TRIG_TEMP             = 0x4,
    INA745_MODE_TRIG_TEMP_BUS         = 0x5,
    INA745_MODE_TRIG_TEMP_CURRENT     = 0x6,
    INA745_MODE_TRIG_TEMP_CURRENT_BUS = 0x7,
    INA745_MODE_CONT_BUS              = 0x9,
    INA745_MODE_CONT_TEMP             = 0xC,
    INA745_MODE_CONT_BUS_TEMP         = 0xD,
    INA745_MODE_CONT_TEMP_CURRENT     = 0xE,
    INA745_MODE_CONT_ALL              = 0xF,  // default
};

enum INA745_ConvTime : uint8_t {
    INA745_CT_50US   = 0x0,
    INA745_CT_84US   = 0x1,
    INA745_CT_150US  = 0x2,
    INA745_CT_280US  = 0x3,
    INA745_CT_540US  = 0x4,
    INA745_CT_1052US = 0x5,  // default
    INA745_CT_2074US = 0x6,
    INA745_CT_4120US = 0x7,
};

enum INA745_Avg : uint8_t {
    INA745_AVG_1    = 0x0,  // default
    INA745_AVG_4    = 0x1,
    INA745_AVG_16   = 0x2,
    INA745_AVG_64   = 0x3,
    INA745_AVG_128  = 0x4,
    INA745_AVG_256  = 0x5,
    INA745_AVG_512  = 0x6,
    INA745_AVG_1024 = 0x7,
};

// ----- DIAG_ALRT bit masks -----
#define INA745_DIAG_ALATCH      (1u << 15)
#define INA745_DIAG_CNVR        (1u << 14)
#define INA745_DIAG_SLOWALERT   (1u << 13)
#define INA745_DIAG_APOL        (1u << 12)
#define INA745_DIAG_ENERGYOF    (1u << 11)
#define INA745_DIAG_CHARGEOF    (1u << 10)
#define INA745_DIAG_MATHOF      (1u <<  9)
#define INA745_DIAG_TMPOL       (1u <<  7)
#define INA745_DIAG_CURRENTOL   (1u <<  6)
#define INA745_DIAG_CURRENTUL   (1u <<  5)
#define INA745_DIAG_BUSOL       (1u <<  4)
#define INA745_DIAG_BUSUL       (1u <<  3)
#define INA745_DIAG_POL         (1u <<  2)
#define INA745_DIAG_CNVRF       (1u <<  1)
#define INA745_DIAG_MEMSTAT     (1u <<  0)

class INA745 {
public:
    INA745();

    bool begin(uint8_t address = INA745_ADDR_DEFAULT, TwoWire *wire = &Wire);

    // Soft reset and accumulator reset.
    bool reset();
    bool resetAccumulators();

    // Configuration.
    bool setConvDelay(uint8_t steps2ms);                  // 0..255, 2 ms per step
    bool setMode(INA745_Mode mode);
    bool setBusConvTime(INA745_ConvTime ct);
    bool setShuntConvTime(INA745_ConvTime ct);
    bool setTempConvTime(INA745_ConvTime ct);
    bool setAveraging(INA745_Avg avg);

    // Measurements in engineering units.
    float  busVoltage();        // volts
    float  current();           // amperes (signed)
    float  power();             // watts (unsigned)
    float  dieTemperature();    // °C (signed)
    double energy();            // joules (unsigned, 40-bit range)
    double charge();            // coulombs (signed, 40-bit range)

    // Raw register reads.
    int16_t  busVoltageRaw();
    int16_t  currentRaw();
    uint32_t powerRaw();        // 24-bit
    int16_t  dieTemperatureRaw(); // sign-extended from 12-bit
    uint64_t energyRaw();       // 40-bit
    int64_t  chargeRaw();       // 40-bit signed

    // Alert thresholds (engineering units).
    bool setCurrentOverLimit(float amps);
    bool setCurrentUnderLimit(float amps);
    bool setBusOverVoltage(float volts);     // >= 0
    bool setBusUnderVoltage(float volts);    // >= 0
    bool setTemperatureOverLimit(float celsius);
    bool setPowerOverLimit(float watts);     // >= 0

    // Alert pin behaviour.
    bool setAlertLatched(bool latched);
    bool setAlertPolarityInverted(bool inverted);
    bool setAlertOnAveraged(bool onAveraged);
    bool enableConversionReadyAlert(bool enable);

    // Diagnostics.
    uint16_t readDiagAlert();
    bool     conversionReady();

    uint16_t manufacturerID();

    // Low-level register access (exposed for advanced use).
    bool writeRegister16(uint8_t reg, uint16_t value);
    bool readRegister16(uint8_t reg, uint16_t &value);
    bool readRegister24(uint8_t reg, uint32_t &value);
    bool readRegister40(uint8_t reg, uint8_t bytes[5]);

private:
    uint8_t   _addr;
    TwoWire  *_wire;

    bool updateBits(uint8_t reg, uint16_t mask, uint16_t value);
};

#endif // INA745_H
