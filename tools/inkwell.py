"""
Inkwell is a loader generator for DBC. It can read various formats, such as its xml format, that of gl.xml,
and has some limited ability to parse header files.
"""

from abc import ABC, abstractmethod
from typing import List, Optional, Union, Dict, Set
from pathlib import Path
from enum import Enum

import platform
import argparse
import os
import xml.etree.ElementTree as ET

clang_avail = False

try:
    from clang.cindex import Index, CursorKind
    clang_avail = True
except ImportError:
    pass

class Line:
    def __init__(self, line: str):
        self.line: str = line

class Include:
    def __init__(self, path: str, **kwargs):
        self.path: str = path
        self.angled: bool = kwargs.get('angled', True)
        self.raw: bool = kwargs.get('raw', False)

class Type:
    def __init__(self, base_type: str, **kwargs):
        self.base_type = base_type
        self.predecorator: Optional[str] = kwargs.get('predecorator')
        self.decorators: List[str] = kwargs.get('decorators', [])

    def to_string(self) -> str:
        composite = ''

        if self.predecorator is not None:
            composite += self.predecorator + ' '

        composite += self.base_type

        if len(self.decorators) > 0:
            composite += ' ' + ' '.join(self.decorators)

        return composite


class Argument:
    def __init__(self, type: Type, name: str):
        self.type = type
        self.name = name

class Function:
    def __init__(self, return_type: Type, name: str, args: List[Argument], **kwargs):
        self.return_type = return_type
        self.name = name
        self.args = args
        self.flex: bool = kwargs.get('flex', False)
        self.prefix: str = kwargs.get('prefix', '')
        self.impl_prefix: str = kwargs.get('impl_prefix', self.prefix)
    
class Variable:
    def __init__(self, type: Type, name: str, **kwargs):
        self.type = type
        self.name = name
        self.deref: bool = kwargs.get('deref', len(self.type.decorators) > 0 and '*' in self.type.decorators[-1])
        self.nullset: bool = kwargs.get('nullset', len(self.type.decorators) > 0 and '*' in self.type.decorators[-1])

class Typedef:
    def __init__(self, type: Type, name: str):
        self.type = type
        self.name = name

class Block:
    next_id = 0

    def __init__(self, **kwargs):
        if 'id' in kwargs:
            self.id: str = kwargs['id']
        else:
            self.id: str = str(Block.next_id)
            Block.next_id += 1

        self.preincludes: List[Line] = kwargs.get('preincludes', [])
        self.includes: List[Include] = kwargs.get('includes', [])
        self.postincludes: List[Line] = kwargs.get('postincludes', [])
        self.typedefs: List[Line] = kwargs.get('typedefs', [])
        self.variables: List[Variable] = kwargs.get('variables', [])
        self.functions: List[Function] = kwargs.get('functions', [])

class Library:
    def __init__(self, name: str, file: str, **kwargs):
        self.name = name
        self.file: str = file
        self.camel: str = kwargs.get('camel', self.name[0].upper() + self.name[1:])
        self.blocks: List[Block] = kwargs.get('blocks', [])
        self.custom_loader: bool = kwargs.get('custom_loader', False)


class CodeParser(ABC):
    @abstractmethod
    def to_library(self, **kwargs) -> Library:
        pass

class CodeGenerator(ABC):
    @abstractmethod
    def to_header(self, path: Union[Path | str], lib: Library, **kwargs):
        pass

    @abstractmethod
    def to_source(self, path: Union[Path | str], lib: Library, **kwargs):
        pass

