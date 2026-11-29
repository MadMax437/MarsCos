#!/usr/bin/env python3
import signal
import subprocess
import sys
import time

# Add all your (package_name, xml_filename) pairs here
LAUNCH_FILES = [
    ("rover_pkg", "rover.launch"),
    ("dev_computer", "dev.launch"),
    # ("other_pkg", "navigation.launch"),
]

processes = []


def shutdown(sig, frame):
    print("\nStopping all launch files...")
    for p in reversed(processes):
        p.send_signal(signal.SIGINT)
    for p in reversed(processes):
        p.wait()
    sys.exit(0)


signal.signal(signal.SIGINT, shutdown)

if __name__ == "__main__":
    for i, (pkg, xml_file) in enumerate(LAUNCH_FILES):
        cmd = f"source ~/Projects/devel/setup.bash && roslaunch {pkg} {xml_file}"
        print(f"Launching {pkg}/{xml_file}...")
        p = subprocess.Popen(["bash", "-c", cmd])
        processes.append(p)

        # Give the first launch file 2 seconds so roscore starts cleanly
        # before the remaining launch files connect to it
        if i == 0:
            time.sleep(2.0)

    # Keep script alive until Ctrl+C
    while True:
        time.sleep(1)
