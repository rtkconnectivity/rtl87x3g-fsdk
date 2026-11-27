# -*- coding: utf-8 -*-
"""
Handles the generation and updating of Keil uVision project files (.uvprojx).

This module takes build information (e.g., from a CMake File API parser),
and populates a Keil project template. It handles setting device-specific options,
compiler flags, include paths, source file grouping, and processing of
GCC-to-Keil specific file conversions (like .a to .lib).
"""
import os
import re
import xml.etree.ElementTree as ET
from collections import defaultdict
from utils import get_file_type, get_relative_path, pretty_print_xml, print_summary

# --- Constants ---

# Maps internal IC type string to Keil-specific device configuration.
# Format: "ic_type": ("CPUTYPE", "Keil Device Name", "FPU Flag")
DEVICE_MAP = {
    "rtl8763e": ("Cortex-M3", "ARMCM3", ""),
    "rtl8773e": ("Cortex-M3", "ARMCM3", ""),
    "rtl8773d": ("Cortex-M4", "ARMCM4_FP", "FPU2"),
}


# --- Internal Helper Functions for XML Manipulation ---

def _set_device_specific_options(target_node, ic_type):
    """
    Sets device-specific options in the Keil project based on the IC type.
    
    This function modifies the <Device>, <Cpu>, <RegisterFile>, and <AdsCpuType>
    XML tags within a <Target> node.

    :param target_node: The <Target> XML element to modify.
    :param ic_type: The IC type string (e.g., "rtl8773d").
    """
    print(f"\n[INFO] Setting device-specific options for IC: {ic_type}...")

    if ic_type not in DEVICE_MAP:
        print(f"  - [ERROR] IC type '{ic_type}' not in DEVICE_MAP. Skipping device configuration.")
        return

    cpu_name, keil_device_name, fpu_flag = DEVICE_MAP[ic_type]
    print(f"  - Found mapping: CPUTYPE='{cpu_name}', Device='{keil_device_name}', FPU='{fpu_flag or 'None'}'")

    common_opt_node = target_node.find('.//TargetCommonOption')
    if common_opt_node is None:
        print("  - [ERROR] './/TargetCommonOption' node not found. Cannot set device options.")
        return

    # 1. Set <Device> tag
    if (device_elem := common_opt_node.find('Device')) is not None:
        device_elem.text = keil_device_name

    # 2. Set <Cpu> tag
    if (cpu_elem := common_opt_node.find('Cpu')) is not None:
        cpu_config_string = (
            f'IRAM(0x20000000,0x00020000) IROM(0x00000000,0x00040000) '
            f'CPUTYPE("{cpu_name}") {fpu_flag} CLOCK(12000000) ESEL ELITTLE'
        ).strip()
        cpu_elem.text = cpu_config_string

    # 3. Set <RegisterFile> tag
    if (regfile_elem := common_opt_node.find('RegisterFile')) is not None:
        device_base_folder = keil_device_name.split('_')[0]
        regfile_elem.text = f'$$Device:{keil_device_name}$Device\\ARM\\{device_base_folder}\\Include\\{keil_device_name}.h'

    # 4. Set <AdsCpuType> tag in <ArmAdsMisc>
    arm_ads_misc_node = target_node.find('.//TargetArmAds/ArmAdsMisc')
    if arm_ads_misc_node is None:
        print("  - [WARN] './/TargetArmAds/ArmAdsMisc' node not found. Cannot set AdsCpuType.")
    elif (ads_cpu_type_elem := arm_ads_misc_node.find('AdsCpuType')) is not None:
        ads_cpu_type_elem.text = f'"{cpu_name}"'

    print("[INFO] Device-specific options set successfully.")


def _process_preincludes(build_info):
    """
    Processes preinclude headers from build_info.
    
    It generates --preinclude flags for MiscControls and adds the header's
    directory to the main include paths.
    
    :param build_info: The build information dictionary. This dictionary is
                       modified in-place by adding new include paths.
    :return: A string containing all generated --preinclude flags.
    """
    misc_controls_flags = []
    preinclude_headers = build_info.get("preinclude", set())
    
    if not preinclude_headers:
        return ""
        
    print("[INFO] Processing preinclude headers...")
    for header_path in sorted(list(preinclude_headers)):
        # Skip headers from generated directories as they are typically handled differently
        if "include/generated" in header_path.replace('\\', '/'):
            print(f"  - Skipping generated header: {header_path}")
            continue
            
        dir_path = os.path.dirname(header_path)
        build_info["includes"].add(dir_path) # Modify build_info in-place
        
        file_name = os.path.basename(header_path)
        flag = f"--preinclude {file_name}"
        misc_controls_flags.append(flag)
        
        print(f"  - Adding include dir: {dir_path}")
        print(f"  - Generating Misc Control: {flag}")
            
    return " ".join(misc_controls_flags)