class XMLParser(CodeParser):
    def __init__(self):
        super().__init__()
        self.root: Optional[ET.ElementTree] = None
        self.blockid = 0

    @staticmethod
    def from_text(text: str) -> 'XMLParser':
        parser = XMLParser()
        parser.root = ET.fromstring(text)
        return parser

    @staticmethod
    def from_file(path: str) -> 'XMLParser':
        parser = XMLParser()
        parser.root = ET.parse(path)
        return parser

    def _parse_preinc(self, elem: ET.Element) -> Line:
        return Line(elem.text)

    def _parse_inc(self, elem: ET.Element) -> Include:
        inc = Include(elem.text)
        inc.angled = bool(elem.get('angled', True))
        return inc

    def _parse_postinc(self, elem: ET.Element) -> Include:
        return Line(elem.text)
    
    def _parse_type(self, text: str) -> Type:
        return Type(text) # be lazy and dump it all in the base type

    def _parse_func(self, elem: ET.Element) -> Function:
        func_name = elem.get('name')

        if func_name is None:
            raise Exception('Malformed xml, <func> node is missing name attribute')
        
        ret_node = elem.find('./return')
        ret_type = Type('void') if ret_node is None else self._parse_type(ret_node.text)

        args: List[Argument] = []

        for node in elem.findall('./params/param'):
            type_node = node.find('./type')
            name_node = node.find('./name')

            if type_node is None or name_node is None:
                raise Exception(f'Function {func_name} has invalid param node, missing name or type')

            args.append(Argument(self._parse_type(type_node.text), name_node.text))

        flex = elem.find('./params/flex') is not None

        return Function(ret_type, func_name, args, flex=flex)


    def _parse_var(self, elem: ET.Element) -> Variable:
        deref = elem.get('deref')
        type_node = elem.find('./type')
        name_node = elem.find('./name')

        args = {}
        if deref is not None:
            args['deref'] = deref

        return Variable(self._parse_type(type_node.text), name_node.text, **args)

    def _parse_block(self, block: ET.Element) -> Block:
        preincs = [self._parse_preinc(elem) for elem in block.findall('./preincludes/line')] 
        includes = [self._parse_inc(elem) for elem in block.findall('./includes/include')] 
        postinc = [self._parse_postinc(elem) for elem in block.findall('./postincludes/line')] 
        funcs = [self._parse_func(elem) for elem in block.findall('./funcs/func')]
        vars = [self._parse_var(elem) for elem in block.findall('./vars/var')]

        args = {
            'preincludes': preincs,
            'includes': includes,
            'postincludes': postinc,
            'functions': funcs,
            'variables': vars
        }

        id = block.get('id')

        if id is not None:
            args['id'] = id

        return Block(**args)
        
    def to_library(self, **kwargs) -> Library:
        if self.root is None:
            raise Exception('The XMLParser has no xml content set, can\'t parse')
        
        name_node = self.root.find('./name')
        if name_node is None:
            raise Exception('Malformed XML, missing <name>')

        file_node = self.root.find(f'./filenames/{platform.system()}')
        if file_node is None:
            raise Exception(f'No filename defined for lib {name_node.text} on platform {platform.system()}')

        args = {
            'blocks': []
        }

        camel_node = self.root.find('./camel')
        if camel_node is not None:
            args['camel'] = camel_node.text

        if self.root.find('./customloader') is not None:
            args['custom_loader'] = True

        for block in self.root.findall('./blocks/block'):
            args['blocks'].append(self._parse_block(block))

        return Library(name_node.text, file_node.text, **args)

