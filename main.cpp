#include <sqlite3.h>
#include <stdio.h>
#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <limits>
#include <iomanip>

using namespace std;

static int createDB(const char* dir);
static int createTable(const char* dir);
static int deleteTasks(const char* dir);
static int insertTasks(const char* dir);
static int updateTasks(const char* dir);
static int displayTasks(const char* dir);
static int resetTable(const char* dir);
static int executeSQL(const char* dir, string sql, string successMsg, string failureMsg);
void handleExit(int exit, char* messageError, string successMsg, string failureMsg);
static int callback(void* NotUsed, int argc, char** argv, char** azColName);

int main()
{
    const char* dir = "todo.db";

    createDB(dir);
    createTable(dir);

    cout << "Welcome to the C++ Todo-List Manager." << endl;

    int choice;
    while (true) {
        cout << "\n--- Main Menu ---\n";
        cout << "1. List all tasks\n";
        cout << "2. Insert new tasks\n";
        cout << "3. Update task status\n";
        cout << "4. Delete tasks\n";
        cout << "5. Reset tasks\n";
        cout << "6. Exit\n";
        cout << "Enter your choice: ";

        cin >> choice;
        cin.ignore(numeric_limits<streamsize>::max(), '\n'); // Clear input buffer

        switch (choice) {
            case 1:
                displayTasks(dir);
                break;
            case 2:
                insertTasks(dir);
                displayTasks(dir);
                break;
            case 3:
                updateTasks(dir);
                displayTasks(dir);
                break;
            case 4:
                deleteTasks(dir);
                displayTasks(dir);
                break;
            case 5:
                resetTable(dir);
                displayTasks(dir);
                break;
            case 6:
                cout << "Exiting program. Goodbye." << endl;
                return 0;
            default:
                cout << "Invalid choice. Please try again." << endl;
                break;
        }
    }

    return 0;
}

static int createDB(const char* dir) {
    sqlite3* DB;
    int exit = 0;
    exit = sqlite3_open(dir, &DB);
    handleExit(exit, NULL, "Database created.", "Error creating database: " + to_string(exit));
    sqlite3_close(DB);
    return 0;
}

static int createTable(const char* dir) {
    string sql = "CREATE TABLE IF NOT EXISTS tasks("
                 "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                 "body TEXT NOT NULL, "
                 "done BOOLEAN NOT NULL DEFAULT 0);";
    return executeSQL(dir, sql, "Table created.", "Error creating table: ");
}

static int insertTasks(const char* dir) {
    vector<string> tasks;
    string body;
    cout << "Enter tasks (one per line, enter a blank line to finish):" << endl;
    while (getline(cin, body) && !body.empty()) {
        tasks.push_back(body);
    }

    if (tasks.empty()) {
        cout << "No tasks to insert." << endl;
        return 0;
    }

    string sql = "INSERT INTO tasks (body) VALUES ";
    for (size_t i = 0; i < tasks.size(); ++i) {
        sql += "('" + tasks[i] + "')";
        if (i < tasks.size() - 1) {
            sql += ", ";
        }
    }
    sql += ";";

    return executeSQL(dir, sql, "Task(s) inserted.", "Error inserting task(s): ");
}

static int updateTasks(const char* dir) {
    string inputIds;
    int state;
    cout << "Enter task IDs to update (e.g., '1 3 5'): ";
    getline(cin, inputIds);
    cout << "Enter state (0=undone, 1=done, 2=toggle): ";
    cin >> state;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    if (state < 0 || state > 2) {
        cout << "Invalid state." << endl;
        return 1;
    }

    stringstream ss(inputIds);
    int id;
    string sql;
    string ids_string;
    bool first = true;

    while (ss >> id) {
        if (!first) ids_string += ", ";
        ids_string += to_string(id);
        first = false;
    }

    if (ids_string.empty()) {
        cout << "No task IDs entered." << endl;
        return 1;
    }

    if (state == 2) {
        sql = "UPDATE tasks SET done = CASE WHEN done = 0 THEN 1 ELSE 0 END WHERE id IN (" + ids_string + ");";
    } else {
        sql = "UPDATE tasks SET done = " + to_string(state) + " WHERE id IN (" + ids_string + ");";
    }

    return executeSQL(dir, sql, "Task(s) updated.", "Error updating task(s): ");
}

