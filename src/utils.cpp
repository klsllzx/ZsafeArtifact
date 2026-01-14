#include "utils.h"
#include <map>
#include <fstream>
#include <iostream>
#include "Dimacs.h"
#include "clauseRAM.h"
#include "CAIG.h"
#include "commons.h"
#include "clause.h"
#include <tuple>
#include <stdint.h>
#include <math.h>

void readproof(string filename, int& d, vector<CLS>& clauses, vector<SPT>& supports, vector<PVT>& pivots, int& ncls, int& nres, int& init_ram_size){
    string filepath = working_dir + "/" + filename;
    std::ifstream file(filepath);
    std::string str;
    ncls = 0;
    nres = 0;
    int nonres = 0;
    std::map<int, int> reindex2index;
    while (std::getline(file, str)) {
        istringstream ss(str);
        string word;
        while (ss >> word) {
            int index;
            int reindex;
            if (word == "reindex:"){
                ss >> word;
                reindex = stoi(word);

            }
            if (word == "index:") {
                ss >> word;
                index = stoi(word);
                reindex2index[reindex]=index;
            }
            if (word == "clause:") {
                int nltr  = 0;
                CLS clause;
                ss >> word;
                while (word != "support:") {
                    int i = stoi(word);
                    clause.push_back(i);
                    nltr = nltr + 1;
                    ss >> word;
                }
                if (d < nltr) d = nltr;
                clauses.push_back(clause);
                ncls ++ ;
            }
            if (word == "support:") {
                SPT support;
                ss >> word;
                while (word != "pivot:") {
                    int i = stoi(word); //i is reindex: from 0 -- nonres-1 is original clause
                    int index = reindex2index[i];// map reindex of support to index of support of the original clause
                    if (i - nonres >= 0){
                        support.push_back(i - nonres + init_ram_size); // map index of support to the added ram index ()
                    }else{
                        support.push_back(index-1); // support index follow ram index 0 -- (n - 1)
                    }
                    ss >> word;
                }
                supports.push_back(support);
            }
            if (word == "pivot:") {
                SPT pchain;
                ss >> word;
                while (word != "end:") {
                    int i = stoi(word);
                    pchain.push_back(i);
                    ss >> word;
                }
                if (pchain.size() > 0){
                    assert(pchain.size() == 1);
                    nres = nres + 1;
                }
                else{
                    nonres++; // the number of original clauses
                }
                pivots.push_back(pchain);

            }
            if (word == "DEGREE:"){
                ss >> word;
                d = max(stoi(word),d); //either the degree of the original clause or the degree of the resolution clause
                // cout << "d: " << d << endl;

            }
        }
    }
}


