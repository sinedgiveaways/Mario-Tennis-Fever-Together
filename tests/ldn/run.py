"""Loopback tests for runtime/ldn.c, with no non-loopback network traffic.

Usage: python tests/ldn/run.py   (CC: a POSIX C compiler, default "clang")
"""

import os
import select
import shutil
import socket
import subprocess
import sys
import tempfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
HERE = Path(__file__).resolve().parent


def base_env():
    return {key: value for key, value in os.environ.items() if not key.startswith("MTF_")}


def unused_port(address="127.0.0.2"):
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.bind((address, 0))
        return sock.getsockname()[1]


def unused_game_port():
    for _ in range(20):
        first = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        second = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        try:
            first.bind(("127.0.0.1", 0))
            port = first.getsockname()[1]
            second.bind(("127.0.0.2", port))
            return port
        except OSError:
            pass
        finally:
            first.close()
            second.close()
    raise RuntimeError("could not allocate a loopback game port")


def build(work):
    cc = os.environ.get("CC", "clang").split()
    shutil.copyfile(ROOT / "runtime" / "ldn.c", work / "ldn.c")
    exe = work / "harness"
    subprocess.run(
        [
            *cc,
            "-std=gnu17",
            "-O1",
            "-g",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-pthread",
            f"-I{HERE / 'stubs'}",
            f"-I{ROOT / 'runtime'}",
            str(HERE / "harness.c"),
            str(work / "ldn.c"),
            "-Wl,--wrap=bind",
            "-Wl,--wrap=sendto",
            "-o",
            str(exe),
        ],
        check=True,
    )
    return exe


def settings(port, game_port, bind, host=None, net="ldn"):
    env = base_env()
    env.update(
        {
            "MTF_LDN_PORT": str(port),
            "MTF_TEST_GAME_PORT": str(game_port),
            "MTF_LDN_BIND": bind,
        }
    )
    if net is not None:
        env["MTF_NET"] = net
    if host is not None:
        env["MTF_LDN_HOST"] = host
    return env


def run_pair(exe, private):
    port = unused_port()
    game_port = unused_game_port()
    host = subprocess.Popen(
        [str(exe), "host"],
        env=settings(port, game_port, "127.0.0.2"),
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
        bufsize=1,
    )
    station = None
    host_lines = []
    try:
        deadline = time.monotonic() + 5
        while True:
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                raise RuntimeError("host did not become ready")
            readable, _, _ = select.select([host.stdout], [], [], remaining)
            if not readable:
                raise RuntimeError("host did not become ready")
            line = host.stdout.readline()
            if not line:
                raise RuntimeError(f"host exited before ready: {host.poll()}")
            host_lines.append(line)
            if "HOST READY" in line:
                break
        role = "station-private" if private else "station"
        station = subprocess.Popen(
            [str(exe), role],
            env=settings(port, game_port, "127.0.0.1", "127.0.0.2"),
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
        )
        station_out, _ = station.communicate(timeout=15)
        host_rest, _ = host.communicate(timeout=15)
        host_out = "".join(host_lines) + host_rest
        if host.returncode or station.returncode:
            raise RuntimeError(
                f"pair failed (host={host.returncode}, station={station.returncode})\n"
                f"--- host ---\n{host_out}\n--- station ---\n{station_out}"
            )
        if "HOST GOT 'station-to-host' from=0a720002:" not in host_out:
            raise RuntimeError(f"host source was not translated:\n{host_out}")
        if "STATION GOT 'host-to-station' from=0a720001:" not in station_out:
            raise RuntimeError(f"station source was not translated:\n{station_out}")
    finally:
        for process in (station, host):
            if process is not None and process.poll() is None:
                process.kill()
                process.communicate()


def run_disabled(exe, net):
    env = settings(unused_port(), unused_game_port(), "127.0.0.1", net=net)
    result = subprocess.run(
        [str(exe), "disabled"],
        env=env,
        capture_output=True,
        text=True,
        timeout=5,
    )
    if result.returncode:
        raise RuntimeError(f"disabled case {net!r} failed:\n{result.stdout}{result.stderr}")


def run_timeout(exe):
    env = settings(unused_port(), unused_game_port(), "127.0.0.1", "127.0.0.2")
    result = subprocess.run(
        [str(exe), "timeout"],
        env=env,
        capture_output=True,
        text=True,
        timeout=5,
    )
    if result.returncode:
        raise RuntimeError(f"timeout case failed:\n{result.stdout}{result.stderr}")


def main():
    work = Path(tempfile.mkdtemp(prefix="mtf-ldn-test-"))
    try:
        exe = build(work)
        run_pair(exe, private=False)
        print("ok   normal connect and bidirectional loopback messages")
        run_pair(exe, private=True)
        print("ok   ConnectPrivate and bidirectional loopback messages")
        run_disabled(exe, None)
        run_disabled(exe, "offline")
        print("ok   network disabled when MTF_NET is unset or offline")
        run_timeout(exe)
        print("ok   connection timeout")
        print("all passed")
        return 0
    finally:
        shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())
