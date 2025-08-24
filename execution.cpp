#include "database.h"
#include <sstream>
#include <fstream>
#include <cstdlib>
#include <iostream>
#include <algorithm>
#include <iomanip>
#include <variant>

Condition create_condition(Table& table, std::string data, Value value, WhereOperator op, std::string& original_query) {
    int data_idx = -1;
    for (int i = 0; i < table.data.size(); i++) {
        if (table.data[i].name == data) {
            data_idx = i;
            break;
        }
    }
    
    if (data_idx == -1){
        throw std::runtime_error("Error in query: " + original_query + "\nError message: Column '" + data + "' not found");
    }

    return [data_idx, value, op](Row &row) -> bool {
        if (std::holds_alternative<int>(value) && std::holds_alternative<int>(row.values[data_idx]))
        {
            int val1 = std::get<int>(value);
            int val2 = std::get<int>(row.values[data_idx]);
            if (op == WhereOperator::EQUAL) return val1 == val2;
            else if (op == WhereOperator::NOT_EQUAL) return val1 != val2;
            else if (op == WhereOperator::LESS_THAN) return val2 < val1;
            else if (op == WhereOperator::GREATER_THAN) return val2 > val1;
            else if (op == WhereOperator::LESS_EQUAL) return val2 <= val1;
            else if (op == WhereOperator::GREATER_EQUAL) return val2 >= val1;
        }
        else if (std::holds_alternative<std::string>(value) && std::holds_alternative<std::string>(row.values[data_idx])) {
            std::string val1 = std::get<std::string>(value);
            std::string val2 = std::get<std::string>(row.values[data_idx]);
            if (op == WhereOperator::EQUAL) return val1 == val2;
            else if (op == WhereOperator::NOT_EQUAL) return val1 != val2;
            else if (op == WhereOperator::LESS_THAN) return val2 < val1;
            else if (op == WhereOperator::GREATER_THAN) return val2 > val1;
            else if (op == WhereOperator::LESS_EQUAL) return val2 <= val1;
            else if (op == WhereOperator::GREATER_EQUAL) return val2 >= val1;
        }
        return false;
    };
}

void print_border(std::string &output, std::vector<int> &col_widths) {
    output += "+";
    for (int i = 0; i < col_widths.size(); i++) {
        output += std::string(col_widths[i] + 2, '-') + "+";
    }
    output += "\n";
}

std::string padding(std::string &headers, int width) {
    return headers + std::string(width - headers.size(), ' ');
}

void print_row(std::string &output, std::vector<std::string> &headers, std::vector<int> &col_widths) {
    output += "|";
    for (int i = 0; i < headers.size(); i++) {
        output += " " + padding(headers[i], col_widths[i]) + " |";
    }
    output += "\n";
}

std::string make_table(std::vector<Row> rows, std::vector<std::string> headers){

    if (headers.empty()){
        return "";
    }
    std::string output;
    std::vector<int> col_widths(headers.size());

    for (int i = 0; i < headers.size(); i++){
        col_widths[i] = headers[i].size();
    }

    for (int j = 0; j < rows.size(); j++) {
        Row row = rows[j];
        for (int k = 0; k < row.values.size() && k < col_widths.size(); k++) {
            std::string val;
            if (std::holds_alternative<int>(row.values[k])) {
                val = std::to_string(std::get<int>(row.values[k]));
            } else {
                val = std::get<std::string>(row.values[k]);
            }
            if (val.size() > col_widths[k]) {
                col_widths[k] = val.size();
            }
        }
    }

    print_border(output, col_widths);
    print_row(output, headers, col_widths);
    print_border(output, col_widths);

    for (int i = 0; i < rows.size(); i++) {
        std::vector<std::string> row_values;
        for (int j = 0; j < std::min(rows[i].values.size(), col_widths.size()); j++) {
            if (std::holds_alternative<int>(rows[i].values[j])) {
                row_values.push_back(std::to_string(std::get<int>(rows[i].values[j])));
            } else {
                row_values.push_back(std::get<std::string>(rows[i].values[j]));
            }
        }
        print_row(output, row_values, col_widths);
    }

    print_border(output, col_widths);
    return output;
}

void Execution::execute_query(Query &query) {
    switch (query.type) {
    case QueryType::CREATE:
        execute_create(query);
        break;
    case QueryType::INSERT:
        execute_insert(query);
        break;
    case QueryType::DELETE:
        execute_delete(query);
        break;
    case QueryType::UPDATE:
        execute_update(query);
        break;
    default:
        throw std::runtime_error("Error in query: " + query.original_text + "\nError message: Unknown query type");
    }
}

