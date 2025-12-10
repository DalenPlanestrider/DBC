"""
Stygian is a stupid simple code generator for DBC. Not even really a general purpose
tool as much as it is just a generator for exactly what DBC needs
"""
from pathlib import Path
from typing import List, Optional, Tuple, Union

import re
import copy

class TypeInfo:
    def __init__(self, name: str, camel: str, **kwargs):
        self.baseType = name.replace('*', '').replace('const', '').strip()
        self.name = name.strip()
        self.camel = camel.strip()
        self.isPointer = self.name.endswith("*")
        self.isConst = self.name.startswith("const")
        self._lengthField: Optional[str] = kwargs.get("lengthField", None)
        self._lengthExpression: Optional[str] = kwargs.get("lengthExpression", None)
        self.knownLength = kwargs.get("knownLength", self._lengthField is not None)
        self._dataField: Optional[str] = kwargs.get("dataField", None)
        self.knownUnicode = kwargs.get("knownUnicode", False)

    def copy(self) -> 'TypeInfo':
        return copy.deepcopy(self)

    def asPointer(self) -> 'TypeInfo':
        if self.isPointer:
            return copy.deepcopy(self)
        else:
            cpy = copy.deepcopy(self)
            cpy.name += "*"
            cpy.camel += "Ptr"
            cpy.isPointer = True
            return cpy

    def asConst(self) -> 'TypeInfo':
        if self.isConst or not self.isPointer:
            return copy.deepcopy(self)
        else:
            cpy = copy.deepcopy(self)
            cpy.name = f"const {cpy.name}"
            cpy.isConst = True
            return cpy

    def lengthExpression(self, param: str) -> str:
        if self._lengthField:
            return f"{param}->{self._lengthField}" if self.isPointer else f"{param}.{self._lengthField}"
        elif self._lengthExpression:
            return self._lengthExpression.format(param=param)
        else:
            raise Exception("Not able to get the length of this type")

    def dataExpression(self, param: str) -> str:
        if self._dataField:
            return f"{param}->{self._dataField}" if self.isPointer else f"{param}.{self._dataField}"
        else:
            return param

    def flagsExpression(self, param: str) -> str:
        return f"{param}->flags" if self.isPointer else f"{param}.flags"

    def constCast(self, param: str) -> str:
        if self.isPointer:
            return f"({self.name.replace('const ', '')}){param}" if self.isConst else f"(({self.name}){param})"
        else:
            raise Exception("Can't const cast a value type")

        
    def __hash__(self):
        return hash(tuple(sorted(vars(self).items())))

    def __eq__(self, other):
        if not isinstance(other, TypeInfo):
            return False
        return vars(self) == vars(other)

    def __repr__(self):
        return f"{self.name}"

    def __lt__(self, other):
        return self.name < other.name

stringTypes = [
    TypeInfo('char*', 'C', lengthExpression="__dbc_strlen({param})"),
    TypeInfo('str*', 'Str', lengthField='len', dataField='data', knownUnicode=True),
    TypeInfo('strview', 'Strview', lengthField='len', dataField='data', knownUnicode=True),
    TypeInfo('strbuf*', 'Strbuf', lengthExpression='{param}->buflen - {param}->bufavail', knownLength=True, dataField='data', knownUnicode=True)
]

indent = "    "
hiddenPrefix = "dbc_"
publicPrefix = "dbc_"

def stringPermutations() -> List[TypeInfo]:
    output = set()
    for type in stringTypes:
        output.add(type.copy())
        output.add(type.asPointer())
        output.add(type.asConst())
        output.add(type.asPointer().asConst())

    return sorted([o for o in output])

def constStringPermutations() -> List[TypeInfo]:
    output = set()
    for type in stringTypes:
        output.add(type.asConst())
        output.add(type.asPointer().asConst())

    return sorted([o for o in output])


