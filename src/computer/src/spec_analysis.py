#!/usr/bin/env python3
import os
import threading
import matplotlib

matplotlib.use("Agg")
import matplotlib.image as mpimg
import matplotlib.pyplot as plt
import numpy as np
import rospy
from scipy.signal import find_peaks
from sensor_msgs.msg import Image
from std_msgs.msg import String


class SpectrometerNode:
    def __init__(self):
        self.latest_rgb = None
        self.lock = threading.Lock()

        self.log_pub = rospy.Publisher("/spectrometer/peaks_log", String, queue_size=1)
        self.pub = rospy.Publisher("/spectrometer/graph", Image, queue_size=1)

        script_dir = os.path.dirname(os.path.realpath(__file__))
        image_path = os.path.join(script_dir, "mercury.png")

        if not os.path.exists(image_path):
            rospy.logerr(f"Failed to find image at: {image_path}")
        else:
            img = mpimg.imread(image_path)

            if img.ndim == 2:
                img = np.stack([img] * 3, axis=-1)
            else:
                img = img[:, :, :3]  # Drop alpha channel if present

            # Normalize floating-point images (0.0-1.0) to 0-255
            if np.issubdtype(img.dtype, np.floating):
                img = img * 255.0

            with self.lock:
                self.latest_rgb = img.astype(np.float32)
            rospy.loginfo(f"Loaded test image: {image_path}")

        # self.sub = rospy.Subscriber(
        #     "/spectrometer/image_raw", Image, self.image_callback, queue_size=1
        # )

        self.timer = rospy.Timer(rospy.Duration(2.0), self.timer_callback)

    # def image_callback(self, msg):
    #     img = np.frombuffer(msg.data, dtype=np.uint8).reshape(msg.height, msg.width, -1)
    #     if msg.encoding == "bgr8":
    #         img = img[:, :, ::-1]  # Convert BGR to RGB
    #     else:
    #         img = img[:, :, :3]
    #     with self.lock:
    #         self.latest_rgb = img.astype(np.float32)

    def timer_callback(self, event):
        with self.lock:
            if self.latest_rgb is None:
                return
            rgb = self.latest_rgb.copy()

        luminance = (
            0.2126 * rgb[:, :, 0] + 0.7152 * rgb[:, :, 1] + 0.0722 * rgb[:, :, 2]
        )
        profile_x = luminance.mean(axis=0)

        peaks, _ = find_peaks(profile_x, prominence=5, distance=15)

        lines = [f"Detected {len(peaks)} peaks:"]
        for i, p in enumerate(peaks):
            line = f"  Peak {i + 1}: x = {p} px, brightness = {profile_x[p]:.2f}"
            rospy.loginfo(line)
            lines.append(line)

        self.log_pub.publish("\n".join(lines))

        with plt.style.context("dark_background"):
            fig, ax = plt.subplots(figsize=(10, 4), dpi=150)
            fig.patch.set_facecolor("#121212")
            ax.set_facecolor("#181818")

            ax.plot(
                profile_x,
                color="#00d4ff",
                linewidth=1.5,
                label="Mean Brightness",
            )
            ax.fill_between(
                range(len(profile_x)),
                profile_x,
                color="#00d4ff",
                alpha=0.12,
            )

            ax.plot(
                peaks,
                profile_x[peaks],
                "o",
                color="#ff4b5c",
                markersize=6,
                label=f"Detected Peaks ({len(peaks)})",
            )
            for p in peaks:
                ax.annotate(
                    f"x={p}",
                    (p, profile_x[p]),
                    textcoords="offset points",
                    xytext=(0, 8),
                    ha="center",
                    fontsize=8,
                    fontweight="bold",
                    color="#ff8a95",
                )

            ax.set_title(
                "Diffraction Brightness Profile & Detected Peaks",
                color="#f0f0f0",
                pad=12,
            )
            ax.set_xlabel("Position x (pixels)", color="#cccccc")
            ax.set_ylabel("Mean Luminance (0–255)", color="#cccccc")

            ax.set_ylim(0, max(1.0, profile_x.max()) * 1.15)
            ax.grid(True, linestyle="--", alpha=0.2, color="#888888")
            ax.spines["top"].set_visible(False)
            ax.spines["right"].set_visible(False)
            ax.spines["left"].set_color("#555555")
            ax.spines["bottom"].set_color("#555555")

            legend = ax.legend(frameon=True, facecolor="#222222", edgecolor="#444444")
            for text in legend.get_texts():
                text.set_color("#eeeeee")

            plt.tight_layout()

            fig.canvas.draw()
            rgb_plot = np.asarray(fig.canvas.buffer_rgba())[:, :, :3].copy()
            plt.close(fig)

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
