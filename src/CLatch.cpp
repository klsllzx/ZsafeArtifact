#include "CLatch.h"
#include <iostream>
#include "CClause.h"
#include "polynomial.h"
#include "CWire.h"
CLatch::CLatch(int64_t _var, int64_t _next, int64_t _init){
    this->var = CWire(_var);
    this->next = CWire(_next);
    this->init_value = _init;


}

vector<CClause> CLatch::unroll(uint64_t bound, int64_t interval){
    // vector<clause> clauses;
    // vector<vector<int64_t>> plain_clauses;
    CWire var = CWire(this->var.aag_index, bound, bound * interval);
    this->var.value_poly.BoundCheck(var.value_poly, bound);
    CWire next = CWire(this->next.aag_index,bound-1, (bound-1) * interval);
    this->next.value_poly.BoundCheck(next.value_poly, bound-1);
    vector<CClause> cclauses;
    assert(!(this->next.aag_index == 0 && party == ALICE));
    if (this->next.aag_index == 1){
        // cout << "introduce tautology issue" << endl;
        // yosys generated aiger won't have 1 as input, would violate asser when 0 as input 
        // we still use tautology encoding scheme for corner case
        //hwmcc will not have this kind of issue so we don't need alignment
        vector<uint64_t> tautology {var.neg_enc_value, var.enc_value};
        vector<uint64_t> unit_var_enc {var.enc_value};
        padding(tautology);
        cclauses.emplace_back(tautology,vector<int64_t>{-var.value, var.value});// dummy clause
        cclauses[0].poly_clause.poly.ProductEqual(var.neg_value_poly,var.value_poly);// dummy clause
        padding(unit_var_enc);
        cclauses.emplace_back(unit_var_enc,vector<int64_t>{var.value});
        vector<polynomial> true_p{var.value_poly};
        cclauses[1].poly_clause.poly.ProductEqual(true_p);

    }else{
        vector<uint64_t> var_neg_next {var.enc_value, next.neg_enc_value};
        vector<uint64_t> neg_var_next {var.neg_enc_value, next.enc_value};
        padding(neg_var_next);
        cclauses.emplace_back(neg_var_next,vector<int64_t>{-var.value, next.value});
        cclauses[0].poly_clause.poly.ProductEqual(var.neg_value_poly, next.value_poly);
        padding(var_neg_next);
        cclauses.emplace_back(var_neg_next,vector<int64_t>{var.value, -next.value});
        cclauses[1].poly_clause.poly.ProductEqual(var.value_poly, next.neg_value_poly);
    }
    // vector<uint64_t> var_neg_next {var.enc_value, next.neg_enc_value};
    // vector<uint64_t> neg_var_next {var.neg_enc_value, next.enc_value};
    // cclauses.emplace_back(neg_var_next,vector<int64_t>{-var.value, next.value});
    // cclauses[0].poly_clause.poly.ProductEqual(var.neg_value_poly, next.value_poly);
    // cclauses.emplace_back(var_neg_next,vector<int64_t>{var.value, -next.value});
    // cclauses[1].poly_clause.poly.ProductEqual(var.value_poly, next.neg_value_poly);
    
    return cclauses;

}
