#include <iostream>
#include <string>
#include <sstream>
#include <cstdlib>
#include <unistd.h>
#include <filesystem>
#include <vector>
#include <sys/wait.h>
#include <fcntl.h>
#include <iomanip>
#include <algorithm>

using namespace std;

struct Job {
    int id;
    pid_t pid;
    string command;
    string status;
};

int get_next_job_id(const vector<Job>& jobs_list) {
    int id = 1;
    for (const auto& job : jobs_list) {
        if (job.id == id) {
            id++;
        }
    }
    return id;
}

void print_and_purge_jobs(vector<Job>& jobs_list, bool print_all) {
    vector<Job> active_jobs;
    for (size_t i = 0; i < jobs_list.size(); ++i) {
        
        if (jobs_list[i].status != "Done") {
            int status;
            pid_t res = waitpid(jobs_list[i].pid, &status, WNOHANG);
            if (res == jobs_list[i].pid) {
                if (WIFEXITED(status)) {
                    jobs_list[i].status = "Done";
                }
            } else if (res == -1) {
                jobs_list[i].status = "Done";
            }
        }

        bool is_done = (jobs_list[i].status == "Done");
        
        if (print_all || is_done) {
            char marker = ' ';
            if (i == jobs_list.size() - 1) marker = '+';
            else if (i == jobs_list.size() - 2) marker = '-';

            string display_cmd = jobs_list[i].command;
            if (is_done) {
                size_t amp_pos = display_cmd.rfind('&');
                if (amp_pos != string::npos) {
                    display_cmd.erase(amp_pos);
                    while (!display_cmd.empty() && display_cmd.back() == ' ') {
                        display_cmd.pop_back();
                    }
                }
            }

            cout << "[" << jobs_list[i].id << "]" << marker << "  " 
                 << left << setw(24) << jobs_list[i].status 
                 << display_cmd << endl;
        }

        if (!is_done) {
            active_jobs.push_back(jobs_list[i]);
        }
    }
    jobs_list = active_jobs;
}

string get_executable_path(const string& cmd) {
    if (cmd.find('/') != string::npos) {
        if (access(cmd.c_str(), X_OK) == 0) {
            return cmd;
        }
        return "";
    }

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

bool run_builtin(const vector<string>& args, vector<Job>& jobs_list, bool& should_exit) {
    if (args.empty()) return false;
    string cmd = args[0];

    if (cmd == "exit") {
        should_exit = true;
        return true;
    }

    if (cmd == "jobs") {
        print_and_purge_jobs(jobs_list, true);
        return true;
    }

    if (cmd == "echo") {
        for (size_t i = 1; i < args.size(); ++i) {
            cout << args[i];
            if (i < args.size() - 1) cout << " ";
        }
        cout << endl;
        return true;
    }

    if (cmd == "pwd") {
        cout << filesystem::current_path().string() << endl;
        return true;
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
                cerr << "cd: " << target << ": No such file or directory" << endl;
            }
        }
        return true;
    }

    if (cmd == "type") {
        if (args.size() > 1) {
            string target = args[1];
            if (target == "echo" || target == "exit" || target == "type" || target == "pwd" || target == "cd" || target == "jobs") {
                cout << target << " is a shell builtin" << endl;
            } else {
                string exec_path = get_executable_path(target);
                if (!exec_path.empty()) {
                    cout << target << " is " << exec_path << endl;
                } else {
                    cerr << target << ": not found" << endl;
                }
            }
        }
        return true;
    }

    return false;
}

