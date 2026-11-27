"""
Main script to convert a CMake-managed project into a Keil uVision project.

This script accomplishes the conversion through the following steps:
1.  Parses command-line arguments to get the user-specified CMake build command.
2.  Calls the Init.py module to initialize the build environment and generate
    the CMake File API data.
3.  Cleans up old Keil project files (.uvprojx) from the output directory.
4.  Iterates through all detected build configurations (each corresponding to a kconfig_path).
5.  For each configuration, it parses the JSON files located in the
    .cmake/api/v1/reply/ directory.
6.  Extracts all necessary build information, such as:
    - Compiler definitions (macros)
    - Include paths
    - Source files and libraries
    - Linker script path
7.  Populates a Keil project template (.uvprojx) with the extracted information
    to generate a fully configured Keil project file.
"""

import argparse
import os
from Init import init
from cmake_parser import extract_target_info
from keil_generator import generate_keil_project
from utils import to_camel_case, extract_chip_and_config

def main():
    parser = argparse.ArgumentParser(
        description="Generate Keil uVision project files from CMake File API data.",
        formatter_class=argparse.ArgumentDefaultsHelpFormatter
    )

    parser.add_argument('--cmake_command', help="The full CMake command string, which should contain one or more '-D kconfig_path=...' arguments.")
    args = parser.parse_args()

    if args.cmake_command:
        build_info_from_init = init(args.cmake_command)
    else:
        build_info_from_init = init()

    if not build_info_from_init:
        print("Error: init() failed to initialize the build environment.")
        return
    
    # Extract key information from the return value of init
    project_name = build_info_from_init.get('project_name')
    project_root = build_info_from_init.get('project_root')
    template_path = build_info_from_init.get('template_uvprojx_path')
    new_uvprojx_base_dir = build_info_from_init.get('new_uvprojx_path')
    build_paths = build_info_from_init.get('build_path', [])
    
    # Ensure all required information has been obtained
    if not all([project_name, project_root, template_path, new_uvprojx_base_dir, build_paths]):
        print("Error: init() returned incomplete information. Missing required fields.")
        return
        
    print("\n--- Initialization complete. Project information obtained as follows ---")
    print(f"Project Name: {project_name}")
    print(f"Project Root: {project_root}")
    print(f"Keil Template Path: {template_path}")
    print(f"New Keil Project Output Directory: {new_uvprojx_base_dir}")
    print(f"Total Build Configurations Found: {len(build_paths)}")
    
    # --- Step 2: Clean up old Keil project files in the target directory ---
    print(f"\n--- Cleaning up previous *.uvprojx files in '{new_uvprojx_base_dir}' ---")
    if os.path.isdir(new_uvprojx_base_dir):
        cleaned_count = 0
        for filename in os.listdir(new_uvprojx_base_dir):
            if filename.endswith(".uvprojx"):
                file_to_delete = os.path.join(new_uvprojx_base_dir, filename)
                try:
                    os.remove(file_to_delete)
                    print(f"  - Deleted: {file_to_delete}")
                    cleaned_count += 1
                except OSError as e:
                    print(f"  - Error deleting file {file_to_delete}: {e}")
        if cleaned_count == 0:
            print("No existing *.uvprojx files found to clean.")
    else:
        print(f"Target directory does not exist, skipping cleanup.")

    # --- Step 3: Iterate through all build configurations and generate a Keil project for each ---
    success_count = 0
    total_count = len(build_paths)
    
    for idx, build_path in enumerate(build_paths, start=1):
        print(f"\n{'='*20} Processing Build Configuration [{idx}/{total_count}] {'='*20}")
        print(f"Current Build Path: {build_path}")
        
        # 3.1. Locate the CMake File API 'reply' directory
        reply_path = os.path.join(build_path, ".cmake", "api", "v1", "reply")
        if not os.path.exists(reply_path):
            print(f"Error: CMake API reply path does not exist, skipping this configuration: {reply_path}")
            continue
        
        # 3.2. Construct the output Keil project file path and name
        chip, config = extract_chip_and_config(build_path, project_name, project_root)
        camel_project_name = to_camel_case(project_name)  # Use camelCase project name to match CMake target
        # Filename format: [Chip_Model]_[Project_Name].uvprojx
        output_filename = f"{chip}_{project_name}.uvprojx"
        new_project_path = os.path.join(new_uvprojx_base_dir, output_filename)
        
        # 3.3. Print information for the current configuration being processed
        print("Current Configuration Details:")
        print(f"  - CMake Reply Path: {reply_path}")
        print(f"  - Keil Template Path: {template_path}")
        print(f"  - New Project Output Path: {new_project_path}")
        print(f"  - CMake Target Name: {project_name} (using project name as target)")
        print(f"  - Chip Model: {chip}")
        print(f"  - Specific Config: {config}")
        
        # 3.4. Extract build information from the CMake File API data
        build_info = extract_target_info(camel_project_name, reply_path)
        
        # 3.5. Call the generator to create the Keil project file
        print(f"\n--- Generating Keil Project at '{new_project_path}' ---")
        generate_keil_project(
            new_project_path,
            template_path,
            build_info,
            project_root,
            project_name,  # Pass the original project name
            chip,
            config
        ) 
        success_count += 1
        print(f"✅ Keil project generated successfully for {chip}_{config}.")
    
    # --- Step 4: Summarize the conversion results ---
    print(f"\n\n{'='*25} Conversion Summary {'='*25}")
    print(f"Total Configurations Processed: {total_count}")
    print(f"Successfully Generated: {success_count}")
    print(f"Failed: {total_count - success_count}")
    print("Conversion process completed.")

if __name__ == '__main__':
    main()