class GLXMLParser(CodeParser):
    class GLProfile(Enum):
        GL_CORE_1_0 = 'GL_VERSION_1_0'
        GL_CORE_1_1 = 'GL_VERSION_1_1'
        GL_CORE_1_2 = 'GL_VERSION_1_2'
        GL_CORE_1_3 = 'GL_VERSION_1_3'
        GL_CORE_1_4 = 'GL_VERSION_1_4'
        GL_CORE_1_5 = 'GL_VERSION_1_5'
        GL_CORE_2_0 = 'GL_VERSION_2_0'
        GL_CORE_2_1 = 'GL_VERSION_2_1'
        GL_CORE_3_0 = 'GL_VERSION_3_0'
        GL_CORE_3_1 = 'GL_VERSION_3_1'
        GL_CORE_3_2 = 'GL_VERSION_3_2'
        GL_CORE_3_3 = 'GL_VERSION_3_3'
        GL_CORE_4_0 = 'GL_VERSION_4_0'
        GL_CORE_4_1 = 'GL_VERSION_4_1'
        GL_CORE_4_2 = 'GL_VERSION_4_2'
        GL_CORE_4_3 = 'GL_VERSION_4_3'
        GL_CORE_4_4 = 'GL_VERSION_4_4'
        GL_CORE_4_5 = 'GL_VERSION_4_5'
        GL_CORE_4_6 = 'GL_VERSION_4_6'
        GL_ES_2_0 = 'GL_ES_VERSION_2_0'
        GL_ES_3_0 = 'GL_ES_VERSION_3_0'
        GL_ES_3_1 = 'GL_ES_VERSION_3_1'
        GL_ES_3_2 = 'GL_ES_VERSION_3_2'

    def __init__(self):
        super().__init__()
        self.root: Optional[ET.ElementTree] = None
        self.includes: List[str] = []
        self.profile = GLXMLParser.GLProfile.GL_ES_3_2

        self.gl_ordering = [
            'GL_VERSION_1_0',
            'GL_VERSION_1_1',
            'GL_VERSION_1_2',
            'GL_VERSION_1_3',
            'GL_VERSION_1_4',
            'GL_VERSION_1_5',
            'GL_VERSION_2_0',
            'GL_VERSION_2_1',
            'GL_VERSION_3_0',
            'GL_VERSION_3_1',
            'GL_VERSION_3_2',
            'GL_VERSION_3_3',
            'GL_VERSION_4_0',
            'GL_VERSION_4_1',
            'GL_VERSION_4_2',
            'GL_VERSION_4_3',
            'GL_VERSION_4_4',
            'GL_VERSION_4_5',
            'GL_VERSION_4_6',
        ]

        self.gles_ordering = [
            'GL_ES_VERSION_2_0',
            'GL_ES_VERSION_3_0',
            'GL_ES_VERSION_3_1',
            'GL_ES_VERSION_3_2',
        ]

    @staticmethod
    def from_file(path: str):
        parser = GLXMLParser()
        parser.root = ET.parse(path)
        return parser
    
    def set_profile(self, profile: GLProfile):
        self.profile = profile

    def to_library(self, **kwargs):
        if self.root is None:
            raise Exception('GLXML parser has no XML to parse')

        commands: Dict[str, ET.Element] = {}

        for command in self.root.findall('./commands/command'):
            name_node = command.find('./proto/name')
            if name_node is None:
                print('Warn: command without name')
                continue

            commands[name_node.text] = command

        apis: List[str] = []
        includes: List[str] = []
        api_type: str = ''

        if self.profile.value in self.gles_ordering:
            for i in range(len(self.gles_ordering)):
                if self.gles_ordering[i] == self.profile.value:
                    apis = self.gles_ordering[:i+1]

            api_type = 'gles'

            if self.profile == GLXMLParser.GLProfile.GL_ES_2_0:
                includes.append('GLES2/gl2.h')
            else:
                includes.append('GLES3/gl3.h')

        elif self.profile.value in self.gl_ordering:
            for i in range(len(self.gl_ordering)):
                if self.gl_ordering[i] == self.profile.value:
                    apis = self.gl_ordering[:i+1]

            api_type = 'gl'
            includes.append('GL/gl.h')
        else:
            raise Exception(f'Not a known profile: {self.profile.value}')



        features: List[ET.Element] = []
        for feature in self.root.findall('./feature'):
            if feature.get('name') in apis:
                features.append(feature)

        if len(features) == 0:
            raise Exception('No features specified')

        feature_names = [node.get('name') for node in features]        
        for api in apis:
            if api not in feature_names:
                raise Exception(f'Failed to find api: {api}')


        # Only the core profile is supported, so
        # we have to do the remove stuff
        command_list: Set[ET.Element] = set()
        removed_commands: Set[str] = set()
        
        for feature in features:
            for cmd in feature.findall('./require/command'):
                name = cmd.get('name')

                if name is None or name not in commands:
                    raise Exception('Command either missing name, or missing implementation')
                
                command_list.add(commands[name])

        for feature in features:
            for remove_block in feature.findall('./remove[@profile="core"]'):
                for cmd in remove_block.findall('./command'):
                    name = cmd.get('name')

                    if name is not None:
                        removed_commands.add(name)

        command_list = [cmd for cmd in command_list if cmd.find('./proto/name').text not in removed_commands]

        funcs: List[Function] = []

        for command in command_list:
            proto_node = command.find('./proto')
            proto_ptype = proto_node.find('./ptype')
            proto_name_node = proto_node.find('./name')

            rettype = None

            if proto_ptype is None: # Case 1: simple text type
                rettype = Type(proto_node.text)
            else: # Case 2: complex ptype type

                # Case 2.1: really complex composite type with a ptype in the midde
                if (proto_node.text is not None and len(proto_node.text) > 0) or (proto_ptype.tail is not None and len(proto_ptype.tail.strip()) > 0):
                    rettype = Type(proto_ptype.text, predcorator=proto_node.text.strip(), decorators=[proto_ptype.tail.strip()])
                else: # Case 2.2: just the ptype is the only type
                    rettype = Type(proto_ptype.text)

            args: List[Argument] = []

            for param in command.findall('./param'):
                ptype_node = param.find('./ptype')
                name_node = param.find('./name')

                typestr = ''

                if ptype_node is None:
                    typestr = param.text
                else:
                    if ptype_node.tail is not None and len(ptype_node.tail) > 0:
                        if param.text is not None and len(param.text) > 0: 
                            typestr = f'{param.text.strip()} {ptype_node.text.strip()} {ptype_node.tail.strip()}'.strip()
                        else:
                            typestr = f'{ptype_node.text.strip()} {ptype_node.tail.strip()}'.strip()
                    elif param.text is not None and len(param.text) > 0:
                        typestr = f'{param.text.strip()} {ptype_node.text.strip()}'.strip()
                    else:
                        typestr = ptype_node.text

                if not isinstance(typestr, str) or len(typestr) == 0:
                    raise Exception(f'Parameter without type on {proto_name_node.text}')

                args.append(Argument(Type(typestr), name_node.text))

            impl_prefix = ''
            if api_type == 'gl':
                impl_prefix = 'gl_'
            elif api_type == 'gles':
                impl_prefix = 'gles_'

            funcs.append(Function(rettype, proto_name_node.text, args, impl_prefix=impl_prefix))

        lib_name = ''
        file_name = ''
        lib_camel = ''

        if api_type == 'gles':
            lib_name = 'gles'
            file_name = 'libGLESv2.so'
            lib_camel = 'GLES'
        elif api_type == 'gl':
            lib_name = 'gl'
            file_name = 'libGL.so'
            lib_camel = 'GL'
        
        if 'name' in kwargs and isinstance(kwargs['name'], str) and len(kwargs['name']) > 0:
            lib_name = kwargs['name']
        if 'file' in kwargs and isinstance(kwargs['file'], str) and len(kwargs['file']) > 0:
            file_name = kwargs['file']
        if 'camel' in kwargs and isinstance(kwargs['camel'], str) and len(kwargs['camel']) > 0:
            lib_camel = kwargs['camel']

        return Library(
            name=lib_name,
            file=file_name,
            camel=lib_camel,
            blocks=[
                Block(
                    postincludes=[
                        Line('typedef void (*GLDEBUGPROC)(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length, const GLchar* message, const void* userParam);')
                    ],
                    functions=funcs,
                    includes=[Include(p, angled=True) for p in includes]
                )
            ],
            custom_loader=True
        )

            
