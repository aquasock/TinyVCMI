#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Run a program that is already on the Tang's card, streaming its output.

`tang_ae350run.py` uploads an ELF from the host first, so it cannot run a build
whose host-side artifact is gone -- `build/vcmi` and VCMI's 882 MB ELF are large
enough to be cleaned between sessions while the card still holds the copy that
was last deployed.  This runs the card's copy in place.

The AE350 image must be loaded and handed over first, with the boot ROM at
TinyVCMI LOAD (`tangload`, then `tools/ddr3_write_probe.py` on the console
port):

    tools/tang_run_card_elf.py /root/tinyvcmi/vcmi91-fair.elf

Output streams line by line.  `TinyVCMI FILE ...` lines are the program's card
service requests and are dropped: their replies are binary and interleaved with
the text, so printing them corrupts the log.  The exit status is the program's
`TinyVCMI EXIT` code, or 1 if the shell prompt returns without one.
"""

import argparse
import os
import re
import sys

import serial

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tang_console import PROMPT, read_until  # noqa: E402

CONSOLE = "/dev/serial/by-id/usb-TinyTang_TinyTang_CDC_0.1.3-if00"


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("remote", help="path on the card, e.g. /root/tinyvcmi/vcmi.elf")
    ap.add_argument("--port", default=CONSOLE, help="TinyTang's USB console")
    ap.add_argument("--quiet", action="store_true",
                    help="drop the program's console text, keep only the exit")
    args = ap.parse_args()

    code = None
    with serial.Serial(args.port, 115200, timeout=0.2, write_timeout=60) as ser:
        ser.reset_input_buffer()
        ser.write(b"\r\n")
        try:
            read_until(ser, PROMPT, 5.0)
        except TimeoutError:
            pass   # an idle shell may not redraw a prompt; the command still works

        ser.write(f"ae350run {args.remote}\r\n".encode())
        buf = b""
        lines = 0
        while True:
            chunk = ser.read(4096)
            if not chunk:
                continue
            buf += chunk
            while b"\n" in buf:
                line, _, buf = buf.partition(b"\n")
                text = line.decode("utf-8", "replace").rstrip("\r")
                lines += 1
                if not args.quiet and not text.startswith("TinyVCMI FILE "):
                    print(text, flush=True)
                m = re.match(r"TinyVCMI EXIT (-?\d+)", text)
                if m:
                    code = int(m.group(1))
            # The shell's prompt ends without a newline: ae350run has returned.
            if lines > 1 and buf.rstrip(b" ").endswith(b"#"):
                break
    return code if code is not None else 1


if __name__ == "__main__":
    sys.exit(main())
