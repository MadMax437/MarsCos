#!/usr/bin/env python3
import io
import os
import matplotlib

matplotlib.use("Agg")  # Required for headless ROS nodes (no popup window)
import matplotlib.image as mpimg
import matplotlib.pyplot as plt
import numpy as np
import rospy
from scipy.signal import find_peaks
from sensor_msgs.msg import Image


class SpectrometerNode:
    def __init__(self):
        self.latest_rgb = None

        self.pub = rospy.Publisher("/spectrometer/graph", Image, queue_size=1)

        # =====================================================================
        # TEMPORARY: Load static image using Matplotlib (no cv2 required)
        # (Delete or comment out this block when switching to a live camera)
        # =====================================================================
        script_dir = os.path.dirname(os.path.realpath(__file__))
        image_path = os.path.join(script_dir, "mercury.png")

        if not os.path.exists(image_path):
            rospy.logerr(f"Failed to find image at: {image_path}")
        else:
            img = mpimg.imread(image_path)[:, :, :3]  # Drop alpha channel if present
            # Matplotlib loads PNGs as 0.0-1.0 floats; scale to 0-255 if needed
            if img.dtype != np.uint8:
                img = img * 255.0
            self.latest_rgb = img.astype(np.float32)
            rospy.loginfo(f"Loaded test image: {image_path}")

        # =====================================================================
        # CAMERA TOPIC: Uncomment this block when your camera node is ready
        # =====================================================================
        # self.sub = rospy.Subscriber(
        #     "/spectrometer/image_raw", Image, self.image_callback, queue_size=1
        # )

        # Trigger plot generation every 2.0 seconds
        self.timer = rospy.Timer(rospy.Duration(2.0), self.timer_callback)

    # =========================================================================
    # CAMERA TOPIC CALLBACK: Pure NumPy conversion (no cv2 or cv_bridge needed)
    # =========================================================================
    # def image_callback(self, msg):
    #     img = np.frombuffer(msg.data, dtype=np.uint8).reshape(msg.height, msg.width, -1)
    #     if msg.encoding == "bgr8":
    #         img = img[:, :, ::-1]  # Convert BGR to RGB
    #     else:
    #         img = img[:, :, :3]
    #     self.latest_rgb = img.astype(np.float32)

    def timer_callback(self, event):
        if self.latest_rgb is None:
            return

        rgb = self.latest_rgb

        # --- Processing & peak detection ---
        luminance = (
            0.2126 * rgb[:, :, 0] + 0.7152 * rgb[:, :, 1] + 0.0722 * rgb[:, :, 2]
        )
        profile_x = luminance.mean(axis=0)

        peaks, _ = find_peaks(profile_x, prominence=5, distance=15)

        for i, p in enumerate(peaks):
            rospy.loginfo(f"Peak {i + 1}: x = {p} px, brightness = {profile_x[p]:.2f}")

        # --- Matplotlib graph ---
        fig = plt.figure(figsize=(10, 4), dpi=150)
        plt.plot(profile_x, color="royalblue", linewidth=1.5, label="Mean Brightness")

        plt.plot(peaks, profile_x[peaks], "ro", label=f"Detected Peaks ({len(peaks)})")
        for p in peaks:
            plt.annotate(
                f"x={p}",
                (p, profile_x[p]),
                textcoords="offset points",
                xytext=(0, 8),
                ha="center",
                fontsize=8,
                color="darkred",
            )

        plt.title("Diffraction Brightness Profile & Detected Peaks")
        plt.xlabel("Position x (pixels)")
        plt.ylabel("Mean Luminance (0–255)")

        plt.ylim(0, max(1.0, profile_x.max()) * 1.15)
        plt.grid(True, alpha=0.3)
        plt.legend()
        plt.tight_layout()

        # --- Convert figure to RGB Image message without cv2 or cv_bridge ---
        buf = io.BytesIO()
        fig.savefig(buf, format="png")
        plt.close(fig)  # Important: prevents memory leaks over time
        buf.seek(0)

        rgba_plot = mpimg.imread(buf, format="png")
        rgb_plot = (rgba_plot[:, :, :3] * 255.0).astype(np.uint8)

        out_msg = Image()
        out_msg.header.stamp = rospy.Time.now()
        out_msg.height = rgb_plot.shape[0]
        out_msg.width = rgb_plot.shape[1]
        out_msg.encoding = "rgb8"
        out_msg.is_bigendian = False
        out_msg.step = rgb_plot.shape[1] * 3
        out_msg.data = rgb_plot.tobytes()

        self.pub.publish(out_msg)


if __name__ == "__main__":
    rospy.init_node("spectrometer_analysis")
    SpectrometerNode()
    rospy.spin()