class Segment:
    def __init__(self, name: str, **kwargs):
        self.name = name.upper()
        self.lines = kwargs.get("lines", [])
        self.nostrip = kwargs.get("nostrip", False)

        if not self.nostrip:
            self.lines = [line.rstrip() for line in self.lines]

    def add(self, line: str = ""):
        if self.nostrip:
            self.lines.append(line)
        else:
            self.lines.append(line.rstrip())

    def extend(self, lines: List[str]):
        if self.nostrip:
            self.lines.extend(lines)
        else:
            self.lines.extend([line.rstrip() for line in lines])

    def output(self) -> str:
        return "\n".join(self.lines)

    def join(self, name: str, segments: List['Segment']) -> 'Segment':
        newSeg = Segment(name, nostrip=self.nostrip)

        for i in range(len(segments)):
            newSeg.extend(segments[i].lines)

            if i != len(segments) - 1:
                newSeg.extend(self.lines)

        return newSeg



# if root detection breaks
root: Optional[Path] = None

def projectRoot() -> Path:
    global root
    if root is not None:
        return root

    current = Path.cwd().absolute()

    if current.name == "dbc" and (current / "CMakeLists.txt").exists():
        root = current
        return root

    for parent in current.parents:
        if parent.name == "dbc" and (parent/ "CMakeLists.txt").exists():
            root = current
            return root

    raise Exception(
        "Cannot find project root. Ensure you're running from within the dbc "
        "project directory or its subdirectories. The root directory should "
        "be named 'dbc' and contain a CMakeLists.txt file. Or set a manual root"
        "in stygian.py"
    )

def isPointerType(type: str) -> bool:
    return type.endswith("*")

def isConstType(type: str) -> bool:
    return type.startswith("const")

def constType(type: str) -> str:
    return f"const {type}" if isPointerType(type) else type

def processFile(file: Path, segments: List[Segment]):
    content = ""
    with open(file, "r") as f:
        content = f.read()

    for seg in segments:
        startPattern = re.compile(r'(//[ ]*\[\[\[' + re.escape(seg.name) + r'\]\]\].*\n)')
        endPattern = re.compile(r'(//[ ]*\[\[\[END\]\]\].*\n)')

        startMatch = startPattern.search(content)
        if not startMatch:
            raise Exception(f"Segment not found: {seg.name}")

        endMatch = endPattern.search(content, startMatch.end())
        if not endMatch:
            raise Exception(f"Segment not terminated: {seg.name}")

        anyStartPattern = re.compile(r'//[ ]*\[\[\[.*?\]\]\].*\n')  # Matches any tag start
        nestedMatch = anyStartPattern.search(content, startMatch.end(), endMatch.start())
        if nestedMatch:
            raise Exception(f"Another segment starts inside segment {seg.name}: {nestedMatch.group().strip()} - likely missing [[[END]]] tag")

        content = (
                content[:startMatch.end()] +
                seg.output() + '\n' +
                content[endMatch.start():]
        )

    with open(file, "w") as f:
        f.write(content)

