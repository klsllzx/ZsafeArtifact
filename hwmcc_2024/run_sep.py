import os
import subprocess

# Define the path to the benchmark file
benchmark_file = "unsat_benchmark_new.list"
success_file = "success_benchmark.list"
success_file_ls=[]
# Read the benchmark file and process each line
with open(success_file, "r") as file:
    for line in file:
        aig_file = line.strip()  # Remove any leading/trailing whitespace
        if aig_file:  # Ensure the line is not empty
            print(f"--------------------------------Processing: {aig_file}--------------------------------------")
            # Check if the file exists
            if not os.path.exists(aig_file):
                print(f"Warning: File {aig_file} does not exist. Skipping...")
                continue
            # Extract the filename with extension
            filename_with_ext = os.path.basename(aig_file)
            # Extract only the filename without the directory path and extension
            filebase_name = os.path.splitext(filename_with_ext)[0]
            # Extract the file extension
            file_extension = os.path.splitext(filename_with_ext)[1]  # Includes the dot
            assert (file_extension == ".aig"), f"Error: {aig_file} is not an AIG file"
            print(filebase_name)  # Output: elevator.3.prop1-back-serstep.aig   
            # Get the parent directory
            parent_directory = os.path.dirname(aig_file)


            command = f"aigtoaig -a {aig_file} > {parent_directory}/{filebase_name}.aag"  # Copy command
            try:
                subprocess.run(command, shell=True,check=True)  # Run the command
                print(f"run command {command}")
            except subprocess.CalledProcessError as e:
                print(f"Error processing {aig_file}: {e}")
            
            abc_command = f'python3 /home/ubuntu/zkaig/hwmcc_2024/sepaag/main.py {filebase_name}.aag'
            try: 
                subprocess.run(abc_command, shell=True, check=True, timeout=600,cwd=parent_directory)  # Timeout set to 600 seconds (10 min)
                success_file_ls.append(aig_file)
                print(f"run command {abc_command}")
            except subprocess.TimeoutExpired:
                print(f"Timeout: {abc_command} took too long (>10 minutes), stopping execution.")
            except subprocess.CalledProcessError as e:
                print(f"Error processing {aig_file}: {e}")

with open(success_file, "w") as file:
    for item in success_file_ls:
        file.write(f"{item}\n")