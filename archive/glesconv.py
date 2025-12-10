import argparse
import xml.etree.ElementTree as ET

from typing import List, Set

def convert_command_to_func(command_node: ET.Element, parent_node: ET.Element) -> ET.Element:
    # Create the new func element
    func = ET.SubElement(parent_node, 'func')
    
    # Get the proto element to extract return type and function name
    proto = command_node.find('proto')
    if proto is None:
        raise ValueError("Command missing proto element")
    
    # Extract function name
    name_elem = proto.find('name')
    if name_elem is None or not name_elem.text:
        raise ValueError("Command missing name")
    
    func.set('name', name_elem.text)
    
    # Extract return type (everything in proto before <name>)
    return_type = (proto.text or '').strip()
    if return_type:
        return_elem = ET.SubElement(func, 'return')
        return_elem.text = return_type
    
    # Create params container
    params_container = ET.SubElement(func, 'params')
    
    # Convert each param
    for param in command_node.findall('param'):
        new_param = ET.SubElement(params_container, 'param')
        
        # Extract type - try ptype first, then fallback to mixed content
        ptype_elem = param.find('ptype')
        if ptype_elem is not None and ptype_elem.text:
            # Standard case: <ptype>GLenum</ptype>
            type_elem = ET.SubElement(new_param, 'type')
            type_elem.text = ptype_elem.text
        else:
            # Mixed content case: const void *<name>indices</name>
            # Extract everything before <name> as the type
            param_text = param.text or ''
            if param_text.strip():
                type_elem = ET.SubElement(new_param, 'type')
                type_elem.text = param_text.strip()
        
        # Extract parameter name
        name_elem = param.find('name')
        if name_elem is not None and name_elem.text:
            name_elem_new = ET.SubElement(new_param, 'name')
            name_elem_new.text = name_elem.text
    
    return func

def gles_conv(intputxml: str) -> ET.ElementTree:
    root = ET.Element('lib')
    name = ET.SubElement(root, 'name')
    name.text = 'gles'
    camel = ET.SubElement(root, 'camel')
    camel.text = 'GLES'
    filenames = ET.SubElement(root, 'filenames')
    linuxfilename = ET.SubElement(filenames, 'Linux')
    linuxfilename.text = 'libGLESv2.so'
    blocks = ET.SubElement(root, 'blocks')
    block = ET.SubElement(blocks, 'block')
    includes = ET.SubElement(block, 'includes')
    include = ET.SubElement(includes, 'include')
    include.text = '<GLES3/gl3.h>'

    funcs = ET.SubElement(block, 'funcs')

    inroot = ET.parse(intputxml)

    gles_conv_funcs(inroot.getroot(), funcs)

    return ET.ElementTree(root)


def gles_conv_funcs(root: ET.Element, outnode: ET.Element):
    to_find = [
        'GL_ES_VERSION_2_0',
        'GL_ES_VERSION_3_0',
        'GL_ES_VERSION_3_1',
        'GL_ES_VERSION_3_2',
    ]

    features: List[ET.Element] = []
    command_names: Set[str] = set()

    for find in to_find:
        children = root.findall(f'.//feature[@name="{find}"]')
        features += children

    for feature in features:
        commands = feature.findall('.//require/command')

        for command in commands:
            command_names.add(command.attrib['name'])

    command_nodes = {}
    for node in root.findall('.//commands/*'):
        proto = node.find('proto')
        if proto is not None:
            name_elem = proto.find('name')
            if name_elem is not None and name_elem.text:
                command_nodes[name_elem.text] = node

    matching_nodes = []
    for name in command_names:
        if name in command_nodes:
            matching_nodes.append(command_nodes[name])

    for node in matching_nodes:
        convert_command_to_func(node, outnode)




if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Convert gl.xml into an Inkwell format")
    parser.add_argument("file", help="The path to gl.xml")
    parser.add_argument("--output", default="gles.xml", help="Path to write the output xml file to")

    args = parser.parse_args()

    doc = gles_conv(args.file)
    ET.indent(doc)
    doc.write(args.output, encoding='utf-8', xml_declaration=True)



