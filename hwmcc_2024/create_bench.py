import os
import subprocess

# Define the path to the benchmark file
benchmark_file = "unsat_benchmark_new.list"
file_list= []
# Read the benchmark file and process each line
with open(benchmark_file, "r") as file:
    for line in file:
        aig_file = line.strip()  # Remove any leading/trailing whitespace
        if aig_file:  # Ensure the line is not empty
            print(f"Processing: {aig_file}")
            # Check if the file exists
            if not os.path.exists(aig_file):
                print(f"Warning: File {aig_file} does not exist. Skipping...")
                continue
            # Extract the filename with extension
            filename_with_ext = os.path.basename(aig_file)
            # Extract only the filename without the directory path and extension
            filebase_name = os.path.splitext(os.path.basename(aig_file))[0]

            print(filebase_name)  # Output: elevator.3.prop1-back-serstep.aig   
            dest_dir = f"./UNSAT_bench/{filebase_name}"


            command = ["cp", aig_file, f"{dest_dir}/{filename_with_ext}"]  # Copy command
            file_list.append(f"{dest_dir}/{filename_with_ext}")
            try:
                subprocess.run(command, check=True)  # Run the command
                print(f"Copied: {aig_file} to {dest_dir}/")
                success_copied+=1
            except subprocess.CalledProcessError as e:
                print(f"Error processing {aig_file}: {e}")

print(f"original benchmark length: {len(visited)}")
print(f"successfully copied: {success_copied}")
