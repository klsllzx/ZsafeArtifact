#pragma once
#include <iostream>
#include <vector>
#include <fstream>
#include <string>
using namespace std;

class Dimacs {
    public:
    int nvars;
    int ncls;
    string filename;
    vector<vector<int64_t>> clauses;
    int party;
    Dimacs(){}
    Dimacs(int nvars, int ncls, vector<vector<int64_t>> clauses,int party, string proof_type);
    friend ostream& operator<<(ostream& os, const Dimacs& dimacs) {
        os << "p cnf " << dimacs.nvars << " " << dimacs.ncls << "\n";
        for (size_t i = 0; i < dimacs.clauses.size(); ++i) {
            for (int64_t lit : dimacs.clauses[i]) {
                os << lit << " ";
            }
            os << "0";  // End clause with '0'
    
            if (i != dimacs.clauses.size() - 1) {  
                os << "\n";  // Append newline only if it's NOT the last clause
            }
        }
        return os;
    }
    void dump_dimacs();
    double sanity_check();
    double generate_resolution_proof(const string& invariant);
    double verify_proof_timing(const string& invariant);
};