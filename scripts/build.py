"""Build standalone Caper64 components. Keep generated files out of the source tree."""
import argparse
import json
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
WINDOWS = sys.platform == "win32"
PLATFORM = "windows" if WINDOWS else "linux"
VERSION = "0.1.3"
CPU_MODES = ("recomp", "decomp")


def game_build(platform, revision, cpu):
    suffix = "win" if platform == "windows" else "linux"
    prefix = "game" if cpu == "recomp" else "game-decomp"
    return f"{prefix}-{suffix}-{revision}"


def run(*args):
    subprocess.run([str(a) for a in args], cwd=ROOT, check=True)


def checkout(name, record):
    target = ROOT / "external" / name
    if not target.exists():
        run("git", "init", target)
        run("git", "-C", target, "config", "core.autocrlf", "false")
        run("git", "-C", target, "remote", "add", "origin", record["url"])
        run("git", "-C", target, "fetch", "--depth=1", "origin", record["revision"])
        run("git", "-C", target, "checkout", "--detach", "FETCH_HEAD")
    if not (target / ".git").exists():
        raise RuntimeError(f"Check the existing source tree at {target} manually")
    def verify(path, expected):
        actual = subprocess.check_output(["git", "-C", path, "rev-parse", "HEAD"], text=True).strip()
        if actual != expected:
            raise ValueError(f"{path}: expected {expected}, found {actual}")
        run("git", "-C", path, "diff", "--quiet", "--ignore-submodules", "HEAD", "--")
    verify(target, record["revision"])
    if record.get("submodules"):
        modules = record["submodules"]
        direct = [p for p in modules if not any(p.startswith(other + "/") for other in modules)]
        run("git", "-C", target, "-c", "core.autocrlf=false", "-c", "core.longpaths=true",
            "submodule", "update", "--init", "--recursive", "--depth=1", "--jobs=4", "--", *direct)
        for path, expected in record["submodules"].items():
            verify(target/path, expected)


def fetch():
    def config(name):
        return json.loads((ROOT / "config" / name).read_text())
    checkout("N64Recomp", config("toolchain.lock.json")["n64recomp"])
    checkout("rt64", config("renderer-candidate.lock.json"))
    for name, record in config("launcher-dependencies.lock.json").items():
        checkout(name, record)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fetch", action="store_true", help="Check out pinned Git dependencies")
    parser.add_argument("--cmake", default="cmake")
    parser.add_argument("-j","--jobs", type=int, default=6)
    parser.add_argument("--rom", type=Path, action="append", default=[],
                        help="Generate a runtime from a local ROM. Repeat for both revisions.")
    parser.add_argument("--ui-only", action="store_true", help="Build the launcher and local service")
    parser.add_argument("--cpu", choices=CPU_MODES, default="recomp",
                        help="Select the generated CPU (default) or the handwritten C++ implementation")
    args = parser.parse_args()
    if args.fetch:
        fetch()
    def build(source, name, *options, targets=()):
        output = ROOT / "build" / name
        generator = (["-G", "Visual Studio 17 2022", "-A", "x64"] if WINDOWS
                     else ["-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release"])
        run(args.cmake, "-S", source, "-B", output, *generator, *options)
        run(args.cmake, "--build", output, "--parallel", args.jobs, "--config", "Release",
            *(["--target",*targets] if targets else []))
        return output / "Release" if WINDOWS else output

    build("launcher", f"ui-{PLATFORM}", f"-DCAPER_VERSION={VERSION}", targets=["Caper64"])
    build("src/service", f"service-{PLATFORM}")
    if args.ui_only:
        return
    if args.rom:
        tools = build("external/N64Recomp", f"tools-{PLATFORM}", targets=["N64RecompCLI","RSPRecomp"])
        for rom in args.rom:
            run(sys.executable, "-m", "scripts.generate", "--tools", tools, rom.resolve())
    builds = [p for p in (ROOT/"generated"/"1.0", ROOT/"generated"/"1.1") if (p/"boot_config.h").exists()]
    if not builds:
        parser.error("Use --rom to generate a private runtime first")
    compiler = [] if WINDOWS else ["-DCMAKE_C_COMPILER=clang", "-DCMAKE_CXX_COMPILER=clang++"]
    build("src/renderer", "renderer" if WINDOWS else "renderer-linux", f"-DCAPER_VERSION={VERSION}", *compiler, targets=["caper64_renderer"])
    cpu_options = (["-DCAPER_DECOMP=ON", f"-DPython3_EXECUTABLE={sys.executable}"]
                   if args.cpu == "decomp" else ["-DCAPER_DECOMP=OFF"])
    for directory in builds:
        build("src/game", game_build(PLATFORM, directory.name, args.cpu),
              f"-DSCOOBY_PRIVATE_BOOT_DIR={directory.as_posix()}", *cpu_options, targets=["caper-game"])


if __name__ == "__main__":
    main()
