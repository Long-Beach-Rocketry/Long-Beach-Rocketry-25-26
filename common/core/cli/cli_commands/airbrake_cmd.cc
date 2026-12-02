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

namespace LBR
{
namespace AirbrakeCmd
{

// Pseudo object
static ServoMotor* servo{nullptr};

void init(ServoMotor* servo_)
{
    servo = servo_;
}

static constexpr Airbrake motor; //instantiate struct 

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
    if (args.argc == 2)
    {
        const std::string_view operation{args.argv[0]};
        const std::string_view angle{args.argv[1]};

        if (operation == "airbrake")
        {
            if (servo == nullptr)
            {
                std::snprintf(reinterpret_cast<char*>(txOut.data()),
                              txOut.size(), "ERROR: airbrake not found!\r\n\n");
                return false;
            }
            //check if servo angle is within range
            if(angle > min_angle || angle < max_angle){
                std::snprintf(
                reinterpret_cast<char*>(txOut.data()), txOut.size(),
                "ERROR: Servo angle is outside the range\r\n\n");
                return false;
            }

            //check second string and summon servo accordingly 
            switch(angle){
                case(all): //airbrake all

                    for(int i = 0; i <= motor.max_angle; i+= motor.partition){
                        servo->set_angle(i);
                        delayms(1000);
                    }

                    servo->set_angle(0);
                    delayms(500);
                    servo->set_angle(30);
                    delayms(500);
                    servo->set_angle(0);

                    break;
                    
                case(angle): //airbrake <angle>

                    servo->set_angle(angle);
                    break;
            }
            std::snprintf(reinterpret_cast<char*>(txOut.data()),
                              txOut.size(), "Airbrakes are working!\r\n\n");
                return true;
        }
    }

    // Incorrect command or argument count
    std::snprintf(reinterpret_cast<char*>(txOut.data()), txOut.size(),
                  "Usage: airbrake <angle>\r\n"
                  "       airbrake --help\r\n\n");
    return false;
}

const Cmd ServoCommand = {
    .name = "servo",
    .desc =
        "Usage: airbrake <angle>\r\n\n"
        "Check whether an angle is allowed for the servo.\r\n\n"
        "Options:\r\n"
        "\tairbrake <angle>\tCheck a requested angle.\r\n"
        "\t-h, --help\tShow this message.\r\n",
    .invoke = servo_cmd_handler,
    .repeatable = false};

}  // namespace AirbrakeCmd
}  // namespace LBR