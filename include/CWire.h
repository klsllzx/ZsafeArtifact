#pragma once
#include "polynomial.h"
#include "CClause.h"

class CWire {
    public:
        int64_t value;
        uint64_t bound;
        polynomial value_poly;
        polynomial neg_value_poly;
        uint64_t neg_enc_value;
        uint64_t enc_value;
        int64_t aag_index;
        int64_t base_cnf_index;
        CClause wire_clause;
        CClause neg_wire_clause;
        CWire(){}
        // CWire(int64_t _output);
        CWire(int64_t _value, uint64_t _bound = 0, int64_t _offset = 0);
        CWire unroll(uint64_t _bound,int64_t _offset);
        int64_t aag_index2_cnf_index( int var);
        void prove_Tseytin();
        friend ostream& operator<<(ostream& os, const CWire& wire) {
            os << wire.value;
            return os;
        }
    };