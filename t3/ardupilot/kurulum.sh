#!/usr/bin/env bash
# T3 Gemstone O1 üzerine ArduRover kurulumu (İKA ayarlarıyla).
# Kullanım (T3 üzerinde, depo kökünden):  sudo bash t3/ardupilot/kurulum.sh
# Kaynak: https://docs.t3gemstone.org/en/projects/ardupilot/
set -euo pipefail

if [ "$(id -u)" -ne 0 ]; then
  echo "sudo ile çalıştırın: sudo bash $0" >&2
  exit 1
fi

KLASOR="$(cd "$(dirname "$0")" && pwd)"
UENV=/boot/uEnv.txt
ENV_DOSYA=/opt/ardupilot/etc/ardupilot.env
PARM_DOSYA=/opt/ardupilot/etc/ardupilot.parm
ZAMAN="$(date +%Y%m%d-%H%M%S)"

# T3 dokümanındaki 9 overlay. PWM pinleri (GPIO5,6,12,13,14,16,18) bizde başka işe ayrılmadı.
OVERLAYLAR=(
  k3-am67a-t3-gem-o1-spidev0-1cs.dtbo
  k3-am67a-t3-gem-o1-i2c1-400000.dtbo
  k3-am67a-t3-gem-o1-uart-ttys0.dtbo
  k3-am67a-t3-gem-o1-uart-ttys6.dtbo
  k3-am67a-t3-gem-o1-pwm-ecap0-gpio12.dtbo
  k3-am67a-t3-gem-o1-pwm-ecap1-gpio16.dtbo
  k3-am67a-t3-gem-o1-pwm-ecap2-gpio18.dtbo
  k3-am67a-t3-gem-o1-pwm-epwm0-gpio5-gpio14.dtbo
  k3-am67a-t3-gem-o1-pwm-epwm1-gpio6-gpio13.dtbo
)

echo "1/5 Paket kuruluyor"
apt-get update
apt-get install -y t3-gem-ardupilot

echo "2/5 Overlay'ler $UENV dosyasına ekleniyor (yedek: $UENV.yedek-$ZAMAN)"
cp "$UENV" "$UENV.yedek-$ZAMAN"
if ! grep -q '^overlays=' "$UENV"; then
  echo "overlays=" >> "$UENV"
fi
for o in "${OVERLAYLAR[@]}"; do
  if ! grep '^overlays=' "$UENV" | grep -qw "$o"; then
    sed -i "/^overlays=/ s/\$/ $o/" "$UENV"
  fi
done
sed -i '/^overlays=/ s/= */=/' "$UENV"
grep '^overlays=' "$UENV"

echo "3/5 Seri port ayarları (SERIAL0, SERIAL1, SERIAL3) yazılıyor (yedek: $ENV_DOSYA.yedek-$ZAMAN)"
cp "$ENV_DOSYA" "$ENV_DOSYA.yedek-$ZAMAN"
while IFS= read -r satir; do
  case "$satir" in
    SERIAL[0-9]=*)
      ad="${satir%%=*}"
      if grep -q "^$ad=" "$ENV_DOSYA"; then
        sed -i "s|^$ad=.*|$satir|" "$ENV_DOSYA"
      else
        echo "$satir" >> "$ENV_DOSYA"
      fi
      ;;
  esac
done < "$KLASOR/ardupilot.env"
grep '^SERIAL' "$ENV_DOSYA"

echo "4/5 İKA parametreleri $PARM_DOSYA sonuna ekleniyor (yedek: $PARM_DOSYA.yedek-$ZAMAN)"
touch "$PARM_DOSYA"
cp "$PARM_DOSYA" "$PARM_DOSYA.yedek-$ZAMAN"
if ! grep -q '^# IKA-BASLANGIC' "$PARM_DOSYA"; then
  { echo "# IKA-BASLANGIC"; grep -v '^#' "$KLASOR/ika-rover.parm" | grep -v '^$'; echo "# IKA-BITIS"; } >> "$PARM_DOSYA"
fi

echo "5/5 Yalnızca ardurover servisi açılıyor"
for s in arducopter arduplane ardusub; do
  systemctl disable --now "$s.service" 2>/dev/null || true
done
systemctl enable ardurover.service

echo
echo "Bitti. Overlay'lerin yüklenmesi için yeniden başlatın: sudo reboot"
echo "Sonra kontrol: sudo journalctl -u ardurover.service -f"
