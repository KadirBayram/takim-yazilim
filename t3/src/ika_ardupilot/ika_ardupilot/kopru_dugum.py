"""
ROS 2 düğümü: ArduRover (MAVLink, yerel UDP) -> /ardupilot/cmd_vel (Twist) + /ardupilot/hazir (Bool).

ArduPilot SERIAL1'i udp:127.0.0.1:14551'e yollar (t3/ardupilot/ardupilot.env).
Bu düğüm motor sürmez. ikart köprüsü otonom modda /ardupilot/cmd_vel'i SURUS_KOMUT olarak
kontrol ESP'sine iletir; hız sınırı ve rampayı yine kontrol ESP uygular.

Çalıştırma: README.md
"""

import time

import rclpy
from rclpy.node import Node
from geometry_msgs.msg import Twist
from std_msgs.msg import Bool
from pymavlink import mavutil

import ika_protokol as ip  # PYTHONPATH'e protokol/uretilen/python eklenmeli (README)

from .donusum import Ayarlar, Kopru

SERVO_OUTPUT_RAW_ID = 36


def simdi_ms():
    return int(time.monotonic() * 1000)


class ArdupilotKopruDugumu(Node):
    def __init__(self):
        super().__init__("ardupilot_kopru")
        self.declare_parameter("mavlink_adres", "udpin:127.0.0.1:14551")  # VARSAYIM
        self.declare_parameter("periyot_ms", 50)  # SURUS_KOMUT periyodu
        self.declare_parameter("zaman_asimi_ms", 500)  # VARSAYIM

        adres = self.get_parameter("mavlink_adres").value
        periyot_ms = self.get_parameter("periyot_ms").value

        self.kopru = Kopru(
            Ayarlar(
                hiz_siniri_mm_s=ip.HIZ_SINIRI_MM_S,
                iz_genisligi_mm=ip.IZ_GENISLIGI_MM,
                acisal_siniri_mrad_s=ip.ACISAL_HIZ_SINIRI_MRAD_S,
                zaman_asimi_ms=self.get_parameter("zaman_asimi_ms").value,
            )
        )
        self.periyot_us = periyot_ms * 1000
        self.aralik_istendi = False

        self.mav = mavutil.mavlink_connection(adres, source_system=255, source_component=191)
        self.pub_hiz = self.create_publisher(Twist, "ardupilot/cmd_vel", 10)
        self.pub_hazir = self.create_publisher(Bool, "ardupilot/hazir", 10)
        self.create_timer(periyot_ms / 1000.0, self.dongu)
        self.get_logger().info(f"ArduPilot bekleniyor: {adres}")

    def mesajlari_oku(self):
        while True:
            m = self.mav.recv_match(blocking=False)
            if m is None:
                return
            tip = m.get_type()
            if tip == "HEARTBEAT" and m.get_srcComponent() == 1:
                silahli = m.base_mode & mavutil.mavlink.MAV_MODE_FLAG_SAFETY_ARMED
                self.kopru.heartbeat_geldi(silahli)
                if not self.aralik_istendi:
                    self.servo_araligi_iste()
            elif tip == "SERVO_OUTPUT_RAW":
                self.kopru.servo_geldi(m.servo1_raw, m.servo3_raw, simdi_ms())

    def servo_araligi_iste(self):
        """SR1_RC_CHAN'a ek olarak SERVO_OUTPUT_RAW'ı periyot_ms'de ister."""
        self.mav.mav.command_long_send(
            self.mav.target_system or 1, 1,
            mavutil.mavlink.MAV_CMD_SET_MESSAGE_INTERVAL, 0,
            SERVO_OUTPUT_RAW_ID, self.periyot_us, 0, 0, 0, 0, 0,
        )
        self.aralik_istendi = True
        self.get_logger().info("ArduPilot bulundu, SERVO_OUTPUT_RAW istendi")

    def dongu(self):
        self.mesajlari_oku()
        now = simdi_ms()
        dogrusal_mm_s, acisal_mrad_s = self.kopru.komut(now)

        t = Twist()
        t.linear.x = dogrusal_mm_s / 1000.0
        t.angular.z = acisal_mrad_s / 1000.0
        self.pub_hiz.publish(t)
        self.pub_hazir.publish(Bool(data=self.kopru.hazir_mi(now)))


def main():
    rclpy.init()
    dugum = ArdupilotKopruDugumu()
    try:
        rclpy.spin(dugum)
    except KeyboardInterrupt:
        pass
    finally:
        dugum.destroy_node()
        rclpy.shutdown()


if __name__ == "__main__":
    main()
