#include <iostream>
using namespace std;
int main () {
  string name;
  cout << "Enter your name: " << endl;
  cin >> name;
  cout << "hello World " << name << endl;
  vector<int> list1 {2, 3, 5, 7, 11};
  cout << "list all elements of a vector:" << endl;
  for (int i = 0; i < list1.size(); i++ ) {
    cout << "item " << i + 1 << " " << list1[i] << endl; 
  }   
  return 0;
}
