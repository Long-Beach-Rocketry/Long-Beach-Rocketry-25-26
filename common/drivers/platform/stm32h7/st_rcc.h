/**
 * @file st_rcc.h
 * @brief Reset Clock Control for stmh7
 * @author Gia Pham
 * @date 12/03/2025
 */

#pragma once
#include <cstdint>
#include "rcc.h"
#include "stm32h723xx.h"

namespace LBR
{

namespace Stmh7
{

enum class GpioPort : uint8_t
{
    A = 0,
    B,
    C,
    D,
    E,
    F,
    G,
    H
};

enum class UartId : uint8_t
{
    U1 = 0,
    U2,
    U3,
    U4,
    U5,
    U6,
    U7,
    U8,
};

enum class I2cId : uint8_t
{
    I1 = 0,
    I2,
    I3,
    I4,
    I5
};

enum class SpiId : uint8_t
{
    S1 = 0,
    S2,
    S3,
    S4,
    S5,
    S6
};

enum class TimId : uint8_t
{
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

enum class CrcId : uint8_t
{
    Crc = 0
};

/**
 * @class HwRcc
 * @brief Rcc class for Stmh7
 */

class HwRcc : public Rcc<GpioPort, UartId, I2cId, SpiId, TimId, CrcId>
{
public:
    explicit HwRcc();

    /**
     * @brief Enable the clock for the specified GPIO port
     * @param port The port which clock to be enabled.
     * @return true if the clock was enabled, false otherwise.
     */
    bool enable_gpio(GpioPort port) override;

    /**
     * @brief Enable the clock for the specified USART/UART peripheral.
     * @param usart The USART/UART id peripheral which clock to be enabled.
     * @return true if the clock was enabled, false otherwise.
     */
    bool enable_uart(UartId uart) override;

    /**
     * @brief Enable the clock for the specified I2C peripheral.
     * @param i2c The I2C id peripheral which clock to be enabled.
     * @return true if the clock was enabled, false otherwise.
     */
    bool enable_i2c(I2cId i2c) override;

    /**
     * @brief Enable the clock for the specified Ethernet peripheral.
     * @param spi The SPI id peripheral which clock to be enabled.
     * @return true if the clock was enabled, false otherwise.
     */
    bool enable_spi(SpiId spi) override;

    /**
     * @brief Enable the clock for the specified Ethernet peripheral.
     * @param timer The TIMER id peripheral which clock to be enabled.
     * @return true if the clock was enabled, false otherwise.
     */
    bool enable_tim(TimId timer) override;

    /**
     * @brief Enable the clock for the specified Ethernet peripheral.
     * @param crc The CRC id peripheral which clock to be enabled.
     * @return true if the clock was enabled, false otherwise.
     */
    bool enable_crc(CrcId crc) override;

private:
    RCC_TypeDef* const base_addr;
};

}  // namespace Stmh7
}  // namespace LBR