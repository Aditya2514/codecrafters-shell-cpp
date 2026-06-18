#include <iostream>
#include <string>

using namespace std;

int main() {
  // Ensure both streams are unbuffered so prompts appear immediately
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

    cout << input << ": command not found" << endl;
  }
  
  return 0;
}