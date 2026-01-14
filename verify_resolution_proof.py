#!/usr/bin/env python3
"""
Resolution Proof Verifier
Takes a resolution proof file, and verifies the proof in plaintext.
"""

import sys
import re
from typing import List, Dict, Set, Tuple, Optional


class Clause:
    """Represents a clause as a set of literals"""
    def __init__(self, literals: List[int]):
        self.literals = frozenset(literals)
    
    def __hash__(self):
        return hash(self.literals)
    
    def __eq__(self, other):
        return self.literals == other.literals
    
    def __repr__(self):
        if not self.literals:
            return "[]"
        return "[" + " ".join(str(lit) for lit in sorted(self.literals)) + "]"
    
    def is_empty(self):
        return len(self.literals) == 0
    
    def resolve(self, other: 'Clause', pivot: int) -> Optional['Clause']:
        """
        Resolve two clauses on a pivot literal.
        Returns the resolvent clause or None if resolution is invalid.
        """
        # Check that pivot appears positively in one and negatively in the other
        if pivot not in self.literals or -pivot not in other.literals:
            if -pivot not in self.literals or pivot not in other.literals:
                return None
        
        # Remove pivot and -pivot from the union
        new_literals = (self.literals | other.literals) - {pivot, -pivot}
        
        # Check for tautology (contains both p and -p for some p)
        for lit in new_literals:
            if -lit in new_literals:
                return None  # Tautology, invalid resolvent
        
        return Clause(list(new_literals))


def parse_dimacs(filepath: str) -> Tuple[int, int, Dict[int, Clause]]:
    """
    Parse a DIMACS CNF file.
    Returns: (num_vars, num_clauses, clause_dict)
    clause_dict maps clause_id -> Clause
    """
    clauses = {}
    num_vars = 0
    num_clauses = 0
    clause_id = 1
    
    with open(filepath, 'r') as f:
        for line in f:
            line = line.strip()
            if not line or line.startswith('c'):
                continue
            if line.startswith('p cnf'):
                parts = line.split()
                num_vars = int(parts[2])
                num_clauses = int(parts[3])
                continue
            
            # Parse clause
            literals = [int(x) for x in line.split() if int(x) != 0]
            clauses[clause_id] = Clause(literals)
            clause_id += 1
    
    return num_vars, num_clauses, clauses


def parse_proof_line(line: str) -> Optional[Dict]:
    """
    Parse a line from the resolution proof.
    Expected format:
    reindex: 0 index: 0 clause: lit1 lit2 ... support: idx1 idx2 ... pivot: piv1 end:
    
    Returns: {
        'reindex': int,
        'index': int,
        'clause': [literals],
        'support': [support_indices],
        'pivot': [pivot_literals],
        'has_pivot': bool
    } or None if not a valid line
    """
    line = line.strip()
    if not line or line.startswith('c'):
        return None
    
    result = {
        'reindex': None,
        'index': None,
        'clause': [],
        'support': [],
        'pivot': [],
        'has_pivot': False
    }
    
    words = line.split()
    i = 0
    while i < len(words):
        if words[i] == "reindex:" and i + 1 < len(words):
            result['reindex'] = int(words[i + 1])
            i += 2
        elif words[i] == "index:" and i + 1 < len(words):
            result['index'] = int(words[i + 1])
            i += 2
        elif words[i] == "clause:":
            i += 1
            while i < len(words) and words[i] != "support:":
                result['clause'].append(int(words[i]))
                i += 1
        elif words[i] == "support:":
            i += 1
            while i < len(words) and words[i] != "pivot:":
                result['support'].append(int(words[i]))
                i += 1
        elif words[i] == "pivot:":
            i += 1
            while i < len(words) and words[i] != "end:":
                result['pivot'].append(int(words[i]))
                i += 1
            result['has_pivot'] = len(result['pivot']) > 0
            i += 1  # Skip "end:"
            break
        else:
            i += 1
    
    if result['reindex'] is None or result['index'] is None:
        return None
    
    return result


def parse_fold_unfold_proof(filepath: str) -> List[Dict]:
    """
    Parse the .fold.unfold proof file.
    Returns list of proof step dictionaries
    """
    proof_steps = []
    degree = 0
    
    with open(filepath, 'r') as f:
        for line in f:
            # Check for DEGREE line
            if "DEGREE:" in line:
                parts = line.split()
                for j, part in enumerate(parts):
                    if part == "DEGREE:" and j + 1 < len(parts):
                        degree = int(parts[j + 1])
                continue
            
            result = parse_proof_line(line)
            if result:
                proof_steps.append(result)
    
    return proof_steps, degree


