#include <iostream>
#include <string>

using namespace std;

int main() {
  // Ensure both streams are unbuffered so prompts appear immediately
  cout << unitbuf;
  cerr << unitbuf;

  cout << "$ ";
  
  string input;
  getline(cin, input);
  
  cout << input << ": command not found" << endl;
  
  return 0;
}