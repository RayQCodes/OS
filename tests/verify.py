#!/usr/bin/env python3
"""Build isolated source copies and verify PeachOS through QEMU's VGA memory."""

import argparse
import json
import os
from pathlib import Path
import re
import shlex
import shutil
import socket
from statistics import median
import struct
import subprocess
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]


def source_copy(source, destination):
    """Copy build inputs with no tracked binaries or Git metadata."""
    destination.mkdir()
    for name in ("Makefile", "hello.txt", "src", "programs", "scripts"):
        path = source / name
        target = destination / name
        if path.is_dir():
            shutil.copytree(path, target, ignore=shutil.ignore_patterns("build", "*.bin"))
        else:
            shutil.copy2(path, target)


def build(source, program, restricted=False):
    """Build a boot image for the chosen user program and profile."""
    command = ["make", "-B", "CROSS=", f"DEMO_SOURCE={program}"]
    if restricted:
        command.append("RESTRICTED=1")
    if "NASM" in os.environ:
        command.append(f"NASM={os.environ['NASM']}")
    result = subprocess.run(command, cwd=source, capture_output=True, text=True)
    if result.returncode:
        raise RuntimeError(result.stdout + result.stderr)
    return source / "bin/os.bin"


class Monitor:
    """Minimal QMP client for screen, register, and physical-memory reads."""

    def __init__(self, connection, directory):
        self.stream = connection.makefile("rwb")
        self.directory = directory
        json.loads(self.stream.readline())
        self.call("qmp_capabilities")

    def call(self, command, **arguments):
        message = {"execute": command, "arguments": arguments}
        self.stream.write(json.dumps(message).encode() + b"\n")
        self.stream.flush()
        while True:
            result = json.loads(self.stream.readline())
            if "return" in result:
                return result["return"]
            if "error" in result:
                raise RuntimeError(result["error"])

    def memory(self, address, size):
        target = self.directory / "memory.bin"
        self.call("pmemsave", val=address, size=size, filename=str(target))
        return target.read_bytes()

    def screen(self):
        cells = self.memory(0xb8000, 80 * 20 * 2)[::2].decode("ascii", "replace")
        return "\n".join(cells[i:i + 80].rstrip() for i in range(0, len(cells), 80)).strip()

    def verify_pages(self):
        registers = self.call("human-monitor-command", **{"command-line": "info registers"})
        assert "CPL=3" in registers, registers
        directory = int(re.search(r"CR3=([0-9a-f]+)", registers, re.I)[1], 16)

        def word(address):
            return struct.unpack("<I", self.memory(address, 4))[0]

        for address, is_user in ((0x100000, False), (0x3fe000, True), (0x400000, True)):
            entry = word(directory + (address >> 22) * 4)
            page = word((entry & ~4095) + ((address >> 12) & 1023) * 4)
            assert entry & page & 1 and bool(entry & page & 4) == is_user


def boot(image, complete, verify_pages=False):
    """Wait for visible guest results instead of relying on a fixed sleep."""
    with tempfile.TemporaryDirectory(prefix="peach-qmp-") as temporary:
        directory = Path(temporary)
        qmp = directory / "qmp"
        command = [os.environ.get("QEMU", "qemu-system-i386")]
        command += shlex.split(os.environ.get("QEMU_ARGS", ""))
        command += [
            "-accel", "tcg", "-m", "128", "-drive", f"file={image},format=raw",
            "-display", "none", "-nic", "none", "-no-reboot",
            "-qmp", f"unix:{qmp},server=on,wait=off",
        ]
        with subprocess.Popen(command, stderr=subprocess.PIPE, text=True) as vm:
            try:
                with socket.socket(socket.AF_UNIX) as connection:
                    connection.settimeout(5)
                    deadline = time.monotonic() + 25
                    while True:
                        try:
                            connection.connect(str(qmp))
                            break
                        except (FileNotFoundError, ConnectionRefusedError):
                            if vm.poll() is not None:
                                raise RuntimeError(vm.stderr.read())
                            if time.monotonic() >= deadline:
                                raise TimeoutError("QEMU monitor did not start")
                            time.sleep(0.02)
                    monitor = Monitor(connection, directory)
                    try:
                        while time.monotonic() < deadline:
                            screen = monitor.screen()
                            if "FAIL" in screen:
                                raise AssertionError(screen)
                            if complete(screen):
                                if verify_pages:
                                    monitor.call("stop")
                                    monitor.verify_pages()
                                return screen
                            time.sleep(0.1)
                        raise TimeoutError(f"Guest did not finish:\n{screen}")
                    finally:
                        monitor.stream.close()
            finally:
                vm.terminate()