class HeaderParser(CodeParser):
    def __init__(self):
        if not clang_avail:
            raise Exception('python libclang not installed, can\'t parse headers')

        super().__init__()
        self.path: Path = Path()
        self.libfile: str = ''

    @staticmethod
    def from_file(path: str, libfile: str):
        parser = HeaderParser()
        parser.path = Path(path)
        parser.libfile = libfile
        return parser
    
    class FilterMode(Enum):
        EXCLUDE_LIBC = "exclude_libc"
        EXCLUDE_ALL_SYSTEM = "exclude_all_system"
        SINGLE_FILE_ONLY = "single_file_only"
        INCLUDE_ALL = "include_all"

    class HeaderFilter:
        def __init__(self, mode, target_file=None, custom_excludes=None):
            self.mode = mode
            self.target_file = os.path.abspath(target_file) if target_file else None
            self.custom_excludes = custom_excludes or []
            
            self.libc_files = [
                'stdio.h', 'stdlib.h', 'string.h', 'math.h', 'time.h',
                'stdint.h', 'stddef.h', 'stdbool.h', 'limits.h', 'errno.h',
                'assert.h', 'ctype.h', 'signal.h', 'setjmp.h', 'locale.h',
                'stdarg.h', 'unistd.h', 'inttypes.h', 'alloca.h', 'strings.h',
                'fcntl.h',
            ]
            
            self.libc_dirs = ['sys/', 'bits/']
            
            self.system_paths = [
                '/usr/include/',
                '/usr/local/include/',
                '/Applications/Xcode.app/',
                'C:\\Program Files',
                '/Library/Developer/CommandLineTools/'
            ]
        
        def should_include(self, cursor):
            """Determine if a cursor should be included based on filter mode"""
            if not cursor.location.file:
                return False
                
            file_path = cursor.location.file.name
            
            if self.mode == HeaderParser.FilterMode.INCLUDE_ALL:
                return True
            elif self.mode == HeaderParser.FilterMode.SINGLE_FILE_ONLY:
                inc = os.path.abspath(file_path) == self.target_file
                if not inc:
                    print(f'Excluding function {cursor.spelling} as it is from another file')

                return inc
            elif self.mode == HeaderParser.FilterMode.EXCLUDE_ALL_SYSTEM:
                inc = not self._is_system_header(file_path)
                if not inc:
                    print(f'Excluding function {cursor.spelling} as it is from a system header')

                return inc
            elif self.mode == HeaderParser.FilterMode.EXCLUDE_LIBC:
                inc = not self._is_libc_header(file_path)
                if not inc:
                    print(f'Excluding function {cursor.spelling} as it is from a libc header')

                return inc
                
            return True
        
        def _is_system_header(self, file_path):
            """Check if file is a system header"""
            return any(file_path.startswith(path) for path in self.system_paths)
        
        def _is_libc_header(self, file_path):
            """Check if file is a libc header"""
            filename = os.path.basename(file_path)
            
            if filename in self.libc_files:
                return True
            
            reses = [dir_pattern in file_path for dir_pattern in self.libc_dirs]
            
            return any(reses)

    def extract_functions(self, filter_mode: 'HeaderParser.FilterMode', include_dirs: Optional[List[str]] = None):
        """Extract functions based on filter mode"""
        index = Index.create()
        
        args = []
        if include_dirs:
            args.extend([f'-I{inc_dir}' for inc_dir in include_dirs])
        
        translation_unit = index.parse(self.path , args=args)
        header_filter = HeaderParser.HeaderFilter(filter_mode, target_file=self.path)
        
        functions = []
        
        for node in translation_unit.cursor.walk_preorder():
            if (node.kind == CursorKind.FUNCTION_DECL and header_filter.should_include(node)):
                functions.append({
                    'name': node.spelling,
                    'return_type': node.result_type.spelling,
                    'file': node.location.file.name,
                    'line': node.location.line,
                    'parameters': [
                        {'name': arg.spelling, 'type': arg.type.spelling}
                        for arg in node.get_arguments()
                    ]
                })
        
        return functions

    def to_library(self, **kwargs) -> Library:
        if not isinstance(self.path, Path) or not self.path.exists():
            raise Exception('No header specified, can\'t parse')
        
        if len(self.libfile) == 0:
            raise Exception('No lib file specified, can\'t generate loader')

        funcs = self.extract_functions(kwargs.get('filter_mode', HeaderParser.FilterMode.EXCLUDE_LIBC))

        functions: List[Function] = []

        for func in funcs:
            params: List[Argument] = []
            flex: bool = False

            for param in func['parameters']:
                if param['type'] == '...':
                    flex = True
                else:
                    params.append(Argument(Type(param['type']), param['name']))

            functions.append(Function(Type(func['return_type']), func['name'], params, flex=flex))

        return Library(
            kwargs.get('name', self.path.name.replace('.', '_')),
            kwargs['file'],
            blocks=[
                Block(
                    functions=functions
                )
            ]
        )


