// A thread gets copies, and a copy isn't an object that a function may change.
// refused: the function must take copies of these arguments
#include <headstart/thread.hpp>

void change(int &number) { ++number; }
void work(int number) { const headstart::thread worker(change, number); }
