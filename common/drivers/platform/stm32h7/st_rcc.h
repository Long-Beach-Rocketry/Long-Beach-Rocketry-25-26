/**
 * @file st_rcc.h
 * @brief Reset Clock Control for stmh7
 * @author Gia Pham
 * @date 12/03/2025
 */

#pragma once
#include <cstdint>
#include "stm32h723xx.h"
#include "rcc.h"

namespace LBR
{

namespace Stmh7
{
/**
 * @class HwRcc
 * @brief Rcc class for Stmh7
 */

class HwRcc : public Rcc
{
public:
    explicit HwRcc();

    bool enable_gpio(GpioPort port) override;

    bool enable_uart(UartId uasrt) override;

    bool enable_i2c(I2cId i2c) override;

    bool enable_spi(SpiId spi) override;

    bool enable_tim(TimId timer) override;

private:
    RCC_TypeDef* const base_addr;
};

} // namespace Stmh7
}  // namespace LBR