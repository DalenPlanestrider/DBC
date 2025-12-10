import enum
import platform
import subprocess
import abc

from pathlib import Path
from typing import Dict, List, Optional, override, Set


class Platform(enum.Enum):
    NONE = 0,
    LINUX = 1,
    WINDOWS = 2

class Arch(enum.Enum):
    NONE = 0,
    X64 = 1,
    X86 = 2,
    ARM = 3,
    AARCH64 = 4,
    MIPS = 5
    MIPS64 = 6,
    RISCV32 = 7,
    RISCV64 = 8,
    WASM32 = 9

class CStandard(enum.Enum):
    C99 = 0,
    C11 = 1,
    C17 = 2,
    C23 = 3

class Language(enum.Enum):
    NONE = 0,
    C = 1,
    CPP = 2

class FileBuildCommand:
    def __init__(self, inPath: Path, outPath: Path):
        self.inFile: Path = inPath
        self.outFile: Path = outPath
        self.includes: List[Path] = []

        self.lang: Language = Language.NONE
        if inPath.suffix == ".c":
            self.lang = Language.C
        elif inPath.suffix == ".cpp":
            self.lang = Language.CPP


class Compiler(abc.ABC):
    @abc.abstractmethod
    def buildFile(self, command: FileBuildCommand):
        raise Exception("Base compiler class called")

    @abc.abstractmethod
    def linkExecutable(self, output, inputs: List[FileBuildCommand]):
        raise Exception("Base compiler class called")

    def _executeCommand(self, args: List[str]):
        result = subprocess.run(args, capture_output=True, text=True)
        if result.returncode != 0:
            raise Exception(f"Compilation failed:\n\nCommand: {' '.join(args)}\n\n{result.stderr}")

class GCCLikeCompiler(Compiler):
    def __init__(self, **kwargs):
        if "cpath" not in kwargs:
            raise ValueError("cpath is the minimum required argument. cpppath is also highly encouraged")

        self.paths: Dict[Language, Path] = {
            Language.C: Path(kwargs["cpath"]),
            Language.CPP: Path(kwargs.get("cpppath", kwargs["cpath"]))
        }

        self.flags: List[str] = kwargs.get("flags", [])

    @override
    def buildFile(self, command: FileBuildCommand):
        args = [str(self.paths.get(command.lang))] + self.flags

        for inc in command.includes:
            args.append(f"-I{str(inc)}")

        args.extend(["-c", str(command.inFile)])
        args.extend(["-o", str(command.outFile)])

        self._executeCommand(args)

    @override
    def linkExecutable(self, output: Path, inputs: List[FileBuildCommand]):
        args = [
            str(self.paths[Language.CPP]) if any([f.lang == Language.CPP for f in inputs]) else str(self.paths[Language.C]),
            "-o",
            str(output),
        ]

        args.extend([str(f.outFile) for f in inputs])

        self._executeCommand(args)


class ClangCompiler(GCCLikeCompiler):
    def __init__(self, **kwargs):
        super().__init__(**kwargs)

        self.flags.extend([
            "-Wno-nullability-extension",
            "-Wno-nullability-completeness",
        ])












userCompiler: Optional[Compiler] = None


def detectPlatform() -> Platform:
    match platform.system():
        case "Linux":
            return Platform.LINUX
        case "Windows":
            return Platform.WINDOWS
        case _:
            raise Exception("Unknown platform")

def detectArch() -> Arch:
    return Arch.X64 # this one is surprisingly tricky

def detectBitWidth() -> int:
    val = platform.architecture()[0]
    if val == "64bit":
        return 64
    elif val == "32bit":
        return 32
    else:
        raise Exception("Weird bit width")

def detectCompiler() -> Compiler:
    plat = detectPlatform()

    if userCompiler is not None:
        return userCompiler

    if plat is Platform.LINUX:
        if Path("/usr/bin/clang").exists() and Path("/usr/bin/clang++"):
            return ClangCompiler(cpath="/usr/bin/clang", cpppath="/usr/bin/clang++")
        elif Path("/usr/bin/gcc").exists() and Path("/usr/bin/g++"):
            return GCCLikeCompiler(cpath="/usr/bin/gcc", cpppath="/usr/bin/g++")
        else:
            raise Exception("Unable to detect compiler, provide a user supplied one in userCompiler")