def _set_compiler_options(target_node, includes, defines, misc_controls):
    """
    Sets compiler options like include paths, defines, and misc controls.
    
    :param target_node: The <Target> XML element.
    :param includes: A list of include paths.
    :param defines: A list of preprocessor definitions.
    :param misc_controls: A string for the MiscControls field.
    """
    inc_str = ";".join(sorted(list(includes)))
    def_str = ",".join(sorted([d for d in defines if not d.startswith('CMAKE_')]))

    for controls_path in ['.//Cads/VariousControls', './/Aads/VariousControls']:
        controls_node = target_node.find(controls_path)
        if controls_node is not None:
            if (define_elem := controls_node.find('Define')) is not None:
                define_elem.text = def_str
            if (include_elem := controls_node.find('IncludePath')) is not None:
                include_elem.text = inc_str
            # MiscControls only exists under Cads
            if 'Cads' in controls_path:
                misc_elem = controls_node.find('MiscControls')
                if misc_elem is None:
                    misc_elem = ET.SubElement(controls_node, 'MiscControls')
                misc_elem.text = misc_controls

def _create_file_groups(target_node, sources, project_root, project_name):
    """
    Groups source files and creates the corresponding <Groups> XML structure.
    
    :param target_node: The <Target> XML element.
    :param sources: A set of source file paths.
    :param project_root: The root directory of the project.
    :param project_name: The name of the main project.
    """
    groups_node = target_node.find('Groups')
    if groups_node is None:
        groups_node = ET.SubElement(target_node, 'Groups')

    group_map = defaultdict(list)
    print("\n[INFO] Mapping files to groups...")
    for src_file in sorted(list(sources)):
        group_name = _get_group_name(src_file, project_root, project_name)
        group_map[group_name].append(src_file)

    for group_name, file_list in sorted(group_map.items()):
        group_node = ET.SubElement(groups_node, 'Group')
        ET.SubElement(group_node, 'GroupName').text = group_name
        
        files_node = ET.SubElement(group_node, 'Files')
        for file_path in sorted(file_list):
            file_node = ET.SubElement(files_node, 'File')
            ET.SubElement(file_node, 'FileName').text = os.path.basename(file_path)
            ET.SubElement(file_node, 'FileType').text = get_file_type(file_path)
            ET.SubElement(file_node, 'FilePath').text = file_path.replace('/', '\\')
    print("[INFO] File grouping complete.")


def _get_group_name(file_path, project_root, main_project_name):
    """
    Determines the group name for a file in Keil based on custom rules.
    
    :param file_path: The absolute path of the file.
    :param project_root: The project's root directory.
    :param main_project_name: The name of the main project target.
    :return: A string representing the group name.
    """
    fname = os.path.basename(file_path).lower()
    if (fname.startswith('system_') and fname.endswith('.c')) or \
       (fname.startswith('startup_') and fname.endswith('.s')):
        return "cmsis"
    if file_path.lower().endswith('.h'): return "include"
    if file_path.lower().endswith(('.lib', '.a')): return "lib"

    rel_path = get_relative_path(file_path, project_root)
    app_marker = "src/sample/"
    if app_marker in rel_path:
        sub_path = rel_path.split(app_marker, 1)[1]
        parts = sub_path.split('/')
        if len(parts) > 1 and parts[0].lower().replace('_', '') == main_project_name.lower().replace('_', ''):
            return parts[1] if len(parts) > 2 else "app"

    parent = os.path.dirname(rel_path)
    return os.path.basename(parent) if parent else "Source"


