#include "AAGParser.h"
#include <iostream>
#include <fstream>
#include <regex>
#include <unordered_map>
#include <set>
#include <vector>
#include <string>
#include "commons.h"
#include "CWire.h"

AAG parse_aag(const string& filepath) {
    ifstream file(filepath);
    if (!file) {
        throw runtime_error("Error opening file: " + filepath);
    }

    regex HEADER_PATTERN(R"(aag (\d+) (\d+) (\d+) (\d+) (\d+)(?: (\d+))?(?: (\d+))?)");
    regex IO_PATTERN(R"((\d+))");
    regex LATCH_PATTERN(R"((\d+) (\d+)(?: (\d+))?)");
    regex AND_PATTERN(R"((\d+) (\d+) (\d+))");
    regex ANNOTATION_PATTERN(R"((\S+ \S+))");

    string line;
    vector<string> annotations;
    vector<int> inputs, outputs, bads, constraints;
    vector<AAGLatch> latches;
    vector<AAGAnd> ands;

    if (!getline(file, line)) {
        throw runtime_error("File is empty");
    }

    smatch match;
    if (!regex_match(line, match, HEADER_PATTERN)) {
        throw runtime_error("Parsing Error: Invalid AAG header");
    }
    int bad_num;
    int constraint_num;
    if (match[6].matched){
        bad_num = stoi(match[6].str());
    }else{
        bad_num = 0; 
    }
    if (match[7].matched){
        constraint_num = stoi(match[7].str());
    }
    else{
        constraint_num = 0;
    }

    Header header(stoi(match[1]), stoi(match[2]), stoi(match[3]), stoi(match[4]), stoi(match[5]), bad_num, constraint_num);
    int input_num = header.inputs, output_num = header.outputs, latch_num = header.latches, and_num = header.ands; bad_num = header.bads; constraint_num = header.constraints;
    assert(bad_num == 0 && constraint_num == 0);
    while (getline(file, line)) {
        if (input_num > 0 && regex_match(line, match, IO_PATTERN)) {
            inputs.push_back(stoi(match[1]));
            --input_num;
        } else if (latch_num > 0 && regex_match(line, match, LATCH_PATTERN)) {
            int var = stoi(match[1]);
            int next = stoi(match[2]);
            int init = 0;
            if (match[3].matched){
                init = (stoi(match[3].str()) == 1) ? 1 : 0;  // except 1 , we set undefined to 0
            }
            latches.emplace_back(var, next, init);
            --latch_num;
        } else if (output_num > 0 && regex_match(line, match, IO_PATTERN)) {
            outputs.push_back(stoi(match[1]));
            --output_num;
        }else if (bad_num > 0 && regex_match(line, match, IO_PATTERN)) {
            bads.push_back(stoi(match[1]));
            --bad_num;
        }else if (constraint_num > 0 && regex_match(line, match, IO_PATTERN)) {
            constraints.push_back(stoi(match[1]));
            --constraint_num;
        } else if (and_num > 0 && regex_match(line, match, AND_PATTERN)) {
            ands.emplace_back(stoi(match[1]), stoi(match[2]), stoi(match[3]));
            --and_num;
        } else if (regex_match(line, match, ANNOTATION_PATTERN)) {
            annotations.push_back(match[1]);
        }
    }
    cout << "Parsed AAG successfully!" << endl;

    return AAG(header, inputs, latches, outputs, bads, constraints, ands, annotations);
}