class StringFunc:
    def __init__(self, ret: str, name: str, args: Union[str, List[str]], **kwargs):
        self.ret: str = ret
        self.name: str = name
        self.corename: str = name[:name.find('{')] if '{' in name else name

        self.args: List[str] = [x.strip() for x in args.split(',')] if isinstance(args, str) else args
        self.signature = f"{self.ret} {hiddenPrefix}{self.name}({', '.join(self.args)})"
        self.funcDocString: Optional[str] = kwargs.get("funcdoc", None)
        self.genDocString: Optional[str] = kwargs.get("gendoc", None)
        self.templDocString: Optional[str] = kwargs.get("templdoc", None)
        self.arity: int = kwargs.get("arity", 1)

        macroArgParam = kwargs.get("macroargs", ["string"] if self.arity == 1 else ["str1", "str2"])

        self.macroArgs: List[str] = [x.strip() for x in macroArgParam.split(',')] if isinstance(macroArgParam, str) else macroArgParam

        genericArgParam = kwargs.get("genericparams", ["string"] if self.arity == 1 else ["str1", "str2"])
        self.genericParms: List[str] = [x.strip() for x in genericArgParam.split(',')] if isinstance(genericArgParam, str) else genericArgParam

    def forwardDeclSegment(self, types: List[TypeInfo]) -> Segment:
        seg = Segment(self.corename)
        self.emitForwardDecls(seg, types)
        return seg

    def genericSegment(self, types: List[TypeInfo]) -> Segment:
        seg = Segment(f"gen{self.corename}")
        self.emitGeneric(seg, types)
        return seg

    def emitForwardDecls(self, segment: Segment, types: List[TypeInfo]):
        if self.funcDocString is not None:
            segment.add(self.funcDocString)

        if self.arity == 1:
            for type in types:
                segment.add(self.signature.format(camel=type.camel, const=type.asConst().name, type=type.name) + ";")
        elif self.arity == 2:
            for type1 in types:
                for type2 in types:
                    segment.add(
                        self.signature.format(
                            camel1=type1.camel, const1=type1.asConst().name, type1=type1.name,
                            camel2=type2.camel, const2=type2.asConst().name, type2=type2.name
                        ) + ";"
                    )
        else:
            raise Exception(f"Unhandled arity: {self.arity}")

    def emitGeneric(self, segment: Segment, types: List[TypeInfo]):
        if self.genDocString is not None:
            segment.add(self.genDocString)

        macroArgString = ', '.join(self.macroArgs)

        if self.arity == 1:
            segment.add(f"#define {publicPrefix}{self.corename}({macroArgString}) _Generic(({self.genericParms[0]}), \\")

            for i in range(len(types)):
                type = types[i]
                if i == len(types) - 1:
                    segment.add(f"{indent}{type.name}: {hiddenPrefix}{self.name.format(camel=type.camel)} \\")
                else:
                    segment.add(f"{indent}{type.name}: {hiddenPrefix}{self.name.format(camel=type.camel)}, \\")

            segment.add(f")({macroArgString})")

        elif self.arity == 2:
            segment.add(f"#define {publicPrefix}{self.corename}({macroArgString}) _Generic(({self.genericParms[0]}), \\")

            for i in range(len(types)):
                type1 = types[i]

                segment.add(f"{indent}{type1.name}: _Generic(({self.genericParms[1]}), \\")
                for j in range(len(types)):
                    type2 = types[j]

                    if j == len(types) - 1:
                        segment.add(f"{indent * 2}{type2.name}: {hiddenPrefix}{self.name.format(camel1=type1.camel, camel2=type2.camel)} \\")
                    else:
                        segment.add(f"{indent * 2}{type2.name}: {hiddenPrefix}{self.name.format(camel1=type1.camel, camel2=type2.camel)}, \\")

                if i == len(types) - 1:
                    segment.add(f"{indent}) \\")
                else:
                    segment.add(f"{indent}), \\")

            segment.add(f")({macroArgString})")

    def emitTemplate(self, segment: Segment, types: List[TypeInfo]):
        if self.templDocString is not None:
            segment.add(self.templDocString)

        if self.arity == 1:
            segment.add(f"template<typename T>")
            segment.add(f"{self.ret} {publicPrefix}{self.corename}(T) {{")

            for i in range(len(types)):
                type = types[i]

                if i == 0:
                    segment.add(f"{indent}if constexpr (std::is_same_v<T, {type.name}>) {{")
                else:
                    segment.add(f"{indent}else if constexpr (std::is_same_v<T, {type.name}>) {{")

                segment.add(f"{indent * 2}return {self.name.format(camel=type.camel)}();")
                segment.add(f"{indent}}}")

            #segment.add(f"{indent}else {{")
            #segment.add(f"{indent * 2}std::dependent_fals")

            segment.add("}")


