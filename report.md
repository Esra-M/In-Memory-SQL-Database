# In-Memory Database

## Software Architecture

The database system includes a modular design to separate the main components:

**main.cpp**: Manages the program flow by coordinating the Parser and Execution classes to achieve the execution of SQL queries in an in-memory database. It also handles the save and load operations by creating a temporary database state "/tmp/database_last_state.txt".

**database.h**: Defines the data structures, such as enums, structs and classes that will be used accross different files.

**database.cpp**: Implements the Table and Database classes to provide the create, insert, delete, update and select instructions. It also handles the transforming of the database in a text format which can later be easily restored back into a database.

**parsing.cpp**: Implements the parsing logic to separate the query into smaller segments that are easier to work with. It can extract the table names, column names and types, the values and where conditions. It also includes error handling to ensure the queries follow the correct syntax and order. 

**execution.cpp**: Uses the parsed queries to execute them in the database. It handles the different command types as well as the where conditions and also includes error handling when the execution fails. 

## C++ Features Used

**std::variant**: Creates a type union that can store either integers or strings in the same variable, making it easier to store different types of values in one place.

**std::function**: Enables callback-based WHERE conditions, allowing flexible query filtering through lambda expressions.

**std::ifstream & std::ofstream**: File I/O streams for reading and writing database state to disk with automatic resource cleanup.

**std::stoi**: String-to-integer conversion for parsing numeric values from text input.

**std::runtime_error**: For error handling with clear messages.

## How to Run

The database system supports three main operations through the Makefile:

**1. Run SQL commands from a file:**
```bash
make filename.sql
```

**2. Save database state from the last execution to a file:**
```bash
make save FILE=filename.txt
```

**3. Load database from a file and run SQL queries from a file:**
```bash
make load FILE=filename.txt SQL=filename.sql
```
