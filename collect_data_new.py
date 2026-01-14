import re
import pandas as pd

def parse_log(log_text):
    # Regex patterns for all the data you want to extract
    patterns = {
        # Design name extraction
        # "design_name": r"Working path: .*/([^/\n]+)$",

        "design_name": r"Base name:\s*(\S+)",
        # Design and property stats
        "design_and": r"Design and/latch is: (\d+) / \d+",
        "design_latch": r"Design and/latch is: \d+ / (\d+)",
        "property_and": r"Property and/latch is: (\d+) / \d+",
        "property_latch": r"Property and/latch is: \d+ / (\d+)",


        # CNF size metrics
        "cnf_lemmas_ands": r"CNF Lemmas ands size is: (\d+)",
        "cnf_property_init": r"CNF Property init size is: (\d+)",
        "cnf_property_ands": r"CNF Property ands size is: (\d+)",
        "cnf_constraint": r"CNF constraint size is: (\d+)",
        "cnf_property_trans": r"CNF Property trans size is: (\d+)",
        "cnf_neg_inv_or_neg_p": r"CNF neg_inv_or_neg_p size is: (\d+)",
        "cnf_property_inv_and_p": r"CNF Property inv_and_p size is: (\d+)",
        "cnf_unroll_property_ands": r"CNF unroll property ands size is: (\d+)",
        "cnf_unroll_lemmas_ands": r"CNF Unroll Lemmas ands size is: (\d+)",
        # AAG commit stage
        "degree": r"DEGREE: (\d+)",
        "tseytin_width": r"Tseytin width is: (\d+)",
        "lemma_size": r"lemma size is: (\d+)",
        "offline_clause_time": r"offline_clause_gen_time: ([\d.]+)",
        "online_commit_aag_time": r"online_commit_aag_time: ([\d.]+)",
        "online_commit_property_time": r"online_commit_property_time: ([\d.]+)",
        "online_commit_invariant_time": r"online_commit_invariant_time:\s*([\d.eE+-]+)",
        
        # Z3 and proof verification timing
        "total_z3_time": r"total z3 time\s+([\d.]+)",
        "total_proof_verification_time": r"total proof verification time\s+([\d.]+)",
        "total_proof_steps": r"total proof steps\s+(\d+)",

        # ZKUNSAT processing
        "init_neg_invproof_size": r"init_neg_invproof size\(nres\) is: (\d+)",
        "init_neg_invproof_ram": r"init_neg_inv RAM size is: (\d+)",
        "inv_neg_pproof_size": r"inv_neg_pproof size\(nres\) is: (\d+)",
        "inv_neg_pproof_ram": r"inv_neg_p RAM size is: (\d+)",
        "trans_inv_neg_inv_primeproof_size": r"trans_inv_neg_inv_primeproof size\(nres\) is: (\d+)",
        "trans_inv_neg_inv_primeproof_ram": r"trans_inv_neg_inv_prime RAM size is: (\d+)",

        # Degree analysis from Z3 check sections
        "init_neg_inv_degree": r"the degree of init_neg_inv is: (\d+)",
        "inv_neg_p_degree": r"the degree of inv_neg_p is: (\d+)",
        "trans_proof_degree": r"the degree of trans_inv_neg_inv is: (\d+)",

        # Cost metrics
        "base_cost_input": r"base_cost_input: ([\d.]+)",
        "base_cost_access": r"base_cost_access: ([\d.]+)",
        "base_cost_resolve": r"base_cost_resolve: ([\d.]+)",
        "step_cost_input": r"step_cost_input: ([\d.]+)",
        "step_cost_access": r"step_cost_access: ([\d.]+)",
        "step_cost_resolve": r"step_cost_resolve: ([\d.]+)"
        ,

        # Cheat probability (for plotting)
        "cheat_prob": r"cheat prob:\s*([\d.eE+-]+)"
    }

    # Split the log by benchmark
    benchmarks = re.split(r"----set up----", log_text)[1:]  # skip the first empty part
    data = []

    for bench in benchmarks:
        entry = {}
        for key, pattern in patterns.items():
            match = re.search(pattern, bench)
            if match:
                # Decide type: float for time/cost, int for others
                if key in ("cheat_prob",) or key.endswith("_time") or key.endswith("_cost") or key.startswith("cost_"):
                    entry[key] = float(match.group(1))
                else:
                    entry[key] = match.group(1)
        data.append(entry)

    return pd.DataFrame(data)

def main():
    # Files
    input_file = "party1.log"  # <- change if your log file has a different name
    output_csv = "benchmark_results_party1.csv"

    # Read log
    with open(input_file, "r") as file:
        log_text = file.read()

    # Parse log
    df = parse_log(log_text)

    # Desired column order (starting with design info)
    # Desired column order (starting with design info)
    column_order = [
        "design_name",
        "design_and", "design_latch",
        "property_and", "property_latch",
        "cheat_prob",
        "degree", "lemma_size", "tseytin_width",
        "offline_clause_time", "online_commit_aag_time", "online_commit_property_time","online_commit_invariant_time",
        "total_z3_time", "total_proof_verification_time", "total_proof_steps",
        "cnf_lemmas_ands", "cnf_property_init", "cnf_property_ands", "cnf_constraint",
        "cnf_property_trans", "cnf_neg_inv_or_neg_p", "cnf_property_inv_and_p",
        "cnf_unroll_property_ands", "cnf_unroll_lemmas_ands",
        "init_neg_invproof_size", "init_neg_invproof_ram",
        "inv_neg_pproof_size", "inv_neg_pproof_ram",
        "trans_inv_neg_inv_primeproof_size", "trans_inv_neg_inv_primeproof_ram",
        "base_cost_input", "base_cost_access", "base_cost_resolve",
        "step_cost_input", "step_cost_access", "step_cost_resolve"
    ]
    # ...existing code...

    # Only keep columns that exist in the DataFrame
    columns_present = [col for col in column_order if col in df.columns]
    df = df[columns_present]

    # Output
    print(df)
    df.to_csv(output_csv, index=False)
    print(f"\nSaved to {output_csv}")

if __name__ == "__main__":
    main()
