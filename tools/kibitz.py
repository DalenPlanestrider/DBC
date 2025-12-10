"""
Kibitz is essentially a glorified shell script for compiling a collection of glsl shaders
for vulkan, and then outputting their bytes into a C source and header file
"""

import os
import subprocess
import shlex
import tempfile
import argparse
from pathlib import Path

from typing import List, Tuple, Optional

# if root detection breaks
root: Optional[str] = None

def project_root() -> str:
    global root
    if root is not None:
        return root

    current = Path.cwd().absolute()

    chosen = None

    for parent in current.parents:
        if parent.name == "dbc":
            chosen = parent
            break

    if chosen is None:
        raise Exception("Cant find project root (no dbc in path). Is this run inside dbc?")

    if not os.path.exists(os.path.join(chosen, "CMakeLists.txt")):
        raise Exception("Root detection failed, doesn't contain CMakeLists.txt - set a manual root in kibitz.py")

    root = str(chosen)
    return root



indentChar = "    "
compiler_command = "glslangValidator --target-env vulkan1.3 {IN_FILE} -o {OUT_FILE}"
input_dirs = [
    os.path.join(project_root(), "data", "shaders", "baked")
]



class ShaderBinary:
    def __init__(self, shaderName: str, vertPath: str, fragPath: str) -> None:
        self.name = shaderName

        with open(vertPath, "rb") as f:
            self.vertBytes = f.read()

        with open(fragPath, "rb") as f:
            self.fragBytes = f.read()

    def emitHeaderData(self) -> str:
        lines = [
            f"extern const uint32_t {self.name}Vertex[];",
            f"extern const uint32_t {self.name}Fragment[];",
            f"extern const size_t {self.name}VertexLength;",
            f"extern const size_t {self.name}FragmentLength;"
        ]

        return "\n".join(lines)

    def emitSourceData(self) -> str:
        lines = []

        if len(self.vertBytes) % 4 != 0 or len(self.fragBytes) % 4 != 0:
            raise Exception("Invalid shader binary length - not a multiple of 4")

        vert_words = []
        for i in range(0, len(self.vertBytes), 4):
            word = int.from_bytes(self.vertBytes[i:i+4], byteorder='little')
            vert_words.append(f"0x{word:08x}")

        frag_words = []
        for i in range(0, len(self.fragBytes), 4):
            word = int.from_bytes(self.fragBytes[i:i+4], byteorder='little')
            frag_words.append(f"0x{word:08x}")

        lines.append(f"const uint32_t {self.name}Vertex[] = {{")
        lines.append(indentChar + ", ".join(vert_words))
        lines.append("};")

        lines.append(f"const uint32_t {self.name}Fragment[] = {{")
        lines.append(indentChar + ", ".join(frag_words))
        lines.append("};")

        lines.append(f"const size_t {self.name}VertexLength = sizeof({self.name}Vertex);")
        lines.append(f"const size_t {self.name}FragmentLength = sizeof({self.name}Fragment);")

        return "\n".join(lines)

def compile_shader(inPath: str, outPath: str) -> None:
    finalCommand = compiler_command.format(
        IN_FILE=inPath,
        OUT_FILE=outPath
    )

    args = shlex.split(finalCommand)
    result = subprocess.run(args, capture_output=True, text=True)

    if result.returncode != 0:
        raise Exception(f"Compilation failed: \n{inPath}\n\n{result.stdout}")

def compile_folder(inPath: str, outPath: str) -> ShaderBinary:
    if not os.path.exists(inPath):
        raise Exception("Requested compiling folder, but not found: " + inPath)

    vertInPath = os.path.join(inPath, "shader.vert")
    fragInPath = os.path.join(inPath, "shader.frag")

    if not os.path.exists(vertInPath):
        raise Exception("Requested compiling folder without shader.vert: " + inPath)
    if not os.path.exists(fragInPath):
        raise Exception("Requested compiling folder without shader.frag: " + inPath)

    folderName = os.path.basename(inPath)
    outputFolder = os.path.join(outPath, folderName)

    os.makedirs(outputFolder, exist_ok=True)

    vertOutPath = os.path.join(outputFolder, "vert.spv")
    fragOutPath = os.path.join(outputFolder, "frag.spv")

    compile_shader(vertInPath, vertOutPath)
    compile_shader(fragInPath, fragOutPath)

    return ShaderBinary(folderName, vertOutPath, fragOutPath)

def compile_all_to(inPath: str, outPath: str) -> List[ShaderBinary]:
    binaries = []

    for folder in os.listdir(inPath):
        folderPath = os.path.join(inPath, folder)

        if not os.path.isdir(folderPath):
            continue

        binaries.append(compile_folder(folderPath, outPath))

    return binaries

def write_header(path: str, binaries: List[ShaderBinary]) -> None:
    with open(path, "w+") as f:
        f.write("#ifndef DBC_GENERATED_SHADERS_H\n")
        f.write("#define DBC_GENERATED_SHADERS_H\n")
        f.write("#include \"dbc/core/core.h\"\n\n")

        for bin in binaries:
            f.write(bin.emitHeaderData())
            f.write("\n\n")

        f.write("#endif //DBC_GENERATED_SHADERS_H")

def write_source(path: str, includePath: str, binaries: List[ShaderBinary]) -> None:
    with open(path, "w+") as f:
        f.write(f"#include \"{includePath}\"\n\n")

        for bin in binaries:
            f.write(bin.emitSourceData())
            f.write("\n\n")



def default_paths() -> Tuple[str, str, str]:
    defaultHeader = os.path.join("dbc", "include", "dbc", "render", "vulkan", "vkgenshaders.h")
    defaultSource = os.path.join("dbc", "src", "render", "vulkan", "vkgenshaders.c")
    defaultInclude = os.path.join("dbc", "render", "vulkan", "vkgenshaders.h")

    projectRoot = project_root()

    return (
        os.path.join(projectRoot, defaultHeader),
        os.path.join(projectRoot, defaultSource),
        defaultInclude
    )


if __name__ == "__main__":
    defaultHeader, defaultSource, defaultInclude = default_paths()

    parser = argparse.ArgumentParser(description="Compile all shaders to a C format using Kibitz")
    parser.add_argument("--headerpath", default=defaultHeader, help="Path to write the header file to")
    parser.add_argument("--sourcepath", default=defaultSource, help="Path to write the source file to")
    parser.add_argument("--includepath", default=defaultInclude, help="The include to use for the source file")

    args = parser.parse_args()

    tempDir = tempfile.TemporaryDirectory()

    binaries = []

    for dir in input_dirs:
        binaries.extend(compile_all_to(dir, tempDir.name))

    write_header(args.headerpath, binaries)
    write_source(args.sourcepath, args.includepath, binaries)

