# Zsafe Artifact Evaluation

This document provides complete instructions for building and evaluating the Zsafe artifact.

There are two ways to evaluate the artifact:

- **[Quick Start with Docker](#quick-start-with-docker)** — a prebuilt image with all
  dependencies and binaries already compiled. Recommended for artifact evaluation.
- **[Build from Source](#build-from-source)** — build everything from scratch on a
  local Ubuntu 22.04 machine.

---

## Quick Start with Docker

The prebuilt image ships with EMP-ZK, PicoSAT, BooleForce, and the main
`aag_parser` binary already compiled, plus the full `hwmcc_2024` benchmark set.
No build step is required.

- **Download the Image**

  The image tarball (~967 MB) is published as a GitHub Release asset, not stored
  in this repository:

  https://github.com/klsllzx/ZsafeArtifact/releases/latest

  ```bash
  curl -L -o zsafe-snapshot.tar.gz \
    https://github.com/klsllzx/ZsafeArtifact/releases/latest/download/zsafe-snapshot.tar.gz
  ```

- **Load the Image**

  ```bash
  docker load < zsafe-snapshot.tar.gz
  ```

  This creates the image `zsafe-snapshot:public`.

- **Start a Container**

  ```bash
  docker run -it --name zsafe zsafe-snapshot:public
  ```

  The working directory is already set to `/home/ZsafeArtifact`.

  To resume a stopped container later:
  ```bash
  docker start -ai zsafe
  ```

- **Initialize the Runtime (required once per container)**

  ```bash
  ldconfig        # refresh the EMP shared library cache
  mkdir -p data   # EMP-OT stores pre-OT data here; it is not created automatically
  ```

  ⚠️ Without `data/`, the protocol fails at the final step with
  `create a directory to store pre-OT data`.

- **Run the Demo**

  Both parties must run concurrently. Inside a single container, background the
  first party:
  ```bash
  ./demo_1.sh &   # Designer  (party 1)
  ./demo_2.sh     # Verifier  (party 2)
  ```

  Expected output (roughly one minute):
  ```
  ------validation------
  check_zero succeed!!!
  communication:5575649
  ----end----
  ```

  `check_zero succeed!!!` indicates the zero-knowledge proof verified
  successfully.

- **Run a Single Benchmark**

  ```bash
  D=hwmcc_2024/UNSAT_bench/cal178
  build/aag_parser 1 8887 127.0.0.1 $D/cal178_design.aag $D/cal178_property.aag &
  build/aag_parser 2 8887 127.0.0.1 $D/cal178_design.aag $D/cal178_property.aag
  ```

- **Run All Experiments**

  ```bash
  ./run_all.sh
  ```

  See the **Run All Experiments** section below for resource requirements.

- **Plotting Inside the Container**

  The Python plotting dependencies are **not** preinstalled in the image, so this
  step requires network access. Follow the **Plot Experimental Results** section
  below.

  To copy results out to the host instead:
  ```bash
  docker cp zsafe:/home/ZsafeArtifact/party1.log .
  docker cp zsafe:/home/ZsafeArtifact/party2.log .
  ```

---

## Build from Source

- **System Dependencies**

  Install all required system packages:
  ```bash
  apt install -y \
    make cmake g++ wget python3 \
    libntl-dev sudo z3 \
    python3-pip python3-venv
  ```

- **EMP-ZK**

  Install EMP-ZK by following the official instructions:
  ```
  https://github.com/emp-toolkit/emp-zk
  ```

  After installation, update the shared library cache:
  ```bash
  ldconfig
  ```

- **Build the Artifact**

  From the project root directory:
  ```bash
  cd ZsafeArtifact/
  ```

  Build PicoSAT:
  ```bash
  cd picosat/
  ./configure.sh -t
  make
  cd ..
  ```

  Build BooleForce:
  ```bash
  cd booleforce-1.3/
  ./configure
  make
  cd ..
  ```

  Build the main project:
  ```bash
  mkdir build
  cd build
  cmake ..
  make
  cd ..
  ```

- **Benchmarks**

  All experimental benchmarks are located at:
  ```
  hwmcc_2024/UNSAT_bench
  ```

- **Demo Execution**

  Create the directory EMP-OT uses for pre-OT data (it is not created
  automatically):
  ```bash
  mkdir -p data
  ```

  Open two terminals:

  - Terminal 1 (Designer):
    ```bash
    ./demo_1.sh
    ```

  - Terminal 2 (Verifier):
    ```bash
    ./demo_2.sh
    ```

- **Run All Experiments**

  To rerun all experiments:
  ```bash
  ./run_all.sh
  ```

  ⚠️ Notes:
  - The full evaluation may take several hours.
  - The largest benchmark requires at least **512 GB of RAM**.

- **Plot Experimental Results**

  Create and activate a Python virtual environment:
  ```bash
  python3 -m venv myenv
  source myenv/bin/activate
  ```

  Install Python dependencies:
  ```bash
  pip3 install -r requirements.txt
  ```

  Collect data and generate plots:
  ```bash
  python3 collect_data_new.py
  ./run_plot_scripts.sh benchmark_results_party1.csv
  ```

- **Expected Output**

  - Experimental logs are generated during execution.
  - Benchmark results are saved as CSV files.
  - Plots are generated from `benchmark_results_party1.csv`.
