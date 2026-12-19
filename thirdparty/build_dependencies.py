"""Builds the Window library's third-party code: SDL3.

Run from anywhere:
    python3 thirdparty/build_dependencies.py

The SDL3 source release is downloaded once into thirdparty/downloads/ and its
SHA-256 is checked. To build offline, put SDL3-<version>.zip next to this
script or into thirdparty/downloads/ yourself.

Produces:
    thirdparty/include/   SDL3 headers
    thirdparty/libs/      Import and static libraries (.lib, .a, .dylib)
    thirdparty/bins/      Runtime libraries (.dll, .so, .pdb)
"""

import glob
import hashlib
import os
import re
import shutil
import subprocess
import sys
import urllib.request

from zipfile import ZipFile

SDL3_VERSION = "3.4.22"
SDL3_SHA256 = "a1835e60125cce9a84ebc6f8cc45895b548d6d4303ff6a35567440b21d3d0fe8"
SDL3_URL = ("https://github.com/libsdl-org/SDL/releases/download/"
            f"release-{SDL3_VERSION}/SDL3-{SDL3_VERSION}.zip")

script_dir = os.path.dirname(os.path.abspath(__file__))
temp_dir = os.path.join(script_dir, "temp")
downloads_dir = os.path.join(script_dir, "downloads")
bins_dir = os.path.join(script_dir, "bins")
include_dir = os.path.join(script_dir, "include")
libs_dir = os.path.join(script_dir, "libs")


def banner(text: str):
    print("\n============================================================================")
    print(text)
    print("============================================================================\n")


def delete_folders(*folders: str):
    for folder in folders:
        if os.path.exists(folder):
            shutil.rmtree(folder)


def sha256_of(path: str) -> str:
    digest = hashlib.sha256()
    with open(path, "rb") as file:
        for chunk in iter(lambda: file.read(1 << 20), b""):
            digest.update(chunk)
    return digest.hexdigest()


def fetch_archive(name: str, url: str, sha256: str) -> str:
    """Returns the path of a verified archive, downloading it if needed."""
    for candidate in (os.path.join(script_dir, name),
                      os.path.join(downloads_dir, name)):
        if os.path.isfile(candidate):
            if sha256_of(candidate) == sha256:
                return candidate
            print(f"Ignoring {candidate}: its SHA-256 does not match")

    os.makedirs(downloads_dir, exist_ok=True)
    target = os.path.join(downloads_dir, name)
    partial = target + ".part"
    print(f"Downloading {url}")
    with urllib.request.urlopen(url, timeout=120) as response, open(partial, "wb") as out:
        shutil.copyfileobj(response, out)

    actual = sha256_of(partial)
    if actual != sha256:
        os.remove(partial)
        raise RuntimeError(f"SHA-256 mismatch for {name}: expected {sha256}, got {actual}")

    os.replace(partial, target)
    return target


def copy_libs(source: str):
    for path in glob.glob(source + "/**", recursive=True):
        if os.path.isfile(path) and "/CMakeFiles/" not in path.replace("\\", "/"):
            name = os.path.basename(path)
            if not name.startswith("SDL3") and not name.startswith("libSDL3"):
                continue
            if re.search(r"\.(lib|dylib|a)$", path):
                shutil.copy(path, libs_dir, follow_symlinks=False)
            elif re.search(r"\.(pdb|dll|so(\.[0-9.]+)?)$", path):
                shutil.copy(path, bins_dir, follow_symlinks=False)


def sdl3_build():
    banner(f"Building SDL3 {SDL3_VERSION}")

    archive = fetch_archive(f"SDL3-{SDL3_VERSION}.zip", SDL3_URL, SDL3_SHA256)
    with ZipFile(archive, "r") as sdl_zip:
        sdl_zip.extractall(temp_dir)

    sdl_dir = os.path.join(temp_dir, f"SDL3-{SDL3_VERSION}")
    sdl_build_dir = os.path.join(sdl_dir, "build")

    configure_args = ["cmake", "-S", sdl_dir, "-B", sdl_build_dir,
                      "-GNinja",
                      "-DCMAKE_C_COMPILER=clang",
                      "-DCMAKE_BUILD_TYPE=Release",
                      "-DSDL_SHARED=ON",
                      "-DSDL_STATIC=OFF",
                      "-DSDL_TEST_LIBRARY=OFF",
                      "-DSDL_TESTS=OFF",
                      "-DSDL_EXAMPLES=OFF",
                      "-DSDL_INSTALL=OFF"]

    # On Linux SDL stops at the first optional feature whose development
    # package is missing, and names the option that turns it off. Turn those
    # off one by one; X11 or Wayland themselves are still required.
    disabled = []
    for _ in range(32):
        result = subprocess.run(configure_args + [f"-D{opt}=OFF" for opt in disabled],
                                capture_output=True, text=True)
        print(result.stdout, end="")
        if result.returncode == 0:
            break
        match = re.search(r"configure with -D(SDL_[A-Z0-9_]+)=OFF", result.stderr)
        if not match or match.group(1) in disabled:
            print(result.stderr, file=sys.stderr)
            raise RuntimeError("SDL3 configuration failed")
        print(f"Optional SDL3 feature unavailable, turning off {match.group(1)}")
        disabled.append(match.group(1))
        shutil.rmtree(sdl_build_dir, ignore_errors=True)
    else:
        raise RuntimeError("SDL3 configuration failed: too many missing features")

    if disabled:
        print("SDL3 was built without: " + ", ".join(disabled))

    subprocess.run(["cmake", "--build", sdl_build_dir], check=True)

    shutil.copytree(os.path.join(sdl_dir, "include", "SDL3"),
                    os.path.join(include_dir, "SDL3"), dirs_exist_ok=True)
    copy_libs(sdl_build_dir)

    banner("Finish Building SDL3")


def main() -> int:
    try:
        delete_folders(temp_dir, bins_dir, include_dir, libs_dir)
        for folder in (temp_dir, bins_dir, include_dir, libs_dir):
            os.mkdir(folder)

        sdl3_build()
        return 0

    except Exception as e:
        print(f"An error occurred: {e}", file=sys.stderr)
        delete_folders(bins_dir, include_dir, libs_dir)
        return 1

    finally:
        delete_folders(temp_dir)


if __name__ == "__main__":
    sys.exit(main())
