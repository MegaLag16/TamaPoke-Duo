#pragma once
// One lock for the whole I2C bus, held for a complete transaction pair.
//
// Touch is read from its own task (see touchTask in the sketch) while the main
// loop talks to the RTC and the PMU on the same Wire object. Wire has a lock of
// its own, but requestFrom() RELEASES it before the caller has read the bytes
// back out of the shared rxBuffer -- so two tasks can still hand each other's
// replies around. This one is held across the read as well.
//
// The host build has one thread and no FreeRTOS, so there it is nothing.
#ifdef ESP32
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
inline SemaphoreHandle_t gI2cLock = nullptr;
inline void i2cLockInit() { if (!gI2cLock) gI2cLock = xSemaphoreCreateRecursiveMutex(); }
struct I2cGuard {
  I2cGuard()  { if (gI2cLock) xSemaphoreTakeRecursive(gI2cLock, portMAX_DELAY); }
  ~I2cGuard() { if (gI2cLock) xSemaphoreGiveRecursive(gI2cLock); }
};
#else
inline void i2cLockInit() {}
struct I2cGuard { I2cGuard() {} ~I2cGuard() {} };
#endif
