#include <iostream>
#include <string>
#include <sstream>
#include <cstdlib>
#include <unistd.h>
#include <filesystem>
#include <vector>
#include <sys/wait.h> // NEW: Required for waitpid()

using namespace std;

string get_executable_path(const string& cmd) {
    const char* path_env = getenv("PATH");
    if (!path_env) return "";

    stringstream ss(path_env);
    string dir;
    
    while (getline(ss, dir, ':')) {
        string full_path = dir + "/" + cmd;
        if (access(full_path.c_str(), X_OK) == 0) {
            return full_path;
        }
    }
    return "";
}

// --- NEW LOGIC FOR PARSING ARGUMENTS ---
// This tokenizer processes the string character by character. 
// It toggles an in_single_quotes state flag to safely capture spaces 
// and gracefully handles concatenated strings like 'hello''world'.
vector<string> parse_arguments(const string& input) {
    vector<string> args;
    string current_arg;
    bool in_single_quotes = false;
    bool in_token = false;

    for (size_t i = 0; i < input.length(); ++i) {
        char c = input[i];

        if (c == '\'') {
            in_single_quotes = !in_single_quotes;
            in_token = true; // Signals we started a token, even if it ends up empty like ''
        } else if (c == ' ' && !in_single_quotes) {
            if (in_token) {
                args.push_back(current_arg);
                current_arg.clear();
                in_token = false;
            }
        } else {
            current_arg += c;
            in_token = true;
        }
    }
    // Push the final token if we reached the end of the line
    if (in_token) {
        args.push_back(current_arg);
    }
    return args;
}
// ---------------------------------------

int main() {
  cout << unitbuf;
  cerr << unitbuf;

  string input;
  
  while (true) {
    cout << "$ ";
    
    if (!getline(cin, input)) {
        break; 
    }

    if (input.empty()) continue;

    // --- CHANGED: Using our new parser instead of basic substring splits ---
    vector<string> args = parse_arguments(input);
    if (args.empty()) continue;

    string cmd = args[0];

    if (cmd == "exit") {
        break;
    }

    if (cmd == "echo") {
        for (size_t i = 1; i < args.size(); ++i) {
            cout << args[i];
            if (i < args.size() - 1) cout << " ";
        }
        cout << endl;
        continue;
    }

    if (cmd == "pwd") {
        cout << filesystem::current_path().string() << endl;
        continue;
    }

    if (cmd == "cd") {
        if (args.size() > 1) {
            string target = args[1];
            
            if (target[0] == '~') {
                const char* home_env = getenv("HOME");
                if (home_env) {
                    target.replace(0, 1, home_env);
                }
            }

            if (chdir(target.c_str()) != 0) {
                cout << "cd: " << target << ": No such file or directory" << endl;
            }
        }
        continue;
    }

    if (cmd == "type") {
        if (args.size() > 1) {
            string target = args[1];
            if (target == "echo" || target == "exit" || target == "type" || target == "pwd" || target == "cd") {
                cout << target << " is a shell builtin" << endl;
            } else {
                string exec_path = get_executable_path(target);
                if (!exec_path.empty()) {
                    cout << target << " is " << exec_path << endl;
                } else {
                    cout << target << ": not found" << endl;
                }
            }
        }
        continue;
    }

    string exec_path = get_executable_path(cmd);
    if (!exec_path.empty()) {
        // --- CHANGED: Moved from system() to fork() & execv() ---
        // This is necessary because we stripped the quotes manually in C++. 
        // execv accepts an array of arguments, completely bypassing the OS's 
        // default shell expansion, executing exactly what we parsed.
        pid_t pid = fork();
        
        if (pid == 0) {
            // Child process: Map C++ vector to C-style string array required by POSIX execv
            vector<char*> c_args;
            for (const auto& arg : args) {
                c_args.push_back(const_cast<char*>(arg.c_str()));
            }
            c_args.push_back(nullptr); // The array must be explicitly null-terminated
            
            execv(exec_path.c_str(), c_args.data());
            exit(1); // Fail gracefully if execv fails to load the binary
        } else if (pid > 0) {
            // Parent process: Wait for the child executable to finish before looping back to prompt
            int status;
            waitpid(pid, &status, 0);
        }
        // --------------------------------------------------------
    } else {
        cout << cmd << ": command not found" << endl;
    }
  }

  return 0;
}