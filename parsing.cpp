#include "database.h"
#include <regex>
#include <sstream>
#include <cctype>
#include <iostream>
#include <string>
#include <map>
#include <cassert>

Value parse_value(std::string word) {
    try {
        int num = std::stoi(word);
        return num;
    }
    catch (...) {
        return word;
    }

    return word;
}

DataType parse_type(std::string word) {
    if (word == "int") {
        return DataType::INT;
    }
    else if (word == "str") {
        return DataType::STR;
    }
    else {
        throw std::runtime_error("Unknown data type: " + word);
    }
}

WhereOperator parse_operator(std::string word) {
    if (word == "=") {
        return WhereOperator::EQUAL;
    }
    else if (word == "!=") {
        return WhereOperator::NOT_EQUAL;
    }
    else if (word == "<") {
        return WhereOperator::LESS_THAN;
    }
    else if (word == ">") {
        return WhereOperator::GREATER_THAN;
    }
    else if (word == "<=") {
        return WhereOperator::LESS_EQUAL;
    }
    else if (word == ">=") {
        return WhereOperator::GREATER_EQUAL;
    }
    else {
        throw std::runtime_error("Unknown operator: " + word);
    }
}

std::vector<std::string> split_into_words(std::string &input) {
    std::vector<std::string> words;
    
    std::regex pattern("\"([^\"]*)\"|'([^']*)'|!=|<=|>=|[(),=<>*]|-?[0-9]+|[a-zA-Z_][a-zA-Z0-9_]*");
    
    std::sregex_iterator start(input.begin(), input.end(), pattern);
    std::sregex_iterator end;
    
    for (std::sregex_iterator i = start; i != end; i++) {
        std::smatch match = *i;
        if (match[1].matched) {
            words.push_back(match[1].str());
        } else if (match[2].matched) {
            words.push_back(match[2].str());
        } else {
            words.push_back(match.str());
        }
    }
    
    return words;
}

Query parse_create(std::vector<std::string> words, std::string& original_text) {
    Query query;
    query.type = QueryType::CREATE;

    if (words.size() < 4 || words[0] != "CREATE" || words[1] != "TABLE") {
        throw std::runtime_error("Error in query: " + original_text + "\nError message: Invalid CREATE syntax");
    }

    query.table_name = words[2];

    if (words[3] != "(") {
        throw std::runtime_error("Error in query: " + original_text + "\nError message: Expected '(' after table name");
    }

    int i = 4;
    bool expecting_column = true;
    
    //() or (
    if (i >= words.size()) {
        throw std::runtime_error("Error in query: " + original_text + "\nError message: Expected column definitions after '('");
    }
    if (words[i] == ")") {
        throw std::runtime_error("Error in query: " + original_text + "\nError message: Table must have at least one column");
    }
    
    while (i < words.size() && words[i] != ")") {
        if (expecting_column) {
            // (, name type) or (name type,, name type) 
            if (words[i] == ",") {
                throw std::runtime_error("Error in query: " + original_text + "\nError message: Expected column name");
            }
            
            std::string column_name = words[i++];

            // (id str, id str)
            for (int j = 0; j < query.data.size(); j++) {
                if (query.data[j].name == column_name) {
                    throw std::runtime_error("Error in query: " + original_text + "\nError message: Duplicate column name '" + column_name + "'");
                }
            }

            // (name or (name,) or (name)
            if (i >= words.size() || words[i] == "," || words[i] == ")") {
                std::string found = (i >= words.size()) ? "end of input" : words[i];
                throw std::runtime_error("Error in query: " + original_text + "\nError message: Expected data type after column name '" + column_name + "'");
            }
            
            // (name xyz)
            DataType data_type;
            try {
                data_type = parse_type(words[i]);
            } catch (std::exception& e) {
                throw std::runtime_error("Error in query: " + original_text + "\nError message: Invalid data type '" + words[i] + "' for column '" + column_name + "'");
            }
            
            Data data_item;
            data_item.name = column_name;
            data_item.type = data_type;
            query.data.push_back(data_item);
            
            i++;
            expecting_column = false; 
            
        } else {
            if (words[i] == ",") {
                i++; 
                expecting_column = true;
                
                // (name type,)
                if (i < words.size() && words[i] == ")") {
                    throw std::runtime_error("Error in query: " + original_text + "\nError message: Unexpected ','");
                }
            } else {
                // (name type name type)
                throw std::runtime_error("Error in query: " + original_text + "\nError message: Expected ',' or ')'");
            }
        }
    }

    // (name type or (name type,
    if (i >= words.size() || words[i] != ")") {
        if (expecting_column) {
            throw std::runtime_error("Error in query: " + original_text + "\nError message: Expected column name");
        } else {
            throw std::runtime_error("Error in query: " + original_text + "\nError message: Expected ')'");
        }
    }
    
    i++;
    
    // (name type) ...;
    if (i < words.size()) {
        throw std::runtime_error("Error in query: " + original_text + "\nError message: Unexpected token after table definition");
    }

    return query;
}