def detectHeader(path: Path) -> bool:
    if detectPlatform() is Platform.LINUX:
        searchPaths = [
            Path("/usr/include"),
            Path("/usr/local/include"),
        ]

        for search in searchPaths:
            if (search / path).exists():
                return True

        return False

    raise Exception("Don't know a header search strat for this platform")

class DependencyInfo:
    def __init__(self, rootPath: Path, **kwargs):
        if "name" not in kwargs:
            raise ValueError("At least name must be specified")

        self.root = rootPath
        self.name = kwargs["name"]
        self.moduleFolder: str = kwargs.get("folderName", self.name)
        self.moduleName: str = kwargs.get("moduleName", self.name.upper())
        self.systemHeaders: List[Path] = [Path(p) for p in kwargs.get("systemHeaders", [])]
        self.dynamicallyAvailable: bool = False
        self.staticallyAvailable: bool = False
        self.extraIncludes: Set[Path] = {Path(p) for p in kwargs.get("extraIncludes", [])}
        self.autoAddIncludes: bool = kwargs.get("autoIncludes", False)

        self.__check()

    def __check(self):
        if (self.root / "external" / "modules" / self.moduleFolder).exists():
            self.staticallyAvailable = True
            return

        for header in self.systemHeaders:
            if not detectHeader(header):
                return

        self.dynamicallyAvailable = True

        if self.autoAddIncludes:
            for p in self.systemHeaders:
                self.extraIncludes.add(p.parent)


    def available(self) -> bool:
        return self.dynamicallyAvailable

    def static(self) -> bool:
        return self.staticallyAvailable


