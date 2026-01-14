#include "CWire.h"
#include "polynomial.h"
#include "CClause.h"

CWire::CWire(int64_t _aag_index, uint64_t _bound , int64_t _offset){
    /*
    input aag_index != 0/1
    output aag_index != 0/1
    latch aag_index ==1 handle by unroll
    and aag_index == 1 handle by CAnd

    */
    assert(!(_aag_index == 0 && party == ALICE));
    this->aag_index = _aag_index;
    this->base_cnf_index = aag_index2_cnf_index(this->aag_index);
    this->bound = _bound;
    this->value = unroll_cnf_index_by_offset(this->base_cnf_index, _offset);
    this->enc_value = wrap(this->base_cnf_index, _bound);
    this->neg_enc_value = get_negate(this->enc_value);
  
    vector<uint64_t> wire_clause{this->enc_value}; 
    padding(wire_clause);
    this->wire_clause = CClause(clause(wire_clause), vector<int64_t>{this->value});
    vector<uint64_t> neg_wire_clause{this->neg_enc_value};
    padding(neg_wire_clause);
    this->neg_wire_clause = CClause(clause(neg_wire_clause), vector<int64_t>{-this->value});

    this->value_poly = this->wire_clause.poly_clause.poly;
    this->neg_value_poly = this->neg_wire_clause.poly_clause.poly;
    this->prove_Tseytin();

   
}

void CWire::prove_Tseytin(){
    this->neg_value_poly.ConverseCheck(this->value_poly);
}

CWire CWire::unroll(uint64_t bound,int64_t interval) {
    assert(interval * bound  < ( 1LL << 20 ) ); // avoid collision
    CWire unroll_wire(this->aag_index, bound, bound*interval);
    this->value_poly.BoundCheck(unroll_wire.value_poly, bound);
    this->neg_value_poly.BoundCheck(unroll_wire.neg_value_poly, bound);
    return unroll_wire;
}


int64_t CWire::aag_index2_cnf_index( int var){
    int64_t index = var;
    if (index % 2 == 0){
        return index/2;
    }else{
        return -(index-1)/2;
    }
}