class SimpleCodeGen(CodeGenerator):
    def __init__(self):
        super().__init__()

    def _block_to_header(self, block: Block) -> List[str]:
        lines = [
            f'//block {block.id}',
        ]

        has_symbols = len(block.functions) > 0 or len(block.variables) > 0

        for preinclude in block.preincludes:
            lines.append(preinclude.line)

        if len(block.preincludes) > 0:
            lines.append('')

        for include in block.includes:
            if include.angled:
                lines.append(f'#include <{include.path}>')
            else:
                lines.append(f'#include "{include.path}"')

        if len(block.includes) > 0:
            lines.append('')
            
        for postinclude in block.postincludes:
            lines.append(postinclude.line)

        if len(block.postincludes) > 0:
            lines.append('')

        if has_symbols:
            lines.append(f'#if !DBC_LIBRARY_{lib.name.upper()}_STATIC')

        for func in block.functions:
            args = ''

            if func.flex:
                args = ', '.join([f'{arg.type.to_string()} {arg.name}' for arg in func.args] + ['...'])
            else:
                args = ', '.join(f'{arg.type.to_string()} {arg.name}' for arg in func.args)

            lines.append(f'typedef {func.return_type.to_string()} (*PFN_{func.name})({args});')

        if len(block.functions) > 0:
            lines.append('')

        for func in block.functions:
            if len(func.impl_prefix) > 0:
                lines.append(f'extern PFN_{func.name} __dbc_{func.impl_prefix}{func.name};')
            else:
                lines.append(f'extern PFN_{func.name} __dbc_{func.name};')

        if len(block.functions) > 0:
            lines.append('')

        for func in block.functions:
            func_impl = ''

            if len(func.impl_prefix) > 0:
                func_impl = f'__dbc_{func.impl_prefix}{func.name}'
            else:
                func_impl = f'__dbc_{func.name}'


            if func.flex:
                args_base = [arg.name for arg in func.args]
                args_in = ', '.join(args_base + ['...'])
                args_out = ', '.join(args_base + ['##__VA_ARGS__']) # NOTE: GNU extension!
                lines.append(f'#define {func.name}({args_in}) {func_impl}({args_out})')
            else:
                args = ', '.join(arg.name for arg in func.args)
                lines.append(f'#define {func.name}({args}) {func_impl}({args})')

        if len(block.functions) > 0:
            lines.append('')

        for var in block.variables:
            lines.append(f'extern {var.type.to_string()} __dbc_{var.name};')

        if len(block.variables) > 0:
            lines.append('')

        for var in block.variables:
            if var.deref:
                lines.append(f'#define {var.name} (*__dbc_{var.name})')
            else:
                lines.append(f'#define {var.name} __dbc_{var.name}')

        if has_symbols:
            lines.append(f'#endif //DBC_LIBRARY_{lib.name.upper()}_STATIC')

        lines.append(f'//end block {block.id}')

        return lines
        

    def to_header(self, path: Union[Path | str], lib: Library, **kwargs):
        self.libname = lib.name
        self.camel = lib.camel
        self.upper = lib.name.upper()

        if isinstance(path, str):
            path = Path(path)

        lines = [
            f'#ifndef DBC_LIB_{self.upper}_H',
            f'#define DBC_LIB_{self.upper}_H',
            '',
            '#include "dbc/core/core.h"',
            '#include "dbc/system/file.h"',
            '',
            f'#if DBC_LIBRARY_{self.upper}_PRESENT',
        ]

        for block in lib.blocks:
            block_lines = self._block_to_header(block)
            if len(block_lines) > 0:
                block_lines.append('')

            lines.extend(block_lines)

        load_sig = f'ErrorCode dbc_libLoad{lib.camel}(void)'
        if lib.custom_loader:
            load_sig = f'ErrorCode dbc_libLoad{lib.camel}(DBCLoaderFunc nullable loadfunc)'

        lines += [
            f'#endif //DBC_LIBRARY_{self.upper}_PRESENT',
            '',
            f'{load_sig};',
            f'void dbc_libUnload{self.camel}(void);',
            f'bool dbc_libIsLoaded{self.camel}(void);',
            f'bool dbc_libIsAvailable{self.camel}(void);',
            f'DBCLibrary* dbc_libGetRaw{self.camel}(void);',
            '',
            f'#endif //DBC_LIBRARY_{self.upper}_H',
        ]

        with open(path, 'w+') as f:
            f.write('\n'.join(lines))

    def to_source(self, path: Union[Path | str], lib: Library, **kwargs):
        indent = kwargs.get('indent', '    ')
        strbuf_size = kwargs.get('strbuf_size', 4096)

        if isinstance(path, str):
            path = Path(path)

        load_sig = f'ErrorCode dbc_libLoad{lib.camel}(void)'
        if lib.custom_loader:
            load_sig = f'ErrorCode dbc_libLoad{lib.camel}(DBCLoaderFunc nullable loadfunc)'

        lines = [
            f'#include "{kwargs.get('incpath', path.name.replace('.c', '.h'))}"',
            '#include "dbc/system/file.h"',
            '#include "dbc/core/log.h"',
            '',
            f'#if DBC_LIBRARY_{lib.name.upper()}_STATIC',
            '',
            f'{load_sig} {{ return ERR_SUCCESS; }}',
            f'void dbc_libUnload{lib.camel}(void) {{ /* NO OP */ }}',
            f'bool dbc_libIsLoaded{lib.camel}(void) {{ return true; }}',
            f'bool dbc_libIsAvailable{lib.camel}(void) {{ return true; }}',
            '',
            f'#elif DBC_LIBRARY_{lib.name.upper()}_PRESENT',
            '',
            f'static DBCLibrary lib{lib.camel};',
            'static bool isLoaded = false;',
            '',
            'static DBCLoaderFunc loader = dbc_librarySymbol;',
            f'#define load(name, namestr) if ((code = loader(lib{lib.camel}, namestr, (void**)&__dbc_##name))) {{ goto fail; }}'
            '',
        ]

        for block in lib.blocks:
            for func in block.functions:
                if len(func.impl_prefix) > 0:
                    lines.append(f'PFN_{func.name} __dbc_{func.impl_prefix}{func.name} = NULL;')
                else:
                    lines.append(f'PFN_{func.name} __dbc_{func.name} = NULL;')

        if len(lib.blocks) > 0:
            lines.append('')

        for block in lib.blocks:
            for var in block.variables:
                if var.nullset:
                    lines.append(f'{var.type.to_string()} __dbc_{var.name} = NULL;')
                else:
                    lines.append(f'{var.type.to_string()} __dbc_{var.name};')

        if len(lib.blocks) > 0:
            lines.append('')

        for block in lib.blocks:
            lines.append(f'static ErrorCode loadBlock{block.id}(void) {{')
            lines.append(f'{indent}ErrorCode code = ERR_SUCCESS;')

            for func in block.functions:
                if len(func.impl_prefix) > 0:
                    lines.append(f'{indent}load({func.impl_prefix}{func.name}, "{func.name}")')
                else:
                    lines.append(f'{indent}load({func.name}, "{func.name}")')

            for var in block.variables:
                lines.append(f'{indent}load({var.name}, "{var.name}")')

            lines += [
                '',
                'fail:',
                f'{indent}return code;',
                '}',
                ''
            ]

        lines += [
            f'{load_sig} {{',
            f'{indent}if (isLoaded) {{ return ERR_SUCCESS; }}',
        ]

        if lib.custom_loader:
            lines += [
                f'{indent}if (loadfunc) {{ loader = loadfunc; }} else {{ loader = dbc_librarySymbol; }}',
                '',
            ]
        else:
            lines.append('')

        lines += [
            f'{indent}ErrorCode code = ERR_SUCCESS;',
            f'{indent}strbuf path = dbc_strbufStack({strbuf_size});',
            '',
            f'{indent}try(dbc_libraryLocate("{lib.file}", &path)) {{',
            f'{indent * 2}goto end;',
            f'{indent}}}',
            '',
            f'{indent}try(dbc_libraryOpen(dbc_strviewFrom(&path), NULL, &lib{lib.camel})) {{',
            f'{indent * 2}goto end;',
            f'{indent}}}',
            '',
        ]

        for block in lib.blocks:
            lines.append(f'{indent}try(loadBlock{block.id}()) {{ goto end; }}')

        lines += [
            '',
            'end:',
            f'{indent}if (code) {{',
            f'{indent * 2}DBC_TRACE("Loader reports that {lib.camel} failed to load: {{code}}", code);',
            f'{indent * 2}dbc_libraryClose(lib{lib.camel});',
            f'{indent * 2}lib{lib.camel} = NULL;',
            f'{indent * 2}return code;',
            f'{indent}}}',
            '',
            f'{indent}isLoaded = true;',
            f'{indent}return code;',
            '}',
            '',
            f'void dbc_libUnload{lib.camel}(void) {{',
            f'{indent}if (isLoaded) {{',
            f'{indent * 2}dbc_libraryClose(lib{lib.camel});',
            f'{indent * 2}isLoaded = false;',
            f'{indent * 2}lib{lib.camel} = NULL;',
            f'{indent}}}',
            '}',
            '',
            f'bool dbc_libIsLoaded{lib.camel}(void) {{ return isLoaded; }}',
            '',
            f'bool dbc_libIsAvailable{lib.camel}(void) {{',
            f'{indent}strbuf path = dbc_strbufStack({strbuf_size});',
            '',
            f'{indent}ErrorCode code;',
            f'{indent}try(dbc_libraryLocate("{lib.file}", &path)) {{ return false; }}',
            '',
            f'{indent}return true;',
            '}',
            ''
        ]

        lines += [
            '#else',
            '',
            f'{load_sig} {{ return ERR_COMPILED_WITHOUT_SUPPORT; }}',
            f'void dbc_libUnload{lib.camel}(void) {{ /* NO OP */ }}',
            f'bool dbc_libIsLoaded{lib.camel}(void) {{ return false; }}',
            f'bool dbc_libIsAvailable{lib.camel}(void) {{ return false; }}',
            '',
            '#endif'
        ]

        with open(path, 'w+') as f:
            f.write('\n'.join(lines))

