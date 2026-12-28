#!/usr/bin/env python3
# Copyright (c) 2024-2025 Voyant Photonics, Inc.
#
# This example code is licensed under the MIT License.
# See the LICENSE file in the repository root for full license text.

"""
Read the IMU samples that arrive with each live frame.
"""

import argparse
import time
from voyant_api import CarbonClient, CarbonConfig, init_voyant_logging


def parse_args():
    parser = argparse.ArgumentParser(
        description="Read the IMU samples that arrive with each live frame",
        formatter_class=argparse.ArgumentDefaultsHelpFormatter,
    )

    parser.add_argument(
        "--config",
        type=str,
        metavar="PATH",
        help=(
            "Path to JSON config file. "
            "If omitted, default CarbonConfig values are used."
        ),
    )

    return parser.parse_args()


def print_sample(sample):
    # Physical units come from the raw counts and the full-scale selectors the sensor
    # reported with them. They are None when this build cannot scale a sample, in
    # which case only the raw counts are meaningful.
    gyro = sample.gyro_rad_s
    accel = sample.accel_m_s2
    temperature = sample.temperature_c
    if gyro is None or accel is None or temperature is None:
        print(
            f"  #{sample.sequence} t={sample.timestamp_ns} ns "
            f"raw gyro={sample.gyro_raw} raw accel={sample.accel_raw} "
            f"(no physical units)"
        )
        return

    print(
        f"  #{sample.sequence} t={sample.timestamp_ns} ns "
        f"gyro=({gyro[0]:+.4f}, {gyro[1]:+.4f}, {gyro[2]:+.4f}) rad/s "
        f"accel=({accel[0]:+.3f}, {accel[1]:+.3f}, {accel[2]:+.3f}) m/s^2 "
        f"temp={temperature:.1f} C"
    )


def main():
    init_voyant_logging()
    args = parse_args()

    config = CarbonConfig.from_json(args.config) if args.config else CarbonConfig()

    print("Starting CarbonClient...")
    print("Press Ctrl+C to stop\n")

    client = CarbonClient(config)
    client.start()

    try:
        while client.is_running():
            frame = client.try_receive_frame()

            if frame is not None:
                # Each IMU sample belongs to one frame, so a frame this loop misses
                # takes its samples with it. The list is empty when no IMU is streaming.
                samples = frame.imu_samples()
                print(f"Frame {frame.frame_index}: {len(samples)} IMU samples")
                for sample in samples:
                    print_sample(sample)

            else:
                # No frame available
                time.sleep(0.001)

    except KeyboardInterrupt:
        pass
    finally:
        client.stop()


if __name__ == "__main__":
    main()
