#include "database.h"
#include <sstream>
#include <iostream>
#include <algorithm>
#include <iomanip>
#include <memory>
#include <sstream>
#include <fstream>

// Table
Table::Table(std::string table_name, std::vector<Data> data)
    : name(table_name), data(data) {}

void Table::insert(std::vector<Value> values) {
    Row row;
    row.values.resize(data.size());

    for (int i = 0; i < data.size(); i++) {
        if (i < values.size()) {
            row.values[i] = values[i];
        } else {
            if (data[i].type == DataType::INT) {
                row.values[i] = 0;
            } else {
                row.values[i] = std::string("");
            }
        }
    }

    rows.push_back(row);
}

void Table::deletee(std::function<bool(Row &)> condition) {
    if (condition == nullptr) {
        rows.clear();
        return;
    }

    std::vector<Row> new_rows;
    for (int i = 0; i < rows.size(); i++) {
        if (!condition(rows[i])) {
            new_rows.push_back(rows[i]);
        }
    }
    rows = new_rows;
}

void Table::update(std::string data_name, Value new_value, Condition condition, std::string &original_query) {
    int data_idx = -1;
    for (int i = 0; i < data.size(); i++) {
        if (data[i].name == data_name) {
            data_idx = i;
            break;
        }
    }
    
    if (data_idx == -1) {
        throw std::runtime_error("Error in query: " + original_query + "\nError message: " + data_name + " not found");
    }

    for (int i = 0; i < rows.size(); i++) {
        if (condition == nullptr || condition(rows[i])) {
            rows[i].values[data_idx] = new_value;
        }
    }
}

std::vector<Row> Table::select(std::vector<std::string> data_names, Condition condition, std::string &original_query) {
    std::vector<Row> result;

    for (int i = 0; i < rows.size(); i++) {
        if (condition == nullptr || condition(rows[i])) {
            Row selected_row;

            for (int j = 0; j < data_names.size(); j++) {
                int idk = -1;
                for (int k = 0; k < data.size(); k++) {
                
                    if (data[k].name == data_names[j]) {
                        idk = k;
                        break;
                    }
                }

                if (idk == -1) {
                    throw std::runtime_error("Error in query: " + original_query + "\nError message: Column(s) " + data_names[j] + " not found");
                }
                selected_row.values.push_back(rows[i].values[idk]);
            }

            result.push_back(selected_row);
        }
    }

    return result;
}

// DB
void Database::create(std::string name, std::vector<Data> data, std::string &original_query) {
    for (int i = 0; i < tables.size(); i++) {
        if (tables[i].name == name) {
            throw std::runtime_error("Error in query: " + original_query + "\nError message: Table " + name + " already exists");
        }
    }

    tables.push_back(Table(name, data));
}

Table& Database::get_table(std::string name, std::string &original_query) {
    for (int i = 0; i < tables.size(); i++) {
        if (tables[i].name == name) {
            return tables[i];
        }
    }
    throw std::runtime_error("Error in query: " + original_query + "\nError message: Table " + name + " not found");
}

void Database::save_to_file(const std::string &filename) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Error: Cannot open file " + filename );
    }
    
    for (int i = 0; i < tables.size(); i++) {
        file << tables[i].name;
        for (int j = 0; j < tables[i].data.size(); j++) {
            file << "|" << tables[i].data[j].name << " " << (tables[i].data[j].type == DataType::INT ? "INT" : "STR");
        }
        file << std::endl;
        
        for (int j = 0; j < tables[i].rows.size(); j++) {
            for (int k = 0; k < tables[i].rows[j].values.size(); k++) {
                if (k > 0) 
                {file << "|";}
                if (std::holds_alternative<int>(tables[i].rows[j].values[k])) {
                    file << std::get<int>(tables[i].rows[j].values[k]);
                } else {
                    std::string str = std::get<std::string>(tables[i].rows[j].values[k]);
                    file << str;
                }
            }
            file << std::endl;
        }
    }
    
    file.close();
}

void Database::load_from_file(const std::string &filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Error: Cannot open file " + filename);
    }
    
    tables.clear();
    
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        
        std::string table_name;
        std::vector<Data> columns;
        
        std::vector<std::string> parts;
        std::string current = "";
        for (int i = 0; i < line.length(); i++) {
            if (line[i] == '|') {
                parts.push_back(current);
                current = "";
            } else {
                current += line[i];
            }
        }
        parts.push_back(current);
        
        table_name = parts[0];
        
        for (int i = 1; i < parts.size(); i++) {
            std::string col_name = "";
            std::string col_type = "";
            bool found_space = false;
            
            for (int j = 0; j < parts[i].length(); j++) {
                if (parts[i][j] == ' ') {
                    found_space = true;
                }
                
                if (parts[i][j] != ' ' && !found_space) {
                    col_name += parts[i][j];
                } else if (parts[i][j] != ' ' && found_space) {
                    col_type += parts[i][j];
                }
            }
            
            DataType type;
            if (col_type == "INT") {
                type = DataType::INT;
            } else {
                type = DataType::STR;
            }
            columns.push_back({col_name, type});
        }
        
        Table new_table(table_name, columns);
        
        while (std::getline(file, line) && !line.empty()) {
            std::vector<Value> values;
            std::vector<std::string> row_parts;
            std::string current = "";
            for (int i = 0; i < line.length(); i++) {
                if (line[i] == '|') {
                    row_parts.push_back(current);
                    current = "";
                } else {
                    current += line[i];
                }
            }
            row_parts.push_back(current);
            
            for (int i = 0; i < columns.size() && i < row_parts.size(); i++) {
                if (columns[i].type == DataType::INT) {
                    values.push_back(std::stoi(row_parts[i]));
                } else {
                    values.push_back(row_parts[i]);
                }
            }
            
            new_table.insert(values);
        }
        
        tables.push_back(new_table);
    }
    
    file.close();
}