def _thorough_cleanup(node_to_clean):
    """
    Performs a thorough cleanup of a Keil project template or a single <Target> node.
    - If a project root is passed, it keeps only the first target and cleans it.
    - If a <Target> node is passed, it cleans that node directly.
    
    :param node_to_clean: The root ET.Element of the project or a specific <Target> element.
    """
    print("[INFO] Performing thorough cleanup...")
    
    target_to_clean = None
    if node_to_clean.tag == 'Target':
        print("  - Cleaning a single <Target> node.")
        target_to_clean = node_to_clean
    else: # Assumes it's the project root
        print("  - Cleaning project root: isolating and cleaning the first target.")
        targets_container = node_to_clean.find('.//Targets')
        if targets_container is None:
            print("[ERROR] <Targets> container not found in the project.")
            return

        first_target = targets_container.find('Target')
        if first_target is None:
            print("[ERROR] No <Target> found to clean.")
            return
            
        targets_container.clear()
        targets_container.append(first_target)
        target_to_clean = first_target

    if target_to_clean is None:
        print("[ERROR] No target node was identified for cleanup.")
        return

    # Remove and recreate an empty <Groups> node
    if (groups_node := target_to_clean.find('Groups')) is not None:
        target_to_clean.remove(groups_node)
    ET.SubElement(target_to_clean, 'Groups')
    
    # Clear content from specified tags
    tags_to_clear = [
        './/Cads/VariousControls/Define',
        './/Cads/VariousControls/MiscControls',
        './/Cads/VariousControls/IncludePath',
        './/LDads/ScatterFile'
    ]
    for tag_path in tags_to_clear:
        if (element := target_to_clean.find(tag_path)) is not None:
            element.text = ""

    print("[INFO] Cleanup complete.")


def _populate_xml_with_build_info(target_node, build_info, project_root, project_name, ic_type, target_config):
    """
    Populates a clean Keil <Target> XML node with new build information.
    This function acts as a coordinator, calling other helpers to perform specific tasks.
    
    :param target_node: The <Target> XML element to populate.
    :param build_info: The dictionary containing all build data.
    :param project_root: The root directory of the project.
    :param project_name: The base name of the project.
    :param ic_type: The IC type string (e.g., "rtl8773d").
    :param target_config: The name for the new target configuration (e.g., "my_app_Release").
    """
    print("\n[INFO] Populating XML tree with new build data...")
    
    # 1. Set device-specific options based on IC type
    if ic_type:
        _set_device_specific_options(target_node, ic_type)
    else:
        print("\n[WARN] 'ic_type' parameter is empty. Skipping device-specific setup.")
    
    # 2. Set Target and Output names
    if (target_name_elem := target_node.find('TargetName')) is not None:
        target_name_elem.text = f"{project_name}_{target_config}"
    if (output_name_elem := target_node.find('.//OutputName')) is not None:
        output_name_elem.text = re.sub(r'(?<!^)(?=[A-Z])', '_', project_name).lower()
    
    # 3. Process preincludes and construct MiscControls string
    preinclude_flags = _process_preincludes(build_info)
    # Add fixed flags before any preinclude flags
    fixed_flags = "--gnu --bss_threshold=0 --diag_suppress=177"
    misc_controls_str = f"{fixed_flags} {preinclude_flags}".strip()

    # 4. Set compiler options (includes, defines, misc controls)
    _set_compiler_options(target_node, build_info["includes"], build_info["defines"], misc_controls_str)
    
    # 5. Set linker script
    if (scatter_elem := target_node.find('.//LDads/ScatterFile')) is not None and build_info.get("libraries"):
        scatter_elem.text = build_info["libraries"]
    
    # 6. Create file groups and populate with source files
    _create_file_groups(target_node, build_info["sources"], project_root, project_name)
    
    print("[INFO] XML population complete.")


def post_process_sources(build_info, project_root):
    """
    Post-processes the source list, replacing GCC-specific files with Keil-compatible ones.
    
    :param build_info: The build information dictionary, modified in-place.
    :param project_root: The project's root directory for logging relative paths.
    """
    final_sources = set()
    print("[INFO] Post-processing source files for Keil compatibility...")
    for src in build_info.get("sources", set()):
        found = False
        # Case 1: Replace GCC static library (.a) with Keil library (.lib)
        if src.lower().endswith('.a'):
            parent_dir = os.path.dirname(os.path.dirname(src))
            core = os.path.basename(src.lower()).replace('.a', '').replace('lib', '', 1)
            names_to_try = ["ROM.lib"] if core == "rom" else [f"{core}.lib", f"lib{core}.lib"]
            
            for root, _, files in os.walk(parent_dir):
                for name in names_to_try:
                    if name in files:
                        path = os.path.join(root, name)
                        final_sources.add(path)
                        print(f"  - [REPLACE] lib: {get_relative_path(src, project_root)} -> {get_relative_path(path, project_root)}")
                        found = True
                        break
                if found: break
            if not found: 
                print(f"  - [WARN] No .lib equivalent found for '{os.path.basename(src)}'.")

        # Case 2: Replace GCC startup file (_gcc.s) with ARMCC version
        elif src.lower().endswith('_gcc.s'):
            parent = os.path.dirname(os.path.dirname(src))
            name = os.path.basename(src).replace('_gcc.s', '.s')
            for folder in ['mdk', 'armcc', 'keil', 'arm']:
                path = os.path.join(parent, folder, name)
                if os.path.exists(path):
                    final_sources.add(path)
                    print(f"  - [REPLACE] startup: {get_relative_path(src, project_root)} -> {get_relative_path(path, project_root)}")
                    found = True
                    break
            if not found: final_sources.add(src) # Keep original if no replacement found
        
        # Case 3: Keep the file as is
        else:
            final_sources.add(src)
            
    build_info["sources"] = final_sources


