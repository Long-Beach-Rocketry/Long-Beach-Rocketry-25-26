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
    /**
     * @brief Enable the clock for the specified GPIO port
     * @param port The port which clock to be enabled.
     * @return true if the clock was enabled, false otherwise.
     */
    virtual bool enable_gpio(GpioPortType port) = 0;

    /**
     * @brief Enable the clock for the specified USART/UART peripheral.
     * @param usart The USART/UART id peripheral which clock to be enabled.
     * @return true if the clock was enabled, false otherwise.
     */
    virtual bool enable_uart(UartIdType uart) = 0;

    /**
     * @brief Enable the clock for the specified I2C peripheral.
     * @param i2c The I2C id peripheral which clock to be enabled.
     * @return true if the clock was enabled, false otherwise.
     */
    virtual bool enable_i2c(I2cIdType i2c) = 0;

    /**
     * @brief Enable the clock for the specified Ethernet peripheral.
     * @param spi The SPI id peripheral which clock to be enabled.
     * @return true if the clock was enabled, false otherwise.
     */
    virtual bool enable_spi(SpiIdType spi) = 0;

    /**
     * @brief Enable the clock for the specified Ethernet peripheral.
     * @param timer The TIMER id peripheral which clock to be enabled.
     * @return true if the clock was enabled, false otherwise.
     */
    virtual bool enable_tim(TimIdType timer) = 0;

    /**
     * @brief Enable the clock for the specified Ethernet peripheral.
     * @param crc The CRC id peripheral which clock to be enabled.
     * @return true if the clock was enabled, false otherwise.
     */
    virtual bool enable_crc(CrcIdType crc) = 0;

    virtual ~Rcc() = default;
};

}  // namespace LBR