# -*- coding: utf-8 -*-

import os
import re
import xml.etree.ElementTree as ET
from xml.dom import minidom

def get_file_type(filename):
    """Return the file type code for Keil projects based on file extension."""
    if filename.endswith(('.c', '.C')): return '1'
    if filename.endswith(('.s', '.S', '.asm')): return '2'
    if filename.endswith(('.lib', '.a')): return '4'
    if filename.endswith(('.h', '.hpp', '.inc')): return '5'
    if filename.endswith(('.cpp', '.cxx', '.CPP', '.CXX')): return '8'
    return '5' # Default to header file

def get_relative_path(path, base):
    """Calculate the relative path, return original path on failure."""
    try:
        abs_path = os.path.abspath(path)
        abs_base = os.path.abspath(base)
        if not abs_path.lower().startswith(abs_base.lower()):
            return path.replace('\\', '/')
        return os.path.relpath(abs_path, abs_base).replace('\\', '/')
    except ValueError:
        return path.replace('\\', '/')

def pretty_print_xml(root_element):
    """Format an ElementTree object into a pretty-printed XML string."""
    xml_string = ET.tostring(root_element, 'utf-8')
    xml_string_no_ns = re.sub(b'\\s*xmlns="[^"]+"', b'', xml_string, count=1)
    reparsed = minidom.parseString(xml_string_no_ns)
    pretty_xml = reparsed.toprettyxml(indent="  ", encoding="UTF-8").decode('utf-8')
    pretty_xml = re.sub(r'<\?xml.*\?>\n', '', pretty_xml)
    pretty_xml = os.linesep.join([s for s in pretty_xml.splitlines() if s.strip()])
    return '<?xml version="1.0" encoding="UTF-8" standalone="no" ?>\n' + pretty_xml

def print_summary(build_info, project_root):
    """Print a detailed summary of all extracted build information."""
    sources = build_info.get("sources", set())
    includes = build_info.get("includes", set())
    defines = build_info.get("defines", set())
    script = build_info.get("libraries")
    preincludes= build_info.get("preinclude", set())

    print("\n--- Build Information Summary ---")
    print(f"\n[Defines] ({len(defines)} total)")
    for d in sorted(list(defines)): print(f"  - {d}")
        
    print(f"\n[Include Paths] ({len(includes)} total)")
    for i in sorted(list(includes)): print(f"  - {get_relative_path(i, project_root)}")

    print(f"\n[PreInclude Paths] ({len(includes)} total)")
    for i in sorted(list(preincludes)): print(f"  - {get_relative_path(i, project_root)}")

    print("\n[Linker Script]")
    print(f"  - {get_relative_path(script, project_root)}" if script else "  - Not found.")

    print(f"\n[Source & Library Files] ({len(sources)} total)")
    c_cpp = sorted([s for s in sources if s.lower().endswith(('.c', '.cpp', '.cxx'))])
    asm = sorted([s for s in sources if s.lower().endswith(('.s', '.asm'))])
    libs = sorted([s for s in sources if s.lower().endswith(('.lib', '.a'))])
    
    if c_cpp:
        print(f"\n  C/C++ Files ({len(c_cpp)}):")
        for f in c_cpp: print(f"    - {get_relative_path(f, project_root)}")
    if asm:
        print(f"\n  Assembly Files ({len(asm)}):")
        for f in asm: print(f"    - {get_relative_path(f, project_root)}")
    if libs:
        print(f"\n  Library Files ({len(libs)}):")
        for f in libs: print(f"    - {get_relative_path(f, project_root)}")
    print("\n" + "-"*35)


# --- Helper function: convert string to camel case ---
def to_camel_case(snake_str):
    components = snake_str.split('_')
    return components[0].lower() + ''.join(x.title() for x in components[1:])

# --- Helper function: extract chip and config from build_path ---
# Example path: D:\HoneyComb\sdk\build_bt_audio_trx\RTL8763E\4M_lea_dual_bank0
# Target: chip='RTL8763E', config='4M_lea_dual_bank0'
def extract_chip_and_config(build_path, project_name,project_root):
    # Assumes path structure: .../<project_root>/build_<project_name>/<chip>/<config>
    # or variations like: .../<project_root>/build_<project_name>/<chip>-<config>
    try:
        # Remove the project_root part
        rel_path = os.path.relpath(build_path, project_root)
        parts = rel_path.split(os.sep)
        
        # Find the build directory name corresponding to project_name (usually build_<project_name>)
        build_dir_prefix = f"build_{project_name}"
        build_dir_index = -1
        for i, part in enumerate(parts):
            if part.startswith(build_dir_prefix):
                build_dir_index = i
                break
        
        if build_dir_index == -1 or build_dir_index + 2 > len(parts):
            raise ValueError(f"Cannot parse build path: {build_path}")
        
        chip = parts[build_dir_index + 1].lower()
        config = parts[build_dir_index + 2].lower()
        
        return chip, config
    except Exception as e:
        print(f"Warning: Failed to extract chip/config from {build_path}: {e}")
        # If parsing fails, use the last parts of the path as a fallback
