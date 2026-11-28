import gc
import network
import sys
import time
import webrepl
try:
    import uasyncio
except Exception:
    uasyncio = None

import config

def reload(mod):
  mod_name = mod.__name__
  sys.modules.pop(mod_name, None)
  globals().pop(mod_name, None)
  gc.collect()
  return __import__(mod_name)


wlan = network.WLAN(network.STA_IF)

def wifi_connect():
    global wlan

    if config.wifi_ssid is not None:
        print("connecting STA")
        wlan.active(False)
        wlan.active(True)
        wlan.connect(config.wifi_ssid, config.wifi_password)

        for check in range(config.wifi_timeout_sec << 1):
            if wlan.isconnected():
                break
            time.sleep_ms(500)
        else:
            print("failed STA")

    if not wlan.isconnected():
        print("switching to AP")
        wlan.active(False)
        wlan = network.WLAN(network.AP_IF)
        wlan.active(True)
        if config.wifi_ap_password is None:
            wlan.config(essid=config.wifi_ap_ssid, authmode=network.AUTH_OPEN)
        else:
            wlan.config(essid=config.wifi_ap_ssid, authmode=network.AUTH_WPA2_WPA3_PSK, password=config.wifi_ap_password)
        print("AP network config:", wlan.ifconfig())
        return False

    print("STA network config:", wlan.ifconfig())
    gc.collect()
    return True


async def wifi_checker():
    global wlan

    while True:
        if not wlan.isconnected():
            if not wifi_connect():
                break
        await uasyncio.sleep(1)


network.WLAN(network.AP_IF).active(False)
if wifi_connect() and uasyncio is not None:
    uasyncio.create_task(wifi_checker)

webrepl.start()
gc.collect()

try:
    import code
except Exception as e:
    sys.modules.pop("code", None)
    globals().pop("code", None)
    print(f"Failed to import code: {e}")
