freeze("$(PORT_DIR)/modules", [
    "_boot.py",
    "flashbdev.py",
    "inisetup.py",
    "machine.py",
], opt=3)

include("$(MPY_DIR)/extmod/asyncio")

require("ntptime")
require("requests")
require("ssl")
require("webrepl")

# Require some micropython-lib modules.
#require("aioespnow")
#require("dht")
#require("ds18x20")
#require("neopixel")
#require("onewire")
#require("umqtt.robust")
require("umqtt.simple")
#require("upysh")