stringFuncs = [
    StringFunc("bool", "isUnicode{camel}", "{const} string"),
    StringFunc("size_t", "strlen{camel}", "{const} string"),
    StringFunc("size_t", "strncpy{camel}", "char* dest, {const} string, size_t len", macroargs="dest, src, len", genericparams="src"),
    StringFunc("bool", "strequal{camel1}To{camel2}", "{const1} str1, {const2} str2", arity=2),
    StringFunc("bool", "strnequal{camel1}To{camel2}", "{const1} str1, {const2} str2, size_t len", arity=2, macroargs="str1, str2, len", genericparams="str1, str2"),
    StringFunc("bool", "strprefix{camel1}To{camel2}", "{const1} string, {const2} prefix", arity=2, macroargs="string, prefix", genericparams="string, prefix"),
    StringFunc("bool", "strsuffix{camel1}To{camel2}", "{const1} string, {const2} suffix", arity=2, macroargs="string, suffix", genericparams="string, suffix"),
    StringFunc("strview", "strviewFrom{camel}", "{const} str"),
    StringFunc("strview", "strviewSlice{camel}", "{const} str, size_t start, size_t len", macroargs="string, start, len"),
    StringFunc("str*", "strdup{camel}", "DBCAllocator* nullable alloc, {const} str", macroargs="alloc, string",),
    StringFunc("bool", "strcontains{camel1}To{camel2}", "{const1} string, {const2} needle", arity=2, macroargs="string, needle", genericparams="string, needle"),
    StringFunc("ssize_t", "strfind{camel1}To{camel2}", "{const1} string, {const2} needle", arity=2, macroargs="string, needle", genericparams="string, needle"),
    StringFunc("ssize_t", "strfindNext{camel1}To{camel2}", "{const1} string, {const2} needle, ssize_t prev", arity=2, macroargs="string, needle, prev", genericparams="string, needle"),
    StringFunc("strtoken", "strtok{camel1}To{camel2}", "{const1} string, {const2} delimiter", arity=2, macroargs="string, delimiter", genericparams="string, delimiter"),
    StringFunc("strtoken", "strtokNext{camel}", "{const} delimiter, const strtoken* prev", macroargs="delimiter, prev", genericparams="delimiter"),
]

def processStringHeader():
    segments = [x.forwardDeclSegment(constStringPermutations()) for x in stringFuncs]

    linebreak = Segment("lbrk", lines=["\n"])
    generic = linebreak.join("generics", [x.genericSegment(stringPermutations()) for x in stringFuncs])

    segments.append(generic)

    path = projectRoot() / "dbc" / "include" / "dbc" / "core" / "string.h"
    processFile(path, segments)


def unicodeLazy(segment: Segment, type: TypeInfo, **kwargs):
    """
    Should be used in ALL string ops, but specifically in ones where you
    don't actually care if it is unicode
    """

    varname: str = kwargs.get("varname", "string")
    indentDepth: int = kwargs.get("indentDepth", 1)

    if type.isPointer and type.baseType == "strview":
        segment.add(f"{indent * indentDepth}if ({type.flagsExpression(varname)} & DBC_STRFLAG_LAZY_UNICODE) {{ __dbc_lazyEvalUnicodeStrviewPtr({type.constCast(varname)}); }}")

def unicodeFlag(segment: Segment, type: TypeInfo, **kwargs):
    """
    Use in string functions to generate a variable to let you
    check if the string has unicode
    """

    varname: str = kwargs.get("varname", "string")
    outname: str = kwargs.get("outname", "unicode")
    indentDepth: int = kwargs.get("indentDepth", 1)

    if type.isPointer and type.baseType == "strview":
        segment.add(f"{indent * indentDepth}if ({type.flagsExpression(varname)} & DBC_STRFLAG_LAZY_UNICODE) {{ __dbc_lazyEvalUnicodeStrviewPtr({type.constCast(varname)}); }}")
        segment.add(f"{indent * indentDepth}bool {outname} = {type.flagsExpression(varname)} & DBC_STRFLAG_UNICODE;")
    elif not type.isPointer and type.baseType == "strview":
        segment.add(f"{indent * indentDepth}bool {outname};")
        segment.add(f"{indent * indentDepth}if ({type.flagsExpression(varname)} & DBC_STRFLAG_LAZY_UNICODE) {{")
        segment.add(f"{indent * (indentDepth + 1)}{outname} = __dbc_isUnicodeFixed({type.dataExpression(varname)}, {type.lengthExpression(varname)});")
        segment.add(f"{indent * indentDepth}}}")
        segment.add(f"{indent * indentDepth}else {{")
        segment.add(f"{indent * (indentDepth + 1)}{outname} = {type.flagsExpression(varname)} & DBC_STRFLAG_UNICODE;")
        segment.add(f"{indent * indentDepth}}}")
    elif type.knownUnicode:
        segment.add(f"{indent * indentDepth}bool {outname} = {type.flagsExpression(varname)} & DBC_STRFLAG_UNICODE;")
    elif type.knownLength:
        segment.add(f"{indent * indentDepth}bool {outname} = __dbc_isUnicodeFixed({type.dataExpression(varname)}, {type.lengthExpression(varname)});")
    else:
        segment.add(f"{indent * indentDepth}bool {outname} = __dbc_isUnicodeDynamic({type.dataExpression(varname)});")

