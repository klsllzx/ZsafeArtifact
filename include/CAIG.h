#pragma once
#include "Dimacs.h"
#include "AAGParser.h"
#include "CWire.h"
#include "CLatch.h"
#include "CAnd.h"
using namespace std;
class CAIG {
public:
    Header header;
    vector<CWire> inputs;
    vector<CLatch> latches;
    vector<CWire> outputs;
    vector<CWire> bads;
    vector<CWire> constraints;
    vector<CAnd> ands;
    vector<std::string> annotations;
    // unordered_map<int64_t, CAnd> and_map;
    CWire invariant;
    
    CAIG() {}
    CAIG(const AAG& aag);
    void prove_Tseytin();
    
    friend ostream& operator<<(ostream& os, const CAIG& cnf) {
        os << cnf.header << std::endl;
        for (const auto& input : cnf.inputs) os << input << std::endl;
        for (const auto& latch : cnf.latches) os << latch << std::endl;
        for (const auto& outputgate : cnf.outputs) os << outputgate << std::endl;
        for (const auto& bad: cnf.bads) os << bad << std::endl;
        for (const auto& constraint: cnf.constraints) os << constraint << std::endl;
        for (const auto& andgate : cnf.ands) os << andgate << std::endl;
        for (const auto& ann : cnf.annotations) os << ann << std::endl;
        return os;
    } 
    // void get_and_map();
    void merge_lemmas(const std::vector<std::vector<int64_t>>& inv);
    void merge_property(AAG & aag);

    // pair<vector<clause>,vector<vector<int64_t>>> get_inv_neg_p_cls();
    // pair<vector<clause>,vector<vector<int64_t>>> get_trans_inv_neg_inv_prime_cls(int64_t interval);
    // pair<vector<clause>,vector<vector<int64_t>>> get_init_neg_inv_cls();
    pair<vector<clause>,vector<vector<int64_t>>> get_design_inits();
    pair<vector<clause>,vector<vector<int64_t>>> get_design_ands();
    pair<vector<clause>,vector<vector<int64_t>>> get_unroll_design_ands(int64_t interval);
    pair<vector<clause>,vector<vector<int64_t>>> get_design_trans(int64_t interval);
};

int64_t negate_aag_index(int64_t aag_index);