#pragma once
#include <iostream>
#include <unordered_map>
#include <set>
#include <vector>
#include <string>

using namespace std;
class clause;
class CWire;
class Header {
public:
    int max_var_index;
    int inputs;
    int latches;
    int outputs;
    int ands;
    int bads;
    int constraints;
    Header() {}
    Header(int maxIdx, int nIn, int nLatch, int nOut, int nAnd, int nBad, int nConstraint)
        : max_var_index(maxIdx), inputs(nIn), latches(nLatch), outputs(nOut), ands(nAnd), bads(nBad),constraints(nConstraint) {}
    
    friend ostream& operator<<(ostream& os, const Header& header) {
        os << "aag " << header.max_var_index << " " <<header.inputs << " "<<header.latches<<" "<<header.outputs<<" "<<header.ands<<" "<<header.bads<<" "<<header.constraints;
        return os;
    }
};

class AAGLatch {
public:
    int var;
    int next;
    int init;

    AAGLatch(int _var, int _next, int _init = 0)
        : var(_var), next(_next), init(_init) {}

    friend ostream& operator<<(ostream& os, const AAGLatch& latch) {
        os << latch.var << " " << latch.next << " " << latch.init;
        return os;
    }
};

class AAGAnd {
public:
    int lhs;
    int rhs0;
    int rhs1;

    AAGAnd(int _lhs, int _rhs0, int _rhs1)
        : lhs(_lhs), rhs0(_rhs0), rhs1(_rhs1) {}

    friend ostream& operator<<(ostream& os, const AAGAnd& andGate) {
        os << andGate.lhs << " " << andGate.rhs0 << " " << andGate.rhs1;
        return os;
    }
};

class AAG {
public:
    Header header;
    vector<int> inputs;
    vector<AAGLatch> latches;
    vector<int> outputs;
    vector<int> bads;
    vector<int> constraints;
    vector<AAGAnd> ands;
    vector<string> annotations;
    int invariant_index;

    AAG(Header _header, vector<int> _inputs, vector<AAGLatch> _latches,
        vector<int> _outputs,vector<int> _bads, vector<int> _constraints, vector<AAGAnd> _ands, vector<string> _annotations)
        : header(_header), inputs(_inputs), latches(_latches),
          outputs(_outputs), bads(_bads), constraints(_constraints), ands(_ands), annotations(_annotations) {}
    AAG merge_aag(const AAG& property_aag);
    void save_to_file(const string& filename);
    void save_to_file_without_annotation(const string& filename);//FOR ABC
    void save_to_file_without_bad_state_constraint(const string& filename);//FOR MCHYPER
    vector<vector<int64_t>> generate_init_clause();// For property aag
    vector<vector<int64_t>> generate_and_clause();
    // vector<vector<int64_t>> generate_lemmas_clause(const vector<vector<int64_t>>& lemmas);
    vector<vector<int64_t>> generate_neg_inv_clause();
    vector<vector<int64_t>> generate_inv_clause();
    vector<vector<int64_t>> generate_neg_p_clause();
    vector<vector<int64_t>> generate_trans_clause();
    vector<vector<int64_t>> generate_constraint_clause();
    vector<vector<int64_t>> generate_neg_inv_or_neg_p_clause();
    vector<vector<int64_t>> generate_inv_and_p_clause();
    vector<vector<int64_t>> generate_lemmas_clause(const vector<vector<int64_t>>& lemmas,int& max_var_index);
    pair<vector<vector<int64_t>>,int64_t>generate_balanced_or(const vector<int64_t>& lemma, int& max_index,int width);
    pair<vector<vector<int64_t>>, int64_t>generate_balanced_and(const vector<int64_t>& cube, int& max_index,int width);

    vector<int> ger_var_map();
    AAG() {}
    AAG(Header _header);
    friend ostream& operator<<(ostream& os, const AAG& aag) {
        os << aag.header << endl;
        for (const auto& input : aag.inputs) os << input << endl;
        for (const auto& latch : aag.latches) os << latch << endl;
        for (const auto& outputgate : aag.outputs) os << outputgate << endl;
        for (const auto& bad: aag.bads) os << bad << endl;
        for (const auto& constraint: aag.constraints) os << constraint << endl;
        for (const auto& andgate : aag.ands) os << andgate << endl;
        for (const auto& ann : aag.annotations) os << ann << endl;
        return os;
    }

          
};
int64_t aag_index2_cnf_index(int var);
int64_t unroll_lit_index_by_offset(int64_t var, int64_t offset);
AAG parse_aag(const string& fileName);
AAG parse_property_aag(const string& fileName);

class AAGLiteral {
public:
    std::set<string> lit_type;
    std::set<string> name;
    AAGLiteral() {}
    AAGLiteral(const string& type, const string& signal_name, int sig_index) {
        lit_type.insert(type);
        name.insert(signal_name + "[" + to_string(sig_index) + "]");
    }

    void update(const AAGLiteral& lit) {
        lit_type.insert(lit.lit_type.begin(), lit.lit_type.end());
        name.insert(lit.name.begin(), lit.name.end());
    }

    friend ostream& operator<<(ostream& os, const AAGLiteral& lit) {
        os << "type: {";
        for (const auto& type : lit.lit_type) os << type << " ";
        os << "} signal: {";
        for (const auto& n : lit.name) os << n << " ";
        os << "}";
        return os;
    }
};

unordered_map<int, AAGLiteral> parse_vmap(const string& symbols, const AAG& aag);
vector<clause> generate_lemmas_clause_zkp(const vector<vector<CWire>>& lemmas,int& max_var_index);
pair<vector<clause>,CWire>generate_balanced_or_zkp(const vector<CWire>& lemma, int& max_index,int width);
pair<vector<clause>, CWire>generate_balanced_and_zkp(const vector<CWire>& cube, int& max_index,int width);