vector<string> parse_arguments(const string& input) {
    vector<string> args;
    string current_arg;
    bool in_single_quotes = false;
    bool in_double_quotes = false;
    bool in_token = false;
    bool escaped = false;

    for (size_t i = 0; i < input.length(); ++i) {
        char c = input[i];

        if (escaped) {
            if (in_double_quotes) {
                if (c == '"' || c == '\\' || c == '$' || c == '`' || c == '\n') {
                    current_arg += c; 
                } else {
                    current_arg += '\\'; 
                    current_arg += c;    
                }
            } else {
                current_arg += c;
            }
            in_token = true;
            escaped = false;
        } 
        else if (c == '\\' && !in_single_quotes) {
            escaped = true;
        } 
        else if (c == '\'' && !in_double_quotes) {
            in_single_quotes = !in_single_quotes;
            in_token = true;
        } else if (c == '"' && !in_single_quotes) {
            in_double_quotes = !in_double_quotes;
            in_token = true;
        } else if (c == ' ' && !in_single_quotes && !in_double_quotes) {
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
    
    if (in_token) {
        args.push_back(current_arg);
    }
    return args;
}

struct FdRedirector {
    int target_fd; 
    int saved_fd;
    bool is_redirected;

    FdRedirector(const string& file, int fd_to_redirect, bool append) : target_fd(fd_to_redirect), is_redirected(false) {
        if (!file.empty()) {
            if (target_fd == STDOUT_FILENO) cout.flush();
            else if (target_fd == STDERR_FILENO) cerr.flush();

            saved_fd = dup(target_fd); 
            
            int flags = O_WRONLY | O_CREAT;
            if (append) flags |= O_APPEND;
            else flags |= O_TRUNC;

            int fd = open(file.c_str(), flags, 0644);
            if (fd >= 0) {
                dup2(fd, target_fd); 
                close(fd);
                is_redirected = true;
            }
        }
    }

    ~FdRedirector() {
        if (is_redirected) {
            if (target_fd == STDOUT_FILENO) cout.flush();
            else if (target_fd == STDERR_FILENO) cerr.flush();

            dup2(saved_fd, target_fd);
            close(saved_fd);
        }
    }
};

int main() {
  cout << unitbuf;
  cerr << unitbuf;

  string input;
  vector<Job> jobs_list;
  
  while (true) {
    print_and_purge_jobs(jobs_list, false);

    cout << "$ ";
    
    if (!getline(cin, input)) {
        break; 
    }

    if (input.empty()) continue;

    vector<string> args = parse_arguments(input);
    if (args.empty()) continue;

    string output_file = "";
    int target_fd = STDOUT_FILENO; 
    bool append_mode = false; 

    for (size_t i = 0; i < args.size(); ++i) {
        if (args[i] == ">>" || args[i] == "1>>") {
            if (i + 1 < args.size()) {
                output_file = args[i + 1];
                target_fd = STDOUT_FILENO;
                append_mode = true;
                args.erase(args.begin() + i, args.begin() + i + 2);
                break;
            }
        } else if (args[i] == "2>>") {
            if (i + 1 < args.size()) {
                output_file = args[i + 1];
                target_fd = STDERR_FILENO;
                append_mode = true;
                args.erase(args.begin() + i, args.begin() + i + 2);
                break;
            }
        } else if (args[i] == ">" || args[i] == "1>") {
            if (i + 1 < args.size()) {
                output_file = args[i + 1];
                target_fd = STDOUT_FILENO;
                append_mode = false; 
                args.erase(args.begin() + i, args.begin() + i + 2);
                break;
            }
        } else if (args[i] == "2>") { 
            if (i + 1 < args.size()) {
                output_file = args[i + 1];
                target_fd = STDERR_FILENO; 
                append_mode = false;
                args.erase(args.begin() + i, args.begin() + i + 2);
                break;
            }
        }
    }

    if (args.empty()) continue;

    bool run_in_background = false;
    if (args.back() == "&") {
        run_in_background = true;
        args.pop_back(); 
    }

    if (args.empty()) continue;

    FdRedirector redirector(output_file, target_fd, append_mode);

    auto pipe_it = find(args.begin(), args.end(), "|");
    if (pipe_it != args.end()) {
        vector<string> left_args(args.begin(), pipe_it);
        vector<string> right_args(pipe_it + 1, args.end());

        if (left_args.empty() || right_args.empty()) {
            cerr << "syntax error near unexpected token `|'" << endl;
            continue;
        }

        int pipefd[2];
        if (pipe(pipefd) == -1) {
            perror("pipe");
            continue;
        }

        pid_t pid1 = fork();
        if (pid1 == 0) {
            dup2(pipefd[1], STDOUT_FILENO);
            close(pipefd[0]);
            close(pipefd[1]);

            bool should_exit = false;
            if (run_builtin(left_args, jobs_list, should_exit)) {
                exit(should_exit ? 0 : 0);
            } else {
                string exec_path_l = get_executable_path(left_args[0]);
                if (!exec_path_l.empty()) {
                    vector<char*> c_args_l;
                    for (const auto& arg : left_args) c_args_l.push_back(const_cast<char*>(arg.c_str()));
                    c_args_l.push_back(nullptr);
                    execv(exec_path_l.c_str(), c_args_l.data());
                } else {
                    cerr << left_args[0] << ": command not found" << endl;
                }
                exit(1);
            }
        }

        pid_t pid2 = fork();
        if (pid2 == 0) {
            dup2(pipefd[0], STDIN_FILENO);
            close(pipefd[0]);
            close(pipefd[1]);

            bool should_exit = false;
            if (run_builtin(right_args, jobs_list, should_exit)) {
                exit(should_exit ? 0 : 0);
            } else {
                string exec_path_r = get_executable_path(right_args[0]);
                if (!exec_path_r.empty()) {
                    vector<char*> c_args_r;
                    for (const auto& arg : right_args) c_args_r.push_back(const_cast<char*>(arg.c_str()));
                    c_args_r.push_back(nullptr);
                    execv(exec_path_r.c_str(), c_args_r.data());
                } else {
                    cerr << right_args[0] << ": command not found" << endl;
                }
                exit(1);
            }
        }

        close(pipefd[0]);
        close(pipefd[1]);

        if (run_in_background) {
            int next_job_id = get_next_job_id(jobs_list);
            cout << "[" << next_job_id << "] " << pid2 << endl;
            jobs_list.push_back({next_job_id, pid2, input, "Running"});
            sort(jobs_list.begin(), jobs_list.end(), [](const Job& a, const Job& b) {
                return a.id < b.id;
            });
        } else {
            int status1, status2;
            waitpid(pid1, &status1, 0);
            waitpid(pid2, &status2, 0);
        }

        continue;
    }

    bool should_exit = false;
    if (run_builtin(args, jobs_list, should_exit)) {
        if (should_exit) break;
        continue;
    }

    string exec_path = get_executable_path(args[0]);
    if (!exec_path.empty()) {
        pid_t pid = fork();
        
        if (pid == 0) {
            vector<char*> c_args;
            for (const auto& arg : args) {
                c_args.push_back(const_cast<char*>(arg.c_str()));
            }
            c_args.push_back(nullptr);
            
            execv(exec_path.c_str(), c_args.data());
            exit(1); 
        } else if (pid > 0) {
            if (run_in_background) {
                int next_job_id = get_next_job_id(jobs_list);
                cout << "[" << next_job_id << "] " << pid << endl;
                
                jobs_list.push_back({next_job_id, pid, input, "Running"});
                
                sort(jobs_list.begin(), jobs_list.end(), [](const Job& a, const Job& b) {
                    return a.id < b.id;
                });
            } else {
                int status;
                waitpid(pid, &status, 0); 
            }
        }
    } else {
        cerr << args[0] << ": command not found" << endl;
    }
  }

  return 0;
}