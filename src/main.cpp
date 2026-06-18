#include <iostream>
#include <string>
#include <sstream>
#include <cstdlib>
#include <unistd.h>
#include <filesystem>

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

    if (input.empty()) continue;

    size_t space_pos = input.find(' ');
    string cmd = (space_pos != string::npos) ? input.substr(0, space_pos) : input;

    if (cmd == "exit") {
        break;
    }

    if (cmd == "echo") {
        if (space_pos != string::npos) {
            cout << input.substr(space_pos + 1) << endl;
        } else {
            cout << endl;
        }
        continue;
    }

    if (cmd == "pwd") {
        cout << filesystem::current_path().string() << endl;
        continue;
    }


    if (cmd == "cd") {
        if (space_pos != string::npos) {
            string target = input.substr(space_pos + 1);
          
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
        if (space_pos != string::npos) {
            string target = input.substr(space_pos + 1);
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
        system(input.c_str());
    } else {
        cout << cmd << ": command not found" << endl;
    }
  }

  return 0;
}