Query parse_insert(std::vector<std::string> words, std::string& original_text) {
    Query query;
    query.type = QueryType::INSERT;

    if (words.size() < 4 || words[0] != "INSERT" || words[1] != "INTO") {
        throw std::runtime_error("Error in query: " + original_text + "\nError message: Invalid INSERT syntax");
    }

    query.table_name = words[2];

    int i = 3;
    
    if (words[i] == "(") {
        i++;
        while (i < words.size() && words[i] != ")") {
            std::string column_name = words[i];
            
            // (id, id)
            for (int j = 0; j < query.data_names.size(); j++) {
                if (query.data_names[j] == column_name) {
                    throw std::runtime_error("Error in query: " + original_text + "\nError message: Duplicate column name '" + column_name + "'");
                }
            }
            
            query.data_names.push_back(column_name);
            i++;
            
            if (i < words.size() && words[i] == ",") {
                i++;
                // (name,)
                if (i < words.size() && words[i] == ")") {
                    throw std::runtime_error("Error in query: " + original_text + "\nError message: Unexpected ',' in column list");
                }
            } else if (i < words.size() && words[i] != ")") {
                // (name name)
                throw std::runtime_error("Error in query: " + original_text + "\nError message: Expected ',' or ')' after column name");
            }
        }
        // (name, or (name
        if (i >= words.size() || words[i] != ")") {
            throw std::runtime_error("Error in query: " + original_text + "\nError message: Expected ')' after column list");
        }
        i++;
    }

    if (i >= words.size() || words[i] != "VALUES") {
        throw std::runtime_error("Error in query: " + original_text + "\nError message: Missing VALUES");
    }

    i++;

    if (i >= words.size()) {
        throw std::runtime_error("Error in query: " + original_text + "\nError message: Missing values");
    }

    while (i < words.size()) {
        if (words[i] != "(") {
            throw std::runtime_error("Error in query: " + original_text + "\nError message: Expected '(' before values");
        }
        i++;

        std::vector<Value> value_set;
        while (i < words.size() && words[i] != ")") {
            value_set.push_back(parse_value(words[i]));
            i++;
            
            if (i < words.size() && words[i] == ",") {
                i++; 
                // (value,)
                if (i < words.size() && words[i] == ")") {
                    throw std::runtime_error("Error in query: " + original_text + "\nError message: Unexpected ',' in values list");
                }
            } else if (i < words.size() && words[i] != ")") {
                // (value value)
                throw std::runtime_error("Error in query: " + original_text + "\nError message: Expected ',' or ')' after value");
            }
        }

        // (value, or (value
        if (i >= words.size() || words[i] != ")") {
            throw std::runtime_error("Error in query: " + original_text + "\nError message: Expected ')' after values");
        }
        i++;

        query.value_sets.push_back(value_set);

        if (i < words.size() && words[i] == ",") {
            i++;
            // (value), value
            if (i >= words.size() || words[i] != "(") {
                throw std::runtime_error("Error in query: " + original_text + "\nError message: Expected '(' after ',' in values list");
            }
        }
        else {
            break;
        }
    }

    // (value) (value)
    if (i < words.size())
    {
        throw std::runtime_error("Error in query: " + original_text + "\nError message: Unexpected token '" + words[i] + "' after values list (missing comma?)");
    }

    return query;
}

Query parse_delete(std::vector<std::string> words, std::string& original_text) {
    Query query;
    query.type = QueryType::DELETE;

    if (words.size() < 3 || words[0] != "DELETE" || words[1] != "FROM") {
        throw std::runtime_error("Error in query: " + original_text + "\nError message: Invalid DELETE syntax");
    }

    query.table_name = words[2];
    query.has_where = false; 

    if (words.size() > 3) {
        if (words[3] != "WHERE") {
            throw std::runtime_error("Error in query: " + original_text + "\nError message: Unexpected token '" + words[3] + "' after table name");
        }
        
        if (words.size() < 7) {
            throw std::runtime_error("Error in query: " + original_text + "\nError message: Incomplete WHERE clause in DELETE");
        }

        if (words.size() > 7)
        {
            throw std::runtime_error("Error in query: " + original_text + "\nError message: Unexpected token '" + words[7] + "' after WHERE clause");
        }
        query.has_where = true;
        query.where_data = words[4];
        query.where_operator = parse_operator(words[5]);
        query.where_value = parse_value(words[6]);
        
    }

    return query;
}

