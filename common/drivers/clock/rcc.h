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

//Enum type prototype
enum class GpioPort : uint8_t;
enum class UartId : uint8_t;
enum class I2cId : uint8_t;
enum class SpiId : uint8_t;
enum class TimId : uint8_t;
enum class CrcId : uint8_t;

class Rcc
{
public:
    virtual bool enable_gpio(GpioPort port) = 0;

    virtual bool enable_uart(UartId uart) = 0;

    virtual bool enable_i2c(I2cId i2c) = 0;

    virtual bool enable_spi(SpiId spi) = 0;

    virtual bool enable_tim(TimId tim) = 0;

    virtual bool enable_crc(CrcId crc) = 0;

    virtual ~Rcc() = default;
};

}  // namespace LBR