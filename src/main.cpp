#include <iostream>
#include <string>
#include <sstream>
#include <cstdlib>
#include <unistd.h>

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

int main() {
  cout << unitbuf;
  cerr << unitbuf;

  string input;
  
  while (true) {
    cout << "$ ";
    
    if (!getline(cin, input)) {
        break; 
    }

    if (input == "exit" || input == "exit 0") {
        break;
    }

    if (input.substr(0, 5) == "echo ") {
        cout << input.substr(5) << endl;
        continue;
    }

    if (input == "echo") {
        cout << endl;
        continue;
    }

    if (input.substr(0, 5) == "type ") {
        string cmd = input.substr(5);
        
        if (cmd == "echo" || cmd == "exit" || cmd == "type") {
            cout << cmd << " is a shell builtin" << endl;
        } else {
            string exec_path = get_executable_path(cmd);
            if (!exec_path.empty()) {
                cout << cmd << " is " << exec_path << endl;
            } else {
                cout << cmd << ": not found" << endl;
            }
        }
        continue;
    }

    cout << input << ": command not found" << endl;
  }

  return 0;
}