class DBCConfig:
    def __init__(self, root: Path):
        self.platform = detectPlatform()
        self.compiler: Compiler = detectCompiler()
        self.cstandard = CStandard.C11
        self.debugEnabled = True

        self.projectDir: Path = root
        self.binaryDir: Path = Path.cwd() / "build"

        self.includeDirs: Set[Path] = {
            self.projectDir / "dbc" / "include",
            self.binaryDir
        }

        self.sourceFiles: List[Path] = []

        self.dependencies: List[DependencyInfo] = [
            DependencyInfo(self.projectDir, name="shaderc", systemHeaders=["shaderc/shaderc.h"]),
            DependencyInfo(self.projectDir, name="glslang", systemHeaders=["glslang/Include/glslang_c_interface.h"]),
            #DependencyInfo(self.projectDir, name="freetype", systemHeaders=["freetype2/ft2build.h"], autoIncludes=True),
            #DependencyInfo(self.projectDir, name="vma", folderName="VulkanMemoryAllocator"),
            #DependencyInfo(self.projectDir, name="backtrace", folderName="libbacktrace"),
            DependencyInfo(self.projectDir, name="harfbuzz", systemHeaders=["harfbuzz/hb.h"]),
            DependencyInfo(self.projectDir, name="X11", moduleName="XLIB", systemHeaders=["X11/Xlib.h"]),
            DependencyInfo(self.projectDir, name="XCB", systemHeaders=["xcb/xcb.h"]),
            DependencyInfo(self.projectDir, name="wayland", systemHeaders=["wayland-client.h"]),
            DependencyInfo(self.projectDir, name="openssl", systemHeaders=["openssl/ssl.h"]),
            DependencyInfo(self.projectDir, name="alsa", systemHeaders=["alsa/asoundlib.h"]),
            DependencyInfo(self.projectDir, name="pulse", systemHeaders=["pulse/pulseaudio.h"]),
            DependencyInfo(self.projectDir, name="pipewire", systemHeaders=["pipewire/pipewire.h", "spa/utils/result.h"]),
            DependencyInfo(self.projectDir, name="vulkan", systemHeaders=["vulkan/vulkan.h"]),
            DependencyInfo(self.projectDir, name="gl", systemHeaders=["GL/gl.h"]),
            DependencyInfo(self.projectDir, name="gles", systemHeaders=["GLES3/gl3.h"]),
        ]

        self.options: Dict[str, bool] = {
            "FORCE_DEBUG_OFF": False,
            "FORCE_ASSERTS": False,
            "FORCE_LOGGING": False,
            "ENABLE_ASAN": False,
            "ENABLE_TESTS": False,
        }

        subsystems: List[Path] = [
            Path("container"),
            Path("core"),
            Path("experimental"),
            Path("format"),
            Path("gui"),
            Path("lib"),
            Path("math"),
            Path("system"),
            Path("util"),
            Path("window"),
            Path("render") / "vulkan",
        ]

        for system in subsystems:
            path = root / "dbc" /  "src" / system
            self.discoverFilesInDir(path)

        if self.platform is Platform.LINUX:
            self.discoverFilesInDir(root / "dbc" / "src" / "platform" / "linux", True)
        elif self.platform is Platform.WINDOWS:
            self.discoverFilesInDir(root / "dbc" / "src" / "platform" / "win", True)

        self.configureHeader()

    def discoverFilesInDir(self, path: Path, recurse: bool = False):
        if not path.is_dir():
            raise Exception("Path is not a directory")

        child: Path
        for child in path.iterdir():
            if child.is_file() and child.suffix == '.c':
                self.sourceFiles.append(child)
            elif child.is_dir() and recurse:
                self.discoverFilesInDir(child, recurse=recurse)

    def configureHeader(self):
        configHeaderPath = self.projectDir / "config" / "config.h.in"
        outputPath = self.binaryDir / "config.h"

        config = {
            "DBC_OS_LINUX": "1" if self.platform is Platform.LINUX else "0",
            "DBC_OS_WINDOWS": "1" if self.platform is Platform.WINDOWS else "0",
            "DBC_OS_UNIX": "1",
            "DBC_OS_FREEBSD": "0",
            "DBC_OS_MACOS": "0",
            "DBC_OS_ANDROID": "1",
            "DBC_64_BIT": "1" if detectBitWidth() == 64 else "0",
            "DBC_ARCH_X86_64": "1",
            "DBC_ARCH_X86": "0",
            "DBC_ARCH_ARM": "0",
            "DBC_ARCH_ARM64": "0",
            "DBC_ARCH_MIPS64": "0",
            "DBC_ARCH_MIPS": "0",
            "DBC_ARCH_RISCV64": "0",
            "DBC_ARCH_RISCV": "0",
            "DBC_ARCH_WASM": "0",
            "DBC_DEBUG": "1" if self.debugEnabled else "0",
            "DBC_FORCE_ASSERTS": "1" if self.options["FORCE_ASSERTS"] else "0",
            "DBC_FORCE_LOGGING": "1" if self.options["FORCE_LOGGING"] else "0",
        }

        for dep in self.dependencies:
            if dep.available() or dep.static():
                config[f"DBC_LIBRARY_{dep.moduleName}_PRESENT"] = "1"
                for p in dep.extraIncludes:
                    self.includeDirs.add(p)
            else:
                config[f"DBC_LIBRARY_{dep.moduleName}_PRESENT"] = "0"

            if dep.static():
                config[f"DBC_LIBRARY_{dep.moduleName}_STATIC"] = "1"
            else:
                config[f"DBC_LIBRARY_{dep.moduleName}_STATIC"] = "0"


        content: str
        with open(configHeaderPath, "r") as f:
            content = f.read()

        for key in config.keys():
            content = content.replace(f"@{key}@", config[key])

        while "@" in content:
            start = content.find("@")
            end = content.find("@", start + 1)
            key = content[start:end + 1]

            print(f"WARN: no config for {key[1:-1]}, defaulting to 0")

            content = content.replace(key, "0")

        with open(outputPath, "w+") as f:
            f.write(content)


    def build(self, fresh: bool = False):
        objdir = self.binaryDir / "objects"

        if not self.binaryDir.exists():
            self.binaryDir.mkdir()
            objdir.mkdir()
        elif fresh:
            objdir.rmdir()
            objdir.mkdir()

        commands: List[FileBuildCommand] = []

        for file in self.sourceFiles:
            relpath = file.relative_to(self.projectDir)
            fullpath = objdir / relpath
            folderpath = fullpath.parent
            folderpath.mkdir(parents=True, exist_ok=True)

            command = FileBuildCommand(file, fullpath.with_suffix(".o"))
            command.includes = self.includeDirs

            commands.append(command)
            self.compiler.buildFile(command)

        self.compiler.linkExecutable(self.binaryDir / "dbc.a", commands)




if __name__ == "__main__":
    config = DBCConfig(Path.cwd())
    config.build()