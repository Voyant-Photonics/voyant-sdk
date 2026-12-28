// Copyright (c) 2024-2025 Voyant Photonics, Inc.
//
// This example code is licensed under the MIT License.
// See the LICENSE file in the repository root for full license text.

#include <carbon_client.hpp>
#include <carbon_config.hpp>
#include <chrono>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <logging_utils_ffi.hpp>
#include <thread>
#include <voyant_frame.hpp>

// Physical units come from the raw counts and the full-scale selectors the sensor
// reported with them. The helpers return nullopt when this build cannot scale a
// sample, in which case only the raw counts are meaningful.
static void printSample(const VoyantImuSample& sample)
{
    const auto gyro        = gyroRadS(sample);
    const auto accel       = accelMS2(sample);
    const auto temperature = temperatureC(sample);

    std::cout << "  #" << sample.sequence << " t=" << timestampNs(sample) << " ns ";
    if (!gyro || !accel || !temperature)
    {
        std::cout << "raw gyro=(" << sample.gyro_raw[0] << ", " << sample.gyro_raw[1] << ", " << sample.gyro_raw[2]
                  << ") raw accel=(" << sample.accel_raw[0] << ", " << sample.accel_raw[1] << ", "
                  << sample.accel_raw[2] << ") (no physical units)" << std::endl;
        return;
    }

    std::cout << std::fixed << std::showpos << std::setprecision(4) << "gyro=(" << gyro->x << ", " << gyro->y << ", "
              << gyro->z << ") rad/s " << std::setprecision(3) << "accel=(" << accel->x << ", " << accel->y << ", "
              << accel->z << ") m/s^2 " << std::noshowpos << std::setprecision(1) << "temp=" << *temperature << " C"
              << std::defaultfloat << std::endl;
}

int main(int argc, char** argv)
{
    voyant_log_init_c();
    CarbonClient::setupSignalHandling();

    // Connect to a real sensor by default; pass --sim to target a local voyant_simulator.
    bool sim = false;
    for (int i = 1; i < argc; ++i)
    {
        if (std::strcmp(argv[i], "--sim") == 0)
        {
            sim = true;
        }
    }

    CarbonConfig config;
    if (sim)
    {
        // Point at the local voyant_simulator on loopback.
        config.setInterfaceAddr("127.0.0.1").setFpgaTargetAddr("127.0.0.1:1234");
    }

    CarbonClient client(config);
    if (!client.start())
    {
        std::cerr << "Failed to start CarbonClient" << std::endl;
        return 1;
    }

    std::cout << "Listening for frames (Ctrl+C to exit)..." << std::endl;

    while (client.isRunning() && !CarbonClient::isTerminated())
    {
        if (auto frame = client.tryReceiveFrame())
        {
            // Each IMU sample belongs to one frame, so a frame this loop misses takes
            // its samples with it. The vector is empty when no IMU is streaming.
            const auto& samples = frame->imuSamples();
            std::cout << "Frame " << frame->frameIndex() << ": " << samples.size() << " IMU samples" << std::endl;
            for (const auto& sample : samples)
            {
                printSample(sample);
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    client.stop();
    return 0;
}
