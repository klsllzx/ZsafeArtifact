# CCS 2026 Artifact Evaluation

This document provides complete instructions for building and evaluating the CCS 2026 artifact.

---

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
  cd CCS2026ArtifactEvaluation/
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