# -*- coding: utf-8 -*-
"""
This module, Init.py, is responsible for initializing the build environment.

It takes a complex CMake command string containing multiple 'kconfig_path' definitions,
parses it, and sets up a separate build directory for each configuration. It then runs
CMake in each of these directories to generate the necessary build files (CMake File API).

When its init() function is called without arguments, it launches a graphical user
interface (GUI) to prompt the user for the necessary commands and paths.
"""

import sys
import re
import os
import shutil
import subprocess
import pprint
from pathlib import Path

# --- GUI Imports ---
try:
    import tkinter as tk
    from tkinter import ttk, filedialog, messagebox
except ImportError:
    print("Error: tkinter library not found. This is a standard Python library, please check your Python installation.")
    sys.exit(1)

# --- Configuration Section (for default values) ---
try:
    # Import essential paths from the configuration file to use as defaults in the GUI.
    from config import PROJECT_ROOT, NEW_UVPROJX_PATH, TEMPLATE_UVPROJX_PATH
except ImportError:
    # In case of packaging, config.py might not exist. Provide defaults to avoid startup failure.
    print("Warning: config.py not found or missing variables. Using empty defaults.")
    PROJECT_ROOT = ""
    NEW_UVPROJX_PATH = ""
    TEMPLATE_UVPROJX_PATH = ""


# --- Internal Functions (prefixed with an underscore) ---

class CMakeGUI:
    """A GUI for inputting CMake command parameters and project paths."""
    def __init__(self, master):
        self.master = master
        self.master.title("CMake Build Environment Initializer")
        self.master.geometry("700x600") # Adjusted height after removing controls

        self.results = None

        main_frame = ttk.Frame(master, padding="10")
        main_frame.pack(fill=tk.BOTH, expand=True)

        # --- Frame for Path Configurations ---
        config_path_frame = ttk.LabelFrame(main_frame, text="1. Project Path Configuration", padding="10")
        config_path_frame.pack(fill=tk.X, pady=5)
        config_path_frame.columnconfigure(1, weight=1)

        # Helper for creating path rows
        def create_path_row(parent, label_text, default_value, row_index, is_dir=True):
            label = ttk.Label(parent, text=label_text)
            label.grid(row=row_index, column=0, sticky="w", padx=5, pady=5)
            
            entry = ttk.Entry(parent)
            entry.grid(row=row_index, column=1, sticky="ew", padx=5, pady=5)
            entry.insert(0, default_value)
            
            def browse():
                if is_dir:
                    path = filedialog.askdirectory(title=f"Select {label_text}")
                else:
                    path = filedialog.askopenfilename(title=f"Select {label_text}")
                if path:
                    entry.delete(0, tk.END)
                    entry.insert(0, path)

            button = ttk.Button(parent, text="Browse...", command=browse)
            button.grid(row=row_index, column=2, sticky="e", padx=5, pady=5)
            return entry

        self.project_root_entry = create_path_row(config_path_frame, "Project Root (PROJECT_ROOT)", PROJECT_ROOT, 0, is_dir=True)
        self.new_uvprojx_entry = create_path_row(config_path_frame, "New Keil Project Path (NEW_UVPROJX_PATH)", NEW_UVPROJX_PATH, 1, is_dir=True)
        self.template_uvprojx_entry = create_path_row(config_path_frame, "Keil Template File (TEMPLATE_UVPROJX_PATH)", TEMPLATE_UVPROJX_PATH, 2, is_dir=False)
        
        # --- Frame for CMake Command ---
        cmd_frame = ttk.LabelFrame(main_frame, text="2. Common CMake Command", padding="10")
        cmd_frame.pack(fill=tk.X, pady=5)

        self.common_cmd_entry = ttk.Entry(cmd_frame, width=80)
        self.common_cmd_entry.pack(fill=tk.X, expand=True)
        self.common_cmd_entry.insert(0, 'cmake -G "MinGW Makefiles" -D compile_lib_only=OFF -D IS_CHECK_FLOW=OFF')

        # --- Frame for kconfig paths ---
        path_frame = ttk.LabelFrame(main_frame, text="3. Add kconfig Paths", padding="10")
        path_frame.pack(fill=tk.BOTH, expand=True, pady=5)

        # [MODIFIED] Frame for action buttons related to the listbox
        list_actions_frame = ttk.Frame(path_frame)
        list_actions_frame.pack(fill=tk.X, pady=(0, 10))

        # [MODIFIED] "Browse Files..." button on the left
        browse_btn = ttk.Button(list_actions_frame, text="Browse Files...", command=self.browse_paths)
        browse_btn.pack(side=tk.LEFT)

        # [MODIFIED] "Remove Selected" button on the right
        remove_btn = ttk.Button(list_actions_frame, text="Remove Selected", command=self.remove_path)
        remove_btn.pack(side=tk.RIGHT)

        # Frame for the listbox and its scrollbar
        list_frame = ttk.Frame(path_frame)
        list_frame.pack(fill=tk.BOTH, expand=True)

        self.path_listbox = tk.Listbox(list_frame, selectmode=tk.SINGLE)
        self.path_listbox.pack(side=tk.LEFT, fill=tk.BOTH, expand=True)

        scrollbar = ttk.Scrollbar(list_frame, orient=tk.VERTICAL, command=self.path_listbox.yview)
        scrollbar.pack(side=tk.RIGHT, fill=tk.Y)
        self.path_listbox.config(yscrollcommand=scrollbar.set)
        
        # --- Action Buttons ---
        action_frame = ttk.Frame(main_frame)
        action_frame.pack(fill=tk.X, pady=10)

        cancel_btn = ttk.Button(action_frame, text="Cancel", command=self.master.quit)
        cancel_btn.pack(side=tk.RIGHT, padx=5)

        submit_btn = ttk.Button(action_frame, text="OK & Execute", command=self.submit)
        submit_btn.pack(side=tk.RIGHT)
        
    def browse_paths(self):
        """
        Opens a file dialog to select one or more files and adds them directly to the listbox.
        """
        filepaths = filedialog.askopenfilenames(
            title="Select one or more defconfig files",
            filetypes=(("All files", "*.*"),)
        )
        if filepaths:
            for path in filepaths:
                self.path_listbox.insert(tk.END, path)

    def remove_path(self):
        selected_indices = self.path_listbox.curselection()
        if not selected_indices:
            messagebox.showwarning("Warning", "Please select an item to remove!")
            return
        # Iterate backwards to safely delete multiple items
        for index in selected_indices[::-1]:
            self.path_listbox.delete(index)

    def submit(self):
        common_part = self.common_cmd_entry.get().strip()
        paths = self.path_listbox.get(0, tk.END)

        if not paths:
            messagebox.showerror("Error", "Please add at least one kconfig_path!")
            return

        kconfig_args_str = ' '.join([f'-D kconfig_path="{p}"' for p in paths])
        final_command = f"{common_part} {kconfig_args_str}".strip()
        
        self.results = {
            "command": final_command,
            "project_root": self.project_root_entry.get().strip(),
            "new_uvprojx_path": self.new_uvprojx_entry.get().strip(),
            "template_uvprojx_path": self.template_uvprojx_entry.get().strip(),
        }
        
        self.master.quit()
        self.master.destroy()

