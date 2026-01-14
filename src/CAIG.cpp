#include "CAIG.h"
#include "Dimacs.h"
#include "AAGParser.h"
#include "CWire.h"
#include "CLatch.h"
#include "CAnd.h"
using namespace std;

CAIG::CAIG(const AAG& aag){
    for (const auto & and_gate: aag.ands){
        int64_t out = and_gate.lhs;
        int64_t in1 = and_gate.rhs0;
        int64_t in2 = and_gate.rhs1;
        assert(!((in1 == 0 || in2 == 0) && party == ALICE));
        // we assume hwmcc will not generate a and gate with 0/1 input
        if (in1 == in2 && party == ALICE){
            throw runtime_error("And gate with same input is not complete in hwmcc branch");
            this->ands.emplace_back(out, vector<int64_t>{in1, 1}); 
        }else{
            this->ands.emplace_back(out, vector<int64_t>{in1, in2}); 
        }
    }
    for (const auto & latch_gate: aag.latches){
        int64_t var = latch_gate.var;
        int64_t next = latch_gate.next;
        assert(!(party == ALICE && latch_gate.next == 0));
        int64_t init = latch_gate.init;
        this->latches.emplace_back(var,next,init);   
    }
    vector<CWire> inputs;
    for (const auto &input: aag.inputs){
        this->inputs.emplace_back(input);
    }
    assert(aag.bads.size() == 0);
    vector<CWire> bads;
    for (const auto &bad: aag.bads){
        this->inputs.emplace_back(bad);
    }
    assert(aag.constraints.size() == 0);
    vector<CWire>constraints;
    for(const auto &constraint: aag.constraints){
        this->inputs.emplace_back(constraint);
    }
    vector<CWire> outputs;
    for (const auto & output: aag.outputs){
        this->outputs.emplace_back(output);
    }
    this->header = aag.header;
    this->annotations = aag.annotations;


}

void CAIG::prove_Tseytin(){
    for (auto & and_gate: this->ands){
        and_gate.prove_Tseytin();
    }
}

//II(s) ∧ ¬P(s)

// pair<vector<clause>,vector<vector<int64_t>>> CAIG::get_inv_neg_p_cls(){
    //II(s)
    // vector<clause> clauses;
    // vector<vector<int64_t>> plain_clauses;
    // for (const auto & and_gate: this->ands){
    //     for (const auto & cnf_clause : and_gate.cclauses){
    //         clauses.emplace_back(cnf_clause.poly_clause);
    //         plain_clauses.emplace_back(cnf_clause.plain_clause);
    //     }
    // }
    // clauses.emplace_back(this->invariant.wire_clause.poly_clause);
    // plain_clauses.emplace_back(this->invariant.wire_clause.plain_clause);
    //¬P(s)
    //P(s) = ¬o1 ∧ ¬o2 ∧ ... ∧ ¬on
    //¬P(s) = o1 ∨ o2 ∨ ... ∨ on
    // vector<int64_t> plain_clause;
    // vector<uint64_t> clause;
    // if (this->bads.size() == 0){
    //     for (const auto & wire_output : this->outputs){
    //         clause.emplace_back(wire_output.enc_value);
    //         plain_clause.emplace_back(wire_output.value);
    //     }
    // }else{
    //     for (const auto & wire_bad : this->bads){
    //         clause.emplace_back(wire_bad.enc_value);
    //         plain_clause.emplace_back(wire_bad.value);
    //     }
    // }
    // clauses.emplace_back(clause);
    // plain_clauses.emplace_back(plain_clause);

//     return make_pair(clauses,plain_clauses);
// }
//T(s,s') ∧ II(s) ∧ ¬II(s') ( T(s,s') ∧ II(s) => II(s') )
// pair<vector<clause>,vector<vector<int64_t>>> CAIG::get_trans_inv_neg_inv_prime_cls(int64_t interval){
//     vector<clause> clauses;
//     vector<vector<int64_t>> plain_clauses;
//     //II(s)
//     for (const auto & and_gate: this->ands){
//         for (const auto & cnf_clause : and_gate.cclauses){
//             clauses.emplace_back(cnf_clause.poly_clause);
//             plain_clauses.emplace_back(cnf_clause.plain_clause);
            