def isUnicode(perm: List[TypeInfo]) -> Segment:
    segment = Segment("isunicode")
    for type in perm:
        signature = f"bool {hiddenPrefix}isUnicode{type.camel}({type.name} string) {{"
        segment.add(signature)

        if type.isPointer:
            segment.add(f"{indent}if (!string) {{ return false; }}")

        unicodeFlag(segment, type)
        segment.add(f"{indent}return unicode;")

        segment.add("}")

    return segment

def strlen(perm: List[TypeInfo]) -> Segment:
    segment = Segment("strlen")
    for type in perm:
        signature = f"size_t {hiddenPrefix}strlen{type.camel}({type.name} string) {{"
        segment.add(signature)

        if type.isPointer:
            segment.add(f"{indent}if (!string) {{ return 0; }}")


        unicodeLazy(segment, type)
        segment.add(f"{indent}return {type.lengthExpression('string')};")
        segment.add("}")

    return segment

def strncpy(perm: List[TypeInfo]) -> Segment:
    segment = Segment("strncpy")
    for type in perm:
        signature = f"size_t {hiddenPrefix}strncpy{type.camel}(char* dest, {type.name} string, size_t len) {{"
        segment.add(signature)


        if type.isPointer:
            segment.add(f"{indent}if (!dest || len == 0 || !string) {{ return 0; }}")
        else:
            segment.add(f"{indent}if (!dest || len == 0) {{ return 0; }}")

        unicodeLazy(segment, type)
        segment.add(f"{indent}return __dbc_strncpy(dest, {type.dataExpression('string')}, len, {type.lengthExpression('string')});")
        segment.add("}")

    return segment

def strdup(perm: List[TypeInfo]) -> Segment:
    segment = Segment("strdup")
    for type in perm:
        signature = f"str* {hiddenPrefix}strdup{type.camel}(DBCAllocator* alloc, {type.name} string) {{"
        segment.add(signature)

        segment.add(f"{indent}str* cpy = __dbc_strdup(alloc, {type.dataExpression('string')}, {type.lengthExpression('string')});")
        segment.add()
        unicodeFlag(segment, type)
        segment.add(f"{indent}if (unicode) {{")
        segment.add(f"{indent * 2}cpy->flags |= DBC_STRFLAG_UNICODE;")
        segment.add(f"{indent}}}")
        segment.add()
        segment.add(f"{indent}return cpy;")
        segment.add("}")

    return segment