def verify(root):
    """Exercise Phase 3 regressions, both boot profiles, and kernel ring logic."""
    with tempfile.TemporaryDirectory(prefix="peach-test-") as temporary:
        unit = Path(temporary) / "security-test"
        subprocess.run([
            "gcc", "-std=c99", "-Wall", "-Wextra", "-Werror", "-Isrc",
            "tests/security_test.c", "src/isr80h/security.c", "-o", str(unit),
        ], cwd=root, check=True)
        subprocess.run([str(unit)], check=True)

        source = Path(temporary) / "source"
        source_copy(root, source)
        screen = boot(build(source, "blank.asm"), lambda s: "Demo complete." in s, True)
        assert screen.count("PASS ") == 9, screen
        print("PASS Phase 3 regression and representative user/kernel page permissions")

        for restricted in (False, True):
            screen = boot(build(source, "phase4.asm", restricted),
                          lambda s: "PASS Phase 4 demo complete." in s, True)
            pid = int(restricted)
            assert f"Audit: recent syscalls for PID {pid}" in screen, screen
            expected = [
                (1, "OK", 0),
                (3, "OK", 0),
                (2, "DENIED", -9) if restricted else (2, "OK", 0),
                (1, "OK", 0),
            ]
            if restricted:
                expected.append((2, "DENIED", -9))
            expected.extend([(4, "OK", 0), (4, "INVALID", -2),
                             (0, "OK", 0), (-1, "UNKNOWN", -7)])
            sequenced = list(enumerate(expected, 1))[-8:]
            rows = [line for line in screen.splitlines() if line.startswith("#")]
            assert rows == [f"#{n} pid={pid} call={cmd} {kind} status={status}"
                            for n, (cmd, kind, status) in sequenced], screen
            if restricted:
                assert "PASS restricted write denied (-9)" in screen and "Peach <-" not in screen, screen
            else:
                assert "Peach <- PASS standard write returned 5" in screen, screen
            print(f"PASS profile PID {pid}, correct console output and eight audit records")
            print(screen, flush=True)


SAMPLE = re.compile(r"^([0-9a-f]{8}) TSC ticks per 10000 sum calls$", re.M)


def benchmark(root, baseline):
    """Run unchanged Phase 3 timing code on both kernels with the same settings."""
    with tempfile.TemporaryDirectory(prefix="peach-bench-") as temporary:
        images = {}
        samples = {"Phase 3": [], "Phase 4": []}
        for label, original in (("Phase 3", baseline), ("Phase 4", root)):
            temporary_source = Path(temporary) / label
            source_copy(original, temporary_source)
            images[label] = build(temporary_source, "benchmark.asm")

        for pair in range(3):
            order = list(images) if pair % 2 == 0 else list(reversed(images))
            for label in order:
                screen = boot(images[label], lambda s: len(SAMPLE.findall(s)) == 5)
                run = [int(value, 16) / 10000 for value in SAMPLE.findall(screen)]
                samples[label].extend(run)
                print(f"Pair {pair + 1}, {label} ticks/call: " +
                      ", ".join(f"{value:.4f}" for value in run), flush=True)

        medians = {label: median(values) for label, values in samples.items()}
        for label, value in medians.items():
            print(f"{label} median: {value:.4f}")
        overhead = (medians["Phase 4"] / medians["Phase 3"] - 1) * 100
        print(f"Median change: {overhead:+.2f}%")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--baseline", type=Path, help="run timing comparison against this Phase 3 source folder")
    args = parser.parse_args()
    if args.baseline:
        benchmark(ROOT, args.baseline.resolve())
    else:
        verify(ROOT)
