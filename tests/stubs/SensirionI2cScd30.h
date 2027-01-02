#pragma once
#include <Arduino.h>
#define SCD30_I2C_ADDR_61 0x61
struct TwoWire {
  bool begin(int, int, int = 0) { return true; }
};
// What the sensor answers next
inline float SCD_CO2, SCD_T, SCD_H;
inline int16_t SCD_ERROR = 0;
inline uint16_t SCD_READY = 1;
struct SensirionI2cScd30 {
  void begin(TwoWire &, int) {}
  int16_t stopPeriodicMeasurement() { return 0; }
  int16_t softReset() { return 0; }
  int16_t readFirmwareVersion(uint8_t &, uint8_t &) { return 0; }
  int16_t startPeriodicMeasurement(uint16_t) { return 0; }
  int16_t setMeasurementInterval(uint16_t) { return 0; }
  int16_t activateAutoCalibration(uint16_t) { return 0; }
  int16_t getDataReady(uint16_t &ready) {
    ready = SCD_READY;
    return 0;
  }
  int16_t readMeasurementData(float &c, float &t, float &h) {
    c = SCD_CO2;
    t = SCD_T;
    h = SCD_H;
    return SCD_ERROR;
  }
};
inline void errorToString(int16_t, char *out, size_t n) { snprintf(out, n, "error"); }