def strequal(perm: List[TypeInfo]) -> Segment:
    segment = Segment("strequal")
    for type1 in perm:
        for type2 in perm:
            signature = f"bool {hiddenPrefix}strequal{type1.camel}To{type2.camel}({type1.name} str1, {type2.name} str2) {{"
            segment.add(signature)

            if type1.isPointer and type2.isPointer:
                segment.add(f"{indent}if (!str1 || !str2) {{ return false; }}")

                if type1.baseType == "strview":
                    segment.add(f"{indent}if ({type1.flagsExpression('str1')} & DBC_STRFLAG_LAZY_UNICODE) {{ __dbc_lazyEvalUnicodeStrviewPtr({type1.constCast('str1')});  }}")
                if type2.baseType == "strview":
                    segment.add(f"{indent}if ({type2.flagsExpression('str2')} & DBC_STRFLAG_LAZY_UNICODE) {{ __dbc_lazyEvalUnicodeStrviewPtr({type2.constCast('str2')});  }}")
            elif type1.isPointer:
                segment.add(f"{indent}if (!str1) {{ return false; }}")
                if type1.baseType == "strview":
                    segment.add(f"{indent}if ({type1.flagsExpression('str1')} & DBC_STRFLAG_LAZY_UNICODE) {{ __dbc_lazyEvalUnicodeStrviewPtr({type1.constCast('str1')});  }}")
            elif type2.isPointer:
                segment.add(f"{indent}if (!str2) {{ return false; }}")
                if type2.baseType == "strview":
                    segment.add(f"{indent}if ({type2.flagsExpression('str2')} & DBC_STRFLAG_LAZY_UNICODE) {{ __dbc_lazyEvalUnicodeStrviewPtr({type2.constCast('str2')});  }}")

            if type1.knownLength and type2.knownLength:
                segment.add(f"{indent}if ({type1.lengthExpression('str1')} != {type2.lengthExpression('str2')}) {{ return false; }}")

            if type1.knownLength:
                segment.add(f"{indent}return __dbc_strequalFA({type1.lengthExpression('str1')}, {type1.dataExpression('str1')}, {type2.dataExpression('str2')});")
            elif type2.knownLength:
                segment.add(f"{indent}return __dbc_strequalFA({type2.lengthExpression('str2')}, {type1.dataExpression('str1')}, {type2.dataExpression('str2')});")
            else:
                segment.add(f"{indent}return __dbc_strequalDA({type1.dataExpression('str1')}, {type2.dataExpression('str2')});")
            segment.add("}")

    return segment

def strnequal(perm: List[TypeInfo]) -> Segment:
    segment = Segment("strnequal")
    for type1 in perm:
        for type2 in perm:
            signature = f"bool {hiddenPrefix}strnequal{type1.camel}To{type2.camel}({type1.name} str1, {type2.name} str2, size_t len) {{"
            segment.add(signature)

            if type1.isPointer and type2.isPointer:
                segment.add(f"{indent}if (!str1 || !str2) {{ return false; }}")
            elif type1.isPointer:
                segment.add(f"{indent}if (!str1) {{ return false; }}")
            elif type2.isPointer:
                segment.add(f"{indent}if (!str2) {{ return false; }}")

            segment.add(f"{indent}return __dbc_strequalCA(len, {type1.dataExpression('str1')}, {type2.dataExpression('str2')});")
            segment.add("}")

    return segment

def strprefix(perm: List[TypeInfo]) -> Segment:
    segment = Segment("strprefix")
    for type1 in perm:
        for type2 in perm:
            signature = f"bool {hiddenPrefix}strprefix{type1.camel}To{type2.camel}({type1.name} string, {type2.name} prefix) {{"
            segment.add(signature)

            if type1.isPointer and type2.isPointer:
                segment.add(f"{indent}if (!string || !prefix) {{ return false; }}")
            elif type1.isPointer:
                segment.add(f"{indent}if (!string) {{ return false; }}")
            elif type2.isPointer:
                segment.add(f"{indent}if (!prefix) {{ return false; }}")

            if type1.knownLength and type2.knownLength:
                segment.add(f"{indent}return __dbc_strprefixFA({type1.dataExpression('string')}, {type2.dataExpression('prefix')}, {type1.lengthExpression('string')}, {type2.lengthExpression('prefix')});")
            else:
                segment.add(f"{indent}return __dbc_strprefixDA({type1.dataExpression('string')}, {type2.dataExpression('prefix')});")
            segment.add("}")

    return segment

