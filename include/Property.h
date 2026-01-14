#include <iostream>
#include <vector>
#include <string>
#include <cstring>  // For memcpy
#include "AAGParser.h"
using namespace std;
void send_vector_string(vector<string> &annotations);
vector<string> recv_vector_string();
void send_vector_int(vector<int> &numbers);
vector<int> recv_vector_int();

void save_AAG_to_filepath(const AAG& aig, const string& filename);
string get_aag_from_ltl(const string& ltl_file_path);
string get_property(const string& ltl_file_path);