//         }
//     }
//     // clauses.emplace_back(this->invariant.wire_clause.poly_clause);
//     // plain_clauses.emplace_back(this->invariant.wire_clause.plain_clause);
//     //T(s,s')
    
//     for(auto & latch : this->latches){
//         vector<CClause>  cclauses= latch.unroll(1,interval);
//         for (const auto & cnf_clause : cclauses){
//             clauses.emplace_back(cnf_clause.poly_clause);
//             plain_clauses.emplace_back(cnf_clause.plain_clause);
//         }
//     }
    
//     // //¬II(s')
//     for (auto & and_gate: this->ands){
//         CAnd unroll_and_gate=and_gate.unroll(1,interval);
//         for (const auto & cnf_clause : unroll_and_gate.cclauses){
//             clauses.emplace_back(cnf_clause.poly_clause);
//             plain_clauses.emplace_back(cnf_clause.plain_clause);
//         }
//     }
//     // CWire unroll_invariant = this->invariant.unroll(1,interval);
//     // clauses.emplace_back(unroll_invariant.neg_wire_clause.poly_clause);
//     // plain_clauses.emplace_back(unroll_invariant.neg_wire_clause.plain_clause);


//     return make_pair(clauses,plain_clauses);
// }
// //Init(s) ∧ ¬II(s) ( Init(s) => II(s) ) 
// pair<vector<clause>,vector<vector<int64_t>>>CAIG::get_init_neg_inv_cls(){
//     vector<clause> clauses;
//     vector<vector<int64_t>> plain_clauses;
//     for (const auto & and_gate: this->ands){
//         for (const auto & cnf_clause : and_gate.cclauses){
//             clauses.emplace_back(cnf_clause.poly_clause);
//             plain_clauses.emplace_back(cnf_clause.plain_clause);
//         }
//     }
//     // clauses.emplace_back(this->invariant.neg_wire_clause.poly_clause);
//     // plain_clauses.emplace_back(this->invariant.neg_wire_clause.plain_clause);

//     for(const auto & latch : this->latches){
//         if (latch.init_value== 0){
//             clauses.emplace_back(latch.var.neg_wire_clause.poly_clause);
//             plain_clauses.emplace_back(latch.var.neg_wire_clause.plain_clause);
//         }
//         else{
//             clauses.emplace_back(latch.var.wire_clause.poly_clause);
//             plain_clauses.emplace_back(latch.var.wire_clause.plain_clause);
//         }
//     }

//     return make_pair(clauses,plain_clauses);
// }
pair<vector<clause>,vector<vector<int64_t>>>CAIG::get_design_ands(){
    vector<clause> clauses;
    vector<vector<int64_t>> plain_clauses;
    for (const auto & and_gate: this->ands){
        for (const auto & cnf_clause : and_gate.cclauses){
            clauses.emplace_back(cnf_clause.poly_clause);
            plain_clauses.emplace_back(cnf_clause.plain_clause);
        }
    }
    return make_pair(clauses,plain_clauses);
}

pair<vector<clause>,vector<vector<int64_t>>>CAIG::get_unroll_design_ands(int64_t interval){
    vector<clause> clauses;
    vector<vector<int64_t>> plain_clauses;
    for (auto & and_gate: this->ands){
        CAnd unroll_and_gate=and_gate.unroll(1,interval);
        for (const auto & cnf_clause : unroll_and_gate.cclauses){
            clauses.emplace_back(cnf_clause.poly_clause);
            plain_clauses.emplace_back(cnf_clause.plain_clause);
        }
    }
    return make_pair(clauses,plain_clauses);

}

