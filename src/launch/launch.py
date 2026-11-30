#!/usr/bin/env python3
import signal
import subprocess
import sys
import time
import webbrowser

# Add either ("package_name", "xml_filename") OR a direct path "/path/to/file.launch"
LAUNCH_FILES = [
    ("rover_pkg", "rover.launch"),
    ("dev_computer", "dev.launch"),
    ("rasberry", "rasberry.launch"),
    ("esp", "esp.launch"),
    ("sensors", "sensors.launch"),
    ("spectrometer", "spectrometer.launch"),
    "/home/max/Projects/src/movement/move_base.launch",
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
    for i, entry in enumerate(LAUNCH_FILES):
        if isinstance(entry, tuple):
            pkg, xml_file = entry
            target = f"{pkg} {xml_file}"
            label = f"{pkg}/{xml_file}"
        else:
            target = entry
            label = entry

        cmd = (
            "source ~/ros_catkin_ws/install_isolated/setup.bash && "
            "source ~/Projects/devel/setup.bash && "
            f"roslaunch {target}"
        )
        print(f"Launching {label}...")
        p = subprocess.Popen(["bash", "-c", cmd])
        processes.append(p)

        # Give the first launch file 2 seconds so roscore starts cleanly
        if i == 0:
            time.sleep(2.0)

    # Wait 3 seconds for rosbridge_websocket (inside move_base.launch) to start,
    # then open Foxglove in a new browser tab pre-connected to ws://localhost:9090
    time.sleep(3.0)
    print("Opening Foxglove in browser...")
    webbrowser.open_new_tab("https://foxglove.dev")

    # Keep script alive until Ctrl+C
    while True:
        time.sleep(1)