# --- Main Public Function ---

def generate_keil_project(new_path, template_path, build_info, project_root, project_name, ic_type, target_config):
    """
    Generates or updates a Keil project file with a new build target.

    - If the project file at `new_path` doesn't exist, it creates one from the template.
    - If it exists, it adds a new target configuration to it by copying and modifying the first existing target.
    
    :param new_path: Path to the target .uvprojx file.
    :param template_path: Path to the template .uvprojx file.
    :param build_info: Dictionary with all build data.
    :param project_root: The project's root directory.
    :param project_name: The base name of the project.
    :param ic_type: The IC type string (e.g., "rtl8773d").
    :param target_config: The name for the new target configuration (e.g., "my_app_Release").
    """
    print("\n--- Starting Keil Project Generation ---")
    
    post_process_sources(build_info, project_root)
    print_summary(build_info, project_root)

    # Load existing project or create from template
    if os.path.exists(new_path):
        print(f"[INFO] Project file exists: {new_path}. Will add/update a target.")
        try:
            tree = ET.parse(new_path)
            root = tree.getroot()
        except ET.ParseError as e:
            print(f"[ERROR] Failed to parse existing project '{new_path}': {e}")
            return
    else:
        print(f"[INFO] Project file not found. Creating new from template '{template_path}'.")
        try:
            with open(template_path, 'r', encoding='utf-8') as f:
                content = re.sub(r'\s*xmlns="[^"]+"', '', f.read(), count=1) # Remove namespace
                root = ET.fromstring(content)
            tree = ET.ElementTree(root)
        except (IOError, ET.ParseError) as e:
            print(f"[ERROR] Failed to load/parse template '{template_path}': {e}")
            return
    
    targets_node = root.find('.//Targets')
    if targets_node is None:
        print("[ERROR] <Targets> node not found in project structure.")
        return
    
    first_target = targets_node.find('Target')
    if first_target is None:
        print("[ERROR] No <Target> found in <Targets> node to use as a base.")
        return
    
    # Logic for new vs. existing project
    if not os.path.exists(new_path):
        # New project: clean the entire root (which isolates and cleans the first target)
        _thorough_cleanup(root)
        _populate_xml_with_build_info(first_target, build_info, project_root, project_name, ic_type, target_config)
    else:
        # Existing project: create a new target by copying the first one
        new_target_name = f"{project_name}_{target_config}"
        print(f"[INFO] Creating new target '{new_target_name}' by copying the first target.")
        new_target = ET.fromstring(ET.tostring(first_target, encoding='unicode'))
        
        # Clean only the new, copied target
        _thorough_cleanup(new_target)
        _populate_xml_with_build_info(new_target, build_info, project_root, project_name, ic_type, target_config)
        
        # Check if a target with the same name already exists and remove it
        for target in targets_node.findall('Target'):
            if (t_name := target.find('TargetName')) is not None and t_name.text == new_target_name:
                print(f"[WARN] Target '{new_target_name}' already exists. Overwriting it.")
                targets_node.remove(target)
                break
        
        targets_node.append(new_target)
    
    # Save the final XML tree
    print(f"\n[INFO] Saving project to '{new_path}'...")
    try:
        with open(new_path, 'w', encoding='utf-8') as f:
            f.write(pretty_print_xml(root))
        print("\n--- Keil Project Generation Successful ---")
        print(f"  Project: {new_path}")
        print(f"  Target:  {project_name}_{target_config}")
        print("------------------------------------------\n")
    except IOError as e:
        print(f"[ERROR] Failed to save project file '{new_path}': {e}")
