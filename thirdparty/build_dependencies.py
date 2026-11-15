"""Builds the Window library's third-party code: GLFW.

Run from anywhere:
    python3 thirdparty/build_dependencies.py

Produces:
    thirdparty/include/   GLFW headers
    thirdparty/libs/      Import and static libraries (.lib, .a, .dylib)
    thirdparty/bins/      Runtime libraries (.dll, .so, .pdb)
"""

import glob
import os
import re
import shutil
import subprocess
import sys

from zipfile import ZipFile

GLFW_VERSION = "3.3.8"

script_dir = os.path.dirname(os.path.abspath(__file__))
temp_dir = os.path.join(script_dir, "temp")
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


def copy_libs(source: str):
    for path in glob.glob(source + "/**", recursive=True):
        if os.path.isfile(path):
            if re.search(r"\.(lib|dylib|a)$", path):
                shutil.copy(path, libs_dir, follow_symlinks=False)
            elif re.search(r"\.(pdb|dll|so(\.[0-9.]+)?)$", path):
                shutil.copy(path, bins_dir, follow_symlinks=False)


def glfw_build():
    banner("Building GLFW")

    with ZipFile(os.path.join(script_dir, f"glfw-{GLFW_VERSION}.zip"), "r") as glfw_zip:
        glfw_zip.extractall(temp_dir)

    glfw_dir = os.path.join(temp_dir, f"glfw-{GLFW_VERSION}")
    glfw_build_dir = os.path.join(glfw_dir, "build")

    subprocess.run(["cmake", "-S", glfw_dir, "-B", glfw_build_dir,
                    "-GNinja",
                    "-DCMAKE_C_COMPILER=clang",
                    "-DCMAKE_BUILD_TYPE=Release",
                    "-DGLFW_BUILD_EXAMPLES=OFF",
                    "-DGLFW_BUILD_TESTS=OFF",
                    "-DGLFW_BUILD_DOCS=OFF",
                    "-DGLFW_INSTALL=OFF",
                    "-DGLFW_VULKAN_STATIC=OFF",
                    "-DBUILD_SHARED_LIBS=ON"], check=True)
    subprocess.run(["cmake", "--build", glfw_build_dir], check=True)

    shutil.copytree(os.path.join(glfw_dir, "include"), include_dir, dirs_exist_ok=True)
    shutil.copy(os.path.join(glfw_build_dir, "src", "glfw_config.h"),
                os.path.join(include_dir, "GLFW", "glfw_config.h"))
    copy_libs(glfw_build_dir)

    banner("Finish Building GLFW")


def main() -> int:
    try:
        delete_folders(temp_dir, bins_dir, include_dir, libs_dir)
        for folder in (temp_dir, bins_dir, include_dir, libs_dir):
            os.mkdir(folder)

        glfw_build()
        return 0

    except Exception as e:
        print(f"An error occurred: {e}", file=sys.stderr)
        delete_folders(bins_dir, include_dir, libs_dir)
        return 1

    finally:
        delete_folders(temp_dir)


if __name__ == "__main__":
    sys.exit(main())