static int deleteTasks(const char* dir) {
    string inputIds;
    cout << "Enter task IDs to delete (e.g., '1 3 5'): ";
    getline(cin, inputIds);

    stringstream ss(inputIds);
    int id;
    string ids_string;
    bool first = true;

    while (ss >> id) {
        if (!first) ids_string += ", ";
        ids_string += to_string(id);
        first = false;
    }

    if (ids_string.empty()) {
        cout << "No task IDs entered." << endl;
        return 1;
    }

    string sql = "DELETE FROM tasks WHERE id IN (" + ids_string + ");";
    return executeSQL(dir, sql, "Task(s) deleted.", "Error deleting task(s): ");
}

static int resetTable(const char* dir) {
    int exit;
    // Drop the table first
    string drop_sql = "DROP TABLE IF EXISTS tasks;";
    exit = executeSQL(dir, drop_sql, "Table dropped.", "Error dropping table: ");
    if (exit != SQLITE_OK) {
        return exit;
    }
    // Then re-create the table
    return createTable(dir);
}

static int displayTasks(const char* dir) {
    sqlite3* DB;
    char* messageError;
    string sql = "SELECT id, body, done FROM tasks;";
    bool isFirstRow = true;

    int exit = sqlite3_open(dir, &DB);
    if (exit != SQLITE_OK) {
        cerr << "Failed to open database: " << sqlite3_errmsg(DB) << endl;
        sqlite3_close(DB);
        return exit;
    }

    cout << "\n--- Current Tasks ---\n";
    exit = sqlite3_exec(DB, sql.c_str(), callback, &isFirstRow, &messageError);
    handleExit(exit, messageError, "", "Error displaying data: ");
    sqlite3_close(DB);
    return exit;
}

static int executeSQL(const char* dir, string sql, string successMsg, string failureMsg) {
    sqlite3* DB;
    char* messageError;
    int exit = sqlite3_open(dir, &DB);
    if (exit != SQLITE_OK) {
        cerr << "Failed to open database: " << sqlite3_errmsg(DB) << endl;
        sqlite3_close(DB);
        return exit;
    }
    /* open database, SQL to be evaluated, callback function (called with each row of output), 1st arg to callback, error msg written here */
    exit = sqlite3_exec(DB, sql.c_str(), NULL, 0, &messageError);
    handleExit(exit, messageError, successMsg, failureMsg);
    sqlite3_close(DB);
    return exit;
}

void handleExit(int exit, char* messageError, string successMsg, string failureMsg) {
    if (exit != SQLITE_OK) {
        cerr << failureMsg << (messageError ? messageError : "") << endl;
        if (messageError) sqlite3_free(messageError);
    } else {
        if (!successMsg.empty()) {
            cout << successMsg << endl;
        }
    }
}

static int callback(void* isFirstRowPtr, int argc, char** argv, char** azColName) {
    bool* isFirstRow = static_cast<bool*>(isFirstRowPtr);

    if (*isFirstRow) {
        cout << left << setw(5) << "ID" << " | ";
        cout << left << setw(40) << "BODY" << " | ";
        cout << "DONE\n";
        cout << string(50, '-') << endl;
        *isFirstRow = false;
    }

    cout << left << setw(5) << (argv[0] ? argv[0] : "NULL") << " | ";
    cout << left << setw(40) << (argv[1] ? argv[1] : "NULL") << " | ";
    cout << (argv[2] ? argv[2] : "NULL") << endl;

    return 0;
}
