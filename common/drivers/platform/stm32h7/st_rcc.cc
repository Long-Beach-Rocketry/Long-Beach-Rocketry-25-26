#include "st_rcc.h"

namespace LBR
{
namespace Stmh7
{

static inline bool enable_clock_bit(volatile uint32_t& reg,
                                    uint32_t bit_position)
{
    const uint32_t mask = 1U << bit_position;

    //Check whether the bit in rcc reg has been set
    if (reg & mask)
    {
        return false;
    }

    reg |= mask;
    const volatile uint32_t dummy = reg;
    (void)dummy;  //Read-back rcc register, small delay to ensure rcc is ready

    return true;
}

HwRcc::HwRcc() : base_addr(RCC)
{
}

bool HwRcc::enable_gpio(GpioPort port)
{
    if (port < GpioPort::A || port > GpioPort::H)
        return false;

    return enable_clock_bit(base_addr->AHB4ENR, static_cast<uint32_t>(port));
}

bool HwRcc::enable_uart(UartId usart)
{
    switch (usart)
    {
        case UartId::U1:
            return enable_clock_bit(base_addr->APB2ENR,
                                    RCC_APB2ENR_USART1EN_Pos);

        case UartId::U2:
            return enable_clock_bit(base_addr->APB1LENR,
                                    RCC_APB1LENR_USART2EN_Pos);

        case UartId::U3:
            return enable_clock_bit(base_addr->APB1LENR,
                                    RCC_APB1LENR_USART3EN_Pos);

        case UartId::U4:
            return enable_clock_bit(base_addr->APB1LENR,
                                    RCC_APB1LENR_UART4EN_Pos);

        case UartId::U5:
            return enable_clock_bit(base_addr->APB1LENR,
                                    RCC_APB1LENR_UART5EN_Pos);

        case UartId::U6:
            return enable_clock_bit(base_addr->APB2ENR,
                                    RCC_APB2ENR_USART6EN_Pos);

        case UartId::U7:
            return enable_clock_bit(base_addr->APB1LENR,
                                    RCC_APB1LENR_UART7EN_Pos);

        case UartId::U8:
            return enable_clock_bit(base_addr->APB1LENR,
                                    RCC_APB1LENR_UART8EN_Pos);

        default:
            return false;
    }
}

bool HwRcc::enable_i2c(I2cId i2c)
{
    switch (i2c)
    {
        case I2cId::I1:
            return enable_clock_bit(base_addr->APB1LENR,
                                    RCC_APB1LENR_I2C1EN_Pos);

        case I2cId::I2:
            return enable_clock_bit(base_addr->APB1LENR,
                                    RCC_APB1LENR_I2C2EN_Pos);

        case I2cId::I3:
            return enable_clock_bit(base_addr->APB1LENR,
                                    RCC_APB1LENR_I2C3EN_Pos);

        case I2cId::I4:
            return enable_clock_bit(base_addr->APB4ENR, RCC_APB4ENR_I2C4EN_Pos);

        case I2cId::I5:
            return enable_clock_bit(base_addr->APB1LENR,
                                    RCC_APB1LENR_I2C5EN_Pos);

        default:
            return false;
    }
}

bool HwRcc::enable_spi(SpiId spi)
{
    switch (spi)
    {
        case SpiId::S1:
            return enable_clock_bit(base_addr->APB2ENR, RCC_APB2ENR_SPI1EN_Pos);

        case SpiId::S2:
            return enable_clock_bit(base_addr->APB1LENR,
                                    RCC_APB1LENR_SPI2EN_Pos);

        case SpiId::S3:
            return enable_clock_bit(base_addr->APB1LENR,
                                    RCC_APB1LENR_SPI3EN_Pos);

        case SpiId::S4:
            return enable_clock_bit(base_addr->APB2ENR, RCC_APB2ENR_SPI4EN_Pos);

        case SpiId::S5:
            return enable_clock_bit(base_addr->APB2ENR, RCC_APB2ENR_SPI5EN_Pos);

        case SpiId::S6:
            return enable_clock_bit(base_addr->APB4ENR, RCC_APB4ENR_SPI6EN_Pos);

        default:
            return false;
    }
}

bool HwRcc::enable_tim(TimId timer)
{
    switch (timer)
    {
        case TimId::T1:
            return enable_clock_bit(base_addr->APB2ENR, RCC_APB2ENR_TIM1EN_Pos);

        case TimId::T2:
            return enable_clock_bit(base_addr->APB1LENR,
                                    RCC_APB1LENR_TIM2EN_Pos);

        case TimId::T3:
            return enable_clock_bit(base_addr->APB1LENR,
                                    RCC_APB1LENR_TIM3EN_Pos);

        case TimId::T4:
            return enable_clock_bit(base_addr->APB1LENR,
                                    RCC_APB1LENR_TIM4EN_Pos);

        case TimId::T5:
            return enable_clock_bit(base_addr->APB1LENR,
                                    RCC_APB1LENR_TIM5EN_Pos);

        case TimId::T6:
            return enable_clock_bit(base_addr->APB1LENR,
                                    RCC_APB1LENR_TIM6EN_Pos);

        case TimId::T7:
            return enable_clock_bit(base_addr->APB1LENR,
                                    RCC_APB1LENR_TIM7EN_Pos);

        case TimId::T8:
            return enable_clock_bit(base_addr->APB2ENR, RCC_APB2ENR_TIM8EN_Pos);

        case TimId::T12:
            return enable_clock_bit(base_addr->APB1LENR,
                                    RCC_APB1LENR_TIM12EN_Pos);

        case TimId::T13:
            return enable_clock_bit(base_addr->APB1LENR,
                                    RCC_APB1LENR_TIM13EN_Pos);

        case TimId::T14:
            return enable_clock_bit(base_addr->APB1LENR,
                                    RCC_APB1LENR_TIM14EN_Pos);

        case TimId::T15:
            return enable_clock_bit(base_addr->APB2ENR,
                                    RCC_APB2ENR_TIM15EN_Pos);

        case TimId::T16:
            return enable_clock_bit(base_addr->APB2ENR,
                                    RCC_APB2ENR_TIM16EN_Pos);

        case TimId::T17:
            return enable_clock_bit(base_addr->APB2ENR,
                                    RCC_APB2ENR_TIM17EN_Pos);

        case TimId::T23:
            return enable_clock_bit(base_addr->APB1HENR,
                                    RCC_APB1HENR_TIM23EN_Pos);

        case TimId::T24:
            return enable_clock_bit(base_addr->APB1HENR,
                                    RCC_APB1HENR_TIM24EN_Pos);

        default:
            return false;
    }
}

bool HwRcc::enable_crc(CrcId crc)
{
    if (crc != CrcId::Crc)
        return false;

    return enable_clock_bit(base_addr->AHB4ENR, RCC_AHB4ENR_CRCEN_Pos);
}

}  // namespace Stmh7
}  // namespace LBR