"""Assemble portable release candidates from an explicit file list."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess
import tarfile
import tempfile
import zipfile

from scripts.build import ROOT, VERSION, game_build

RUNTIME_SHA = "617aa77314d57c8b8e4fae9c3f0b35af7b30d5529cb69e98f64f92510ed98a46"
LANGUAGES = json.loads((ROOT/"config/languages.lock.json").read_bytes())
if len(LANGUAGES) != 9 or any(not re.fullmatch(r"[a-z]{2}(?:-[A-Za-z]+)?", code) for code in LANGUAGES):
    raise ValueError("Invalid language pack list")
LANGUAGE_PACKS = {f"languages/{code}.c64lang": sha for code, sha in LANGUAGES.items()}
RELEASE_METADATA = ("recomplauncher.json", "README.md", "BUILD.md", "THIRD_PARTY_NOTICES.md",
                    "matching/README.md", "matching/progress.svg")
RELEASE_FILES = (*RELEASE_METADATA, *LANGUAGE_PACKS)


def digest(path):
    with path.open("rb") as stream:
        h = hashlib.sha256()
        for block in iter(lambda: stream.read(1024*1024), b""):
            h.update(block)
        return h.hexdigest()


def files_for(platform):
    win = platform == "windows"
    build = ROOT/"build"
    suffix = "Release" if win else ""
    ext = ".exe" if win else ""
    ui = build/f"ui-{platform}"/suffix
    service = build/f"service-{platform}"/suffix
    renderer = build/("renderer" if win else "renderer-linux")/suffix
    for name in ("LICENSE", *RELEASE_FILES,
                 "art/banner.jpg", "art/launcher.png", "art/settings.png", "art/linux.svg", "art/windows.svg"):
        yield name, ROOT/name
    yield "Caper64"+ext, ui/("Caper64"+ext)
    yield "bin/CaperService"+ext, service/("CaperService"+ext)
    for revision in ["1.0","1.1"]:
        yield f"bin/{revision}/caper-game"+ext, build/game_build(platform, revision)/suffix/("caper-game"+ext)
    if win:
        if digest(renderer/"dxcompiler.dll") != "15304a82c8a61db615a83961d8967a5c468ae7ce77b86d8e9b3dec60f7ae2166":
            raise ValueError("Unexpected shader compiler")
        for dll in ("caper64_renderer.dll","dxcompiler.dll","SDL2.dll"):
            yield "bin/"+dll, renderer/dll
    else:
        yield "bin/libcaper64_renderer.so", renderer/"libcaper64_renderer.so"
        for file in ("AppRun","Caper64.desktop","Caper64.svg"):
            yield file, ROOT/"packaging"/file
    for source in sorted((ROOT/"launcher/assets").rglob("*")):
        if source.is_file() and source.suffix.lower() in {".svg",".rml",".rcss",".ttf",".ico",".txt"}:
            name = source.relative_to(ROOT/"launcher/assets").as_posix()
            yield "ui/"+name, source
    for name in ("Caper64","FreeType","RmlUi","nlohmann-json","JFG"):
        yield f"ui/{name}-LICENSE.txt", ui/"ui"/f"{name}-LICENSE.txt"
    for file in sorted((ROOT/"third_party").rglob("*")):
        if "dxc" in file.parts and not win:
            continue
        if file.is_file() and ("notices" in file.name.lower() or "license" in file.name.lower() or file.name.startswith(("COPYING","NOTICES","NOTICE"))):
            yield "licenses/"+file.relative_to(ROOT/"third_party").as_posix(), file


def mode(name):
    return 0o755 if Path(name).name in ("AppRun","Caper64","CaperService","caper-game") else 0o644


def bundle(platform, out):
    entries = list(files_for(platform))
    members = dict(entries)
    if len(entries) != len(members):
        raise ValueError("Duplicate package entry")
    for name, source in entries:
        if not source.is_file() or source.is_symlink() or not source.resolve().is_relative_to(ROOT):
            raise ValueError(f"Missing or unsafe package input: {source}")
        if source.stat().st_size == 0:
            raise ValueError(f"Empty package input: {name}")
        data = source.read_bytes().lower()
        for marker in (b"c:\\users\\", b"c:/users/", b"/mnt/c/users/", str(ROOT).lower().encode()):
            if marker in data or marker.decode().encode("utf-16le") in data:
                raise ValueError(f"Local build path in {name}")
    hashes = {name:digest(source) for name,source in entries}
    if any(hashes.get(name) != sha for name, sha in LANGUAGE_PACKS.items()):
        raise ValueError("Language pack differs from the reviewed checksums")
    for path in (ROOT/"config"/"roms.json",):
        forbidden = {r["sha256"] for r in json.loads(path.read_text())["roms"]}
        if forbidden.intersection(hashes.values()):
            raise ValueError("Cartridge data in package")
    out.mkdir(parents=True, exist_ok=True)
    stem = f"Caper64-{VERSION}-{platform.capitalize()}-x64"
    manifest = json.loads((ROOT/"recomplauncher.json").read_text())
    program = "Caper64.exe" if platform == "windows" else "AppRun"
    programs = manifest["start"]["program"]
    if program not in members or program not in programs:
        raise ValueError(f"Missing RecompLauncher entry point: {program}")
    if platform == "linux" and stem+".AppImage" not in programs:
        raise ValueError("RecompLauncher AppImage name does not match package version")
    slot = out/stem
    with tempfile.TemporaryDirectory(dir=out) as tmp:
        tmp = Path(tmp)
        stage = tmp/stem
        for name, source in entries:
            target = stage/name
            target.parent.mkdir(parents=True,exist_ok=True)
            shutil.copyfile(source,target)
            target.chmod(mode(name))
        if platform == "windows":
            archive = tmp/(stem+".zip")
            with zipfile.ZipFile(archive,"w",zipfile.ZIP_DEFLATED,compresslevel=6) as z:
                for name in members:
                    z.write(stage/name,name)
            with zipfile.ZipFile(archive) as z:
                actual = {n:hashlib.sha256(z.read(n)).hexdigest() for n in z.namelist()}
        else:
            archive = tmp/(stem+".tar.gz")
            with tarfile.open(archive,"w:gz") as tar:
                for name in members:
                    info = tar.gettarinfo(str(stage/name),arcname=stem+"/"+name)
                    info.mode = mode(name)
                    info.uid = info.gid = 0
                    info.uname = info.gname = ""
                    with (stage/name).open("rb") as data:
                        tar.addfile(info,data)
            with tarfile.open(archive) as tar:
                actual = {n.name.split("/",1)[1]:hashlib.sha256(tar.extractfile(n).read()).hexdigest()
                          for n in tar.getmembers() if n.isfile()}
        if actual != hashes:
            raise ValueError("Archive differs from package inputs")
        if slot.exists():
            if slot.is_symlink() or not (slot/"recomplauncher.json").is_file():
                raise ValueError(f"Existing folder is not a package: {slot}")
            inventory = out/(stem+".inventory.json")
            previous = json.loads(inventory.read_text())["members"]
            contents = {p.relative_to(slot).as_posix(): digest(p) for p in slot.rglob("*") if p.is_file()}
            if contents != previous:
                raise ValueError(f"Package was modified. Move it aside before rebuilding: {slot}")
            slot.rename(tmp/"previous")
        stage.rename(slot)
        final = out/archive.name
        archive.replace(final)
        write_checksum(final)
        (out/(stem+".inventory.json")).write_text(json.dumps(
            {"version":VERSION, "cpu":"decomp", "sha256":digest(final), "members":hashes},indent=2)+"\n")
    print(slot)


def write_checksum(path):
    path.with_name(path.name+".sha256").write_text(digest(path)+"  "+path.name+"\n")


def appimage(out):
    runtime = ROOT/"build"/"runtime-x86_64"
    if digest(runtime) != RUNTIME_SHA:
        raise ValueError("AppImage runtime SHA-256 differs")
    stem = f"Caper64-{VERSION}-Linux-x64"
    archive = out/(stem+".tar.gz")
    inventory = json.loads((out/(stem+".inventory.json")).read_text(encoding="utf-8"))
    if (inventory.get("cpu") != "decomp" or inventory.get("version") != VERSION
            or inventory.get("sha256") != digest(archive)
            or any(inventory["members"].get(name) != digest(ROOT/name) for name in RELEASE_FILES)
            or any(inventory["members"].get(name) != sha for name, sha in LANGUAGE_PACKS.items())):
        raise ValueError("Build a matching Linux archive with scripts.package linux first")
    image = out/(stem+".AppImage")
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        subprocess.run(["tar","-xzf",archive,"-C",tmp],check=True)
        appdir = tmp/archive.name.removesuffix(".tar.gz")
        squash = tmp/"payload"
        subprocess.run(["mksquashfs",appdir,squash,"-all-root","-noappend","-comp","gzip","-no-progress"],check=True)
        with image.open("wb") as stream:
            stream.write(runtime.read_bytes())
            with squash.open("rb") as payload:
                shutil.copyfileobj(payload,stream)
    image.chmod(0o755)
    write_checksum(image)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("platform",choices=["windows","linux","appimage"])
    args = parser.parse_args()
    out = ROOT/"dist"
    if args.platform=="appimage":
        appimage(out)
    else:
        bundle(args.platform, out)