AAG parse_property_aag(const string& filepath) {
    // (TODO: compared with parse_aag we don't assert the bads and constraints is 0), code can be optimized 
    ifstream file(filepath);
    if (!file) {
        throw runtime_error("Error opening file: " + filepath);
    }

    regex HEADER_PATTERN(R"(aag (\d+) (\d+) (\d+) (\d+) (\d+)(?: (\d+))?(?: (\d+))?)");
    regex IO_PATTERN(R"((\d+))");
    regex LATCH_PATTERN(R"((\d+) (\d+)(?: (\d+))?)");
    regex AND_PATTERN(R"((\d+) (\d+) (\d+))");
    regex ANNOTATION_PATTERN(R"((\S+ \S+))");

    string line;
    vector<string> annotations;
    vector<int> inputs, outputs, bads, constraints;
    vector<AAGLatch> latches;
    vector<AAGAnd> ands;

    if (!getline(file, line)) {
        throw runtime_error("File is empty");
    }

    smatch match;
    if (!regex_match(line, match, HEADER_PATTERN)) {
        throw runtime_error("Parsing Error: Invalid AAG header");
    }

    int bad_num;
    int constraint_num;
    if (match[6].matched){
        bad_num = stoi(match[6].str());
    }else{
        bad_num = 0; 
    }
    if (match[7].matched){
        constraint_num = stoi(match[7].str());
    }
    else{
        constraint_num = 0;
    }

    Header header(stoi(match[1]), stoi(match[2]), stoi(match[3]), stoi(match[4]), stoi(match[5]), bad_num, constraint_num);
    int input_num = header.inputs, output_num = header.outputs, latch_num = header.latches, and_num = header.ands; bad_num = header.bads; constraint_num = header.constraints;
    
    while (getline(file, line)) {
        if (input_num > 0 && regex_match(line, match, IO_PATTERN)) {
            inputs.push_back(stoi(match[1]));
            --input_num;
        } else if (latch_num > 0 && regex_match(line, match, LATCH_PATTERN)) {
            int var = stoi(match[1]);
            int next = stoi(match[2]);
            int init = 0;
            if (match[3].matched){
                init = (stoi(match[3].str()) == 1) ? 1 : 0;  // except 1 , we set undefined to 0
            }
            latches.emplace_back(var, next, init);
            --latch_num;
        } else if (output_num > 0 && regex_match(line, match, IO_PATTERN)) {
            outputs.push_back(stoi(match[1]));
            --output_num;
        }else if (bad_num > 0 && regex_match(line, match, IO_PATTERN)) {
            bads.push_back(stoi(match[1]));
            --bad_num;
        }else if (constraint_num > 0 && regex_match(line, match, IO_PATTERN)) {
            constraints.push_back(stoi(match[1]));
            --constraint_num;
        } else if (and_num > 0 && regex_match(line, match, AND_PATTERN)) {
            ands.emplace_back(stoi(match[1]), stoi(match[2]), stoi(match[3]));
            --and_num;
        } else if (regex_match(line, match, ANNOTATION_PATTERN)) {
            annotations.push_back(match[1]);
        }
    }
    cout << "Parsed AAG successfully!" << endl;
    return AAG(header, inputs, latches, outputs, bads, constraints, ands, annotations);
}

AAG::AAG(Header header){
    int counter = 2;
    for (int i = 0; i < header.inputs; i++){
        this->inputs.emplace_back(counter);
        counter += 2;
    }
    for (int i = 0; i < header.latches; i++){
        this->latches.emplace_back(counter,0,0);   
        counter += 2;
    }
    for (int i = 0; i < header.ands; i++){
        this->ands.emplace_back(counter,0,0); 
        counter += 2;  
    }
    for(int i = 0; i < header.outputs; i++){
        this->outputs.emplace_back(counter);
    }
    for(int i = 0; i < header.bads; i++){
        this->bads.emplace_back(counter);
    }
    for(int i = 0; i < header.constraints; i++){
        this->constraints.emplace_back(counter);
    }
    vector<string> annotations;
    this->annotations = annotations;
    this->header = header;
}

