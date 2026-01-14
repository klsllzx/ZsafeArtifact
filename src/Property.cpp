#include <iostream>
#include <vector>
#include <string>
#include <cstring>  // For memcpy
#include "Property.h"
#include "commons.h"
#include <filesystem>
using namespace std;
namespace fs = std::filesystem;
// Function to send a vector<string>
void send_vector_string(vector<string> &annotations) {
    // Send the number of strings first
    size_t vector_size = annotations.size();
    io->send_data(&vector_size, sizeof(vector_size));

    // Send each string's length and content
    for (const auto &str : annotations) {
        size_t str_length = str.size();
        io->send_data(&str_length, sizeof(str_length)); // Send length of the string
        io->send_data(str.c_str(), str_length); // Send actual string data
    }
}


// Function to receive a vector<string>
vector<string> recv_vector_string() {
    vector<string> annotations;

    // Receive the number of strings
    size_t vector_size;
    io->recv_data(&vector_size, sizeof(vector_size));

    // Receive each string
    for (size_t i = 0; i < vector_size; i++) {
        // Receive string length
        size_t str_length;
        io->recv_data(&str_length, sizeof(str_length));

        // Receive actual string content
        char *buffer = new char[str_length + 1]; // +1 for null terminator
        io->recv_data(buffer, str_length);
        buffer[str_length] = '\0';  // Null-terminate the string
        cout << "Received string: " << buffer << endl;
        // Store in vector
        annotations.emplace_back(buffer);

        // Free buffer memory
        delete[] buffer;
    }

    return annotations;
}


void send_vector_int(vector<int> &numbers) {
    // Send the number of elements first
    size_t vector_size = numbers.size();
    io->send_data(&vector_size, sizeof(vector_size));

    // Send the actual data (entire vector at once)
    io->send_data(numbers.data(), vector_size * sizeof(int));
}

vector<int> recv_vector_int() {
    vector<int> numbers;

    // Receive the number of elements
    size_t vector_size;
    io->recv_data(&vector_size, sizeof(vector_size));

    // Resize vector to hold incoming data
    numbers.resize(vector_size);

    // Receive the actual data (entire vector at once)
    io->recv_data(numbers.data(), vector_size * sizeof(int));

    return numbers;
}


void save_AAG_to_filepath(const AAG& aag, const string& filename) {
    ofstream outFile(filename);  // Open file in write mode
    if (!outFile) {
        cerr << "Error: Unable to open file " << filename << endl;
        return;
    }

    outFile << aag;  // Use the overloaded operator<< to write AAG to the file
    outFile.close(); // Close the file

    cout << "AIG successfully saved to " << filename << endl;
}

string get_aag_from_ltl(const string& ltl_filepath){
    string aag_filepath;
    string property_aag_name;
    if (party == ALICE) {
        aag_filepath = working_dir + "/" + "Alice_fake_design.aag";
        property_aag_name = "Alice_ltl_property.aag";
    }
    else {
        aag_filepath = working_dir + "/" + "Bob_fake_design.aag";
        property_aag_name = "Bob_ltl_property.aag";
    }
    string property_aag_file_path = working_dir + "/" +property_aag_name;
    string property = get_property(ltl_filepath);
    cout << "LTL property is : " << property << endl;
    string ltl2aag_command = "MChyper/src/Main " + aag_filepath + " " + property+ " "+ property_aag_file_path;
    cout << "LTL2AAG command: " << ltl2aag_command << endl;
    int mchyper_status = system(ltl2aag_command.c_str());
 
    if (mchyper_status != 0) {
         cerr << "Error: Failed to run LTL2AAG on " << aag_filepath << endl;
         exit(EXIT_FAILURE);
    }
    return property_aag_name; 

}


string get_property(const string& ltl_filepath) {
    ifstream file(ltl_filepath);  // Open the file
    if (!file) {
        cerr << "Error: Unable to open file " << ltl_filepath << endl;
        exit(EXIT_FAILURE);
    }

    string property;
    if (getline(file, property)) {  // Read the first line
        cout << "Reading property : " << property << endl;
    } else {
        cerr << "Error: File is empty or unreadable." << endl;
        exit(EXIT_FAILURE);
    }

    file.close();  // Close the file
    return property;
}