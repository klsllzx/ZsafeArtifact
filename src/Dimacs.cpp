#include "Dimacs.h"
#include <iostream>
#include <vector>
#include <fstream>
#include <string>
#include <chrono>
#include "commons.h"
#include <filesystem> 
using namespace std;

void Dimacs::dump_dimacs() {
    filename =this->filename;
    if (std::filesystem::exists(working_dir+"/"+filename)) {
        std::filesystem::remove(working_dir+"/"+filename);
    }
    ofstream outFile(working_dir+"/"+filename);
    if (outFile.is_open()) {
        outFile << *this;
        outFile.close();
    } else {
        cerr << "Error: Could not open " << filename << " for writing." << endl;
    }
}
double Dimacs::sanity_check() {
    using clock = std::chrono::high_resolution_clock;
    string filepath = working_dir+"/"+this->filename;
    cout << "Running Z3 check for " << filename << endl;
    string command = "z3 -dimacs " + filepath + " 2>&1";
    auto start = clock::now();
    FILE* pipe = popen(command.c_str(), "r");
    if (!pipe) {
        cerr << "Error: Failed to execute Z3 for " << filename << endl;
        exit(EXIT_FAILURE);
    }

    char buffer[128];
    string result;

    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        result += buffer;
    }
    pclose(pipe);
    auto end = clock::now();     // ⏱ end
    double elapsed =
        std::chrono::duration<double>(end - start).count();
    cout << "[Z3 TIME] " << filename << ": " << elapsed << " seconds" << endl;
    cout << result<<endl;
    if (result.find("UNSATISFIABLE") != string::npos) {
        cout << "Z3 check passed (UNSAT) for " << filename << endl;
    } else if (result.find("sat") != string::npos) {
        cerr << "Error: Z3 reported SAT for " << filename << ". Exiting." << endl;
        exit(EXIT_FAILURE);
    } else {
        cerr << "Error: Z3 failed or returned an unknown result for " << filename << endl;
        exit(EXIT_FAILURE);
    }
    return elapsed;
}

double Dimacs::generate_resolution_proof(const string& invariant) {
    string dimacsFile = this->filename;
    string invariant_proof = invariant + ".proof";
    string extented_invariant_proof = invariant + ".ext";
    string fold_proof =invariant + ".fold"; 
    if (filesystem::exists(working_dir+"/" +invariant_proof)) {
        filesystem::remove(working_dir+"/" +invariant_proof);
    }
    if (filesystem::exists(working_dir+"/" +extented_invariant_proof)) {
        filesystem::remove(working_dir+"/" +extented_invariant_proof);
    }
    if (filesystem::exists(working_dir+"/" +fold_proof)) {
        filesystem::remove(working_dir+"/" +fold_proof);
    }
    std::string picosatCommand = "picosat/picosat -T " + working_dir+"/" +invariant_proof +" " + working_dir+"/"+dimacsFile;
    int ret1 = std::system(picosatCommand.c_str());
    if (ret1 != 5120) {
        std::cerr << ret1 << std::endl;
        std::cerr << picosatCommand << std::endl;
        std::cerr << "Error: Non - UNSAT return.\n";
        return 0.0;
    }
    std::string tracecheckCommand = "booleforce-1.3/tracecheck " + working_dir+"/" +invariant_proof+ " -E " + working_dir+"/" +extented_invariant_proof;
    int ret4 = std::system(tracecheckCommand.c_str());
    if (ret4 != 0) {
        std::cerr << "Error: tracecheck execution failed.\n";
        return 0.0;
    }
    string command = "backend/ModSort.py " + working_dir+"/" +extented_invariant_proof+ " > " + working_dir + "/" + fold_proof;
    if (filesystem::exists(working_dir + "/" + fold_proof)) {
        filesystem::remove(working_dir + "/" + fold_proof);
    }
    int ret2 = std::system(command.c_str());
    if (ret2 != 0) {
        std::cerr << "Error: Sort.py execution failed.\n";
        return 0.0;
    }
    string command2 = "backend/Modunfold_proof.py " + working_dir + "/" + fold_proof;
    int ret3 = std::system(command2.c_str());
    if (ret3 != 0) {
        std::cerr << "Error: unfold_proof.py execution failed.\n";
        return 0.0;
    }

    std::cout << "All backend processes completed successfully.\n";
    
    // Verify the proof and record timing
    double verify_time = verify_proof_timing(invariant);
    std::cout << "Proof verification time: " << verify_time << " seconds\n";
    return verify_time;
}

double Dimacs::verify_proof_timing(const string& invariant) {
    string fold_unfold_proof = invariant + ".fold.unfold";
    string proof_file = working_dir + "/" + fold_unfold_proof;
    
    // Check if proof file exists
    if (!filesystem::exists(proof_file)) {
        std::cerr << "Warning: Proof file not found: " << proof_file << std::endl;
        return 0.0;
    }
    
    // Build the Python command (disable verbose for speed)
    string pythonCommand = "python3 verify_resolution_proof.py " + proof_file;
    
    auto timer_start = chrono::high_resolution_clock::now();
    int ret = std::system(pythonCommand.c_str());
    auto timer_end = chrono::high_resolution_clock::now();
    
    double verify_time = chrono::duration<double>(timer_end - timer_start).count();
    
    if (ret != 0) {
        std::cerr << "Warning: Proof verification failed with return code " << ret << std::endl;
        return verify_time;
    }
    
    std::cout << "✓ Proof verification passed\n";
    return verify_time;
}

Dimacs::Dimacs(int nvars, int ncls, vector<vector<int64_t>> clauses,int party, string proof_type) {
    this->nvars = nvars;
    this->ncls = ncls;
    this->clauses = clauses;
    this->filename = proof_type + (party == 1 ? "_Alice_" : "_Bob_")  + ".dimacs";
    this->party = party;

}