AAG AAG::merge_aag(const AAG& property_aag) { 
    Header new_header;
    new_header = this->header;
    new_header.ands = this->header.ands + property_aag.header.ands;
    new_header.latches = this->header.latches + property_aag.header.latches;
    new_header.bads = this->header.bads + property_aag.header.bads;
    new_header.constraints = this->header.constraints + property_aag.header.constraints;
    // Copy and merge inputs
    // because the inputs of property_aag is not used, we can just use the inputs of this AAG
    vector<int> new_inputs = this->inputs;  

    // new_inputs.insert(new_inputs.end(), property_aag.inputs.begin(), property_aag.inputs.end());

    // Copy and merge latches
    vector<AAGLatch> new_latches = this->latches;
    new_latches.insert(new_latches.end(), property_aag.latches.begin(), property_aag.latches.end());

    // Copy and merge AND gates
    vector<AAGAnd> new_ands = this->ands;
    new_ands.insert(new_ands.end(), property_aag.ands.begin(), property_aag.ands.end());

    // Use property_aag outputs as the output (bad state)
    vector<int> new_bads = property_aag.bads;
    vector<int> new_outputs;
    vector<int> new_constraints = property_aag.constraints;

    // No annotations needed
    vector<string> new_annotations;

    return AAG(new_header, new_inputs, new_latches, new_outputs, new_bads,new_constraints, new_ands, new_annotations); 
}

  /*
        Parse Variable Map
        unordered_map<int, AAGLiteral> symbol_table = parse_vmap(symbols_file, aag);
        cout << "Parsed Variable Map successfully!" << endl;

        Display parsed symbols
        for (const auto& entry : symbol_table) {
            cout << "AAG Index: " << entry.first << " -> " << entry.second << endl;
        }
        */

void AAG::save_to_file(const string& filename) {
    string full_filepath = working_dir + "/" + filename;
    ofstream outFile(full_filepath);  // Open file in write mode
    if (!outFile) {
        cerr << "Error: Unable to open file " << filename << endl;
        return;
    }

    outFile << *this;  // Use the overloaded operator<< to write AAG to the file
    outFile.close(); // Close the file

    cout << "AIG successfully saved to " << filename << endl;
}

void AAG::save_to_file_without_bad_state_constraint(const string& filename) {
    string full_filepath = working_dir + "/" + filename;
    ofstream outFile(full_filepath);  // Open file in write mode
    if (!outFile) {
        cerr << "Error: Unable to open file " << filename << endl;
        return;
    }

    outFile << "aag " << this->header.max_var_index << " " <<this->header.inputs << " "<<this->header.latches<<" "<<this->header.outputs<<" "<<this->header.ands<<endl;
    for (const auto& input : this->inputs) outFile << input << endl;
    for (const auto& latch : this->latches) outFile << latch << endl;
    for (const auto& outputgate : this->outputs) outFile << outputgate << endl;
    for (const auto& andgate : this->ands) outFile << andgate << endl;
    for (const auto& ann : this->annotations) outFile << ann << endl;
    outFile.close(); // Close the file

    cout << "AIG successfully saved to " << filename << endl;
}

void AAG::save_to_file_without_annotation(const string& filename) {
    string full_filepath = working_dir + "/" + filename;
    ofstream outFile(full_filepath);  // Open file in write mode
    if (!outFile) {
        cerr << "Error: Unable to open file " << filename << endl;
        return;
    }

    outFile << this->header << endl;
    for (const auto& input : this->inputs) outFile << input << endl;
    for (const auto& latch : this->latches) outFile << latch << endl;
    for (const auto& outputgate : this->outputs) outFile << outputgate << endl;
    for (const auto& bad: this->bads) outFile << bad << endl;
    for (const auto& constraint: this->constraints) outFile << constraint << endl;
    for (const auto& andgate : this->ands) outFile << andgate << endl;
    outFile.close(); // Close the file

    cout << "AIG successfully saved to " << filename << endl;
}
unordered_map<int, AAGLiteral> parse_vmap(const string& symbols, const AAG& aag) {
    ifstream file(symbols);
    if (!file) {
        throw runtime_error("Error opening file: " + symbols);
    }

    unordered_map<int, AAGLiteral> symbol_table;
    regex SYMBOL_PATTERN(R"(^(.+)\s+(\d+)\s+(\d+)\s+(.+))");

    string line;
    while (getline(file, line)) {
        smatch match;
        if (!regex_match(line, match, SYMBOL_PATTERN)) {
            throw runtime_error("Cannot parse the variable map");
        }

        string lit_type = match[1];
        int lit_index = stoi(match[2]);
        int sig_index = stoi(match[3]);
        string name = match[4];

        int aag_index;
        if (lit_type == "input") {
            aag_index = aag.inputs[lit_index];
        } else if (lit_type == "output") {
            aag_index = aag.outputs[lit_index];
        } else if (lit_type == "latch") {
            aag_index = aag.latches[lit_index].var;
        } else if (lit_type == "wire") {
            aag_index = lit_index;
        } else {
            throw invalid_argument("Unsupported type: " + lit_type);
        }

        AAGLiteral lit(lit_type, name, sig_index);
        if (symbol_table.find(aag_index) == symbol_table.end()) {
            symbol_table[aag_index] = lit;
        } else {
            symbol_table[aag_index].update(lit);
        }
    }

    return symbol_table;
}