tuple<double, double, double> process_zkunsat(pair<vector<clause>,vector<vector<int64_t>>>& inv ,AAG&aag, string invariant){
    Dimacs dimacs;
    if (invariant == "init_neg_inv") {
        dimacs = Dimacs(aag.header.max_var_index, inv.second.size(), inv.second, party, invariant); 
    }
    // else if (invariant == "inv_neg_p") {
    //     dimacs = Dimacs(aag.header.max_var_index, inv.second.size(), inv.second, party, invariant);
    // }
    else if (invariant == "trans_inv_neg_inv_prime")
    {
        dimacs = Dimacs(aag.header.max_var_index*2, inv.second.size(), inv.second,party,invariant);
    }
    else{
        error("invariant name error");
    }
    if (party == ALICE) {
    cout << "generate dimacs" << endl;
    dimacs.dump_dimacs();//genearte the dimacs and exec z3 for unzat check
    dimacs.sanity_check();
    // dimacs.generate_resolution_proof(invariant); // generate the resolution proof
    }
    int init_ram_size =inv.second.size(); 
    int ncls = 0, nres = 0;
    vector<CLS> clauses;
    vector<SPT> supports;
    vector<PVT> pivots;
    int RES_DEGREE = 0;
    if (party == ALICE) {
        readproof("pre_"+invariant + ".fold.unfold", RES_DEGREE, clauses, supports, pivots, ncls, nres, init_ram_size); //picosat index from 1-n, but we need 0-n-1 in ram access

        io->send_data(&nres, 4);// num of res proof step
        io->send_data(&ncls, 4);// num of all cls
        io->send_data(&RES_DEGREE, 4);// the degree which is the maximal number of the literal in each clause
        // for (int i = 0; i < ncls; i++) {
        //     cout << "clause: ";
        //     for (int j = 0; j < clauses[i].size(); j++) {
        //         cout << clauses[i][j] << " ";
        //     }
        //     cout << "support: ";
        //     for (int j = 0; j < supports[i].size(); j++) {
        //         cout << supports[i][j] << " ";
        //     }
        //     cout << "pivot: ";
        //     for (int j = 0; j < pivots[i].size(); j++) {
        //         cout << pivots[i][j] << " ";
        //     }
        //     cout << endl;
        // }
    } 

    if (party == BOB) {
        io->recv_data(&nres, 4);
        io->recv_data(&ncls, 4);
        io->recv_data(&RES_DEGREE, 4);

        clauses = vector<CLS>(ncls);//fake for bob
        supports = vector<SPT>(ncls);//fake for bob
        pivots = vector<PVT>(ncls);//fake for bob
    }
    double cost_input = 0;
    double cost_resolve = 0;
    double cost_access = 0 ;

    auto timer_0 = chrono::high_resolution_clock::now();
    cout << invariant << "proof size(nres) is: " << nres << endl;
    cout << invariant <<" RAM size is: " << nres + inv.first.size() << endl;
    // bool flag = true;
    // if ((nres > 1500000) | flag) {
    //     cout << "We skip the proof " << endl;
    //     return {cost_input, cost_access, cost_resolve};
    // }
    for (int i = ncls-nres; i < ncls; i++) { //For each clause in the proof 
        vector <uint64_t> literals;
        for (int64_t lit: clauses[i]) {
            uint64_t encoded_lit = plaintext_index_to_encoded_index(lit, aag.header.max_var_index);
            literals.push_back(encoded_lit);
        }
        padding(literals);
        clause c(literals);// ALICE commits the clause and generates the VOLE based commitment, this step should be accomplish by ALICE only
        //ALICE only commmits the proof intermediate value not the pivot information
        inv.first.push_back(c);
    }
    // cout << invariant <<" RAM size is: " << inv.first.size() << endl;
    clauseRAM<BoolIO<NetIO>>* formula = new clauseRAM<BoolIO<NetIO>>(party, INDEX_SZ);
    formula->init(inv.first); // ALICE init the Oblivious RAM , BOB will generate the fake one
    auto timer_1 = chrono::high_resolution_clock::now();
    cost_input = chrono::duration<double>(timer_1 - timer_0).count();




    int proof_ptr = init_ram_size; // add the lemmas from the index of proof_ptr

    // conduct the resulotion proof
    for (int64_t i = ncls - nres; i < ncls; i++) {
        int64_t chain_length = 0L;
        vector<Integer> chain;

        if (party == ALICE) {
            chain_length = supports[i].size();
            io->send_data(&chain_length, 8);
        }else{
            io->recv_data(&chain_length, 8);
        }

        SPT s = supports[i];
        PVT p = pivots[i];

        if (party == BOB) {//sync the chain_length, fake the s & p for BOB side 
            for (int j = s.size(); j < chain_length; j++) {
                s.push_back(0L);
            }
            for(int j = p.size(); j < chain_length-1; j++){
                p.push_back(0L);
            }
        }

        assert(s.size() ==p.size()+1);
        assert(p.size() == 1);
        for (int64_t index: s) {
            chain.push_back(Integer(INDEX_SZ, index, ALICE));
        }


        bool last_clause = (proof_ptr == (init_ram_size + nres - 1)); // the last clause is empt
        uint64_t  pivot = plaintext_index_to_encoded_index(p[0], aag.header.max_var_index);
        // cout << "pivot: " << pivot << endl;
        auto cost = check_chain(chain, pivot, proof_ptr, formula, last_clause);
        cost_resolve = cost_resolve + cost.second;
        cost_access = cost_access + cost.first;
        proof_ptr ++;
    }
    auto timer_2 = chrono::high_resolution_clock::now();
    formula->check();
    auto timer_3 = chrono::high_resolution_clock::now();
    cost_access = cost_access + chrono::duration<double>(timer_3 - timer_2).count();
    // delete formula;
    return {cost_input, cost_access,cost_resolve};
}


uint64_t plaintext_index_to_encoded_index(int64_t lit, int max_index){
    uint64_t bound = (abs(lit)-1)/max_index;
    int64_t base = 0 ;
        if (lit > 0){
            base = lit - max_index * bound;
        }
        else{
            base = lit + max_index * bound;
        }
    uint64_t ret = wrap(base,bound);
    return ret;
}

pair<vector<clause>,vector<vector<int64_t>>> commit_clause(vector<vector<int64_t>>& clauses,int max_var_index){
    vector<clause> cls;
    vector<vector<int64_t>> plain_clauses;
    for (const auto & clause : clauses){
        vector<uint64_t> ells;
        for (const auto & ell : clause){
            ells.push_back(plaintext_index_to_encoded_index(ell,max_var_index ));
        }
        padding(ells);
        cls.emplace_back(ells);
        plain_clauses.emplace_back(clause);
    }
    return make_pair(cls,plain_clauses);

}

