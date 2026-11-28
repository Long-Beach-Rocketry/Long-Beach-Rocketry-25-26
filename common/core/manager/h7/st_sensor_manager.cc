/**
 * @file st_sensor_manager.cc
 * @brief Implementation for the H7 Sensor Manager
 * @author Joseph Chang, Alex Pulido
 */
#include "st_sensor_manager.h"

#include <cmath>

namespace LBR
{
namespace Stmh7
{
namespace
{

constexpr double kReferencePressurePa{101325.0};
constexpr double kAltitudeExponent{1.0 / 5.255};

double pressure_to_altitude(const double pressure_pa)
{
    return 44330.0 * (1.0 - std::pow(pressure_pa / kReferencePressurePa,
                                     kAltitudeExponent));
}

double vertical_acceleration(const Bno055Data& imu)
{
    const double ax = imu.linear_accel.x;
    const double ay = imu.linear_accel.y;
    const double az = imu.linear_accel.z;
    const double qw = imu.quat.w;
    const double qx = imu.quat.x;
    const double qy = imu.quat.y;
    const double qz = imu.quat.z;

    return 2.0 * ax * (qx * qz - qw * qy) + 2.0 * ay * (qy * qz + qw * qx) +
           az * (1.0 - 2.0 * (qx * qx + qy * qy));
}

}  // namespace

HwSensorMgr::HwSensorMgr(const StSensorMgrParams& params_)
    : sensors{params_.sensors},
      timebase{params_.timebase},
      ekf{params_.ekf},
      sample_period{params_.sample_period}
{
}

bool HwSensorMgr::start()
{
    running = false;
    if (sample_period.count() <= 0 || ekf == nullptr)
    {
        return false;
    }

    if (!timebase.set_period(sample_period) || !timebase.start())
    {
        return false;
    }

    // Record the current time as the last sample time to start the sampling window
    last_sample_us = timebase.uptime_us();
    running = true;
    return true;
}

bool HwSensorMgr::period_elapsed()
{
    if (!running)
    {
        return false;
    }

    const uint64_t period_us = static_cast<uint64_t>(sample_period.count());

    // Check if the required sample period has elapsed since the last sample
    if (timebase.elapsed_since_us(last_sample_us) < period_us)
    {
        return false;
    }

    // Advance by one period so a late caller catches up instead of drifting.
    last_sample_us += period_us;
    return true;
}

bool HwSensorMgr::update(RawSensorData& out)
{
    // Read raw data from the sensors and update validity flags
    imu_valid =
        sensors.bno055 != nullptr && sensors.bno055->read_all(raw_data.imu);
    baro_valid =
        sensors.ms561101 != nullptr &&
        sensors.ms561101->read_all(raw_data.baro.press, raw_data.baro.temp);

    // If both sensors are invalid, the update will fail
    if (!imu_valid && !baro_valid)
    {
        return false;
    }

    raw_buffer.write(raw_data);
    out = raw_data;
    return true;
}

FilteredSensorData HwSensorMgr::filter_data(const RawSensorData& raw_data)
{
    // If any sensor is invalid or the EKF is not initialized, return the last filtered data
    if (!imu_valid || !baro_valid || ekf == nullptr)
    {
        return filtered_data;
    }

    // Measurement vector for the EKF: [altitude in meters, vertical acceleration in m/s^2]
    Eigen::Matrix<double, 2, 1> measurement;
    measurement << pressure_to_altitude(raw_data.baro.press),
        vertical_acceleration(raw_data.imu);

    // Elapsed time since the last EKF update in seconds
    const double dt_seconds =
        std::chrono::duration<double>(sample_period).count();

    // If the EKF prediction or update fails, return the last filtered data
    if (!ekf->predict(dt_seconds) || !ekf->update(measurement))
    {
        return filtered_data;
    }

    // Extract the EKF state and update the filtered data structure
    const Eigen::Matrix<double, 3, 1>& state = ekf->get_state();
    filtered_data = {
        .position = state(0),
        .velocity = state(1),
        .acceleration = state(2),
    };
    filtered_buffer.write(filtered_data);
    return filtered_data;
}

bool HwSensorMgr::get_raw(RawSensorData& out) const
{
    return raw_buffer.read(out);
}

bool HwSensorMgr::get_filtered(FilteredSensorData& out) const
{
    return filtered_buffer.read(out);
}

}  // Namespace Stmh7
}  // Namespace LBR