vector<vector<int64_t>> AAG::generate_init_clause(){
    vector<vector<int64_t>> clauses;
    for (const auto & latch : this->latches){
        int64_t var = aag_index2_cnf_index(latch.var);
        assert (latch.init == 0 || latch.init == 1);
        if (latch.init == 0){
            clauses.emplace_back(vector<int64_t>{-var});
        }
        else{
            clauses.emplace_back(vector<int64_t>{var});
        }
    }
    return clauses;

}
vector<vector<int64_t>> AAG::generate_and_clause( ){
    vector<vector<int64_t>> clauses;
    for (const auto & and_gate: this->ands){
        vector<int64_t> clause;
        int lhs = and_gate.lhs;
        int rhs0 = and_gate.rhs0;
        int rhs1 = and_gate.rhs1;
        int64_t output = aag_index2_cnf_index(lhs);
        int64_t input0 = aag_index2_cnf_index(rhs0);
        int64_t input1 = aag_index2_cnf_index(rhs1);
        if ( rhs0 == 0 || rhs1 == 0 ){
            clauses.emplace_back(vector<int64_t>{-output});
        }else if (rhs0 == 1 && rhs1 == 1){
            clauses.emplace_back(vector<int64_t>{output});
        }else if (rhs0 == 1){
            clauses.emplace_back(vector<int64_t>{-output, input1});
            clauses.emplace_back(vector<int64_t>{output, -input1});
        }else if (rhs1 == 1){
            clauses.emplace_back(vector<int64_t>{-output, input0});
            clauses.emplace_back(vector<int64_t>{output, -input0});
        }else if (rhs1 == rhs0)
        {
            clauses.emplace_back(vector<int64_t>{-output, input0});
            clauses.emplace_back(vector<int64_t>{-output, output});//align with the encoded clause with a dummay clause
            clauses.emplace_back(vector<int64_t>{-input0, output});
        }else{
            clauses.emplace_back(vector<int64_t>{-output, input0});
            clauses.emplace_back(vector<int64_t>{-output, input1});
            clauses.emplace_back(vector<int64_t>{-input0, -input1, output});
        }
    }
    return clauses;
}

pair<vector<vector<int64_t>>,int64_t>AAG::generate_balanced_or(const vector<int64_t>& lemma, int& max_index,int width){

    if (lemma.empty()) {
        throw invalid_argument("Lemma cannot be empty, We check this before calling this function");
    }
    if (lemma.size() == 1) {
        return {{ /*no clauses needed*/ }, lemma[0]};
    }
    if (lemma.size() <= width) {
        vector<vector<int64_t>> clauses;
        int64_t root = ++max_index;        // fresh variable ϕ
        // (¬li ∨ ϕ)   for every literal in the lemma
        for (int64_t lit : lemma){
            clauses.emplace_back(vector<int64_t>{-lit,root});
        }
        // (l1 ∨ l2 ∨ … ∨ ¬ϕ)
        vector<int64_t> big_or {-root};
        for (int64_t lit : lemma) {
            big_or.emplace_back(lit);
        }
        clauses.push_back(std::move(big_or)); 
        return {move(clauses),root};                          // ≤ width-size + 1 clause emitted
    }

    // 3) Otherwise split into chunks, recurse on each chunk
    vector<int64_t> chunk_roots;
    vector<vector<int64_t>> all_clauses;
    for (size_t i = 0; i < lemma.size(); i += width) {
        size_t end = min(lemma.size(), i + width);
        vector<int64_t> chunk(lemma.begin()+i, lemma.begin()+end);
        auto [chunk_clauses, chunk_root] =
            generate_balanced_or(chunk, max_index, width);
        // collect clauses and the chunk’s OR-variable
        all_clauses.insert(all_clauses.end(),
                           chunk_clauses.begin(), chunk_clauses.end());
        chunk_roots.push_back(chunk_root);
    }

    // 4) Finally, OR together all those chunk_roots
    auto [upper_clauses, upper_root] =
        generate_balanced_or(chunk_roots, max_index, width);
    all_clauses.insert(all_clauses.end(),
                       upper_clauses.begin(), upper_clauses.end());
    return { move(all_clauses), upper_root };
}

