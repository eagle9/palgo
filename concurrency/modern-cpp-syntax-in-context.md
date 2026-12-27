# Modern C++ Syntax in Context

A quick reference for reading C++17 code and preparing for systems interviews.

**First identify where the symbol appears.** Are you declaring a type, evaluating an expression, listing lambda captures, or reading a template? The answer often tells you how to read the symbol.

## 1. One symbol, three meanings

```cpp
int x = 10;
int& r = x;                // Declaration. r is another name for x.
int* p = &x;               // Expression. &x produces the address of x.
auto increment = [&x]() {  // Capture list. The lambda can modify the original x.
    ++x;
};

increment();               // x, r and *p now all read as 11.
```

Read `int& r` as “r is a reference to an integer.” Read `[&x]` as “capture x by reference.” Outside the capture list, the expression `&x` takes the address of this integer.

## 2. Symbols at a glance

| Symbol | Example | Meaning here |
|---|---|---|
| `&` | `int& r = x;` | Declare an lvalue reference |
| `&` | `&x` | Take an address |
| `&` | `[&x]` | Capture x by reference |
| `&` | `a & b` | Bitwise AND |
| `&&` | `a && b` | Logical AND with short-circuit evaluation for built-in operands |
| `&&` | `int&& x = 42;` | Declare an rvalue reference |
| `&&` | `template<class T> void f(T&& x);` | Forwarding reference when T is deduced from the argument |
| `*` | `int* p;` | Declare a pointer |
| `*` | `*p` | Dereference a pointer |
| `*` | `a * b` | Multiply |
| `[]` | `a[i]` | Index into a container or array |
| `[]` | `[this]() { return stopping; }` | Capture the current object's pointer |
| `()` | `f()` | Invoke a callable |
| `()` | `int x(10);` | Directly initialize x |
| `::` | `std::thread` | Find thread in namespace std |
| `::` | `TaskExecutor::submit` | Identify a member of TaskExecutor |

**A common interview trap.** In `int&& x = 42;`, the declared type of x is an rvalue reference. The expression `x` is an lvalue because it names the variable. Inside a forwarding function, `std::forward<T>(x)` preserves the original caller's value category.

## 3. Keywords that change meaning with context

| Keyword | Example | Meaning here |
|---|---|---|
| `static` | `static int calls = 0;` inside a function | Preserve the counter across calls |
| `static` | `static int count;` inside a class | Associate the member with the class, shared across instances |
| `static` | `static void helper() {}` at namespace scope | Give the function internal linkage within its translation unit |
| `const` | `const int x = 10;` | x cannot be modified |
| `const` | `int get() const;` | The member function cannot modify ordinary non-mutable members through this |
| `const` | `const int* p = &x;` | Cannot change the integer through p |
| `const` | `int* const p = &y;` | Cannot redirect p to another integer |
| `delete` | `delete p;` | Destroy and deallocate an object created with matching single-object new |
| `delete` | `Foo(const Foo&) = delete;` | Forbid copy construction |
| `default` | `Foo() = default;` | Request the compiler's default constructor implementation |
| `default` | `default:` | Handle unmatched switch cases |
| `auto` | `auto x = 10;` | Deduce a variable's type |
| `auto` | `auto f() { return 10; }` | Deduce a function's return type |

### When does = mean assignment?

```cpp
Foo a;
Foo b = a;   // b is being created. Copy construction.
Foo c(a);    // c is being created. Copy construction.
b = a;       // b already exists. Copy assignment.
Foo& d = a;  // d is another name for a. No copy.
```

## 4. Reading a concurrency example

```cpp
#include <future>
#include <thread>

int main() {
    std::promise<void> p;
    auto f = p.get_future();

    std::thread receiver([&f] { f.wait(); });
    std::thread sender([&p] { p.set_value(); });

    sender.join();
    receiver.join();
}
```

- **Capture** — `[&p]` lets the sender use the original promise. A promise cannot be copied.
- **Lifetime** — Both threads finish before p and f go out of scope. Capturing by reference does not extend an object's lifetime.
- **Synchronization** — `set_value()` makes the shared state ready once. If the sender finishes first, the receiver's later `wait()` returns immediately.
- **Result type** — `void` means the signal carries no data. With `std::promise<int>`, the sender could publish 42 and the receiver could retrieve it with `get()`.

### Reading a task executor from the inside out

```cpp
tasks.emplace([task] { (*task)(); });
```

Assume task is a shared pointer to a packaged task.

1. `[task]` copies the shared pointer into the lambda, keeping the packaged task alive.
2. `*task` accesses the packaged task.
3. `(*task)()` invokes it. Its result or exception becomes available through the future.
4. `tasks.emplace(...)` queues the lambda. A worker invokes it later.

The parentheses around `*task` matter. Writing `*task()` would try to call task first and dereference the result.

## 5. How modern C++ accumulated these features

| Era | Selected additions or inherited features |
|---|---|
| C heritage | Pointers, address arithmetic, explicit memory management |
| C++98 | Classes, templates, STL containers and algorithms, RAII |
| C++11 | Lambdas, move semantics, modern smart pointers, threads and futures |
| C++14 | Generic lambdas, initialized captures, function return type deduction |
| C++17 | Structured bindings, inline variables, `if constexpr` |
| C++20 | Concepts, coroutines, ranges, `std::jthread` |
| C++23 | `std::expected`, `std::print` |

## 6. Six questions for interview practice

| Mental model | Ask yourself |
|---|---|
| Lifetime | Can a worker still access this variable after its scope ends? |
| Ownership | Who releases the resource? Can ownership move or be shared? |
| Value categories | Is this expression an lvalue or an rvalue? Should I move or forward it? |
| Type deduction | What type did the compiler deduce? Did it preserve the reference? |
| Concurrency | Which state is shared? What makes a write visible to the reader? |
| Callables | What does the lambda capture, who invokes it, and where does the result go? |

**Practice prompt.** Why does the sender use `[&p]` while the executor queues `[task]`?

The sender can borrow p because main joins the thread before p is destroyed. The queued work can outlive the call to submit, so the lambda keeps its own copy of the shared pointer.
