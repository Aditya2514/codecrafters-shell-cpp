#include <iostream>
#include <string>

using namespace std;

int main() {
  // Ensure both streams are unbuffered so prompts appear immediately
  cout << unitbuf;
  cerr << unitbuf;

  cout << "$ ";
  
  string input;
  while (true) {
    cout << "$ ";
    
    if (!getline(cin, input)) {
        break; 
    }

    cout << input << ": command not found" << endl;
  }
  
  return 0;
}