pair<vector<vector<int64_t>>, int64_t> AAG::generate_balanced_and(const vector<int64_t>& cube, int& max_index,int width){

    if (cube.empty()) {
        throw invalid_argument("cube cannot be empty, We check this before calling this function");
    }
    if (cube.size() == 1) {
        return {{ /*no clauses needed*/ },cube[0]};
    }
    if (cube.size() <= width) {
        vector<vector<int64_t>> clauses;
        int64_t root = ++max_index;     
        for (int64_t lit : cube){
            clauses.emplace_back(vector<int64_t>{lit,-root});
        }
        vector<int64_t> big_and {root};      
        for (int64_t lit : cube) {
            big_and.emplace_back(-lit);
        }
        clauses.push_back(std::move(big_and)); 
        return {move(clauses),root};                          // ≤ width-size + 1 clause emitted
    }

    // Recursive chunking for larger cubes
    std::vector<int64_t> chunk_roots;
    std::vector<std::vector<int64_t>> all_clauses;
    for (size_t i = 0; i < cube.size(); i += width) {
        size_t end = std::min(cube.size(), i + width);
        std::vector<int64_t> chunk(cube.begin() + i, cube.begin() + end);

        auto [chunk_clauses, chunk_root] =
            generate_balanced_and(chunk, max_index, width);

        // collect the clauses and the chunk’s root
        all_clauses.insert(all_clauses.end(),
                           chunk_clauses.begin(), chunk_clauses.end());
        chunk_roots.push_back(chunk_root);
    }

    // Finally, AND together all the chunk_roots
    auto [upper_clauses, upper_root] =
        generate_balanced_and(chunk_roots, max_index, width);
    all_clauses.insert(all_clauses.end(),
                       upper_clauses.begin(), upper_clauses.end());

    return { move(all_clauses), upper_root };
}


vector<vector<int64_t>> AAG::generate_lemmas_clause(const vector<vector<int64_t>>& lemmas,int& max_var_index){
    cout << "max_var_index" << max_var_index << endl;
    vector<vector<int64_t>> clauses;
    vector<int64_t> equiv_cube; 
    if (lemmas.size() == 0){
        int64_t inv_lit = ++max_var_index;
        this->invariant_index = inv_lit;
        clauses.emplace_back(vector<int64_t>{inv_lit});
        this->header.max_var_index = max_var_index;
        return clauses;
    }

    for (const auto & lemma : lemmas){
        vector<int64_t> cnf_lemma;  
        for (const auto & lit : lemma){
            int64_t var = aag_index2_cnf_index(lit); // the bug from rIC3 so we need to reduce index by 1
            cnf_lemma.emplace_back(var);
        }
        auto [big_lemma,or_root] = generate_balanced_or(cnf_lemma, max_var_index, max_cls_width);
        equiv_cube.emplace_back(or_root);
        clauses.insert(clauses.end(), big_lemma.begin(), big_lemma.end());
    }
    auto [big_lemmas,and_root] = generate_balanced_and(equiv_cube, max_var_index, max_cls_width);
    clauses.insert(clauses.end(), big_lemmas.begin(), big_lemmas.end());
    this->invariant_index = and_root;
    this->header.max_var_index = max_var_index;
    return clauses;

}


// vector<vector<int64_t>> AAG::generate_lemmas_clause(const vector<vector<int64_t>>& lemmas,int& max_var_index){
//     vector<vector<int64_t>> clauses;
//     vector<int64_t> equiv_literals; 
//     if (lemmas.size() == 0){
//         int64_t inv_lit = ++max_var_index;
//         clauses.emplace_back(vector<int64_t>{inv_lit});
//         this->header.max_var_index = max_var_index;
//         return clauses;
//     }
//     for (const auto & lemma : lemmas){
//         /*
//         lemma = {A,B}
//         f = A ∨ B
//         (A ∨ B ∨ ¬f)
//         (¬A ∨ f)
//         (¬B ∨ f)
//         */
//         int64_t equv_lit = ++max_var_index;
//         equiv_literals.emplace_back(equv_lit);
//         vector<int64_t> clause;
//         for (const auto & lit : lemma){
//             int64_t var = aag_index2_cnf_index(lit);//the bug from rIC3 so we need to reduce index by 1