pair<vector<clause>,vector<vector<int64_t>>>CAIG::get_design_trans(int64_t interval){
    vector<clause> clauses;
    vector<vector<int64_t>> plain_clauses;
   
    for(auto & latch : this->latches){
        vector<CClause>  cclauses= latch.unroll(1,interval);
        for (const auto & cnf_clause : cclauses){
            clauses.emplace_back(cnf_clause.poly_clause);
            plain_clauses.emplace_back(cnf_clause.plain_clause);
        }
    } 

    return make_pair(clauses,plain_clauses); 
}
pair<vector<clause>,vector<vector<int64_t>>>CAIG::get_design_inits(){
    vector<clause> clauses;
    vector<vector<int64_t>> plain_clauses;
    for(const auto & latch : this->latches){
        if (latch.init_value== 0){
            clauses.emplace_back(latch.var.neg_wire_clause.poly_clause);
            plain_clauses.emplace_back(latch.var.neg_wire_clause.plain_clause);
        }
        else{
            clauses.emplace_back(latch.var.wire_clause.poly_clause);
            plain_clauses.emplace_back(latch.var.wire_clause.plain_clause);
        }
    }

    return make_pair(clauses,plain_clauses);

} 

/*
void CAIG::get_and_map(){
    for (const auto& and_gate: this->ands){
        this->and_map.emplace(and_gate.output, and_gate);
    }
}
*/
void CAIG::merge_property(AAG & aag){
    this->header.max_var_index = aag.header.max_var_index;
    this->header.inputs = aag.header.inputs;
    this->header.latches = aag.header.latches;
    this->header.bads = aag.header.outputs;
    this->header.ands = aag.header.ands;
    for (const auto & and_gate: aag.ands){
        int64_t out = and_gate.lhs;
        int64_t in1 = and_gate.rhs0;
        int64_t in2 = and_gate.rhs1;
        if (in1 == in2){
            this->ands.emplace_back(out, vector<int64_t>{in1, 1});
        }else{
            this->ands.emplace_back(out, vector<int64_t>{in1, in2});   
        }
    }
    for (const auto & latch_gate: aag.latches){
        int64_t var = latch_gate.var;

        int64_t next = latch_gate.next;
        int64_t init =latch_gate.init;
        this->latches.emplace_back(var,next,init);   
    }
    for (const auto &input: aag.inputs){
        this->inputs.emplace_back(input);
    }
    this->outputs.clear();
    for (const auto & bad: aag.bads){
        this->bads.emplace_back(bad);
    }
}

void CAIG::merge_lemmas(const vector<vector<int64_t>>& lemmas){
    int max_var_index = this->header.max_var_index;
    int nands = this->header.ands;
    // build the and gates for the lemmas
    for (const auto & clause : lemmas){
        int64_t output = ++max_var_index;
        vector<int64_t> lemma_gate_inputs;
        for (const auto & input : clause){
            lemma_gate_inputs.emplace_back(negate_aag_index(input));
        }
        this->ands.emplace_back(2*output, lemma_gate_inputs);
        nands++;
    }
    //merge the output for all the lemmas and safety output
    vector<int64_t> root_gate_inputs;
    for (int i =this->header.max_var_index+1; i <= max_var_index; i++){
        root_gate_inputs.emplace_back(2*i+1);
    }
    if (this->bads.size()==0){
        for (const auto & output_wire : this->outputs){ 
            root_gate_inputs.emplace_back(negate_aag_index(output_wire.aag_index));
            nands++;
        }
    }
    else{
        for (const auto & bad_wire : this->bads){
            root_gate_inputs.emplace_back(negate_aag_index(bad_wire.aag_index));
            nands++;
        }
    }
    this->ands.emplace_back(2*(++max_var_index), root_gate_inputs);

    this->header.max_var_index = max_var_index;
    this->invariant = CWire(2*max_var_index);
    this->header.ands = nands;

}








int64_t negate_aag_index(int64_t aag_index){
    if (aag_index % 2 == 0){
        return aag_index + 1;
    }else{
        return aag_index - 1;
    }
}
