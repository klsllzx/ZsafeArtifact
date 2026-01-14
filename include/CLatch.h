#pragma once
#include <iostream>
#include "CClause.h"
#include "polynomial.h"
#include "CWire.h"

class CLatch {
    public:
        CWire var;
        CWire next;
        int64_t init_value;
    
        vector<CClause> unroll(uint64_t _bound,int64_t _offset);
        CLatch(int64_t _var, int64_t _next, int64_t _init);
        void prove_Tseytin();
        friend ostream& operator<<(ostream& os, const CLatch& latch) {
            os << latch.var << " " << latch.next << " " << latch.init_value;
            return os;
        }
    };
    