#include "database.h"
#include <iostream>
#include <string>
#include <fstream>

int main(int argc, char* argv[]) {
    Execution engine;
    Parser parser;

    if (argc == 3 && std::string(argv[1]) == "save") {
        try {
            std::ifstream temp_file("/tmp/database_last_state.txt");
            if (!temp_file.is_open()) {
                std::cerr << "Error: No previous database state found. Run make <filename>.sql first" << std::endl;
                return 1;
            }
            temp_file.close();
            
            engine.load_database("/tmp/database_last_state.txt");
            engine.save_database(argv[2]);
            std::cout << "Database saved to " << argv[2] << std::endl;
        } catch (std::runtime_error &e) {
            std::cerr << e.what() << std::endl;
            return 1;
        }
        return 0;
    } else if (argc == 4 && std::string(argv[1]) == "load") {
        try {
            engine.load_database(argv[2]);
            
            std::ifstream sql_file(argv[3]);
            if (!sql_file.is_open()) {
                std::cerr << "Error: Could not open SQL file " << argv[3] << std::endl;
                return 1;
            }
            
            std::string file_input;
            std::string line;
            while (std::getline(sql_file, line)) {
                file_input += line + "\n";
            }
            sql_file.close();
            
            std::vector<Query> queries = parser.parse_file(file_input);
            for (int i = 0; i < queries.size(); i++) {
                if (queries[i].type == QueryType::SELECT) {
                    std::cout << engine.execute_select(queries[i]);
                } else {
                    engine.execute_query(queries[i]);
                }
            }
            
            engine.save_database("/tmp/database_last_state.txt");
        } catch (std::runtime_error &e) {
            std::cerr << e.what() << std::endl;
            return 1;
        }
        return 0;
    }

    std::string file_input;
    std::string line;
    
    while (std::getline(std::cin, line)) {
        file_input += line;
    }

    try {
        std::vector<Query> queries = parser.parse_file(file_input);

        for (int i = 0; i < queries.size(); i++) {
            if (queries[i].type == QueryType::SELECT) {
                std::cout << engine.execute_select(queries[i]);
            } else {
                engine.execute_query(queries[i]);
            }
        }
        
        engine.save_database("/tmp/database_last_state.txt");
    }
    catch (std::runtime_error &e){
        std::cerr << e.what() << std::endl;
        return 1;
    }

    return 0;
}