def _get_params_from_gui() -> dict:
    """
    (Internal) Launch the GUI to get all user-defined parameters.
    :return: A dictionary containing the cmake command and project paths, or None if cancelled.
    """
    root = tk.Tk()
    app = CMakeGUI(root)
    root.mainloop()
    return app.results

def _parse_and_create(command_string: str, project_root_str: str) -> list:
    """
    Parses the command, creates build directories, and initializes the CMake File API query structure.
    """
    project_root = Path(project_root_str)

    if not project_root_str or not project_root.is_dir():
        print(f"Error: Invalid PROJECT_ROOT ('{project_root}'). It's either empty or not a directory.")
        messagebox.showerror("Error", f"Invalid Project Root Path:\n\n'{project_root}'\n\nPlease select a valid directory.")
        return []

    print(f"Project root set to: {project_root}\n")

    kconfig_paths = re.findall(r'-D\s*kconfig_path="([^"]+)"', command_string)
    if not kconfig_paths:
        print("Warning: No 'kconfig_path' parameters found in command string. Nothing to process.")
        return []

    processed_items = []
    for full_path in kconfig_paths:
        try:
            print(f"--- Processing: {full_path} ---")
            p = Path(full_path)
            filename = p.name

            match = re.search(r'[/\\]evb[/\\]([^/\\]+)', full_path)
            if not match:
                print(f"  -> Error: Could not extract project name from path. Skipping.")
                continue
            project_name = match.group(1)

            parts = filename.split('.')
            if len(parts) < 3:
                print(f"  -> Error: Invalid filename format. Skipping.")
                continue
            
            ic_type = parts[1]
            bank_info_parts = parts[2:]
            bank_info = ".".join(bank_info_parts)
            config_name = bank_info.replace(f"{project_name}_", "", 1)

            print(f"  -> Parsed: Project='{project_name}', IC='{ic_type}', Config='{config_name}'")

            top_level_dir_name = f"build_{project_name}"
            target_dir = project_root / top_level_dir_name / ic_type / config_name
            target_dir.mkdir(parents=True, exist_ok=True)
            
            dest_cmake_dir = target_dir / ".cmake"
            if dest_cmake_dir.exists():
                shutil.rmtree(dest_cmake_dir)

            query_base_path = dest_cmake_dir / "api" / "v1" / "query" / "client-generator"

            (query_base_path / "cache-v2").mkdir(parents=True, exist_ok=True)
            (query_base_path / "codemodel-v2").mkdir(parents=True, exist_ok=True)
            (query_base_path / "toolchains-v1").mkdir(parents=True, exist_ok=True)
            
            print(f"  -> ✅ Directory created and CMake API query structure initialized in: {target_dir}\n")

            processed_items.append({
                "path": str(target_dir),
                "project_name": project_name,
                "ic_type": ic_type,
                "bank_info": bank_info
            })
        except Exception as e:
            print(f"  -> An unexpected error occurred while processing '{full_path}': {e}\n")

    return processed_items

