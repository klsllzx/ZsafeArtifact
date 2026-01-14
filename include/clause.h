//
// Created by anonymized on 12/7/21.
//

#pragma once


#include "utils.h"
#include "polynomial.h"



class clause {
public:
    polynomial poly;
    vector<uint64_t> literals;
    clause(){
    }


    clause(vector<uint64_t> & ells){
        assert(!(ells.size() > DEGREE));
        this->poly = polynomial(ells);
        this->literals = ells;
    }

    void get_literals(vector<Integer>& lts) const{
        assert(lts.size() == 0);
        for(int i = 0; i < this->literals.size(); i ++){
            lts.push_back(Integer(VAL_SZ, literals[i], ALICE));
        }
    }

    void print() const{
        for (auto ell : this->literals){
            cout << ell << ",";
        }
        cout << endl;
   }
};


inline std::vector<polynomial> witness_generator(clause& a, clause& b, clause& res, uint64_t& pivot) {
    //TODO: 84 84 136 //-84//136  p: -84 np =84
    GF2EX ap, bp, resp;
    GF2EX w0, w1;
    vector<uint64_t> pv{pivot};

    uint64_t  neg_pivot = get_negate(pivot);
    vector<uint64_t> npv{neg_pivot};

    ap = get_GF2EX_with_roots(a.literals);
    bp = get_GF2EX_with_roots(b.literals);
    resp = get_GF2EX_with_roots(res.literals);
    GF2EX pivot_p = get_GF2EX_with_roots(pv);
    GF2EX neg_pivot_p = get_GF2EX_with_roots(npv);

    int party = ostriple->party;
    if (party == ALICE) {
        assert(divide(w0, resp*pivot_p, ap));
        assert(divide(w1, resp*neg_pivot_p, bp));
    }
    polynomial res0, res1;
    GF2EX2polynomial(w0, res0);
    GF2EX2polynomial(w1, res1);
    std::vector<polynomial> r{res0, res1};
    return  r;
}

inline void check_xres(clause& c0, clause& c1, clause cres, uint64_t pivot){
    vector<polynomial> witness = witness_generator(c0, c1, cres, pivot);
    vector<block> zero_coeff{zero_block, zero_block, zero_block};
    vector<uint64_t> pivot_v{pivot};
    vector<uint64_t> neg_pivot_v{get_negate(pivot)};
    /*
    c0 = a b c d
    c1 = -a e f
    cres = b c d e f
    pivot = a / -a
    w[0] = e f
    w[1] = b c d
    */
    polynomial zero_p = polynomial(zero_coeff); // ALICE commits the zero coefficient block and pivot/neg_pivot block
    polynomial pivot_polynomial(pivot_v); // above
    polynomial pivot_neg_polynomial(neg_pivot_v); // above
    vector<polynomial> c0_res {c0.poly, cres.poly };// {a b c d, b c d e f}
    vector<polynomial> c1_res {c1.poly, cres.poly };// {-a e f , b c b e f}
    vector<polynomial> witness_pivot{witness[0], pivot_polynomial};//{e f , a }
    vector<polynomial> witness_neg_pivot{witness[1], pivot_neg_polynomial};//{b c d , -a}
    zero_p.InnerProductEqual(c0_res, witness_pivot);
    zero_p.InnerProductEqual(c1_res, witness_neg_pivot);
    pivot_neg_polynomial.ConverseCheck(pivot_polynomial); 
}


inline clause get_res_f2k(const clause& a,  const clause& b, uint64_t pivot, int ptr){
    uint64_t  npivot  = get_negate(pivot);

    std::vector<uint64_t> altr = a.literals;
    std::vector<uint64_t> bltr = b.literals;
    vector<uint64_t> res_raw;
    std::set<uint64_t> res_l;

    for (auto e: altr) {
        if (e == pivot or e == 0) continue;
            res_l.insert(e);
    }

    for (auto e: bltr) {
        if (e == npivot or e == 0) continue;
        res_l.insert(e);
    }

    for (auto l: res_l) {
        res_raw.push_back(l);
    }

    if (res_raw.size() > DEGREE) {
        cout << res_raw.size() << endl;
        for (auto i : res_raw) cout << i << " ";
        cout << endl;
        cout <<"overflow error!" << endl;
    }
    padding(res_raw);
    assert(res_raw.size() == DEGREE);
    clause c(res_raw);
    return c;
}






