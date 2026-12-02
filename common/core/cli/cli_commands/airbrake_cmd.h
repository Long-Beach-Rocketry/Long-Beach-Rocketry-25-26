/**
 * @file airbrake_cmd.h
 * @author Aaron Oh
 * @brief CLI command for checking servo angles
 * 
 */

#pragma once

#include <span>
#include "cmd.h"
#include <cstdint>

namespace LBR
{

class ServoMotor;  // Placeholder for your servo driver class

struct AirBrake{
    static constexpr uint16_t min_angle = 0;
    static constexpr uint16_t max_angle = 30;
    static constexpr uint16_t partition = 5;
};


namespace AirbrakeCmd
{

extern const Cmd ServoCommand;

/**
 * @brief Give the command its servo driver object
 * @param servo Pointer to the servo object
 */
void init(ServoMotor* servo);

/**
 * @brief Handle servo CLI arguments and write the result to txOut
 * @param args CLI command arguments
 * @param txOut Buffer for the response
 * @return true if the command succeeds; false otherwise
 */
bool servo_cmd_handler(const CmdArgs& args, std::span<uint8_t> txOut);

}  // namespace AirbrakeCmd
}  // namespace LBR