vector<vector<int64_t>> unroll_cnf_index(vector<vector<int64_t>>& clauses, int offset){
    vector<vector<int64_t>> res;
    for (const auto & clause : clauses){
        vector<int64_t> res_clause;
        for (const auto & ell : clause){
            // cout << "unroll ell: " << ell << " offset: " << offset << endl;
            res_clause.push_back(unroll_cnf_index_by_offset(ell, offset));
            // cout << "unroll result is " << res_clause.back() << endl;
        }
        res.push_back(res_clause);
    }
    return res;
}

pair<vector<clause>, vector<vector<int64_t>>> merge_pairs(const vector<pair<vector<clause>, vector<vector<int64_t>>>> &pairs) {
    vector<clause> merged_clauses;
    vector<vector<int64_t>> merged_plain_clauses;

    for (const auto &p : pairs) {
        merged_clauses.insert(merged_clauses.end(), p.first.begin(), p.first.end());
        merged_plain_clauses.insert(merged_plain_clauses.end(), p.second.begin(), p.second.end());
    }

    return make_pair(merged_clauses, merged_plain_clauses);
}

vector<vector<int64_t>> merge_plain_clauses(const vector<vector<vector<int64_t>>> &cls) {
    vector<vector<int64_t>> merged_plain_clauses;

    for (const auto &cl : cls) {
        merged_plain_clauses.insert(merged_plain_clauses.end(), cl.begin(), cl.end());
    }

    return merged_plain_clauses;
}

void converse_check(vector<clause>& neg_cls, vector<clause>& cls){
    for (size_t i = 0; i < neg_cls.size(); i++){
        neg_cls[i].poly.ConverseCheck(cls[i].poly);
    }
}

void bound_check(vector<clause>& cls, vector<clause>& unroll_cls ){
    for (size_t i = 0; i < cls.size(); i++){
        cls[i].poly.BoundCheck(unroll_cls[i].poly, 1);
    }
}
int find_max_size(const std::vector<int>& nums) {
    if (nums.empty()) {
        return 0;
    }
    int max_val = nums[0];
    for (int num : nums) {
        if (num > max_val) {
            max_val = num;
        }
    }
    return max_val;
}
int find_degree(string file_name){
    string filepath = working_dir + "/" + file_name;
    std::ifstream
    file(filepath);
    std::string str;
    int degree = 0;
    while (std::getline(file, str)) {
        istringstream ss(str);
        string word;
        while (ss >> word) {
            if (word == "DEGREE:") {
                ss >> word;
                degree = stoi(word);
            }
        }
    }
    return degree;
}
int find_proof_length_with_pivot(string file_name) {
    std::string filepath = working_dir + "/" + file_name;
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open file " << filepath << std::endl;
        return -1;
    }

    std::string line;
    int proof_length = 0;

    while (std::getline(file, line)) {
        std::istringstream ss(line);
        std::string word;
        while (ss >> word) {
            if (word == "pivot:") {
                std::string pivot_val;
                if (ss >> pivot_val) {
                    if (pivot_val != "end:") {  // means pivot not empty
                        proof_length++;
                    }
                }
            }
        }
    }
    return proof_length;
}
vector<vector<CWire>> commit_lemmas(const vector<vector<int64_t>>& lemmas) {
    vector<vector<CWire>> c_lemmas;
    for (const auto& lemma : lemmas) {
        vector<CWire> c_lemma;
        for (const auto& lit : lemma) {
            c_lemma.emplace_back(lit);
        }
        c_lemmas.push_back(c_lemma);
    }
    return c_lemmas;
}

uint64_t calculate_k(const vector<vector<int64_t>>& encoded_clause) {
    uint64_t k = 0;
    for (const auto& clause : encoded_clause) {
        k += clause.size();
    }
    return k;
}


// Approximate cheat probability: p ≈ 1 - exp(-(K*M)/N)
double cheat_prob_approx(uint64_t K, uint64_t M, uint64_t N) {
    if (K == 0 || M == 0) return 0.0;
    if (N == 0 || K >= N) return 1.0;

    long double x = ((long double)K * (long double)M) / (long double)N;
    // Use expm1 for better accuracy when x is small: 1 - exp(-x) == -expm1(-x)
    long double p = -expm1l(-x);

    if (p < 0) p = 0;          // numerical guard
    if (p > 1) p = 1;
    return (double)p;
}