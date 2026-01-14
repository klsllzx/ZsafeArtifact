//
// Created by anonymized on 12/7/21.
//
#pragma once
#include "utils.h"
#include "commons.h"

class polynomial {
public:
    vector <block> coefficient;
    vector <block> mcoefficient;
    polynomial(){
    }
    polynomial(vector<block> coefficient);
    polynomial(vector<uint64_t> roots);
    void Evaluate(block &res, block &mres, block &input) const ;
    void Equal(const polynomial& lfh) const;
    void InnerProductEqual(vector<polynomial>& p1, vector<polynomial>& p2);
    void ProductEqual(polynomial& p1, polynomial& p2);
    void ConverseCheck(polynomial& lhs);
    void ProductEqual(polynomial& p1, polynomial &p2, polynomial &p3) ;
    void ProductEqual(vector<polynomial>& p);
    void BoundCheck(polynomial & lhs, uint64_t bound)const;
    void print() {
        for (block b: coefficient) {
            cout << "[" << (b) << "]";
        }
        cout << endl;
    }
    friend ostream& operator<<(ostream& os, const polynomial& poly) {
        for (block b: poly.coefficient) {
            os << "[" << (b) << "]";
        }
        return os;
    }
};
inline void GF2EX2polynomial(GF2EX& a, polynomial& b){

    long d = deg(a);
    assert(!(d > DEGREE));
    std::vector<block> coeff;
    for (long i = 0; i < DEGREE; i ++){
        GF2E c = NTL::coeff(a, i);
        GF2X raw = c._GF2E__rep;
        block tmp = zero_block;
        for(int i = 0; i < 128; i++){
            if (IsOne(NTL::coeff(raw, i)))
                tmp = set_bit(tmp, i);
        }
        coeff.push_back(tmp);
    }
    b = polynomial(coeff);
}