def verify_resolution_proof(proof_file: str, verbose: bool = True, max_verbose_steps: int = None):
    """
    Verify a resolution proof using only the proof file (no DIMACS needed).
    max_verbose_steps: limit detailed output to N steps (None = show all)
    """
    if verbose:
        print(f"Parsing proof file: {proof_file}")
    proof_steps, proof_degree = parse_fold_unfold_proof(proof_file)
    if verbose:
        print(f"  Proof steps: {len(proof_steps)}")
        print(f"  Proof degree: {proof_degree}")
    
    if max_verbose_steps is None:
        max_verbose_steps = len(proof_steps)  # Show all
    
    # Build the proof database
    # Map reindex to clause
    clause_db: Dict[int, Clause] = {}
    
    # Count of non-resolution (original) clauses
    original_count = 0
    resolution_count = 0
    
    if verbose:
        print("\n" + "="*80)
        print("VERIFYING PROOF")
        print("="*80)
    
    for step_num, step in enumerate(proof_steps, 1):
        reindex = step['reindex']
        index = step['index']
        clause_literals = step['clause']
        support_indices = step['support']
        pivot_literals = step['pivot']
        has_pivot = step['has_pivot']
        
        if verbose and step_num <= max_verbose_steps:
            print(f"\nStep {step_num}: reindex={reindex}, index={index}")
            print(f"  Clause: {clause_literals}")
            print(f"  Support: {support_indices}")
            print(f"  Pivot: {pivot_literals}")
        
        if not has_pivot:
            # Axiom - original clause from proof file
            clause = Clause(clause_literals)
            clause_db[reindex] = clause
            original_count += 1
            if verbose and step_num <= max_verbose_steps:
                print(f"  ✓ AXIOM (original clause): {clause}")
        else:
            # Resolution step
            if len(support_indices) != 2:
                print(f"\n❌ ERROR at step {step_num}: Expected 2 support indices, got {len(support_indices)}")
                return False
            
            sup1, sup2 = support_indices
            if sup1 not in clause_db:
                print(f"\n❌ ERROR at step {step_num}: Support index {sup1} not found!")
                return False
            if sup2 not in clause_db:
                print(f"\n❌ ERROR at step {step_num}: Support index {sup2} not found!")
                return False
            
            clause1 = clause_db[sup1]
            clause2 = clause_db[sup2]
            
            # The pivot should be in pivot_literals
            if len(pivot_literals) != 1:
                print(f"\n❌ ERROR at step {step_num}: Expected 1 pivot literal, got {len(pivot_literals)}")
                return False
            
            pivot = pivot_literals[0]
            
            if verbose and step_num <= max_verbose_steps:
                print(f"  RESOLVE {sup1} and {sup2}")
                print(f"    {sup1}: {clause1}")
                print(f"    {sup2}: {clause2}")
                print(f"    Pivot: {pivot}")
            
            # Perform resolution
            resolvent = clause1.resolve(clause2, pivot)
            if resolvent is None:
                print(f"\n❌ ERROR at step {step_num}: Invalid resolution on pivot {pivot}!")
                return False
            
            clause_db[reindex] = resolvent
            resolution_count += 1
            
            if verbose and step_num <= max_verbose_steps:
                print(f"    Result: {resolvent}")
            
            # Check if we derived the empty clause
            if resolvent.is_empty():
                if verbose:
                    print(f"\n✓ Empty clause derived at step {step_num} (reindex {reindex})!")
                    print("\n" + "="*80)
                    print("PROOF VERIFICATION: SUCCESS")
                    print("="*80)
                    print(f"Original clauses: {original_count}")
                    print(f"Resolution steps: {resolution_count}")
                    print(f"Total steps: {len(proof_steps)}")
                    print("The CNF formula is UNSATISFIABLE")
                    print("="*80)
                return True
    
    if verbose:
        print("\n❌ PROOF VERIFICATION FAILED")
        print("Empty clause not derived!")
    return False


def main():
    if len(sys.argv) < 2:
        print("Usage: python verify_resolution_proof.py <proof_file.fold.unfold> [--verbose] [--steps N]")
        print("\nExamples:")
        print("  python verify_resolution_proof.py pre_trans_inv_neg_inv_prime.fold.unfold")
        print("  python verify_resolution_proof.py pre_trans_inv_neg_inv_prime.fold.unfold --verbose")
        print("  python verify_resolution_proof.py pre_trans_inv_neg_inv_prime.fold.unfold --verbose --steps 50")
        print("  python verify_resolution_proof.py pre_trans_inv_neg_inv_prime.fold.unfold --verbose --steps all")
        sys.exit(1)
    
    verbose = "--verbose" in sys.argv or "-v" in sys.argv
    max_verbose_steps = None  # Default: show all steps
    
    # Parse --steps parameter
    if "--steps" in sys.argv:
        idx = sys.argv.index("--steps")
        if idx + 1 < len(sys.argv):
            steps_arg = sys.argv[idx + 1]
            if steps_arg.lower() == "all":
                max_verbose_steps = None  # Show all
            else:
                try:
                    max_verbose_steps = int(steps_arg)
                except ValueError:
                    print(f"Error: --steps value must be a number or 'all'")
                    sys.exit(1)
    
    # Detect format: if we have 2+ file arguments, use new format (proof only)
    file_args = [arg for arg in sys.argv[1:] if not arg.startswith('--') and not arg.isdigit()]
    
    if len(file_args) >= 2:
        # Old format: cnf_file and proof_file (ignore cnf_file)
        proof_file = file_args[1]
        print(f"Note: Ignoring CNF file (proof file contains all needed info)")
    elif len(file_args) == 1:
        # New format: just proof file
        proof_file = file_args[0]
    else:
        print("Error: No proof file specified")
        sys.exit(1)
    
    success = verify_resolution_proof(proof_file, verbose=verbose, max_verbose_steps=max_verbose_steps)
    sys.exit(0 if success else 1)


if __name__ == "__main__":
    main()
