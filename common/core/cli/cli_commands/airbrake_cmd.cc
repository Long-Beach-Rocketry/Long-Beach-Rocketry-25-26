/**
 * @file airbrake_cmd.cc
 * @author Aaron Oh
 * @brief testing angles on the motor for airbrakes
 * 
 */

#include "airbrake_cmd.h"
#include <cstdio>
#include <span>
#include <string_view>
#include "servo_motor.h"
#include "string_span.h"
#include "pwm.h"
#include "delay.h"

namespace LBR
{
namespace ServoCmd
{

// Pseudo object
static ServoMotor* servo{nullptr};

void init(ServoMotor* servo_)
{
    servo = servo_;
}

static constexpr servo motor;  

bool servo_cmd_handler(const CmdArgs& args, std::span<uint8_t> txOut)
{
    if (args.argc == 1)
    {
        const std::string_view operation{args.argv[0]};
        if (operation == "-h" || operation == "--help")
        {
            const std::span<const uint8_t> help = sv_to_span(ServoCommand.desc);

            if (txOut.size() >= help.size())
            {
                std::copy(help.begin(), help.end(), txOut.begin());
            }
            return false;
        }
    }

    // Check an angle: servo check <angle> 
    // eg: "airbrake test", "airbrake" <angle>
    if (args.argc == 2)
    {
        const std::string_view operation{args.argv[0]};
        const std::string_view angle{args.argv[1]};

        if (operation == "airbrake")
        {
            if (servo == nullptr)
            {
                std::snprintf(reinterpret_cast<char*>(txOut.data()),
                              txOut.size(), "ERROR: motor not found!\r\n\n");
                return false;
            }
            //check if servo angle is within range
            if(angle < min_angle || angle > max_angle){
                std::snprintf(
                reinterpret_cast<char*>(txOut.data()), txOut.size(),
                "ERROR: Servo angle is outside the range\r\n\n");
                return false;
            }

            //check second string and summon servo accordingly 
            switch(angle){
                case("test"): //airbrake all
                    // angle <0, 5, 10, 15, 20, 25, 30, 0, 30>
                    for(int i = 0; i <= motor.max_angle; i+= motor.partition){
                        servo->set_angle(i);
                        Utils::DelayMs(500);
                    }
                    servo->set_angle(0);
                    Utils::DelayMs(500);
                    servo->set_angle(30);
                    Utils::DelayMs(500);
                    servo->set_angle(0);

                    break;
                //servo <angle>    
                case("0"):  servo->set_angle(0); break;
                case("5"):  servo->set_angle(5); break;
                case("10"): servo->set_angle(10); break;
                case("15"): servo->set_angle(15); break;
                case("20"): servo->set_angle(20); break;
                case("25"): servo->set_angle(25); break;
                case("30"): servo->set_angle(30); break;
            }
            std::snprintf(reinterpret_cast<char*>(txOut.data()),
                              txOut.size(), "Servos are working!\r\n\n");
                return true;
        }
    }

    // Incorrect command or argument count
    std::snprintf(reinterpret_cast<char*>(txOut.data()), txOut.size(),
                  "Usage: servo <angle>\r\n"
                  "       servo --help\r\n\n");
    return false;
}

const Cmd ServoCommand = {
    .name = "servo",
    .desc =
        "Usage: servo <angle>\r\n\n"
        "Check whether an angle is allowed for the servo.\r\n\n"
        "Options:\r\n"
        "\tservo <angle>\tCheck a requested angle.\r\n"
        "\t-h, --help\tShow this message.\r\n",
    .invoke = servo_cmd_handler,
    .repeatable = false};

}  // namespace ServoCmd
}  // namespace LBR