def strsuffix(perm: List[TypeInfo]) -> Segment:
    segment = Segment("strsuffix")
    for type1 in perm:
        for type2 in perm:
            signature = f"bool {hiddenPrefix}strsuffix{type1.camel}To{type2.camel}({type1.name} string, {type2.name} suffix) {{"
            segment.add(signature)

            if type1.isPointer and type2.isPointer:
                segment.add(f"{indent}if (!string || !suffix) {{ return false; }}")
            elif type1.isPointer:
                segment.add(f"{indent}if (!string) {{ return false; }}")
            elif type2.isPointer:
                segment.add(f"{indent}if (!suffix) {{ return false; }}")


            segment.add()
            segment.add(f"{indent}size_t stringLen = {type1.lengthExpression('string')};")
            segment.add(f"{indent}size_t sufLen = {type2.lengthExpression('suffix')};")
            segment.add()
            segment.add(f"{indent}return __dbc_strsuffixFA({type1.dataExpression('string')}, {type2.dataExpression('suffix')}, stringLen, sufLen);")
            segment.add("}")

    return segment

def strviewfrom(perm: List[TypeInfo]) -> Segment:
    segment = Segment("strviewfrom")
    for type in perm:
        signature = f"strview {hiddenPrefix}strviewFrom{type.camel}({type.name} string) {{"
        segment.add(signature)

        if type.isPointer:
            segment.add(f"{indent}if (!string) {{ return (strview){{0}}; }}")


        segment.add(f"{indent}strview ret = {{")
        segment.add(f"{indent * 2}.data = {type.dataExpression('string')},")
        segment.add(f"{indent * 2}.len = {type.lengthExpression('string')}")
        segment.add(f"{indent}}};")
        segment.add()

        unicodeFlag(segment, type)
        segment.add(f"{indent}if (unicode) {{")
        segment.add(f"{indent * 2}ret.flags |= DBC_STRFLAG_UNICODE;")
        segment.add(f"{indent}}}")
        segment.add()

        segment.add(f"{indent}return ret;")
        segment.add("}")

    return segment

def strviewslice(perm: List[TypeInfo]) -> Segment:
    segment = Segment("strviewslice")
    for type in perm:
        signature = f"strview {hiddenPrefix}strviewSlice{type.camel}({type.name} string, size_t start, size_t len) {{"
        segment.add(signature)

        if type.isPointer:
            segment.add(f"{indent}if (!string || len == 0) {{ return (strview){{0}}; }}")
        else:
            segment.add(f"{indent}if (len == 0) {{ return (strview){{0}}; }}")

        unicodeLazy(segment, type)
        segment.add(f"{indent}return __dbc_strviewSlice({type.dataExpression('string')}, {type.lengthExpression('string')}, start, len);")
        segment.add("}")

    return segment

def strcontains(perm: List[TypeInfo]) -> Segment:
    segment = Segment("strcontains")
    for type1 in perm:
        for type2 in perm:
            signature = f"bool {hiddenPrefix}strcontains{type1.camel}To{type2.camel}({type1.name} string, {type2.name} needle) {{"
            segment.add(signature)

            if type1.isPointer and type2.isPointer:
                segment.add(f"{indent}if (!string || !needle) {{ return false; }}")
            elif type1.isPointer:
                segment.add(f"{indent}if (!string) {{ return false; }}")
            elif type2.isPointer:
                segment.add(f"{indent}if (!needle) {{ return false; }}")

            unicodeLazy(segment, type1)
            unicodeLazy(segment, type2, varname="needle")
            segment.add(f"{indent}return __dbc_strcontains({type1.dataExpression('string')}, {type2.dataExpression('needle')}, {type1.lengthExpression('string')}, {type2.lengthExpression('needle')});")
            segment.add("}")

    return segment

