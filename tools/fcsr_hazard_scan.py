#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Find the A25's load-to-FP-CSR hazard in an image.

On this A25 (cpu_probe, core-log entry 52) a write of fcsr, frm or fflags
from a register loaded by one of the instructions just before it -- the
very next instruction, or after one nop -- takes the load's base address
instead of the loaded value: a reserved rounding mode then makes the next
dynamically rounded FP instruction illegal.  Four instructions between, or
any arithmetic on the value first, gave the right value every time.  This
lists every FP CSR write whose source register a load wrote within the
WINDOW instructions before it with nothing writing it since, and exits 1
if there is one.

    tools/fcsr_hazard_scan.py build/firmware/apps/vcmi/vcmi.elf
"""
import argparse
import os
from pathlib import Path
import re
import subprocess
import sys

OBJDUMP = os.environ.get("RISCV_OBJDUMP") or str(
    Path(__file__).resolve().parent.parent / ".." / "Tang-Build" / "toolchain"
    / "xpack-riscv-none-elf-gcc-15.2.0-1" / "bin" / "riscv-none-elf-objdump")
WINDOW = 3	# instructions before the write; 4 measured safe, 2 and 3 not measured

LOADS = {"lw", "lh", "lhu", "lb", "lbu", "c.lw", "c.lwsp"}
FUNC = re.compile(r"^[0-9a-f]+ <(.+)>:$")
INSN = re.compile(r"^\s*([0-9a-f]+):\s+[0-9a-f]+\s+(\S+)\s*(.*)$")
CSR_NAMES = {"fflags", "frm", "fcsr", "0x1", "0x2", "0x3", "0x001", "0x002", "0x003"}


def csr_write_source(mnem, ops):
    """The register an FP CSR write takes its value from, or None."""
    args = [a.strip() for a in ops.split("#")[0].split(",") if a.strip()]
    if mnem in ("fscsr", "fsflags", "fsrm"):
        # fscsr rs  or  fscsr rd, rs
        return args[-1] if args else None
    if mnem in ("csrw", "csrs", "csrc") and len(args) == 2 and args[0] in CSR_NAMES:
        return args[1]
    if mnem in ("csrrw", "csrrs", "csrrc") and len(args) == 3 and args[1] in CSR_NAMES:
        return args[2]
    return None


def written_reg(mnem, ops):
    """The integer register an instruction writes, as objdump names it."""
    if mnem.startswith(("s", "c.s", "b", "c.b", "j", "c.j", "f", "fence", "ecall", "ebreak", "c.ebreak",
                        "mret", "c.nop", "nop", "csrw", "csrs", "csrc")) and not mnem.startswith(
                            ("sub", "sll", "slt", "sra", "srl", "sext", "fmv.x", "fcvt.w", "fcvt.l",
                             "feq", "flt", "fle", "fclass", "frcsr", "frrm", "frflags", "fscsr", "fsrm",
                             "fsflags")):
        return None
    args = [a.strip() for a in ops.split("#")[0].split(",") if a.strip()]
    return args[0] if args else None


def scan(elf):
    out = subprocess.run([OBJDUMP, "-d", elf],
                         capture_output=True, text=True, check=True).stdout
    findings, func, recent = [], "?", []
    for line in out.splitlines():
        m = FUNC.match(line)
        if m:
            func, recent = m.group(1), []
            continue
        m = INSN.match(line)
        if not m:
            continue
        addr, mnem, ops = m.group(1), m.group(2), m.group(3)
        src = csr_write_source(mnem, ops)
        if src and src != "zero":
            for back, (raddr, rmnem, rops, rdst) in enumerate(reversed(recent), 1):
                if rdst == src:
                    if rmnem in LOADS:
                        findings.append((func, addr, f"{mnem} {ops}".strip(), raddr,
                                         f"{rmnem} {rops}".strip(), back))
                    break
        recent.append((addr, mnem, ops, written_reg(mnem, ops)))
        recent = recent[-WINDOW:]
    return findings


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("elf")
    args = ap.parse_args()
    found = scan(args.elf)
    for func, addr, insn, raddr, rinsn, back in found:
        print(f"{addr}: {insn}  <- {raddr}: {rinsn} ({back} before)  in {func}")
    print(f"{os.path.basename(args.elf)}: {len(found)} load-to-FP-CSR hazards")
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main())
