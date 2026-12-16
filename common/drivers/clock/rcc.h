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

// Each platform supplies its own peripheral ID types.
// Rcc uses those types in its interface without depending on platform headers.
template <typename GpioPortType, typename UartIdType, typename I2cIdType,
          typename SpiIdType, typename TimIdType, typename CrcIdType>

/**
 * @class Rcc
 * @brief Rcc driver instance
 */

class Rcc
{
public:
    // Enable the clock for the selected GPIO port.
    virtual bool enable_gpio(GpioPortType port) = 0;

    // Enable the clock for the selected USART or UART peripheral.
    virtual bool enable_uart(UartIdType uart) = 0;

    // Enable the clock for the selected I2C peripheral.
    virtual bool enable_i2c(I2cIdType i2c) = 0;

    // Enable the clock for the selected SPI peripheral.
    virtual bool enable_spi(SpiIdType spi) = 0;

    // Enable the clock for the selected timer.
    virtual bool enable_tim(TimIdType tim) = 0;

    // Enable the clock for the selected CRC peripheral.
    virtual bool enable_crc(CrcIdType crc) = 0;

    virtual ~Rcc() = default;
};

}  // namespace LBR