def _run_cmake_commands(generated_paths_info: list, project_root_str: str, original_command: str):
    print("\n--- Starting CMake Build Process ---")
    if not generated_paths_info:
        print("No valid build paths were generated. Skipping CMake execution.")
        return

    common_part = re.sub(r'\s{2,}', ' ', re.sub(r'-D\s*kconfig_path="[^"]+"', '', original_command).strip())
    kconfig_args = re.findall(r'(-D\s*kconfig_path="[^"]+")', original_command)

    if len(kconfig_args) != len(generated_paths_info):
        print("\nError: The number of kconfig arguments does not match the number of generated directories. Aborting.")
        return

    project_root_path = Path(project_root_str)
    
    for kconfig_arg, item_info in zip(kconfig_args, generated_paths_info):
        try:
            full_build_path_str = item_info['path']
            relative_build_path = Path(full_build_path_str).relative_to(project_root_path)
            build_arg = f'-B "{relative_build_path.as_posix()}"'
            final_command = f"{common_part} {kconfig_arg} {build_arg}"
            
            print(f"\nExecuting in directory: {project_root_path}")
            print(f"Executing command: {final_command}")

            result = subprocess.run(final_command, cwd=project_root_path, shell=True, capture_output=True, text=True, check=False, encoding='utf-8', errors='ignore')

            if result.returncode == 0:
                print(f"✅ Success: CMake configuration for '{relative_build_path.as_posix()}' is complete.")
            else:
                print(f"❌ Error: CMake configuration for '{relative_build_path.as_posix()}' failed.")
                print(f"--- STDOUT ---\n{result.stdout.strip()}")
                print(f"--- STDERR ---\n{result.stderr.strip()}")
        except Exception as e:
            print(f"\nAn unexpected Python error occurred while trying to run CMake: {e}")

# --- Main Public Function ---
def init(input_command_str: str = None) -> dict:
    """
    Initializes the build environment.
    If input_command_str is not provided, it launches a GUI for user input.
    :param input_command_str: (Optional) The full CMake command string with all parameters.
    :return: A dictionary containing build information, or an empty dict on cancellation/failure.
    """
    params = {}
    
    if input_command_str is None:
        print("Input command string not provided, launching GUI...")
        gui_params = _get_params_from_gui()
        if not gui_params:
            print("\nNo valid command received from GUI or user cancelled the operation. Initialization aborted.")
            return {}
        params = gui_params
    else:
        print("Running in non-GUI mode, using provided command and paths from config.py.")
        params = {
            "command": input_command_str,
            "project_root": PROJECT_ROOT,
            "new_uvprojx_path": NEW_UVPROJX_PATH,
            "template_uvprojx_path": TEMPLATE_UVPROJX_PATH,
        }

    command = params["command"]
    project_root = params["project_root"]
    new_uvprojx_path = params["new_uvprojx_path"]
    template_uvprojx_path = params["template_uvprojx_path"]
    
    print("\n===== Initializing Build Environment =====")
    print(f"Using command string: {command}\n")
    
    processed_items = _parse_and_create(command, project_root)
    
    if not processed_items:
        print("\nInitialization failed: No projects were processed.")
        return {}
        
    the_project_name = processed_items[0]['project_name']

    build_info = {
        'project_name': the_project_name,
        'new_uvprojx_path': new_uvprojx_path,
        'template_uvprojx_path': template_uvprojx_path,
        'project_root': project_root,
        'build_path': [item['path'] for item in processed_items],
        the_project_name: {}
    }
    
    for item in processed_items:
        ic = item['ic_type']
        bank = item['bank_info']
        if ic not in build_info[the_project_name]:
            build_info[the_project_name][ic] = []
        build_info[the_project_name][ic].append(bank)

    _run_cmake_commands(processed_items, project_root, command)
    
    print("\n===== Build Environment Initialization Complete =====")
    print("\n--- Returned Build Information ---")
    pprint.pprint(build_info)
    
    return build_info


# --- Module Execution Entry Point ---
if __name__ == "__main__":
    try:
        final_info = init()
        
        if final_info:
            print("\nInitialization process completed successfully.")
        else:
            print("\nProgram aborted.")

    except Exception as e:
        print(f"\nA critical error occurred during the initialization process: {e}")
        try:
            root = tk.Tk()
            root.withdraw()
            messagebox.showerror("Execution Error", f"A critical error occurred during the initialization process:\n\n{e}")
        except Exception as tk_error:
            print(f"(Could not display graphical error message: {tk_error})")