//             clause.emplace_back(var);
//             clauses.emplace_back(vector<int64_t>{-var, equv_lit});
//         }
//         clause.emplace_back(-equv_lit);
//         clauses.emplace_back(clause);
//     }
//     /*
//     f = {equv1 ∧  equv2, ..., ∧ ¬bad } 
//     f == 1 represents the inv holds
//     (¬f ∨ A)    
//     (¬f ∨ B)    
//     (¬A ∨ ¬B ∨ f)
//     */  
    
//     int lemmas_size = equiv_literals.size();
//     int index = 0;
//     if (lemmas_size > 2){
//         int64_t inter_equv_lit = ++max_var_index;
//         clauses.emplace_back(vector<int64_t>{-inter_equv_lit,equiv_literals[0]});
//         clauses.emplace_back(vector<int64_t>{-inter_equv_lit,equiv_literals[1]});
//         clauses.emplace_back(vector<int64_t>{inter_equv_lit,-equiv_literals[1],-equiv_literals[0]});
//         for (int i = 2; i < lemmas_size; i++){
//             int64_t prev_inter = max_var_index;
//             int64_t new_inter = ++max_var_index;
//             clauses.emplace_back(vector<int64_t>{-new_inter, equiv_literals[i]});
//             clauses.emplace_back(vector<int64_t>{-new_inter, prev_inter});
//             clauses.emplace_back(vector<int64_t>{new_inter, -equiv_literals[i], -prev_inter});
//         }

//     }
//     else {
//         vector<int64_t> clause;
//         int64_t inv_lit = ++max_var_index;
//         for (const auto & equv_lit : equiv_literals){
//             clauses.emplace_back(vector<int64_t>{-inv_lit, equv_lit});
//             clause.emplace_back(-equv_lit);
//         }

//         clause.emplace_back(inv_lit);
//         clauses.emplace_back(clause);
//     }
//     this->header.max_var_index = max_var_index;
//     return clauses;

// }

vector<vector<int64_t>>  AAG::generate_neg_inv_clause(){
    vector<vector<int64_t>> clauses;
    int64_t inv = this->header.max_var_index;
    clauses.emplace_back(vector<int64_t>{-inv});
    return clauses;
}

vector<vector<int64_t>>  AAG::generate_inv_clause(){
    vector<vector<int64_t>> clauses;
    int64_t inv = this->header.max_var_index;
    clauses.emplace_back(vector<int64_t>{inv});
    return clauses;
}
vector<vector<int64_t>> AAG::generate_constraint_clause(){
    vector<vector<int64_t>> clauses;
    for (const auto & cons: this->constraints){
        int64_t var = aag_index2_cnf_index(cons);
        clauses.emplace_back(vector<int64_t>{var});
    }
    return clauses;
}
vector<vector<int64_t>> AAG::generate_neg_p_clause(){
    vector<vector<int64_t>> clauses;
    assert(this->bads.size() == 1);

    int64_t bad_lit =aag_index2_cnf_index(this->bads[0]);
    vector<int64_t> clause;
    clause.emplace_back(bad_lit);
    // for (const auto & cons: this->constraints){
    //     int64_t var = aag_index2_cnf_index(cons);
    //     clause.emplace_back(-var);
    // }
    clauses.emplace_back(clause);
    return clauses;
}
int64_t aag_index2_cnf_index(int var){
    if (var == 0){
        return 0;
    }
    else if (var == 1){
        return 1;
    }
    else if (var % 2 == 0){
        return var / 2;
    }
    else{
        return - (var - 1) / 2;
    }
}

