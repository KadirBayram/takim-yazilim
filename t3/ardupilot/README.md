# T3 üzerinde ArduPilot (ArduRover)

ArduRover, T3 Gemstone O1'de resmi destekli olarak çalışır (Linux üzerinde servis).
Kaynaklar: https://docs.t3gemstone.org/en/projects/ardupilot/ ,
https://ardupilot.org/rover/docs/common-t3-gem-o1-overview.html

## Ne yapar, ne yapmaz

- **Yapar:** T3'ün üzerindeki ICM-20948 IMU, barometre ve M8N GPS ile konum kestirimi (EKF3),
  waypoint görevi, skid steer hız ve dönüş kontrolü, log. Görev YKİ'den Mission Planner /
  QGroundControl ile çizilir (MAVLink, UDP 14550).
- **Yapmaz:** Motor sürmez. ArduPilot'un sol/sağ gaz çıkışını `ika_ardupilot` köprüsü
  (`t3/src/ika_ardupilot`) okur ve `/ardupilot/cmd_vel` olarak yayınlar. ikart köprüsü otonom
  modda bunu `SURUS_KOMUT` ile kontrol ESP'sine iletir. Hız sınırı, rampa, E-STOP ve
  güvenlik ESP'si aynen geçerlidir (CLAUDE.md bölüm 6).

```
ArduRover --MAVLink udp 127.0.0.1:14551--> ardupilot_kopru --/ardupilot/cmd_vel--> ikart köprüsü --SURUS_KOMUT (UART)--> kontrol ESP
          --MAVLink udp :14550 (yayın)--> YKİ (Mission Planner / QGC)
```

## Dosyalar

| Dosya | Ne |
|---|---|
| `kurulum.sh` | Paketi kurar, overlay'leri ekler, seri port ve parametreleri yazar, `ardurover` servisini açar. Her dosyanın yedeğini alır. |
| `ardupilot.env` | Seri port ayarları. **SERIAL1 ttyS0'dan alınıp yerel UDP'ye taşınır**, çünkü ttyS0 (UART-WKUP0, pin 18/26) bizim ikart hattımızdır. |
| `ika-rover.parm` | Rover, skid steer (SERVO1=73 sol, SERVO3=74 sağ), failsafe ve seyir hızı varsayılanları. |

## Kurulum (T3 üzerinde)

```bash
cd takim-yazilim
sudo bash t3/ardupilot/kurulum.sh
sudo reboot
sudo journalctl -u ardurover.service -f     # çalışıyor mu
```

Ayar değişince: `sudo systemctl restart ardurover.service`.
Geri alma: `kurulum.sh`'nin aldığı `*.yedek-TARİH` dosyaları geri kopyalanır.

## Köprü düğümü

```bash
sudo apt install python3-pymavlink   # yoksa: pip install pymavlink
cd takim-yazilim/t3
colcon build --packages-select ika_ardupilot
source install/setup.bash
export PYTHONPATH=$PWD/../protokol/uretilen/python:$PYTHONPATH
ros2 run ika_ardupilot ardupilot_kopru
ros2 topic echo /ardupilot/cmd_vel
```

Köprü şu durumlarda **0 hız** yayınlar: ArduPilot silahlı (armed) değil, `SERVO_OUTPUT_RAW`
500 ms'den uzun gelmedi `[VARSAYIM]`, PWM geçersiz. Tam gaz = `HIZ_SINIRI_MM_S`, iz genişliği
`IZ_GENISLIGI_MM` (ikisi de `mesajlar.yaml` sabitlerinden gelir).

Testler (ROS gerekmez, depo kökünden):

```bash
python -m unittest discover -s t3/src/ika_ardupilot/test -v
```

## Bilinen noktalar

1. **Pusula:** Dahili pusula (ICM-20948 içindeki AK09916) kutunun içinde kalır, sapabilir.
   Pusulalı GPS modülü önerilir. ArduPilot harici pusulayı I2C-MCU0'da (pin 3/5) arar; BNO055
   de bu hatta. ROS'un BNO055 okumasıyla çakışma olup olmadığı tezgâhta denenmeli.
2. **Silahlandırma:** Kumanda (SBUS) yok. ArduPilot YKİ'den MAVLink ile silahlandırılır. RC
   kalibrasyonu kontrolü silahlandırmayı engellerse `ARMING_CHECK` tezgâhta ayarlanır.
3. **Mod geçişi:** ArduPilot'un çıkışı yalnızca araç otonom moddayken kullanılır. Bu seçim
   ikart köprüsünde yapılacak (henüz yazılmadı).
4. **LTE:** UDP yayın (`:bcast`) VPN'den geçmez; LTE'de `SERIAL0` YKİ'nin VPN adresine yazılır.
5. Bu dosyalar gerçek T3 üzerinde henüz denenmedi.
