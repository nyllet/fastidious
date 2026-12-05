# Why global variables are rejected

Using global variables in programming languages like Python (or any language) is generally
discouraged for several reasons. While they can be convenient in small scripts or specific cases,
their overuse or misuse often leads to unpredictable behavior, harder maintenance, and reduced code
quality. Below are the key reasons why global variables are considered bad practice:

## 1. Unintended Side Effects

Global variables can be modified anywhere in the code, making it difficult to track where and how
they change. This can lead to unexpected behavior when a function modifies a global variable without
explicit intent. Example:

```python
total = 0

def add_to_total(value):
    global total
    total += value  # Modifies the global 'total'

def reset_total():
    global total
    total = 0  # Also modifies the global 'total'

add_to_total(5)
reset_total()
print(total)  # Output: 0 (unexpected if you assumed 'total' was 5)
```

## 2. Harder to Debug

Since global variables can be accessed and modified from anywhere, debugging becomes difficult. You
have to check the entire codebase to find where a global variable was changed. Example: If a global
variable config is suddenly modified, you need to search through all functions to find the culprit.

## 3. Reduced Code Reusability

Functions that rely on global variables are less reusable because they depend on external state.
Example:

```python
max_limit = 100  # Global variable

def process_data(data):
    if len(data) > max_limit:
        print("Data too large!")
```

This function cannot be reused in another context where max_limit is different.

## 4. Thread Safety Issues

Global variables can cause race conditions in multithreaded programs. Multiple threads accessing or
modifying the same global variable can lead to data corruption or unpredictable results. Example:

```python
counter = 0

def increment():
    global counter
    counter += 1  # Not thread-safe!
```

## 5. Violates the Principle of Least Surprise

Global variables make code harder to understand because their behavior isn’t obvious. Developers
expect functions to rely on their inputs rather than external state. Example:

```python
user_input = input("Enter a number: ")

def calculate():
    return int(user_input) * 2  # Depends on global 'user_input'
```

This function’s behavior depends on a global variable, which is not intuitive.

## 6. Difficult to Test

Functions that use global variables are harder to test because they depend on external state. You
need to reset or mock the global state before each test. Example:

```python
database_connection = connect_to_db()  # Global variable

def fetch_data():
    return database_connection.query("SELECT * FROM users")
```

Testing fetch_data requires a real database connection, making unit tests more complex.

## 7. Namespace Pollution

Global variables clutter the global namespace, increasing the risk of naming conflicts (e.g., two
variables with the same name in different modules). Example:

```python
# Module A
count = 0

# Module B
count = 100  # Overwrites Module A's 'count' if both are imported!
```

## 8. Violates Encapsulation

Global variables expose internal state, breaking the principle of encapsulation. This makes it
harder to reason about the code and increases coupling between components. Example:

```python
app_state = {"logged_in": False}

def login():
    app_state["logged_in"] = True  # Modifies global state directly
```

## When Are Global Variables Acceptable?

While global variables are generally discouraged, there are rare cases where they might be
acceptable:

Constants: Global variables that are immutable (e.g., PI = 3.14159) are fine because they cannot be
modified.

```python
PI = 3.14159
```

Configuration Settings: Global variables used for read-only configuration (e.g., DEBUG_MODE = True)
are acceptable if they are never modified.

Small Scripts: In very small scripts or prototypes, global variables might be used for
simplicity.

## Better Alternatives

Instead of using global variables, consider:

Passing arguments: Explicitly pass values to functions.

```python
def add(a, b):
    return a + b
```

Returning values: Return results from functions.

```python
def process_data(data):
    return data * 2
```

Using classes: Encapsulate state within class instances.

```python
class Calculator:
    def __init__(self):
        self.total = 0

    def add(self, value):
        self.total += value
```

Using closures: Use nested functions to maintain state.

```python
def make_counter():
    count = 0
    def counter():
        nonlocal count
        count += 1
        return count
    return counter

counter = make_counter()
print(counter())  # Output: 1
```

## Summary

| Issue | Explanation |
|---|---|
| Unintended Side Effects | Global variables can be modified anywhere, leading to unpredictable behavior. |
| Harder to Debug | Tracking changes to global variables requires searching the entire codebase. |
| Reduced Reusability | Functions depending on global variables are harder to reuse. |
| Thread Safety Issues | Global variables can cause race conditions in multithreaded programs. |
| Violates Least Surprise | Global variables make code behavior less intuitive. |
| Difficult to Test | Functions using global variables require complex setup for testing. |
| Namespace Pollution | Global variables increase the risk of naming conflicts. |
| Violates Encapsulation | Global variables expose internal state, increasing coupling. |

## Key Takeaway

Avoid global variables unless absolutely necessary. Instead, explicitly pass values to functions or
encapsulate state within classes or closures. This leads to cleaner, more maintainable, and safer
code.