int64_t unroll_lit_index_by_offset(int64_t var, int64_t offset){
    if (var == 0){
        return 0;
    }else if (var == 1){
        return 1;
    }else if (var > 0){
        return var + offset;
    }else {
        return var - offset;
    }
}

vector<vector<int64_t>> AAG::generate_trans_clause(){
    vector<vector<int64_t>> clauses;
    int64_t max_var_index = this->header.max_var_index;
    for (const auto & latch : this->latches){
        int64_t var = aag_index2_cnf_index(latch.var);
        var = unroll_lit_index_by_offset(var, max_var_index);
        int64_t next = aag_index2_cnf_index(latch.next);
        if (latch.next == 0){
            clauses.emplace_back(vector<int64_t>{-var});
        }else if (latch.next == 1){
            clauses.emplace_back(vector<int64_t>{var});
        }else{
            clauses.emplace_back(vector<int64_t>{-var, next});
            clauses.emplace_back(vector<int64_t>{var, -next});
        }
    }
    return clauses;
    
}

vector<vector<int64_t>> AAG::generate_neg_inv_or_neg_p_clause(){
    vector<vector<int64_t>> clauses;
    int64_t inv = this->invariant_index;
    vector<int64_t> clause;
    clause.emplace_back(-inv);
    assert(this->bads.size() == 1);
    int64_t bad_lit =aag_index2_cnf_index(this->bads[0]);
    if (bad_lit == -inv){
        // if the p is the same as inv, we don't need to add it again
    }
    else{
        clause.emplace_back(bad_lit);  
    }

    clauses.emplace_back(clause);
    return clauses;
}

vector<vector<int64_t>> AAG::generate_inv_and_p_clause(){
    vector<vector<int64_t>> clauses;
    int64_t inv = this->invariant_index;
    clauses.emplace_back(vector<int64_t>{inv});
    assert(this->bads.size() == 1);
    int64_t bad_lit =aag_index2_cnf_index(this->bads[0]);
    clauses.emplace_back(vector<int64_t>{-bad_lit}); 
    // clauses.emplace_back(clause);
    return clauses;
}
vector<int> AAG::ger_var_map(){
    vector<int> map;
    for (auto& input: this->inputs){
        map.emplace_back(input);
    }
    for (auto& latch: this->latches){
        map.emplace_back(latch.var);
    }
    for(auto& and_gate: this->ands){
        map.emplace_back(and_gate.lhs);
    }
    return map;
}



pair<vector<clause>,CWire>generate_balanced_or_zkp(const vector<CWire>& lemma, int& max_index,int width){

    if (lemma.empty()) {
        throw invalid_argument("Lemma cannot be empty, We check this before calling this function");
    }
    if (lemma.size() == 1) {
        return {{ /*no clauses needed*/ }, lemma[0]};
    }
    if (lemma.size() <= width) {
        vector<clause> clauses;
        int64_t root = ++max_index;
        CWire c_root(root*2);        // fresh variable ϕ
        // (¬li ∨ ϕ)   for every literal in the lemma
        for (CWire lit : lemma){
            // clauses.emplace_back(vector<int64_t>{-lit,root});
            vector<uint64_t> minus_lit_root={lit.neg_enc_value,c_root.enc_value};
            padding(minus_lit_root);
            clauses.emplace_back(minus_lit_root);
            clauses.back().poly.ProductEqual(lit.neg_value_poly,c_root.value_poly);
        }
        // (l1 ∨ l2 ∨ … ∨ ¬ϕ)
        vector<uint64_t> big_or {c_root.neg_enc_value};
        vector<polynomial> big_or_poly {c_root.neg_value_poly};
        for (CWire lit : lemma) {
            big_or.emplace_back(lit.enc_value);
            big_or_poly.emplace_back(lit.value_poly);
        }
        padding(big_or);    
        clauses.emplace_back(big_or);
        clauses.back().poly.ProductEqual(big_or_poly);
        return {move(clauses),c_root};                          // ≤ width-size + 1 clause emitted
    }

    // 3) Otherwise split into chunks, recurse on each chunk
    vector<CWire> chunk_roots;
    vector<clause> all_clauses;
    for (size_t i = 0; i < lemma.size(); i += width) {
        size_t end = min(lemma.size(), i + width);
        vector<CWire> chunk(lemma.begin()+i, lemma.begin()+end);
        auto [chunk_clauses, chunk_root] =
            generate_balanced_or_zkp(chunk, max_index, width);
        // collect clauses and the chunk’s OR-variable
        all_clauses.insert(all_clauses.end(),
                           chunk_clauses.begin(), chunk_clauses.end());
        chunk_roots.push_back(chunk_root);
    }

    // 4) Finally, OR together all those chunk_roots
    auto [upper_clauses, upper_root] =
        generate_balanced_or_zkp(chunk_roots, max_index, width);
    all_clauses.insert(all_clauses.end(),
                       upper_clauses.begin(), upper_clauses.end());
    return { move(all_clauses), upper_root };
}

