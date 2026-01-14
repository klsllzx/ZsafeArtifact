#pragma once
#include <iostream>
#include <vector>
#include "polynomial.h"
#include "CClause.h"
#include "CWire.h"
using namespace std;
class CAnd {
    public:
        uint64_t bound;
        CWire output;
        vector<CWire> inputs;    
        vector<CClause> cclauses;
    
    
    
        // CAnd(int64_t _output, vector<int64_t> _inputs);
        CAnd(int64_t _output, vector<int64_t> _inputs, uint64_t _bound = 0, int64_t _offset = 0);
        CAnd unroll( uint64_t bound, int64_t offset);
        void prove_Tseytin();
        friend ostream& operator<<(ostream& os, const CAnd& andGate) {
            os<<andGate.output<<" ";
            for (const auto& input : andGate.inputs) os << input << " ";
            return os;
        }
    };
    