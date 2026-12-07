#!/usr/bin/env python3
"""ub.py break | ub.py send '<cmd>' [wait_s]  -- drive the U-Boot prompt through the UART; output is read from the capture log."""
import os, sys, time, re
DEV = "/dev/serial/by-id/usb-FTDI_FT232R_USB_UART_A904QHS1-if00-port0"
LOG = os.path.expanduser("~/opi-uart/opi4pro-uart.log")
fd = os.open(DEV, os.O_WRONLY | os.O_NOCTTY)
f = open(LOG, "rb"); f.seek(0, 2)
def tail():
    return f.read().decode("latin1")
strip = lambda s: re.sub(r"\x1b\[[0-9;]*[A-Za-z]", "", re.sub(r"\n?\d{4}-\d\d-\d\dT[\d:.]+ \| ", "\n", s))
if sys.argv[1] == "break":
    end = time.time() + 150; seen = ""
    while time.time() < end:
        os.write(fd, b"\r"); time.sleep(0.05)
        seen += tail()
        if re.search(r"\n=> ?$|=> $", strip(seen)[-40:]) or "=> " in strip(seen)[-30:]:
            print("AT PROMPT"); break
    else:
        print("no prompt in 150 s")
    print(strip(seen)[-300:])
else:
    cmd = sys.argv[2] if len(sys.argv) > 2 else ""; w = float(sys.argv[3]) if len(sys.argv) > 3 else 2
    tail(); os.write(fd, cmd.encode() + b"\r"); time.sleep(w)
    print(strip(tail())[-2500:])