pair<vector<clause>, CWire> generate_balanced_and_zkp(const vector<CWire>& cube, int& max_index,int width){

    if (cube.empty()) {
        throw invalid_argument("cube cannot be empty, We check this before calling this function");
    }
    if (cube.size() == 1) {
        return {{ /*no clauses needed*/ },cube[0]};
    }
    if (cube.size() <= width) {
        vector<clause> clauses;
        int64_t root = ++max_index;
        CWire c_root(root*2);
        for (CWire lit : cube) {
            
            // clauses.emplace_back(vector<int64_t>{lit, -root});
            vector<uint64_t> lit_neg_root={lit.enc_value,c_root.neg_enc_value};
            padding(lit_neg_root);
            clauses.emplace_back(lit_neg_root);
            clauses.back().poly.ProductEqual(lit.value_poly,c_root.neg_value_poly);
        }
        vector<uint64_t> big_and {c_root.enc_value};
        vector<polynomial> big_and_poly {c_root.value_poly};
        for (CWire lit : cube) {
            big_and.emplace_back(lit.neg_enc_value);
            big_and_poly.emplace_back(lit.neg_value_poly);
        }
        padding(big_and);
        clauses.emplace_back(big_and); 
        clauses.back().poly.ProductEqual(big_and_poly);
        return {move(clauses),c_root};                          // ≤ width-size + 1 clause emitted
    }

    // Recursive chunking for larger cubes
    std::vector<CWire> chunk_roots;
    std::vector<clause> all_clauses;
    for (size_t i = 0; i < cube.size(); i += width) {
        size_t end = std::min(cube.size(), i + width);
        std::vector<CWire> chunk(cube.begin() + i, cube.begin() + end);

        auto [chunk_clauses, chunk_root] =
            generate_balanced_and_zkp(chunk, max_index, width);

        // collect the clauses and the chunk’s root
        all_clauses.insert(all_clauses.end(),
                           chunk_clauses.begin(), chunk_clauses.end());
        chunk_roots.push_back(chunk_root);
    }

    // Finally, AND together all the chunk_roots
    auto [upper_clauses, upper_root] =
        generate_balanced_and_zkp(chunk_roots, max_index, width);
    all_clauses.insert(all_clauses.end(),
                       upper_clauses.begin(), upper_clauses.end());

    return { move(all_clauses), upper_root };
}


vector<clause> generate_lemmas_clause_zkp(const vector<vector<CWire>>& lemmas,int& max_var_index){
    cout << "old_max_var_index" << max_var_index << endl;
    vector<clause> clauses;
    vector<CWire> equiv_cube;
    if (lemmas.size() == 0){
        int64_t inv_lit = ++max_var_index;
        CWire inv_wire(inv_lit*2);
        clauses.emplace_back(inv_wire.wire_clause.poly_clause);
        return clauses;
    }

    for (const auto & lemma : lemmas){
        auto [big_lemma,or_root] = generate_balanced_or_zkp(lemma, max_var_index, max_cls_width);
        equiv_cube.emplace_back(or_root);
        clauses.insert(clauses.end(), big_lemma.begin(), big_lemma.end());
    }
    auto [big_lemmas,and_root] = generate_balanced_and_zkp(equiv_cube, max_var_index, max_cls_width);
    clauses.insert(clauses.end(), big_lemmas.begin(), big_lemmas.end());
    // this->invariant_index = and_root;
    // this->header.max_var_index = max_var_index;
    return clauses;

}

