#include "AAGParser.h"
#include "CAIG.h"
#include <cstdint>
#include "commons.h"
#include "utils.h"
#include "clause.h"
#include "clauseRAM.h"
#include "Lemmas.h"
#include "Property.h"
#include <filesystem>
#include <algorithm>

namespace fs = std::filesystem;
using namespace std;
/*Global used in polynomial*/
uint64_t constant;
int DEGREE;
block *pmac, *pdata;
SVoleF2k <BoolIO<NetIO>> *svole;
F2kOSTriple <BoolIO<NetIO>> *ostriple;
BoolIO <NetIO> *io;
uint64_t data_mac_pointer;
int port, party;
string working_dir;
string base_name;
int max_cls_width;
const int threads = 8;
int main(int argc, char** argv) {
    cout << "---- begin ----" << endl;
    constant = 1UL << (VAL_SZ - 2);
    parse_party_and_port(argv, &party, &port);
    BoolIO <NetIO> *ios[threads];
    for (int i = 0; i < threads; ++i)
        ios[i] = new BoolIO<NetIO>(new NetIO(party == ALICE ? nullptr : argv[3], port + i), party == ALICE); 

    setup_zk_bool < BoolIO < NetIO >> (ios, threads, party);
    ZKBoolCircExec <BoolIO<NetIO>> *exec = (ZKBoolCircExec < BoolIO < NetIO >> *)(CircuitExecution::circ_exec);
    io = exec->ostriple->io;
    ostriple = new F2kOSTriple <BoolIO<NetIO>>(party, exec->ostriple->threads, exec->ostriple->ios,
                                               exec->ostriple->ferret, exec->ostriple->pool);
    svole = ostriple->svole;

    data_mac_pointer = 0;
    uint64_t test_n = svole->param.n;;
    
    uint64_t mem_need = svole->byte_memory_need_inplace(test_n);
    cout << "Memory needed: " << mem_need << " bytes" << endl;
    
    pdata = new block[svole->param.n];
    pmac = new block[svole->param.n];
    svole->extend_inplace(pdata, pmac, svole->param.n);
    cout << "----set up----" << endl;

    GF2X P;
    SetCoeff(P, 128, 1);
    SetCoeff(P, 7, 1);
    SetCoeff(P, 2, 1);
    SetCoeff(P, 1, 1);
    SetCoeff(P, 0, 1);
    GF2E::init(P);


    string aag_filepath = argv[4];
    fs::path pathObj = fs::absolute(aag_filepath);

    working_dir = pathObj.parent_path().string();
    cout << "Working path: " << working_dir << endl;

    base_name = pathObj.stem().string(); 
    cout << "Base name: " << base_name << endl;
    

    // string symbols_file =argv[5];
    string property_filepath = argv[5]; 

    CAIG cnf;
    AAG aag;
    AAG property_aag;
    vector<vector<int64_t>> lemmas;
    vector<int> lemmas_size;
    double ltl_time;
    double abc_time;
    if (party == ALICE){
        // Parse AAG
        aag = parse_aag(aag_filepath);
        aag.save_to_file("Alice_design.aag");
        Header aag_header = aag.header;
        cout << "Design and/latch is: " << aag_header.ands<<" / " <<aag_header.latches<< endl;
        io->send_data(&aag_header, sizeof(Header));
        send_vector_int(aag.outputs);
        send_vector_string(aag.annotations);

        AAG model_aag;
        AAG fake_aag = AAG(aag_header);
        fake_aag.outputs = aag.outputs;
        fake_aag.annotations = aag.annotations;
        // assume the design follows the old standard
        
        fake_aag.save_to_file_without_bad_state_constraint("Alice_fake_design.aag");
        // auto ltl_timer_0 = chrono::high_resolution_clock::now();
        // string property_file_name = get_aag_from_ltl(property_filepath);// property file is public known
        // auto ltl_timer_1 = chrono::high_resolution_clock::now();
        // ltl_time = chrono::duration<double>(ltl_timer_1 - ltl_timer_0).count();
        // string property_filepath = working_dir + "/" + property_file_name;
        property_aag =  parse_property_aag(property_filepath);
        cout << "Property and/latch is: " << property_aag.header.ands<<" / " <<property_aag.header.latches<< endl;
        property_aag.save_to_file("Alice_property.aag");
        // property_aag is 1 bad 0 output 0 constraint
        model_aag=aag.merge_aag(property_aag);
        // the model_aag should be a either 0 output/ 0 bad
        model_aag.save_to_file_without_annotation("Alice_merged.aag");
        // Run ABC to get invariants
        auto abc_timer_0 = chrono::high_resolution_clock::now();
        // for (const auto & i : rIC3_map){
        //     cout << "rIC3_map: " << i << endl;
        // }
        lemmas=parse_lemmas_from_rIC3("Alice_merged.aag",model_aag);
        // cout << "lemmas is : " << endl;
        // for (const auto & lemma : lemmas){
        //     for (const auto &var : lemma) {
        //         cout << var << " ";
        //     }
        //     cout << endl;
        // }
        auto abc_timer_1 = chrono::high_resolution_clock::now();
        abc_time = chrono::duration<double>(abc_timer_1 - abc_timer_0).count();
        save_lemmas_to_file(lemmas, "Alice_lemmas.txt");
        lemmas_size = extract_lemmas_size(lemmas);
        send_vector_int(lemmas_size);

    }
    if (party == BOB) {
        Header aag_header;
        io->recv_data(&aag_header, sizeof(Header));
        vector<int> ouputs = recv_vector_int();
        vector<string> annotations = recv_vector_string();
        cout << "Design and/latch is: " << aag_header.ands<<" / " <<aag_header.latches<< endl;
        aag = AAG(aag_header);
        aag.annotations = annotations;
        aag.outputs = ouputs;
        aag.save_to_file_without_bad_state_constraint("Bob_fake_design.aag");

        // cout << "property file is: " << property_filepath << endl;
        // string property_file_name = get_aag_from_ltl(property_filepath);// property file is public known
        // string property_filepath = working_dir + "/" + property_file_name;
        property_aag =  parse_property_aag(property_filepath);
        cout << "Property and/latch is: " << property_aag.header.ands<<" / " <<property_aag.header.latches<< endl;
        property_aag.save_to_file("Bob_property.aag");
        lemmas_size = recv_vector_int();
        //keep the lemmas pattern the same as Alice
        for (const auto & i : lemmas_size){
            lemmas.push_back(vector<int64_t>(i, 0));   
        }
        save_lemmas_to_file(lemmas,"Bob_lemmas.txt");

    }
    int tseytin_width = extract_tseytin_width(lemmas);
    // maximum width of Tseytin encoding
    cout << "Tseytin width is: " << tseytin_width << endl;
    // number of clause in invariant
    cout<<"lemma size is: "<< lemmas_size.size()<<endl;
    double offline_clause_generate_time = 0;
    auto timer_0 = chrono::high_resolution_clock::now();
    int max_index = property_aag.header.max_var_index;
    int old_max_index = max_index;
    assert(property_aag.bads.size() == 1);
    max_cls_width =100;
    vector<vector<int64_t>> lemmas_ands= property_aag.generate_lemmas_clause(lemmas,max_index); // the max_var_index is increasing
    int number_of_fresh_var = max_index - old_max_index;
    cout << "CNF Lemmas ands size is: " << lemmas_ands.size() << endl;
    vector<vector<int64_t>> property_init =property_aag.generate_init_clause();
    cout << "CNF Property init size is: " << property_init.size() << endl;
    vector<vector<int64_t>> property_ands = property_aag.generate_and_clause();
    cout << "CNF Property ands size is: " << property_ands.size() << endl;
    // vector<vector<int64_t>> neg_inv= property_aag.generate_neg_inv_clause();
    // vector<vector<int64_t>> neg_p = property_aag.generate_neg_p_clause();
    // vector<vector<int64_t>> inv = property_aag.generate_inv_clause();
    vector<vector<int64_t>> constraint = property_aag.generate_constraint_clause();
    cout << "CNF constraint size is: " << constraint.size() << endl;
    vector<vector<int64_t>> property_trans = property_aag.generate_trans_clause();
    cout << "CNF Property trans size is: " << property_trans.size() << endl;
    vector<vector<int64_t>> neg_inv_or_neg_p = property_aag.generate_neg_inv_or_neg_p_clause();
    cout << "CNF neg_inv_or_neg_p size is: " << neg_inv_or_neg_p.size() << endl;
    vector<vector<int64_t>> inv_and_p = property_aag.generate_inv_and_p_clause();
    cout << "CNF Property inv_and_p size is: " << inv_and_p.size() << endl;
    vector<vector<int64_t>> unroll_property_ands = unroll_cnf_index(property_ands, max_index);
    cout << "CNF unroll property ands size is: " << unroll_property_ands.size() << endl;
    vector<vector<int64_t>> unroll_lemmas_ands = unroll_cnf_index(lemmas_ands, max_index);
    cout << "CNF Unroll Lemmas ands size is: " << unroll_lemmas_ands.size() << endl;
    // vector<vector<int64_t>> neg_unroll_inv = unroll_cnf_index(neg_inv, max_index);
    vector<vector<int64_t>> unroll_constraint = unroll_cnf_index(constraint, max_index);
    vector<vector<int64_t>> unroll_neg_inv_or_neg_p = unroll_cnf_index(neg_inv_or_neg_p, max_index);
    // DEGREE = 30;
    auto timer_1 = chrono::high_resolution_clock::now();
    offline_clause_generate_time = chrono::duration<double>(timer_1 - timer_0).count();
    cout<<"offline_clause_gen_time: "<<offline_clause_generate_time<<endl;
    //find the DEGREE
    //Alice should do it offline to generate a suitable degree for the polynomial for latter commitment
    
    aag.header = property_aag.header;
    vector<vector<int64_t>> design_ands = aag.generate_and_clause(); 
    vector<vector<int64_t>> design_inits = aag.generate_init_clause();
    vector<vector<int64_t>> design_trans = aag.generate_trans_clause();
    vector<vector<int64_t>> unroll_design_ands = unroll_cnf_index(design_ands, max_index);

    vector<vector<vector<int64_t>>> init_neg_inv_plain_cls = {design_ands, property_ands, lemmas_ands, neg_inv_or_neg_p, design_inits, property_init, constraint}; 
    // vector<vector<vector<int64_t>>> inv_neg_p_plain_cls = {design_ands, property_ands, lemmas_ands, inv, neg_p, constraint};
    vector<vector<vector<int64_t>>> trans_inv_neg_inv_prime_plain_cls = {design_ands, property_ands, lemmas_ands, inv_and_p, design_trans, property_trans, unroll_design_ands, unroll_property_ands, unroll_lemmas_ands, unroll_neg_inv_or_neg_p, constraint,unroll_constraint};
   
    //////Code for calculating cheat probability
    vector<vector<vector<int64_t>>> encoded_clause = {design_ands ,property_ands,lemmas, neg_inv_or_neg_p, design_inits, property_init, constraint,lemmas, inv_and_p, design_trans, property_trans, unroll_design_ands, unroll_property_ands, unroll_neg_inv_or_neg_p, unroll_constraint};
    vector<vector<int64_t>> merged_encoded_clause = merge_plain_clauses(encoded_clause);
    uint64_t k = calculate_k(merged_encoded_clause);
    uint64_t n = 1ULL << (VAL_SZ - 2 + 1);
    uint64_t m = number_of_fresh_var;
    cout << "m: " << m << endl;
    cout << "n: " << n << endl;
    cout << "k: " << k << endl;
    double cheat_prob = cheat_prob_approx(k, m, n);
    cout << "cheat prob:"<<cheat_prob<<endl;
    // return 0;
    /////Code for calculation cheat probability
    
    vector<vector<int64_t>> init_neg_inv_plain = merge_plain_clauses(init_neg_inv_plain_cls);
    // vector<vector<int64_t>> inv_neg_p_plain = merge_plain_clauses(inv_neg_p_plain_cls);
    vector<vector<int64_t>> trans_inv_neg_inv_prime_plain = merge_plain_clauses(trans_inv_neg_inv_prime_plain_cls); 

    if (party == ALICE) {
        Dimacs init_neg_inv_dimacs = Dimacs(aag.header.max_var_index, init_neg_inv_plain.size(), init_neg_inv_plain, party, "pre_init_neg_inv"); 
        // cout << "generate dimacs" << endl;
        init_neg_inv_dimacs.dump_dimacs();//genearte the dimacs and exec z3 for unzat check
        double init_check_time;
        init_check_time = init_neg_inv_dimacs.sanity_check();
        double init_proof_verify_time = init_neg_inv_dimacs.generate_resolution_proof("pre_init_neg_inv"); // generate the resolution proof
        int init_neg_inv_degree=find_degree("pre_init_neg_inv.fold.unfold");
        int base_proof_length = find_proof_length_with_pivot("pre_init_neg_inv.fold.unfold");
        cout << "the degree of init_neg_inv is: " << init_neg_inv_degree << endl;

        // Dimacs inv_neg_p_dimacs = Dimacs(aag.header.max_var_index, inv_neg_p_plain.size(), inv_neg_p_plain, party, "pre_inv_neg_p");
        // // cout << "generate dimacs" << endl;
        // inv_neg_p_dimacs.dump_dimacs();//genearte the dimacs and exec z3 for unzat check
        // inv_neg_p_dimacs.sanity_check();
        // inv_neg_p_dimacs.generate_resolution_proof("pre_inv_neg_p"); // generate the resolution proof
        // int inv_neg_p_degree=find_degree("pre_inv_neg_p.fold.unfold");
        // cout << "the degree of inv_neg_p is: " << inv_neg_p_degree << endl;

        Dimacs trans_inv_neg_inv_prime_dimacs = Dimacs(2*aag.header.max_var_index,trans_inv_neg_inv_prime_plain.size(),trans_inv_neg_inv_prime_plain,party,"pre_trans_inv_neg_inv_prime");
        // cout << "generate dimacs" << endl;
        trans_inv_neg_inv_prime_dimacs.dump_dimacs();//genearte the dimacs and exec z3 for unzat check
        double trans_inv_check_time;
        trans_inv_check_time = trans_inv_neg_inv_prime_dimacs.sanity_check();
        double trans_proof_verify_time = trans_inv_neg_inv_prime_dimacs.generate_resolution_proof("pre_trans_inv_neg_inv_prime"); // generate the resolution proof
        cout << "total z3 time "<< init_check_time + trans_inv_check_time << endl;
        cout << "total proof verification time " << init_proof_verify_time + trans_proof_verify_time << endl;
        int trans_inv_neg_inv_prime_degree=find_degree("pre_trans_inv_neg_inv_prime.fold.unfold");
        int step_proof_length = find_proof_length_with_pivot("pre_trans_inv_neg_inv_prime.fold.unfold");
        cout << "the degree of trans_inv_neg_inv is: "<< trans_inv_neg_inv_prime_degree << endl;
        int max_lemma_size = find_max_size(lemmas_size);
        if (tseytin_width > max_cls_width){
            DEGREE = std::max({init_neg_inv_degree,max_cls_width+1,trans_inv_neg_inv_prime_degree}); 
        }
        else{
            DEGREE = std::max({init_neg_inv_degree,tseytin_width+1,trans_inv_neg_inv_prime_degree}); 
        }
        io->send_data(&DEGREE, 4);
        int step_ram=step_proof_length+trans_inv_neg_inv_prime_plain.size();
        int base_ram=base_proof_length+init_neg_inv_plain.size();
        cout << "the RAM of step is: " << step_ram << endl;
        cout << "the RAM of base is: " << base_ram << endl;
        cout << "total proof steps " << base_proof_length + step_proof_length << endl;
    }
        if (party == BOB) {
        io->recv_data(&DEGREE, 4);
    }
    // return 0;
    cout << "DEGREE: " << DEGREE << endl; 
    // return 0;
    io->flush();
    double online_commit_invariant_time = 0;
    auto timer_6 = chrono::high_resolution_clock::now();
    vector<vector<CWire>> c_lemmas = commit_lemmas(lemmas);
    vector<clause> c_lemmas_ands_tmp = generate_lemmas_clause_zkp(c_lemmas,old_max_index);
    pair<vector<clause>,vector<vector<int64_t>>> c_lemmas_ands = {c_lemmas_ands_tmp,lemmas_ands};
    assert(old_max_index == max_index);
    pair<vector<clause>, vector<vector<int64_t>>> c_unroll_lemmas_ands = commit_clause(unroll_lemmas_ands,max_index); // bound check finish
    bound_check(c_lemmas_ands.first, c_unroll_lemmas_ands.first);
    auto timer_7 = chrono::high_resolution_clock::now();
    online_commit_invariant_time = chrono::duration<double>(timer_7 - timer_6).count();
    cout<<"online_commit_invariant_time: "<<online_commit_invariant_time<<endl;
    io->flush();
    double online_commit_property_lemma_time = 0;
    auto timer_4 = chrono::high_resolution_clock::now();
    pair<vector<clause>,vector<vector<int64_t>>>  c_constraint= commit_clause(constraint,max_index);
    pair<vector<clause>,vector<vector<int64_t>>>  c_neg_inv_or_neg_p= commit_clause(neg_inv_or_neg_p,max_index);
    pair<vector<clause>,vector<vector<int64_t>>>  c_inv_and_p= commit_clause(inv_and_p,max_index); // design is public
    pair<vector<clause>,vector<vector<int64_t>>>  c_unroll_constraint= commit_clause(unroll_constraint,max_index);
    pair<vector<clause>,vector<vector<int64_t>>>  c_unroll_neg_inv_or_neg_p= commit_clause(unroll_neg_inv_or_neg_p,max_index); 
    pair<vector<clause>,vector<vector<int64_t>>>  c_property_ands= commit_clause(property_ands,max_index); // property is public
    pair<vector<clause>,vector<vector<int64_t>>>  c_property_init= commit_clause(property_init,max_index); // property is public
    //pair<vector<clause>,vector<vector<int64_t>>>  c_lemmas_ands= commit_clause(lemmas_ands,max_index); // no need to prove_Tseytin
    // pair<vector<clause>,vector<vector<int64_t>>>  c_neg_inv= commit_clause(neg_inv,max_index); // index of inv is max_index, which is public
    // pair<vector<clause>,vector<vector<int64_t>>>  c_neg_p= commit_clause(neg_p,max_index); // p is public
    // pair<vector<clause>, vector<vector<int64_t>>> c_inv = commit_clause(inv, max_index); //  inv is public
    pair<vector<clause>, vector<vector<int64_t>>> c_property_trans = commit_clause(property_trans, max_index); // property is public
    pair<vector<clause>, vector<vector<int64_t>>> c_unroll_property_ands = commit_clause(unroll_property_ands,max_index); //property is public
    // pair<vector<clause>, vector<vector<int64_t>>> c_unroll_lemmas_ands = commit_clause(unroll_lemmas_ands,max_index); // bound check finish
    // bound_check(c_lemmas_ands.first, c_unroll_lemmas_ands.first);
    // pair<vector<clause>, vector<vector<int64_t>>> c_neg_unroll_inv = commit_clause(neg_unroll_inv,max_index); // inv is public

    auto timer_5 = chrono::high_resolution_clock::now();
    online_commit_property_lemma_time = chrono::duration<double>(timer_5 - timer_4).count();
    cout<<"online_commit_property_time: "<<online_commit_property_lemma_time<<endl;

    io->flush();
    double online_commit_aag_time = 0;
    auto timer_2 = chrono::high_resolution_clock::now(); 
    cout << "------commit aag------" << endl;
    cnf = CAIG(aag);
    pair<vector<clause>,vector<vector<int64_t>>>  c_design_ands = cnf.get_design_ands();
    pair<vector<clause>,vector<vector<int64_t>>>  c_design_inits = cnf.get_design_inits();
    pair<vector<clause>, vector<vector<int64_t>>> c_design_trans = cnf.get_design_trans(max_index);
    pair<vector<clause>, vector<vector<int64_t>>> c_unroll_design_ands = cnf.get_unroll_design_ands(max_index);

    auto timer_3 = chrono::high_resolution_clock::now();
    online_commit_aag_time = chrono::duration<double>(timer_3 - timer_2).count();
    cout<<"online_commit_aag_time: "<<online_commit_aag_time<<endl;

    //Init(s) ∧ ¬II(s) ( Init(s) => II(s) ) 
    //property_aag latch init
    //design_aag latch init
    //property_aag ands
    //design_aag ands
    //lemmas ands
    //neg_inv

    //II(s) ∧ ¬P(s)
    // design_ands
    // property_ands
    // lemmas_ands
    // inv
    // neg_p

    //T(s,s') ∧ II(s) ∧ ¬II(s') ( T(s,s') ∧ II(s) => II(s') )
    //design_ands
    //property_ands
    //lemmas_ands
    //inv
    //design_trans
    //property_trans
    //unroll_design_ands
    //unroll_property_ands
    //unroll_lemmas_ands
    //neg_unroll_inv


    // cout<<"ltl_time: "<<ltl_time<<endl;
    // cout<<"inv_time: "<<abc_time<<endl;





    vector<pair<vector<clause>, vector<vector<int64_t>>>> pairs1 = {c_design_ands, c_property_ands, c_lemmas_ands, c_neg_inv_or_neg_p, c_design_inits, c_property_init,c_constraint};
    pair<vector<clause>, vector<vector<int64_t>>> merged_pair = merge_pairs(pairs1); 
    // vector<pair<vector<clause>, vector<vector<int64_t>>>> pairs2 = {c_design_ands, c_property_ands, c_lemmas_ands, c_inv, c_neg_p,c_constraint};
    // pair<vector<clause>, vector<vector<int64_t>>> merged_pair2 = merge_pairs(pairs2);
    vector<pair<vector<clause>, vector<vector<int64_t>>>> pairs3 = {c_design_ands, c_property_ands, c_lemmas_ands, c_inv_and_p, c_design_trans, c_property_trans, c_unroll_design_ands, c_unroll_property_ands, c_unroll_lemmas_ands,c_unroll_neg_inv_or_neg_p ,c_constraint,c_unroll_constraint};
    pair<vector<clause>, vector<vector<int64_t>>> merged_pair3 = merge_pairs(pairs3);
    cout << "------processing ZKUNSAT base check------" << endl;
    tuple<double, double, double> cost1 =  process_zkunsat(merged_pair,property_aag,"init_neg_inv");
    // tuple<double, double, double> cost2 =  process_zkunsat(merged_pair2,property_aag,"inv_neg_p");
    cout << "------processing ZKUNSAT step check------" << endl;
    tuple<double, double, double> cost3 =  process_zkunsat(merged_pair3,property_aag,"trans_inv_neg_inv_prime");
    double base_cost_input = get<0>(cost1);
    double base_cost_access = get<1>(cost1);
    double base_cost_resolve = get<2>(cost1);

    double step_cost_input = get<0>(cost3);
    double step_cost_access = get<1>(cost3);
    double step_cost_resolve = get<2>(cost3);

    cout<<"base_cost_input: "<<base_cost_input<<endl;
    cout<<"base_cost_access: "<<base_cost_access<<endl;
    cout<<"base_cost_resolve: "<<base_cost_resolve<<endl;
    cout<<"step_cost_input: "<<step_cost_input<<endl;
    cout<<"step_cost_access: "<<step_cost_access<<endl;
    cout<<"step_cost_resolve: "<<step_cost_resolve<<endl;

    cout << "------validation------" << endl;
    check_zero_MAC(zero_block, 1);
    bool cheat = finalize_zk_bool<BoolIO<NetIO>>();
    if(cheat)error("cheat! : check fail on finalize_zk_bool\n");

    uint64_t  counter = 0;

    for(int i = 0; i < threads; ++i) {
        counter = ios[i]->counter + counter;
        delete ios[i]->io;
        delete ios[i];
    }
    cout << "communication:" << counter << endl;
    cout << "----end----" << endl;

    return 0;
}