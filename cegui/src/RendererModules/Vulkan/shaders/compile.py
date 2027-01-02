#!/usr/bin/env python3
"""Compiles the shaders of this folder into ../Shaders.inl. Needs glslc, which is part of the Vulkan SDK."""

import pathlib
import struct
import subprocess

FOLDER = pathlib.Path(__file__).resolve().parent


def compile_shader(path):
    """Returns the SPIR-V code of a shader as numbers."""
    code = subprocess.run(["glslc", "-O", "--target-env=vulkan1.1", str(path), "-o", "-"], check=True, stdout=subprocess.PIPE).stdout
    return struct.unpack("<%dI" % (len(code) // 4), code)


def main():
    lines = ["// SPIR-V code of the shaders in the folder \"shaders\", created by shaders/compile.py", ""]
    for path in sorted(FOLDER.glob("*.vert")) + sorted(FOLDER.glob("*.frag")):
        numbers = ["0x%08x" % number for number in compile_shader(path)]
        lines.append("static const std::uint32_t %s%s[] = {" % (path.stem, path.suffix[1:].capitalize()))
        lines += ["    " + ", ".join(numbers[i:i + 10]) + "," for i in range(0, len(numbers), 10)]
        lines += ["};", ""]
    (FOLDER.parent / "Shaders.inl").write_text("\n".join(lines), newline="\n")


if __name__ == "__main__":
    main()
