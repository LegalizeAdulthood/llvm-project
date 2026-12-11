# Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
# See https://llvm.org/LICENSE.txt for license information.
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

"""Build and install the TMS340 builtins in a TI COFF archive."""

import argparse
import os
from pathlib import Path
import shutil
import subprocess
import tempfile


def build(clang, mc, tools, dosbox, sysroot, fpu=None):
    source = Path(__file__).resolve().parent
    builtins = (
        "divdi3",
        "moddi3",
        "udivdi3",
        "umoddi3",
        "udivmoddi4",
        "ashldi3",
        "ashrdi3",
        "lshrdi3",
        "addsf3", "subsf3", "mulsf3", "divsf3",
        "adddf3", "subdf3", "muldf3", "divdf3",
        "comparesf2", "comparedf2", "fp_mode",
        "extendsfdf2", "truncdfsf2",
        "fixsfsi", "fixdfsi", "fixunssfsi", "fixunsdfsi",
        "fixsfdi", "fixdfdi", "fixunssfdi", "fixunsdfdi",
        "floatsisf", "floatsidf", "floatunsisf", "floatunsidf",
        "floatdisf", "floatdidf", "floatundisf", "floatundidf",
    )
    sources = [source.parent / f"{name}.c" for name in builtins]
    sources.extend((source / "memory.c", source / "cxx.c"))
    sysroot.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="tms340-builtins-", dir=sysroot) as tmp:
        work = Path(tmp)
        objects = []
        for index, path in enumerate(sources):
            obj = f"rt{index}.obj"
            subprocess.run(
                [
                    clang, "--target=tms340-unknown-none", "-mcpu=tms34010",
                    "-ffreestanding", "-fno-builtin", "-O2", "-c", str(path),
                    "-o", str(work / obj),
                ],
                check=True,
            )
            objects.append(obj)

        obj = f"rt{len(objects)}.obj"
        subprocess.run(
            [mc, "-triple=tms340", "-mcpu=tms34010", "-filetype=obj",
             str(source / "muldi3.s"), "-o", str(work / obj)],
            check=True,
        )
        objects.append(obj)

        if fpu == "tms34082":
            for helper in ("addsf3", "adddf3", "arith-d"):
                obj = f"rt{len(objects)}.obj"
                subprocess.run(
                    [mc, "-triple=tms340", "-mcpu=tms34020", "-filetype=obj",
                     str(source / f"tms34082-{helper}.s"), "-o", str(work / obj)],
                    check=True,
                )
                objects.append(obj)

            members = ("tms34082-arith.c", "tms34082-compare.c",
                       "tms34082-convert.c")
            for member in members:
                obj = f"rt{len(objects)}.obj"
                subprocess.run(
                    [clang, "--target=tms340-unknown-none", "-mcpu=tms34020",
                     "-ffreestanding", "-fno-builtin", "-O2", "-c",
                     str(source / member), "-o", str(work / obj)],
                    check=True,
                )
                objects.append(obj)

        for name, flags in (("crtbegin.obj", ()),
                            ("crtend.obj", ("--defsym=TMS340_CRT_END=1",))):
            subprocess.run(
                [mc, "-triple=tms340", "-mcpu=tms34010", "-filetype=obj",
                 *flags, str(source / "cxx-crt.s"), "-o", str(work / name)],
                check=True,
            )

        shutil.copyfile(tools / "gspar.exe", work / "gspar.exe")
        commands = ["@echo off"]
        for start in range(0, len(objects), 8):
            batch = " ".join(objects[start:start + 8])
            commands.extend((f"gspar -r builtins.lib {batch} >> ar.log",
                             "if errorlevel 1 goto end"))
        commands.extend(("echo ok > ar.ok", ":end"))
        (work / "run.bat").write_bytes(
            ("\r\n".join(commands) + "\r\n").encode("ascii")
        )
        config = work / "dosbox.conf"
        config.touch()
        subprocess.run(
            [str(dosbox), "-conf", str(config), "-nogui", "-noconsole", "-silent",
             "-fastlaunch", "-c", f'mount c "{work}"', "-c", "c:",
             "-c", "run.bat", "-c", "exit"],
            cwd=dosbox.parent,
            env=dict(os.environ, SDL_AUDIODRIVER="dummy", SDL_VIDEODRIVER="dummy"),
            creationflags=subprocess.CREATE_NO_WINDOW if os.name == "nt" else 0,
            timeout=40,
            check=True,
        )

        outputs = {path.name.lower(): path for path in work.iterdir()}
        archive = outputs.get("builtins.lib")
        if archive is None or "ar.ok" not in outputs:
            log = outputs.get("ar.log")
            raise RuntimeError(
                log.read_text(errors="replace") if log else "GSPAR did not run"
            )
        lib = sysroot / "lib"
        headers = sysroot / "include" / "tms340"
        lib.mkdir(exist_ok=True)
        headers.mkdir(parents=True, exist_ok=True)
        archive.replace(lib / ("built82.lib" if fpu else "builtins.lib"))
        for name in ("builtins.h", "cxx.h"):
            shutil.copyfile(source / name, headers / name)
        for name in ("crtbegin.obj", "crtend.obj"):
            shutil.copyfile(work / name, lib / name)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sysroot", type=lambda name: Path(name).resolve(),
                        required=True)
    parser.add_argument("--fpu", choices=("tms34082",))
    parser.add_argument("--clang", default="clang")
    parser.add_argument("--llvm-mc", dest="mc", default="llvm-mc")
    parser.add_argument("--tools", type=lambda name: Path(name).resolve(),
                        default=os.environ.get("TMS340_TI_TOOLS"))
    parser.add_argument("--dosbox", type=lambda name: Path(name).resolve(),
                        default=os.environ.get("TMS340_DOSBOX"))
    args = parser.parse_args()
    if args.tools is None or args.dosbox is None:
        parser.error("set TMS340_TI_TOOLS and TMS340_DOSBOX or pass both paths")
    build(**vars(args))
