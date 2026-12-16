#include "blink_cmd.h"
#include "cli.h"
#include "flash_cmd.h"
#include "gpio.h"
#include "sensor_cmd.h"
#include "usart.h"

namespace LBR
{
#ifdef STM32H723xx

void cli_init(Cli& cli, Usart* usart, Gpio& led1, Gpio& led2, Gpio& led3,
              Bno055* imu, Bmp390* bmp_baro, Ms561101* ms511_baro, W25q* flash)
{
    /* Init Commands here */
    BlinkCmd::init(&led1, &led2, &led3);
    SensorCmd::init(imu, bmp_baro, ms511_baro);
    FlashCmd::init(flash);

    /* Register Commands here */
    cli.register_cmd(BlinkCmd::blinkCmd);
    cli.register_cmd(SensorCmd::sensorCmd);
    cli.register_cmd(FlashCmd::flashCmd);
}
/* This ifdef is mainly because H7 has 3 controllable led gpios while L4 has 1 */
#elif defined(STM32L476xx)
void cli_init(Cli& cli, Usart* usart, Gpio& led1)
{
    /* TODO: INIT and register */
    BlinkCmd::init(&led1, nullptr, nullptr);
    cli.register_cmd(BlinkCmd::blinkCmd);
}
#endif

}  // namespace LBR