class XMLGen(CodeGenerator):
    def to_header(self, path: Union[Path | str], lib: Library, **kwargs):
        print('XMLGen can\'t make a header, skipping this')

    def to_source(self, path: Union[Path | str], lib: Library, **kwargs):
        if isinstance(path, str):
            path = Path(path)

        lib_name: Optional[str] = kwargs.get('name', lib.name if isinstance(lib.name, str) and len(lib.name) > 0 else None)
        lib_camel: Optional[str] = kwargs.get('camel', lib.camel if isinstance(lib.camel, str) and len(lib.camel) > 0 else None)
        lib_filename: Optional[str] = kwargs.get('file', lib.file if isinstance(lib.file, str) and len(lib.file) > 0 else None)

        root = ET.Element('lib')

        if lib_name is not None:
            name = ET.SubElement(root, 'name')
            name.text = lib_name

        if lib_camel is not None:
            camel = ET.SubElement(root, 'camel')
            camel.text = lib_camel

        if lib_filename is not None:
            filenames = ET.SubElement(root, 'filenames')
            plat = ET.SubElement(filenames, platform.system())
            plat.text = lib_filename

        blocks = ET.SubElement(root, 'blocks')

        for bdata in lib.blocks:
            block = ET.SubElement(blocks, 'block')

            if len(bdata.preincludes) > 0:
                preincs = ET.SubElement(block, 'preincludes')

                for preinc in bdata.preincludes:
                    line = ET.SubElement(preincs, 'line')
                    line.text = preinc.line
            
            if len(bdata.includes) > 0:
                incs = ET.SubElement(block, 'includes')

                for inc in bdata.includes:
                    include = ET.SubElement(incs, 'include')
                    include.text = inc.path
                    include.attrib['angled'] = inc.angled
                    include.attrib['raw'] = inc.raw

            if len(bdata.postincludes) > 0:
                postincs = ET.SubElement(block, 'postincludes')

                for postinc in bdata.postincludes:
                    line = ET.SubElement(postincs, 'line')
                    line.text = postinc.line

            if len(bdata.functions) > 0:
                funcs = ET.SubElement(block, 'funcs')

                for func in bdata.functions:
                    function = ET.SubElement(funcs, 'func')
                    function.attrib['name'] = func.name

                    ret = ET.SubElement(function, 'return')
                    ret.text = func.return_type.to_string()

                    if len(func.args) > 0 or func.flex:
                        params = ET.SubElement(function, 'params')

                        for arg in func.args:
                            param = ET.SubElement(params, 'param')
                            type = ET.SubElement(param, 'type')
                            name = ET.SubElement(param, 'name')

                            type.text = arg.type.to_string()
                            name.text = arg.name

                        if func.flex:
                            ET.SubElement(params, 'flex')
                        
            if len(bdata.variables) > 0:
                vars = ET.SubElement(block, 'vars')

                for var in bdata.variables:
                    variable = ET.SubElement(vars, 'var')
                    type = ET.SubElement(variable, 'type')
                    name = ET.SubElement(variable, 'name')

                    type.text = var.type.to_string()
                    name.text = var.name

                    variable.attrib['deref'] = var.deref
                    variable.attrib['nullset'] = var.nullset

        ET.indent(root, space='    ', level=0)
        tree = ET.ElementTree(root)

        with open(path, 'w+') as f:
            tree.write(f, encoding='unicode')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description="Create a library loader using Inkwell")
    parser.add_argument('file', help='The input file of the library definitions')
    parser.add_argument('--inputtype', default='xml', help='The input file type. One of [xml, gl, header]. Default: xml')
    parser.add_argument('--outputtype', default='c', help='The output file type. One of [c, xml]. Default: c')
    parser.add_argument('--headerpath', default='output.h', help='The location to write the header to. Only used if the output type is c. Default: output.h')
    parser.add_argument('--sourcepath', default='', help='The location to write the implementation file to. Used by BOTH c and xml. Default: output.c/.xml')
    parser.add_argument('--includepath', default='', help='The include path to use in the implementation file. Only used if the output type is c. Default: the h')
    parser.add_argument('--glprofile', default='GL_ES_VERSION_3_2', help='The gl profile to use. GL_VERSION_* (1_0-4_6) or GL_ES_VERSION_* (2_0-3_2). Default: gles3.2')
    parser.add_argument('--libfile', default='', help='The path to the lib file to load the symbols from. Only used if input type is header.')

    input = None
    output = None

    args = parser.parse_args()
    implargs = {}

    if args.sourcepath == '':
        if args.outputtype == 'c':
            args.sourcepath = 'output.c'
        elif args.outputtype == 'xml':
            args.sourcepath = 'output.xml'
        else:
            raise Exception('Invalid output type. Must be one of [c, xml]')

    if args.inputtype == 'xml':
        input = XMLParser.from_file(args.file)
    elif args.inputtype == 'gl':
        input = GLXMLParser.from_file(args.file)

        for prof in GLXMLParser.GLProfile:
            if prof.value == args.glprofile:
                input.set_profile(prof)
                break

    elif args.inputtype == 'header':
        input = HeaderParser.from_file(args.file, args.libfile)
    else:
        raise Exception('Invalid input type. Must be one of [xml, gl, header]')

    if args.outputtype == 'c':
        output = SimpleCodeGen()
    elif args.outputtype == 'xml':
        output = XMLGen()
    else:
        raise Exception('Invalid output type. Must be one of [c, xml]')

    if hasattr(args, 'includepath') and args.includepath != '':
        implargs['incpath'] = args.includepath
    else:
        implargs['incpath'] = args.headerpath

    lib = input.to_library(file=args.libfile)
    output.to_header(args.headerpath, lib)
    output.to_source(args.sourcepath, lib, **implargs)