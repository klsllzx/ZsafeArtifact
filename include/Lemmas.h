#pragma once
#include <string>
#include <vector>
#include "AAGParser.h"
using namespace std;

vector<vector<int64_t>> parse_lemmas_from_rIC3(const string& filename, const AAG &aag);
string run_rIC3(const std::string& filename);
vector<int> extract_lemmas_size (const vector<vector<int64_t>>& lemmas);
int extract_tseytin_width(const vector<vector<int64_t>>& lemmas);
void save_lemmas_to_file(const vector<vector<int64_t>> &lemmas, const string &filename);
string read_config(const string &file_path);