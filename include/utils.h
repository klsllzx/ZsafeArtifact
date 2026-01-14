#pragma once
#include "commons.h"
#include <tuple>
class CWire;
class clause;
class CAIG;
class AAG;
const block one_block = makeBlock(0, 1);

pair<vector<clause>, vector<vector<int64_t>>> merge_pairs(const vector<pair<vector<clause>, vector<vector<int64_t>>>> &pairs);
inline GaloisFieldPacking gp;
inline int64_t unroll_cnf_index_by_offset(int64_t var, int64_t offset){
    assert(!(var == 0 && party == ALICE));
    if (var > 0){
        return var + offset;
    }else if (var < 0){
        return var - offset;
    }else{
        return 0;
    }
}

// inline uint64_t wrap(int64_t input){
//     uint64_t  res = 0UL;
//     if(input >  0) {
//         res = (uint64_t) input | 1UL<<(VAL_SZ-2);
//         res = res | 1UL<<(VAL_SZ-1);
//     }
//     if(input <  0) {
//         res = (uint64_t)(-input);
//         res = res | 1UL<<(VAL_SZ-1);
//     }
//     return  res;
// }
inline uint64_t  get_negate(uint64_t encode){
    if (encode == 0) return encode;
    return constant^encode;
}
inline void fill_data_and_mac(block& d, block& m){
    if (data_mac_pointer == svole->param.n){
        svole->extend_inplace(pdata, pmac, svole->param.n);
        data_mac_pointer = 0;
    }
    d = pdata[data_mac_pointer];
    m = pmac[data_mac_pointer];
    data_mac_pointer = data_mac_pointer + 1;

}

inline uint64_t wrap(int64_t input, uint64_t bound = 0){ //bound start from 0... 01 ... 10
    uint64_t  res = 0UL;
    if(input >  0) {
        res = (uint64_t) input | 1UL<<(VAL_SZ-2);
        res = res | 1UL<<(VAL_SZ-1);
        res = res | (bound << BOUND_SZ);
    }
    if(input <  0) {
        res = (uint64_t)(-input);
        res = res | 1UL<<(VAL_SZ-1);
        res = res | (bound << BOUND_SZ);
    }
    return  res;
}
/*
 * conversion from block to Galois field element of size 128
 * */

inline void block2GF(GF2E& res, const block a ){
    GF2X raw;
    //  cout <<(a) << endl;
    auto low = _mm_extract_epi64(a, 0);
    auto high = _mm_extract_epi64(a, 1);
    // cout << low << endl;
    //cout << high << endl;

    raw.SetMaxLength(128);
    for(int i = 0; i < 64; i++){
        SetCoeff(raw, long(i), (1 &(low >> (i))));
        SetCoeff(raw, long(i+64), (1 &(high >> (i))));
    }
    res._GF2E__rep = raw;
}

inline __uint128_t get_128uint_from_uint64(uint64_t value) {
    return (((__uint128_t)value)) ;
}


inline void check_zero_MAC(block MAC, int end = 0) {
    static Hash hash;
    hash.put(&MAC, sizeof(block));
    if (end == 1){
        BoolIO<NetIO>* io = ostriple->io;
        int party = ostriple->party;
        char dig[Hash::DIGEST_SIZE];
        hash.digest(dig);

        if(party == ALICE) {
            io->send_data(dig, sizeof(dig));
        } else {
            char receive[Hash::DIGEST_SIZE];
            io->recv_data(receive, sizeof(receive));
            if (memcmp(receive, dig, sizeof(dig))!=0) {
                error("check_zero failed!\n");
            }else {
                cout << "check_zero succeed!!!" << endl;
            }
        }
        return;
    }

}

/*
 * multiply a committed value x by cst; mac of x is m;
 * val = m * cst;
 * mac is the mac of val;
 */

inline void multiply_const(block &val, block &mac,
                           const block& x, const block& m, const block& cst, int party) {
                            
    // cout << "=====before ==== \n";
    // cout << (cst) << endl; 
    //  cout << (x) << endl;     
    // cout << (val) << endl;                       
    if(party == ALICE) {
        gfmul(x, cst, &val);//   cout << mac << endl;
    }
    gfmul(m, cst, &mac);
    // cout << "====after ===== \n";
    // cout << (cst) << endl; 
    // cout << (x) << endl;     
    // cout << (val) << endl; 
 }

/*
 * compute addition of vala and valb;
 * valc = vala + valb; maca is mac of a, macb is mac of b;
 * macc = mac(valc)
 */
inline void compute_xor(block &valc, block &macc,
                        const block vala, const block maca, const block valb, const block macb){
    valc = vala ^ valb;
    macc = maca ^ macb;
}

/*
 * padding a vector of int64 to the size of degree
 * used when prover input a clause
 */
inline void padding(vector<uint64_t>& input){
    for (int i = input.size() ; i < DEGREE; i ++){
        input.push_back(0UL);
    }
}
inline GF2EX get_GF2EX_with_roots(vector<uint64_t>& roots){
    GF2EX res, tmp;
    SetCoeff(res, 0); // res = 1
    for (auto r : roots){
        tmp = GF2EX();
        GF2E coefficient, constant;
        if (r == 0){
            block2GF(coefficient, zero_block);
            block2GF(constant, one_block);
            SetCoeff(tmp, 0, constant);
            SetCoeff(tmp, 1, coefficient);
        }else{
            block2GF(constant, (block)get_128uint_from_uint64(r));
            block2GF(coefficient, one_block);
            SetCoeff(tmp, 0, constant);
            SetCoeff(tmp, 1, coefficient);
        }
        res = tmp * res;
    }
    return res;
}

typedef vector<int64_t> CLS;
typedef vector<int64_t> SPT;
typedef vector<int64_t> PVT;


void readproof(string filename, int& d, vector<CLS>& clauses, vector<SPT>& supports, vector<PVT>& pivots, int& ncls, int& nres, int& init_ram_size);
tuple<double, double, double> process_zkunsat(pair<vector<clause>,vector<vector<int64_t>>>& inv ,AAG&aag, string invariant);
uint64_t plaintext_index_to_encoded_index(int64_t lit, int max_index);
pair<vector<clause>,vector<vector<int64_t>>> commit_clause(vector<vector<int64_t>>& clauses,int max_var_index);
vector<vector<int64_t>> unroll_cnf_index(vector<vector<int64_t>>& clauses, int max_var_index); 
void converse_check(vector<clause>& neg_cls, vector<clause>& cls);
void bound_check(vector<clause>& cls, vector<clause>& unroll_cls );
vector<vector<int64_t>> merge_plain_clauses(const vector<vector<vector<int64_t>>> &cls);
int find_degree(string file_name);
int find_max_size(const vector<int>& nums);
vector<vector<CWire>> commit_lemmas(const vector<vector<int64_t>>& lemmas);
int find_proof_length_with_pivot(string file_name);
uint64_t calculate_k(const vector<vector<int64_t>>& encoded_clause); 
double cheat_prob_approx(uint64_t K, uint64_t M, uint64_t N);
// pair<vector<clause>, vector<vector<int64_t>>> commit_lemmas_ands(const vector<vector<int64_t>>& lemmas, int old_max_index,int64_t bad_lit);