def strfind(perm: List[TypeInfo]) -> Segment:
    segment = Segment("strfind")
    for type1 in perm:
        for type2 in perm:
            signature = f"ssize_t {hiddenPrefix}strfind{type1.camel}To{type2.camel}({type1.name} string, {type2.name} needle) {{"
            segment.add(signature)

            if type1.isPointer and type2.isPointer:
                segment.add(f"{indent}if (!string || !needle) {{ return false; }}")
            elif type1.isPointer:
                segment.add(f"{indent}if (!string) {{ return false; }}")
            elif type2.isPointer:
                segment.add(f"{indent}if (!needle) {{ return false; }}")

            unicodeLazy(segment, type1)
            unicodeLazy(segment, type2, varname="needle")
            segment.add(f"{indent}return __dbc_strfind({type1.dataExpression('string')}, {type2.dataExpression('needle')}, {type1.lengthExpression('string')}, {type2.lengthExpression('needle')});")
            segment.add("}")

    return segment

def strfindnext(perm: List[TypeInfo]) -> Segment:
    segment = Segment("strfindnext")
    for type1 in perm:
        for type2 in perm:
            signature = f"ssize_t {hiddenPrefix}strfindNext{type1.camel}To{type2.camel}({type1.name} string, {type2.name} needle, ssize_t prev) {{"
            segment.add(signature)

            if type1.isPointer and type2.isPointer:
                segment.add(f"{indent}if (!string || !needle) {{ return false; }}")
            elif type1.isPointer:
                segment.add(f"{indent}if (!string) {{ return false; }}")
            elif type2.isPointer:
                segment.add(f"{indent}if (!needle) {{ return false; }}")

            unicodeLazy(segment, type1)
            unicodeLazy(segment, type2, varname="needle")
            segment.add(f"{indent}return __dbc_strfindnext({type1.dataExpression('string')}, {type2.dataExpression('needle')}, {type1.lengthExpression('string')}, {type2.lengthExpression('needle')}, prev);")
            segment.add("}")

    return segment

def strtok(perm: List[TypeInfo]) -> Segment:
    segment = Segment("strtok")
    for type1 in perm:
        for type2 in perm:
            signature = f"strtoken {hiddenPrefix}strtok{type1.camel}To{type2.camel}({type1.name} string, {type2.name} delimiter) {{"
            segment.add(signature)

            if type1.isPointer and type2.isPointer:
                segment.add(f"{indent}if (!string || !delimiter) {{ return (strtoken){{0}}; }}")
            elif type1.isPointer:
                segment.add(f"{indent}if (!string) {{ return (strtoken){{0}}; }}")
            elif type2.isPointer:
                segment.add(f"{indent}if (!delimiter) {{ return (strtoken){{0}}; }}")

            unicodeLazy(segment, type1)
            unicodeLazy(segment, type2, varname="delimiter")

            segment.add(f"{indent}return __dbc_strtok({type1.dataExpression('string')}, {type2.dataExpression('delimiter')}, {type1.lengthExpression('string')}, {type2.lengthExpression('delimiter')});")
            segment.add("}")

    return segment

def strtoknext(perm: List[TypeInfo]) -> Segment:
    segment = Segment("strtoknext")
    for type in perm:
        signature = f"strtoken {hiddenPrefix}strtokNext{type.camel}({type.name} delimiter, const strtoken* prev) {{"
        segment.add(signature)

        if type.isPointer:
            segment.add(f"{indent}if (!delimiter) {{ return (strtoken){{0}}; }}")

        segment.add(f"{indent}return __dbc_strokNext({type.dataExpression('delimiter')}, {type.lengthExpression('delimiter')}, prev);")
        segment.add("}")

    return segment


def processStringSource():
    perm = constStringPermutations()

    segments = [
        isUnicode(perm),
        strlen(perm),
        strncpy(perm),
        strdup(perm),
        strequal(perm),
        strnequal(perm),
        strprefix(perm),
        strsuffix(perm),
        strviewfrom(perm),
        strviewslice(perm),
        strcontains(perm),
        strfind(perm),
        strfindnext(perm),
        strtok(perm),
        strtoknext(perm),
    ]

    path = projectRoot() / "dbc" / "src" / "core" / "string.c"
    processFile(path, segments)

def runStgyian():
    processStringHeader()
    processStringSource()

if __name__ == "__main__":
    runStgyian()