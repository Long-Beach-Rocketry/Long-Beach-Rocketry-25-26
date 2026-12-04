/**
 * @file rcc.h
 * @brief Reset Clock Control interface
 * @author Gia Pham
 * @date 12/03/2025
 */

#pragma once
#include <cstdint>

namespace LBR
{
/**
 * @class Rcc
 * @brief Rcc driver instance
 */

enum class GpioPort : uint8_t {
    A = 0,
    B,
    C,
    D,
    E,
    F,
    G,
    H
};

enum class UartId : uint8_t {
    U1 = 0,
    U2,
    U3,
    U4,
    U5,
    U6,
    U7,
    U8,
};

enum class I2cId : uint8_t {
    I1 = 0,
    I2,
    I3, 
    I4, 
    I5
};

enum class SpiId : uint8_t {
    S1 = 0,
    S2,
    S3, 
    S4, 
    S5
};

enum class TimId : uint8_t {
    T1 = 0,
    T2,
    T3,
    T4,
    T5,
    T6, 
    T7,
    T8,
    T12,
    T13,
    T14,
    T15,
    T16,
    T17,
    T23, 
    T24
};

class Rcc
{
public:
    virtual bool enable_gpio(GpioPort port) = 0;

    virtual bool enable_uart(UartId uart) = 0;

    virtual bool enable_i2c(I2cId i2c) = 0;

    virtual bool enable_spi(SpiId spi) = 0;

    virtual bool enable_tim(TimId tim) = 0;
    
    virtual ~Rcc() = default;
};

}  // namespace LBR