std::string Execution::execute_select(Query &query) {
    Table& table = db.get_table(query.table_name, query.original_text);

    Condition condition = nullptr;
    if (query.has_where) {
        condition = create_condition(table, query.where_data, query.where_value, query.where_operator, query.original_text);
    }

    std::vector<std::string> headers;
    if (query.data_names.size() == 1 && query.data_names[0] == "*") {
        for (int i = 0; i < table.data.size(); ++i) {
            headers.push_back(table.data[i].name);
        }
    } else {
        headers = query.data_names;
    }

    std::vector<Row> rows = table.select(headers, condition, query.original_text);

    return make_table(rows, headers);
}

void Execution::execute_create(Query &query) {
    db.create(query.table_name, query.data, query.original_text);
}

void Execution::execute_insert(Query &query) {
    Table& table = db.get_table(query.table_name, query.original_text);

    for (int i = 0; i < query.value_sets.size(); i++)
    {
        std::vector<Value> value_set = query.value_sets[i];

        if (!query.data_names.empty() && value_set.size() != query.data_names.size()){
            throw std::runtime_error("Error in query: " + query.original_text + "\nError message: Column count doesn't match value count");
        }

        if (query.data_names.empty() && value_set.size() != table.data.size()) {
            throw std::runtime_error("Error in query: " + query.original_text + "\nError message: Column count doesn't match value count");
        }
        
        std::vector<Value> row_values(table.data.size());

        for (int i = 0; i < table.data.size(); i++)
        {
            if (table.data[i].type == DataType::INT) {
                row_values[i] = 0;
            } else {
                row_values[i] = std::string("");
            }
        }

        if (query.data_names.empty()) {
            for (int i = 0; i < value_set.size() && i < table.data.size(); i++) {
                DataType expected_type = table.data[i].type;
                Value value = value_set[i];
                
                if (expected_type == DataType::INT && !std::holds_alternative<int>(value)) {
                    throw std::runtime_error("Error in query: " + query.original_text + "\nError message: Column '" + table.data[i].name + "' expects INT but got STR");
                }
                if (expected_type == DataType::STR && !std::holds_alternative<std::string>(value)) {
                    throw std::runtime_error("Error in query: " + query.original_text + "\nError message: Column '" + table.data[i].name + "' expects STR but got INT");
                }
                
                row_values[i] = value_set[i];
            }
        } else {
            for (int i = 0; i < value_set.size(); i++)
            {
                int data_idx = -1;
                for (int j = 0; j < table.data.size(); j++) {
                    if (table.data[j].name == query.data_names[i]) {
                        data_idx = j;
                        break;
                    }
                }
                if (data_idx == -1) {
                    throw std::runtime_error("Error in query: " + query.original_text + "\nError message: Column '" + query.data_names[i] + "' does not exist in table '" + table.name + "'");
                }
                
                DataType expected_type = table.data[data_idx].type;
                Value value = value_set[i];
                
                if (expected_type == DataType::INT && !std::holds_alternative<int>(value)) {
                    throw std::runtime_error("Error in query: " + query.original_text + "\nError message: Type mismatch: Column '" + query.data_names[i] + "' expects INT but got string value");
                }
                if (expected_type == DataType::STR && !std::holds_alternative<std::string>(value)) {
                    throw std::runtime_error("Error in query: " + query.original_text + "\nError message: Type mismatch: Column '" + query.data_names[i] + "' expects STR but got integer value");
                }
                
                row_values[data_idx] = value_set[i];
            }
        }

        table.insert(row_values);
    }
}

void Execution::execute_delete(Query &query) {
    Table& table = db.get_table(query.table_name, query.original_text);

    Condition condition = nullptr;
    if (query.has_where) {
        condition = create_condition(table, query.where_data, query.where_value, query.where_operator, query.original_text);
    }

    table.deletee(condition);
}

void Execution::execute_update(Query &query) {
    Table& table = db.get_table(query.table_name, query.original_text);

    Condition condition = nullptr;
    if (query.has_where)
    {
        condition = create_condition(table, query.where_data, query.where_value, query.where_operator, query.original_text);
    }

    table.update(query.set_data, query.set_value, condition, query.original_text);
}

void Execution::save_database(const std::string &filename) {
    db.save_to_file(filename);
}

void Execution::load_database(const std::string &filename) {
    db.load_from_file(filename);
}

