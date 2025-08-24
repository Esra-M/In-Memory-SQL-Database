#include <string>
#include <vector>
#include <iostream>
#include <regex>
#include <unordered_map>
#include <variant>
#include <memory>
#include <stdexcept>
#include <functional>
#include <sstream>
#include <fstream>

enum class DataType {
    INT,
    STR
};

enum class QueryType{
    CREATE,
    INSERT,
    DELETE,
    UPDATE,
    SELECT
};

enum class WhereOperator{
    EQUAL,
    NOT_EQUAL,
    LESS_THAN,
    GREATER_THAN,
    LESS_EQUAL,
    GREATER_EQUAL
};

// DB
using Value = std::variant<int, std::string>;

struct Data {
    std::string name;
    DataType type;
};

struct Row {
    std::vector<Value> values;
};

using Condition = std::function<bool(Row&)>;

class Table {
public:
    
    std::string name;
    std::vector<Data> data;
    std::vector<Row> rows;

    Table(std::string table_name, std::vector<Data> data);

    void insert(std::vector<Value> values);
    void deletee(Condition condition = nullptr);
    void update(std::string data_name, Value new_value, Condition condition, std::string &original_query);
    std::vector<Row> select(std::vector<std::string> data_names, Condition condition, std::string &original_query);
};

class Database {
private:
    std::vector<Table> tables;

public:
    void create(std::string name, std::vector<Data> data, std::string &original_query);
    Table& get_table(std::string name, std::string &original_query);
    void save_to_file(const std::string &filename);
    void load_from_file(const std::string &filename);
};

// Parsing

struct Query {

    std::string original_text;

    QueryType type;
    std::string table_name;

    std::vector<Data> data;
    std::vector<std::string> data_names;
    std::vector<std::vector<Value>> value_sets;

    bool has_where;
    std::string where_data;
    Value where_value;
    WhereOperator where_operator;

    std::string set_data;
    Value set_value;
};

class Parser {
public:
    std::vector<Query> parse_file(std::string input);
};

// Execution
class Execution {
private:
    Database db;
    
    void execute_create(Query &query);
    void execute_insert(Query &query);
    void execute_delete(Query &query);
    void execute_update(Query &query);

public:
    void execute_query(Query &query);
    std::string execute_select(Query &query);
    void save_database(const std::string &filename);
    void load_database(const std::string &filename);
};