Query parse_update(std::vector<std::string> words, std::string& original_text) {
    Query query;
    query.type = QueryType::UPDATE;

    if (words.size() < 6 || words[0] != "UPDATE") {
        throw std::runtime_error("Error in query: " + original_text + "\nError message: Invalid UPDATE syntax");
    }

    query.table_name = words[1];
    query.has_where = false;

    if (words[2] != "SET") {
        throw std::runtime_error("Error in query: " + original_text + "\nError message: Unexpected token '" + words[2] + "' after table name");
    }

    query.set_data = words[3];
    if (words[4] != "=") {
        throw std::runtime_error("Error in query: " + original_text + "\nError message: Expected '=' after column name '" + words[3] + "'");
    }
    query.set_value = parse_value(words[5]);

    if (words.size() > 6) {
        if (words[6] != "WHERE") {
            throw std::runtime_error("Error in query: " + original_text + "\nError message: Missing WHERE clause");
        }
        
        if (words.size() < 10) {
            throw std::runtime_error("Error in query: " + original_text + "\nError message: Incomplete WHERE clause");
        }

        query.has_where = true;
        query.where_data = words[7];
        query.where_operator = parse_operator(words[8]);
        query.where_value = parse_value(words[9]);
        
        if (words.size() > 10) {
            throw std::runtime_error("Error in query: " + original_text + "\nError message: Unexpected token '" + words[10] + "' after WHERE clause");
        }
    }

    return query;
}

Query parse_select(std::vector<std::string> words, std::string& original_text) {
    Query query;
    query.type = QueryType::SELECT;

    if (words.size() < 4 || words[0] != "SELECT") {
        throw std::runtime_error("Error in query: " + original_text + "\nError message: Invalid SELECT syntax");
    }
    query.has_where = false;

    int i = 1;

    if (words[i] == "*") {
        query.data_names.push_back("*");
        i++;
        
        if (i < words.size() && words[i] == ",") {
            throw std::runtime_error("Error in query: " + original_text + "\nError message: Cannot mix '*' with other columns");
        }
    }
    else {
        bool expecting_column = true;
        
        while (i < words.size() && words[i] != "FROM") {
            if (expecting_column) {
                if (words[i] == ",") {
                    throw std::runtime_error("Error in query: " + original_text + "\nError message: Expected column name in SELECT");
                }
                query.data_names.push_back(words[i]);
                i++;
                expecting_column = false;
            } else {
                if (words[i] == ",") {
                    i++;
                    expecting_column = true;
                    if (i < words.size() && words[i] == "FROM") {
                        throw std::runtime_error("Error in query: " + original_text + "\nError message: Unexpected ',' before FROM");
                    }
                } else {
                    throw std::runtime_error("Error in query: " + original_text + "\nError message: Expected ',' or 'FROM' after column name");
                }
            }
        }
        
        if (expecting_column) {
            throw std::runtime_error("Error in query: " + original_text + "\nError message: Expected column name after ',' in SELECT");
        }
    }

    if (i >= words.size() || words[i] != "FROM") {
        throw std::runtime_error("Error in query: " + original_text + "\nError message: missing FROM");
    }
    i++;

    if (i >= words.size()) {
        throw std::runtime_error("Error in query: " + original_text + "\nError message: Missing table name after FROM");
    }
    query.table_name = words[i];
    i++;

    if (i < words.size() && words[i] == "WHERE") {
        if (i + 4 > words.size()) {
            throw std::runtime_error("Error in query: " + original_text + "\nError message: Incomplete WHERE clause");
        }

        query.has_where = true;
        query.where_data = words[i + 1];
        query.where_operator = parse_operator(words[i + 2]);
        query.where_value = parse_value(words[i + 3]);
        i += 4;
        
        if (i < words.size()) {
            throw std::runtime_error("Error in query: " + original_text + "\nError message: Unexpected token '" + words[i] + "' after WHERE clause");
        }
    } else if (i < words.size()) {
        throw std::runtime_error("Error in query: " + original_text + "\nError message: Unexpected token '" + words[i] + "' after table name");
    }

    return query;
}

std::vector<Query> Parser::parse_file(std::string input) {
    std::vector<Query> queries;
    std::vector<std::string> query_strings;
    std::string current;
    bool in_quotes = false;
    Query query;

    for (int i = 0; i < input.length(); i++) {
        char c = input[i];
        if (c == '"' || c == '\'') {
            in_quotes = !in_quotes;
            current += c;
        }
        else if (c == ';' && !in_quotes) {
            if (current != "") {
                query_strings.push_back(current);
                current = "";
            }
        }
        else {
            current += c;
        }
    }

    for (int i = 0; i < query_strings.size(); i++) {

        auto words = split_into_words(query_strings[i]);

        if (words[0] == "CREATE") {
            query = parse_create(words, query_strings[i]);
        }
        else if (words[0] == "INSERT") {
            query = parse_insert(words, query_strings[i]);
        }
        else if (words[0] == "DELETE") {
            query = parse_delete(words, query_strings[i]);
        }
        else if (words[0] == "UPDATE") {
            query = parse_update(words, query_strings[i]);
        }
        else if (words[0] == "SELECT") {
            query = parse_select(words, query_strings[i]);
        }
        else {
            throw std::runtime_error("Error in query: " + query_strings[i] + "\nError message: Unknown query type: " + words[0]);
        }
        
        query.original_text = query_strings[i];
        
        queries.push_back(query);
    }

    return queries;
}
