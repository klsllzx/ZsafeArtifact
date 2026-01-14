#include "Lemmas.h"
#include <vector>
#include <iostream>
#include <fstream>
#include <string>
#include <regex>
#include "AAGParser.h"
#include <cstdlib>
#include <filesystem>
#include "commons.h"

using namespace std;
namespace fs = std::filesystem;

string run_rIC3(const string& filename) {
    // Construct the new AIG file path
    string aag_filepath = working_dir + "/" + filename;
    string inv_file_name = base_name + ".inv";
    // string inv_file_name = "Invariant.txt";
    string inv_file_path = working_dir + "/" + inv_file_name;
    string config_file_path = working_dir + "/config.txt";
    // If the inv file already exists, remove it
    if (std::filesystem::exists(inv_file_path)) {
        cout << "File " << inv_file_path << " exists. Removing it." << endl;
        filesystem::remove(inv_file_path);
    }
    // Construct the command
    string pre_rIC3_cmd = "/home/ubuntu/rIC3/target/release/rIC3 " + aag_filepath + " > " + config_file_path;
    cout << "Executing pre_rIC3 command: " << pre_rIC3_cmd << endl;
    int status_0 = system(pre_rIC3_cmd.c_str());
    string config = read_config(config_file_path);
    string rIC3_cmd = "/home/ubuntu/rIC3/target/release/rIC3 --no-abc -e "+ config  +" "+aag_filepath + " > " + inv_file_path;

    cout << "Executing rIC3 command: " << rIC3_cmd << endl;

    // Run the command and capture output
    int status_1 = system(rIC3_cmd.c_str());
    // status is not stable, we ignore it
    // Check for errors 
    // if (status != 20) {
    //     cerr <<"status is: " << status << endl;
    //     cerr << "Error: rIC3 failed to run IC3 on " << aag_filepath << endl;
    //     exit(EXIT_FAILURE);
    // }
    
    return inv_file_name;
}
string read_config(const string &file_path) {
    ifstream file(file_path);
    if (!file) {
        throw runtime_error("Error opening file: " + file_path);
    }
    
    const string prefix = "best configuration: ";
    string line;
    
    while (getline(file, line)) {
        // Check if the line starts with the prefix
        if (line.compare(0, prefix.size(), prefix) == 0) {
            return line.substr(prefix.size());
        }
    }
    
    throw runtime_error("Best configuration not found in file: " + file_path);
}
vector<vector<int64_t>> parse_lemmas_from_rIC3(const string& filename, const AAG &aag) {
    // return the aag lemmas of aag symbols
    cout << "running rIC3 is: " << endl;
    // string inv_file_name = run_rIC3(filename);
    // if inv exists, parse the lemmas
    string inv_file_name = base_name + ".inv";

    string inv_file_path = working_dir + "/" + inv_file_name;
    cout << "Parsing lemmas from " << inv_file_path << endl;
    ifstream file(inv_file_path);
    vector<vector<int64_t>> lemmas;
    if (!file) {
        throw runtime_error("Error opening file: " + inv_file_path);
    }
    string line;
    bool start = false;
    int lemma_size = 0;
    regex lemma_pattern(R"(Lemma: \[(-?\d+(?:, -?\d+)*)\])");
    regex number_pattern(R"(-?\d+)");
    while (getline(file, line)) {
        if (line.find("Found Lemma: ") == 0) {
            regex pattern(R"(Found Lemma:\s*(\d+))");
            smatch match;
            start = true;

            if (regex_search(line, match, pattern)) {
                lemma_size = stoi(match[1]);
            } else {
                cerr << "No match found for size of lemmas." << std::endl;
                exit(EXIT_FAILURE);
            }
            if (lemma_size == 0) {
                return lemmas; // lemma is false, inv is true 
            }
        }else if (start && lemma_size == 0){
            break;
        }
        else if (start) {
            // cout << "prcessing line: " << line << endl;
            lemma_size--;
            std::smatch match;
            if (regex_search(line, match, lemma_pattern)) { 
                // cout << "Extracted numbers from: \"" << line << "\" -> ";
            
                string number_string = match[1].str(); // Extract the number list
                vector<int64_t> lemma;
    
                sregex_iterator iter(number_string.begin(), number_string.end(), number_pattern);
                sregex_iterator end;
    
                while (iter != end) {
                    int64_t lit = stoi(iter->str());
                    // cout << "get the lit: " << lit << endl;
                    // cout << "lemmas lit is: " << lit << endl;
                    // int index = abs(lit)-1;
                    // int aag_index= rIC3_map[index];
                    int aag_index = abs(lit)*2;
                    // if (index >=aag.header.inputs+ aag.header.latches){
                    //     cout << "Lemma includs innard: aag_index is :"<< aag_index << endl;
                    // }
                    // cout << "aag_index is: " << aag_index << endl;
                    if (lit > 0) {
                        lemma.emplace_back(aag_index+ 1);
                    }
                    else{
                        lemma.emplace_back(aag_index); // Convert string to int 
                    }
                    ++iter;
                }
                lemmas.emplace_back(lemma);
                // for (int num : lemma) {
                //     std::cout << num << " ";
                // }
                // std::cout << std::endl;
            }
            else{
                cerr << "No match found. No lemmas presented" << std::endl;
                exit(EXIT_FAILURE); 
            }
        }
        else{
            continue;
        }

    }

    file.close();
    return lemmas;

}
vector<int> extract_lemmas_size (const vector<vector<int64_t>>& lemmas){
    vector<int> lemmas_size;
    for (const auto & lemma : lemmas){
        lemmas_size.emplace_back(lemma.size());
    }   
    return lemmas_size;
}
int extract_tseytin_width(const vector<vector<int64_t>>& lemmas) {
    int max_width = lemmas.empty() ? 0 : lemmas.size();
    for (const auto & lemma : lemmas) {
        if (lemma.size() > max_width) {
            max_width = lemma.size();
        }
    }
    return max_width;
}
void save_lemmas_to_file(const vector<vector<int64_t>> &lemmas, const string &filename) {
    string filepath = working_dir + "/" + filename;
    ofstream lemma_file(filepath);
    if (!lemma_file.is_open()) {
        cerr << "Error: Could not open file " << filename << " for writing lemmas!" << endl;
        return;
    }

    for (const auto &lemma : lemmas) {
        for (const auto &var : lemma) {
            lemma_file << var << " ";
        }
        lemma_file << '\n'; // Newline for each lemma
    }

    lemma_file.close();
    cout << "Lemmas successfully saved to " << filename << endl;
}