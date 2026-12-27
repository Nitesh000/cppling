#include "core/explain.hpp"

#include <algorithm>
#include <iterator>
#include <vector>

#include "core/report.hpp"

namespace cppling {
namespace {

// `pattern` is searched for in the message. "%" stands for any text within a
// line, and $1, $2... put it into the explanation. "||" separates patterns
// with the same meaning, usually GCC's words and Clang's.
struct Rule {
    std::string_view pattern, why, fix;
};

// Order matters: the first match wins, so specific rules come first.
constexpr Rule rules[] = {
    // ---- syntax
    {"expected ',' or ';' before||expected ';' before||expected ';' after||expected ';' at end of||expected ';' in||expected unqualified-id before 'return'",
     "A statement or declaration isn't finished: the `;` is missing. The compiler only notices at the next word, so it often points at the line below the mistake.",
     "Look at the end of the line it points at, and of the line above, and add the `;`. A `struct` or `class` also needs one after its closing brace."},
    {"expected '}' at end of input||expected '}'", "A block was opened with `{` but never closed, so the compiler reached the end of the file still waiting.",
     "Match every `{` with its `}`. Your editor highlights the pair when the cursor is on a brace."},
    {"expected primary-expression before 'int'||expected primary-expression before 'double'||expected primary-expression before 'const'",
     "A type name appears where a value should be.", "When you call a function, pass only the value: `f(x)`, not `f(int x)`."},
    {"expected primary-expression before||expected expression",
     "The compiler wanted a value here and found something else. Often an operator has nothing on one side, or a name or bracket is missing.",
     "Read the line from left to right up to the marked spot. What is missing between the two symbols there?"},
    {"expected ')' before||expected ')'", "A `(` has no matching `)` at this point.", "Count the round brackets on this line. A missing operator or comma can also cause it."},
    {"missing terminating||unterminated", "A string or character was opened with a quote but not closed on the same line.",
     "Add the closing quote. To put a quote inside a string, write `\\\"`."},
    {"character constant too long||multi-character character constant||multi-character literal", "Single quotes hold exactly one character, like `'a'`.",
     "Use double quotes for text: `\"abc\"`."},
    {"'else' without a previous 'if'||expected expression before 'else'", "This `else` has no `if` right before it. A `;` after the condition or a missing brace can separate them.",
     "Check that the `if` has no `;` after its condition, and that its block is closed right before the `else`."},
    {"expected unqualified-id||expected declaration before '}'||extraneous closing brace||is not allowed at namespace scope",
     "The compiler expected the start of a declaration here. Usually a brace too many closed a function early, or a word is misspelled.",
     "Check the braces and the word at the marked spot."},
    {"stray '%' in program||unexpected character <U+%||non-ASCII character", "There is a character here that C++ doesn't know, often a curly quote or a special space from a copy and paste.",
     "Delete the character and type it again."},

    // ---- names
    {"'%' was not declared in this scope; did you mean '%'||use of undeclared identifier '%'; did you mean '%'",
     "The compiler doesn't know the name `$1` here. It has a guess: `$2`.",
     "If `$2` is what you meant, use it. Names from the standard library need `std::` in front and the right `#include`."},
    {"use of undeclared identifier 'std'||'std' has not been declared", "Nothing from the standard library has been included yet.", "Add the `#include` this code needs, for example `<iostream>` or `<vector>`."},
    {"'%' was not declared in this scope||use of undeclared identifier '%'||'%' has not been declared||'%' does not name a type||unknown type name '%'",
     "The compiler doesn't know the name `$1` at this point.",
     "Check the spelling. Names from the standard library need `std::` in front. Your own names must be declared above the line that uses them, and not inside a block that already ended."},
    {"'%' is not a member of 'std'; did you mean||'%' is defined in header '%'", "`std::$1` isn't known here.", "Check the spelling, or add the `#include` that provides it. The top of its page on cppreference names the header."},
    {"'%' is not a member of 'std'||no member named '%' in namespace 'std'||no type named '%' in namespace 'std'||no template named '%' in namespace 'std'",
     "The standard library has `std::$1` in a header you haven't included, or not under this name.",
     "Look up `std::$1` on cppreference. The top of the page names the `#include` it needs."},
    {"'%' has no member named '%'||no member named '%' in '%'||'%' is not a member of '%'", "That type has no member with this name.",
     "Check the spelling, and which type the object really has. For a pointer or a smart pointer, use `->` to reach the members of the object behind it."},
    {"%: No such file or directory||'%' file not found||%: No such file", "The compiler can't find the file `$1`.",
     "Check the spelling. Use `<...>` for the standard library and other libraries, and `\"...\"` for files next to this one."},
    {"redefinition of '%'||redeclaration of '%'||conflicting declaration '%'", "The name `$1` is defined twice.",
     "Remove one, or rename it. To change an existing variable, leave the type away: `x = 5`, not `int x = 5`. If it comes from a header, that header needs `#pragma once`."},
    {"reference to '%' is ambiguous", "`$1` could mean two different things, often because of `using namespace std;`.", "Write the full name, for example `std::$1`, and avoid `using namespace`."},
    {"'%' was not declared in this scope, and no declarations were found by argument-dependent lookup||there are no arguments to '%' that depend on a template parameter",
     "Inside a template, `$1` must be declared before the template or belong to a base class.", "Declare it above. For a member of a base class template write `this->$1`."},

    // ---- functions and calls
    {"too few arguments to function||requires at least % argument||requires % arguments, but % was provided||requires single argument||too few arguments",
     "The function needs more arguments than you gave it.", "Compare your call with the function's declaration."},
    {"too many arguments to function||requires 0 arguments||too many arguments", "The function takes fewer arguments than you gave it.", "Compare your call with the function's declaration."},
    {"no matching function for call to '%::%()'||does not have a default constructor||no default constructor exists||implicit default constructor for '%' must", "An object is created without arguments, but its class has no constructor for that.",
     "Pass the arguments, or give the class a default constructor: `Thing() = default;`."},
    {"must be invocable after conversion to rvalues", "The thread can't call the function with these arguments. A thread gets copies, so a parameter of type `T&` doesn't accept them.",
     "Wrap the argument: `std::ref(x)`. Otherwise compare the arguments with the function's parameters."},
    {"function-definition is not allowed here||function definition is not allowed here", "A function starts inside another function, which C++ doesn't allow.",
     "Usually the function above is missing its closing `}`. If you want a small local function, write a lambda."},
    {"no matching function for call to 'make_unique||no matching function for call to 'std::make_unique||no matching function for call to 'construct_at||no matching constructor for initialization of '%'",
     "No constructor accepts these arguments.", "Compare the number and the types of the arguments with the constructors of the class."},
    {"no matching function for call to '%'||no matching function for call to '%||no matching member function for call to '%'",
     "There is a function with this name, but none that accepts these arguments.",
     "Compare your arguments with the parameters: the number, the types, and `const`. The lines marked `candidate` say why each version doesn't fit."},
    {"call of overloaded '%' is ambiguous||call to '%' is ambiguous||call to member function '%' is ambiguous||ambiguous overload for",
     "Several functions fit equally well, so the compiler can't choose.", "Make the argument types exact, for example with `static_cast`, or `2.0` instead of `2`."},
    {"'%' cannot be used as a function||called object type '%' is not a function", "You put `()` after something that isn't a function.",
     "Remove the brackets if it is a variable. If a variable has the same name as the function, rename the variable."},
    {"no return statement in function returning non-void||non-void function does not return a value||control reaches end of non-void function",
     "The function promises a result, but some way through it ends without `return`. Using that result is undefined behaviour.",
     "Add a `return` for every path, also after the last `if` or loop."},
    {"return-statement with a value, in function returning 'void'||void function '%' should not return a value", "A `void` function returns nothing, but this one tries to.",
     "Change `void` to the type you return, or remove the value."},
    {"return-statement with no value", "The function promises a result, so a bare `return;` isn't enough.", "Return a value of the declared type."},
    {"void value not ignored||variable or field '%' declared void||cannot initialize a variable of type '%' with an rvalue of type 'void'||invalid use of void expression",
     "The function returns nothing (`void`), so there is no value to use.", "Call it on a line of its own, or let it return something."},
    {"cannot declare variable '%' to be of abstract type '%'||invalid new-expression of abstract class type '%'||allocating an object of abstract class type '%'||variable type '%' is an abstract class||invalid cast to abstract class type '%'",
     "The class is abstract: at least one pure virtual function (`= 0`) has no implementation yet, so no object can be made.",
     "Implement every pure virtual function. The signature must match exactly, including `const`. `override` makes the compiler check that."},
    {"marked 'override', but does not override||only virtual member functions can be marked 'override'||marked 'override' but does not override||hides virtual member function",
     "No virtual function in the base class has exactly this signature, so this isn't an override but a new function.",
     "Compare both declarations: the name, the parameters, `const` at the end, and `virtual` in the base class."},
    {"overriding final function||overrides a 'final' function||cannot derive from 'final' base||base '%' is marked 'final'", "`final` forbids overriding this function, or deriving from this class.",
     "Don't override it, or remove `final` if it is your own code."},
    {"looser exception specification||exception specification of overriding function", "The base class promises `noexcept`, and the override doesn't keep that promise.", "Add `noexcept` to the overriding function."},

    // ---- types and conversions
    {"narrowing conversion of||cannot be narrowed||narrowing conversion", "Braces `{}` refuse conversions that can lose information, such as `double` to `int` or `int` to `char`.",
     "Use a type that can hold the value, or say that you mean it: `static_cast<int>(x)`."},
    {"assignment of read-only||cannot assign to variable '%' with const-qualified||cannot assign to non-static data member within const||cannot assign to return value because function||increment of read-only||decrement of read-only||cannot assign to",
     "This is `const` (or behaves like it), so it can't be changed after it was created.",
     "Change something else, or remove `const` if it really has to change. A member function that changes the object can't be marked `const`."},
    {"discards qualifiers||but function is not marked const||not marked const", "You call a function that may change the object, but here the object is `const`.",
     "If the function doesn't change anything, mark it `const`: `int size() const`. Otherwise you need an object that isn't `const`."},
    {"binding reference of type '%' to '%' discards||drops 'const' qualifier", "A plain reference could change the object behind it, and that object is `const`.", "Take it by `const` reference: `const T&`."},
    {"cannot bind non-const lvalue reference of type '%' to an rvalue||non-const lvalue reference to type '%' cannot bind",
     "A `T&` needs an object with a name that lives on. This is a temporary value or a value of another type.", "Store the value in a variable first, or make the parameter `const T&`."},
    {"cannot bind rvalue reference of type '%' to lvalue||rvalue reference to type '%' cannot bind to lvalue", "A `T&&` only accepts temporaries and things you explicitly give away.",
     "Write `std::move(x)` if you don't need the value in `x` any more. If you still do, make a copy."},
    {"invalid conversion from 'const char*' to||cannot initialize a variable of type '%' with an lvalue of type 'const char", "A text in double quotes is a `const char*`, and that doesn't fit here.",
     "Use `std::string` for text and single quotes for one character."},
    {"invalid conversion from '%*' to '%'||invalid conversion from '%' to '%*'", "One side is a pointer and the other isn't, or they point to different types.",
     "Use `&x` to get the address of `x`, and `*p` to get the value that `p` points to."},
    {"invalid conversion from '%' to '%'", "C++ doesn't turn a `$1` into a `$2` by itself.", "Check that you use the right variable. If the conversion is right, write it down with `static_cast`."},
    {"invalid use of non-static member function||cannot convert '%' from type '%(%::)(%||reference to non-static member function must be called", "You named a member function without calling it.", "Add the brackets: `x.size()`."},
    {"cannot convert '%' to '%'||could not convert '%' from '%' to '%'||conversion from '%' to non-scalar type '%' requested||no viable conversion from '%' to '%'||cannot initialize a variable of type '%' with||cannot initialize return object||cannot initialize a parameter||no known conversion",
     "The value has one type, the place it goes to has another, and there is no automatic conversion between them.",
     "Compare both types in the message. Is it the right variable? Is a `*`, a `&` or a call such as `.size()` missing?"},
    {"invalid operands % to binary||invalid operands to binary expression||no match for 'operator%'||no viable overloaded '%'",
     "This operator doesn't work for these two types.",
     "Check the types on both sides. For your own class you have to write the operator yourself. For `<<`, look for a missing `.member` or `*`."},
    {"no match for call to '%'||type '%' does not provide a call operator", "The object can't be called like a function with these arguments.", "For a lambda or `std::function`, compare the arguments with its parameters."},
    {"base operand of '->' has non-pointer type||member reference type '%' is not a pointer||is not a pointer; did you mean", "`->` is for pointers. This is an object or a reference.", "Use a dot: `x.member`."},
    {"which is of pointer type||member reference type '%' is a pointer||is a pointer; did you mean||maybe you meant to use '->'", "This is a pointer, and a pointer itself has no members.", "Use `->` to reach the object behind it: `p->member`."},
    {"invalid type argument of unary '*'||indirection requires pointer operand", "`*` follows a pointer to its object, but this isn't a pointer.", "Leave the `*` away."},
    {"lvalue required||expression is not assignable", "The left side of `=` must be something you can store into.", "Did you mean `==` to compare? Otherwise put the variable on the left."},
    {"comparison of integer expressions of different signedness||comparison of integers of different signs",
     "One side can be negative and the other can't. A negative number turns into a huge positive one before they are compared.",
     "Use `std::size_t` for the index, or `std::ssize(v)` for a signed size, or `std::cmp_less`."},
    {"suggest parentheses around assignment||using the result of an assignment as a condition", "`=` stores a value. Here you probably want to compare.", "Use `==`."},
    {"declaration of '%' has no initializer||'%' declared as reference but not initialized||declaration of reference variable '%' requires an initializer||with deduced type '%' requires an initializer", "This has to refer to something from the start.",
     "Give it its value on the same line: `int& r = x;` or `auto x = 5;`."},
    {"uninitialized const||default initialization of an object of const type", "A `const` value can't be changed later, so it needs its value now.", "Initialise it on this line."},
    {"incompatible types||deduced conflicting types||deduced as '%' in declaration||inconsistent deduction||no matching function for call to 'max||no matching function for call to 'min",
     "The same type was expected twice, but the compiler found two different ones, for example `int` and `double`.",
     "Convert one of them, or name the type: `std::max<double>(a, b)`."},

    // ---- classes
    {"uninitialized reference member||must explicitly initialize the reference member||constructor for '%' must explicitly initialize",
     "Reference and `const` members, and members without a default constructor, need their value before the constructor's body starts.",
     "Use the member initialiser list: `Thing(int& x) : ref_(x) {}`."},
    {"use of deleted function '%unique_ptr||call to deleted constructor of '%unique_ptr||call to deleted constructor of 'std::unique_ptr||copy of 'unique_ptr", "A `std::unique_ptr` is the only owner of its object, so it can't be copied.",
     "Hand it over with `std::move(p)`, or lend the object out with `*p` or `p.get()`."},
    {"use of deleted function '%(const %||call to deleted constructor of '%'||call to implicitly-deleted copy constructor of '%'||copy assignment operator is implicitly deleted||object of type '%' cannot be assigned because its copy",
     "This makes a copy, and copying this type is forbidden (deleted). Types that own something, such as a file, a thread or a lock, are often like that.",
     "Pass it by reference, or give it away with `std::move`. In a range-for loop use `auto&`. If copying should work, write the copy constructor."},
    {"use of deleted function||attempt to use a deleted function||call to deleted", "This function exists only to say `= delete`: it must not be used.", "Look for the reason next to its declaration. Often a member can't be copied or default-constructed."},
    {"is private within this context||is a private member of||is protected within this context||is a protected member of", "This member is hidden from code outside the class.",
     "Use the public functions of the class. Making data public is rarely the right answer."},
    {"invalid use of incomplete type||has incomplete type||has initializer but incomplete type||incomplete type '%'||implicit instantiation of undefined template||field has incomplete type",
     "The compiler knows that the type exists, but not what is inside. It was only declared, not defined.",
     "Include the header with the full definition. For a type from the standard library, one `#include` is missing."},
    {"cannot call member function '%' without object||call to non-static member function without an object", "This function belongs to an object, and there is none here.", "Create an object and call it on that, or make the function `static`."},
    {"invalid use of 'this'", "`this` only exists inside member functions that belong to an object.", "In a static or free function, pass the object as a parameter."},
    {"has virtual functions and accessible non-virtual destructor||non-virtual destructor", "Deleting an object through a pointer to this base class would skip the destructor of the derived class.", "Give the base class a `virtual ~Base() = default;`."},
    {"will be initialized after||field '%' will be initialized after", "Members are always initialised in the order in which the class declares them, not in the order of the list.", "Put the initialiser list in the same order as the members."},
    {"is not captured||cannot be implicitly captured in a lambda with no capture-default", "The lambda uses a variable from outside that it hasn't captured.", "Name it in the square brackets: `[x]` for a copy, `[&x]` for a reference."},
    {"explicit constructor||chosen constructor is explicit||converting to '%' from initializer list would use explicit", "This constructor is `explicit`, so it isn't used for silent conversions.", "Name the type: `Thing(5)` or `Thing{5}`."},

    // ---- templates, concepts, compile time
    {"constraints not satisfied||use of function '%' with unsatisfied constraints||constraint not satisfied||does not satisfy '%'",
     "The type doesn't meet what the template asks for in its `requires` or concept.",
     "Read the lines after \"because\" or \"required\": they name the expression that doesn't work for your type. Add it to the type, or pass another type."},
    {"template argument deduction/substitution failed||couldn't infer template argument||couldn't deduce template parameter||candidate template ignored||cannot deduce template arguments||no viable constructor or deduction guide",
     "The compiler can't work out the template arguments from this call.", "Name them: `f<int>(x)` or `std::vector<int> v`. Or check that the argument has the shape the template expects."},
    {"static assertion failed: %||static assertion failed due to requirement '%': %||static_assert failed", "A `static_assert` in the code checks something while compiling, and it isn't true.",
     "Read the text and the condition of the `static_assert`. It says what your code has to provide."},
    {"static assertion failed", "A `static_assert` in the code checks something while compiling, and it isn't true.", "Look at the condition on the marked line and make it true."},
    {"need 'typename' before||missing 'typename' prior to dependent type name", "Inside a template the compiler can't know that this name is a type.", "Write `typename` in front of it."},
    {"wrong number of template arguments||too few template arguments||too many template arguments||invalid use of template-name '%' without an argument list||use of class template '%' requires template arguments||missing template arguments",
     "The template needs a different number of arguments between `<` and `>`.", "Look at its declaration. `std::map`, for example, needs two types: `std::map<std::string, int>`."},
    {"is not a constant expression||constant expression||is not usable in a constant expression||call to non-'constexpr' function||must be initialized by a constant expression||call to consteval function",
     "This value has to be known while compiling, and something in it is only known when the program runs.", "Make the values and functions it depends on `constexpr`."},
    {"use of 'auto' in||'auto' not allowed||unable to deduce '%' from||cannot deduce actual type for variable", "`auto` needs a value to take the type from.", "Initialise it on the same line, or write the type."},
    {"template instantiation depth exceeds||recursive template instantiation exceeded", "A template keeps using itself without an end.", "Add the case that stops the recursion: a specialisation or `if constexpr`."},
    {"jump to case label||cannot jump from switch statement to this case label", "A variable is created in one `case`, and another `case` would jump past it.", "Put braces around the code of each `case`."},
    {"duplicate case value", "Two `case` labels have the same value.", "Remove or change one of them."},
    {"may fall through", "Without a `break`, the program runs on into the next `case`.", "Add `break;`, or `[[fallthrough]];` if you mean it."},
    {"enumeration value '%' not handled", "The `switch` has no `case` for `$1`.", "Add a `case` for it."},

    // ---- warnings that often are the real bug
    {"'%' is used uninitialized||'%' may be used uninitialized||variable '%' is uninitialized when used||is uninitialized", "The variable is read before it got a value, so it holds garbage.", "Give it a value where you declare it: `int x = 0;`."},
    {"reference to local variable '%' returned||reference to stack memory associated||address of local variable '%' returned||address of stack memory||returning reference to temporary||returning reference to local",
     "The variable is gone when the function ends, so the caller gets a reference to nothing.", "Return the value itself. That is cheap, because the compiler moves it."},
    {"dangling reference||dangling pointer||will be destroyed at the end of the full-expression", "The object this refers to is a temporary that ends with this line.", "Store the object itself in a variable, not a reference to it."},
    {"unused variable '%'||variable '%' set but not used||unused parameter '%'", "`$1` is never used.", "Use it or remove it. `[[maybe_unused]]` says that it is on purpose."},
    {"ignoring return value of '%'||nodiscard", "The result of this call matters (it is `[[nodiscard]]`), and you threw it away.", "Store the result and use it."},
    {"division by zero", "Dividing by zero has no result. For whole numbers it is undefined behaviour and usually ends the program.", "Check the divisor before you divide."},
    {"does not match%format||format specifies type||format string||format-string", "The format string and the values after it don't match.", "Check the number of `{}` and what is written inside them against the types."},
    {"all warnings being treated as errors||-Werror=", "In this exercise, warnings count as errors.", "Fix what the warning describes."},

    // ---- linker
    {"undefined reference to 'main'||\"_main\", referenced from", "The program has no `main` function, so it has nowhere to start.", "Write `int main() { ... }`, with exactly this name."},
    {"undefined reference to 'vtable for||undefined reference to 'typeinfo for", "A virtual function was declared but never defined, and the linker noticed.",
     "Define every virtual function that isn't `= 0`, also the destructor: `virtual ~Base() = default;`."},
    {"undefined reference to '%'||undefined symbol: %||Undefined symbols", "The function `$1` was declared and used, but its body is nowhere to be found.",
     "Write the definition, with exactly the same parameters, `const` and namespace (`Class::function`). Templates must be defined in the header."},
    {"multiple definition of '%'||duplicate symbol", "The same thing is defined in more than one `.cpp` file. A header that is included twice in a program does that when it contains a plain function or variable.",
     "In a header, mark it `inline`, or keep only the declaration there and move the definition into one `.cpp` file."},
    {"cannot find -l%||library not found for -l%", "The linker can't find the library `$1`.", "Check the name in the CMake file or in the flags, and that it is installed."},

    // ---- AddressSanitizer
    {"heap-use-after-free", "The program uses memory that was already given back. Typical causes: `delete` came too early, or a `vector` grew and moved its elements while a pointer, reference or iterator still pointed to the old place.",
     "Look at where it was freed. Then make sure nothing uses it afterwards, or give it one clear owner."},
    {"stack-use-after-return", "A pointer or reference to a local variable outlived its function.", "Return the value itself instead of a pointer or reference. Don't capture locals by reference in a lambda that runs later."},
    {"stack-use-after-scope", "A pointer, reference or `string_view` outlived the block or the expression in which its object lived.", "Move the object to where it lives long enough, or keep a copy."},
    {"heap-buffer-overflow||stack-buffer-overflow||global-buffer-overflow||container-overflow||dynamic-stack-buffer-overflow", "The program reads or writes past the end (or before the start) of an array, string or container.",
     "Check the index and the loop condition. The last valid index is `size() - 1`, so a loop runs while `i < size()`, not `<=`."},
    {"attempting double-free||double free", "The same memory was deleted twice. Often two objects think they own the same pointer, because the class was copied member by member.",
     "Use `std::unique_ptr`, or write the copy operations (rule of five), so there is one owner."},
    {"alloc-dealloc-mismatch", "The memory was created one way and released another way.", "`new` goes with `delete`, `new[]` with `delete[]`, `malloc` with `free`. Better: use `std::vector` or `std::unique_ptr`."},
    {"attempting free on address which was not malloc||bad-free", "`delete` got a pointer that didn't come from `new`.", "Only delete what you created with `new`. Local variables clean up after themselves."},
    {"detected memory leaks", "Memory was allocated and never released.", "Every `new` needs a `delete` on every path. Better, let `std::unique_ptr` or a container own it. With `shared_ptr`, look for two objects that own each other, and make one side a `weak_ptr`."},
    {"stack-overflow", "The stack is full. Almost always a function calls itself without ever stopping.", "Check the condition that ends the recursion, and that every call gets closer to it."},
    {"SEGV||Segmentation fault||SIGSEGV||Bus error", "The program touched memory that isn't there. Usually a pointer was null or was never set.",
     "Find the pointer on the marked line. Check it before you use it, and make sure it was given a value."},
    {"memcpy-param-overlap||strcpy-param-overlap", "Source and target of the copy overlap.", "Use `std::memmove` or `std::copy_backward`."},
    {"use-of-uninitialized-value", "A decision was made on a value that was never set.", "Initialise the variable where you declare it."},
    {"new-delete-type-mismatch", "The object was deleted through a pointer to another type.", "Give the base class a virtual destructor."},

    // ---- UndefinedBehaviorSanitizer
    {"signed integer overflow: %||signed integer overflow", "The result doesn't fit into the type. For signed numbers that is undefined behaviour, not a wrap-around.",
     "Use a larger type such as `long long` before you calculate, or check the limits with `std::numeric_limits`."},
    {"negation of % cannot be represented", "The smallest `int` has no positive counterpart, so changing its sign overflows.", "Use a larger type first."},
    {"null pointer||null reference||nullptr", "The program follows a pointer that is null, so there is no object there. An `optional`, smart pointer or empty container can cause it too.",
     "Check it before you use it: `if (p)`. Then ask why it is null at this point."},
    {"index % out of bounds for type", "The index `$1` is outside the array. Valid indexes go from 0 to the size minus 1.", "Check the loop condition and where the index comes from."},
    {"shift exponent % is||left shift of||shift exponent", "Shifting by a negative number, or by as many bits as the type has, is undefined.", "Keep the shift below the number of bits, and use an unsigned type such as `1u` or `1ull`."},
    {"misaligned address||misaligned", "An object of this type may only live at certain addresses, and this isn't one. A pointer was cast to a type it doesn't point to.",
     "Copy the bytes with `std::memcpy` or use `std::bit_cast`, instead of casting the pointer."},
    {"does not point to an object of type '%'||invalid vptr||vptr", "The memory doesn't hold a `$1`. The object was destroyed already, or the pointer was cast to the wrong class.",
     "Check how long the object lives. Use `dynamic_cast` when you aren't sure of the type."},
    {"is outside the range of representable values", "The number is too large (or not a number) for the type it is converted to.", "Check the range before you convert."},
    {"load of value %, which is not a valid value for type 'bool'||not a valid value for type", "The variable holds bits that mean nothing for its type, because it was never initialised or was overwritten.", "Give it a value where you declare it."},
    {"execution reached the end of a value-returning function||reached the end of a value-returning", "The function promised a result but ended without `return`.", "Add a `return` for every path."},
    {"execution reached an unreachable program point", "The code claims that this point is never reached, and it was.", "Handle the case that led here."},
    {"variable length array bound", "The size of an array must be positive.", "Use `std::vector` with a checked size."},
    {"applying non-zero offset||pointer index expression||applying zero offset to null", "The pointer arithmetic leaves the object, or starts from a null pointer.", "Check the pointer and the number that is added to it."},

    // ---- ThreadSanitizer
    {"lock-order-inversion", "Two threads can lock the same mutexes in opposite order. Then each waits for the other forever: a deadlock.",
     "Lock them in the same order everywhere, or take both at once with `std::scoped_lock lock(a, b);`."},
    {"data race on vptr", "One thread destroys or builds an object while another one calls a virtual function on it.", "Join the threads before the object is destroyed."},
    {"data race", "Two threads use the same memory at the same time, and at least one of them writes. That is undefined behaviour, even if the result often looks right.",
     "Protect every access with the same mutex (`std::scoped_lock`), or make it a `std::atomic`."},
    {"thread leak", "A thread was started and never joined.", "Use `std::jthread`, which joins by itself, or call `join()`."},
    {"unlock of an unlocked mutex||double lock of a mutex||destroy of a locked mutex", "The mutex isn't used in pairs of one lock and one unlock.", "Let `std::scoped_lock` do both, and never lock the same mutex twice in one thread."},

    // ---- exceptions and crashes
    {"std::out_of_range||out_of_range", "`.at()` or a similar function got an index or key that doesn't exist, and nobody caught the exception.", "Check the index against `size()`, or look the key up with `find` or `contains` first."},
    {"bad_alloc||allocation-size-too-big||length_error||out-of-memory", "The program asked for far too much memory. Usually a size was negative and turned into a huge number.", "Check how the size is calculated. `size() - 1` of an empty container is enormous."},
    {"bad_optional_access||bad_expected_access", "`.value()` was called on something that holds no value.", "Check `has_value()` first, or use `value_or(...)`."},
    {"bad_variant_access", "`std::get` asked for a type that the variant doesn't hold right now.", "Use `std::visit`, `std::holds_alternative` or `std::get_if`."},
    {"bad_function_call", "An empty `std::function` was called.", "Give it a function first, or check it with `if (f)`."},
    {"bad_cast", "A `dynamic_cast` to a reference failed: the object has another type.", "Cast to a pointer and check for null, or use a virtual function."},
    {"bad_weak_ptr", "`shared_from_this` or a `weak_ptr` was used without a `shared_ptr` that owns the object.", "Create the object with `std::make_shared`."},
    {"std::invalid_argument||invalid_argument", "A function got a value it can't work with, for example `std::stoi` with text that isn't a number, and nobody caught the exception.", "Check the input, or catch the exception and handle it."},
    {"Resource deadlock avoided||deadlock", "A thread waits for itself, or threads wait for each other in a circle.", "Check what is locked or joined at this point."},
    {"pure virtual method called", "A virtual function was called while the base class was being built or destroyed.", "Don't call virtual functions in constructors and destructors."},
    {"Assertion%failed||Assertion failed", "An `assert` in the code checks something that must be true, and it isn't.", "Look at the condition: which of your values breaks it?"},
    {"without an active exception", "A `std::thread` was destroyed while it could still be running. That ends the program.", "Call `join()` before the thread object goes away, or use `std::jthread`."},
    {"terminate called after throwing||uncaught exception||terminating due to||nobody caught", "An exception left `main`, a destructor, a `noexcept` function or a thread without being caught, so the program was ended.",
     "Catch it with `try` and `catch`, or remove the reason why it is thrown."},
    {"terminate called recursively||terminate called", "`std::terminate` was called: an exception could not be handled.", "Look for an exception thrown in a destructor, in a `noexcept` function or in a thread."},
    {"Aborted||Abort trap||SIGABRT", "The program ended itself with `abort`, usually after a failed check or an exception that nobody caught.", "Read the last lines it printed. They name the reason."},
    {"Floating point exception||Arithmetic exception||SIGFPE||FPE", "A whole number was divided by zero.", "Check the divisor before `/` and `%`."},
    {"Illegal instruction||Trace/BPT||SIGILL", "The program ran into code that must never run. Often a function that promises a result ended without `return`.", "Look at the compiler's warnings first."},
    {"Killed", "The system stopped the program, usually because it used too much memory.", "Look for a loop or recursion that keeps adding to a container."},
    {"Still running after", "The program didn't finish. Either a loop never ends, or something waits forever: a lock, a thread, a condition variable or input.",
     "Check that every loop gets closer to its end. With threads, check who should wake up whom."},

    // ---- CMake
    {"Cannot find source file", "A file in `add_executable` or `add_library` doesn't exist.", "Compare the name and the folder with the files on disk."},
    {"cannot specify link libraries for target \"%\" which||Cannot specify link libraries for target \"%\"||which is not built by this project", "CMake doesn't know this target yet.", "Create it with `add_executable` or `add_library` first, and check the spelling."},
    {"Target \"%\" links to||but the target was not found", "A library with `::` in its name must be a target that exists, and this one doesn't.", "Check the name, and that `find_package`, `add_subdirectory` or `add_library(... ALIAS ...)` comes before it."},
    {"Unknown CMake command \"%\"||Unknown CMake command", "CMake has no command `$1`.", "Check the spelling, or `include` the module that provides it."},
    {"By not providing \"Find%.cmake\"||Could not find a package configuration file||Could NOT find", "`find_package` didn't find the library.", "Check the name, and where CMake looks: `CMAKE_PREFIX_PATH`."},
    {"cannot create target \"%\" because another target||add_library cannot create target||add_executable cannot create target", "The name is used for two targets.", "Rename one of them."},
    {"Parse error||Function missing ending", "CMake can't read this line. Usually a bracket or a quote isn't closed.", "Check the brackets and quotes from this line upwards."},
    {"called with incorrect number of arguments||called with invalid signature||invoked with incorrect arguments", "The command got too few or too many arguments.", "Compare it with its page on cmake.org."},
    {"No tests were found||No tests found", "`ctest` found nothing to run.", "Call `enable_testing()` in the top folder, and `add_test(...)` for each test."},
    {"does not contain a CMakeLists.txt", "The folder has no `CMakeLists.txt`.", "Check the path in `add_subdirectory`, or create the file."},
};

// Matches `pattern` anywhere in `text` and fills in what the % stood for.
bool matches(std::string_view text, std::string_view pattern, std::vector<std::string_view>& found) {
    auto first = pattern.find('%');
    auto head = pattern.substr(0, first);
    for (std::size_t from = 0;;) {
        // A pattern that starts with % captures from the start of the line.
        auto at = head.empty() ? from : text.find(head, from);
        if (at == std::string_view::npos || at > text.size()) return false;
        found.clear();
        auto line = text.substr(0, std::min(text.find('\n', at), text.size()));
        std::size_t pos = at + head.size();
        auto rest = pattern.substr(std::min(first, pattern.size()));
        bool ok = true;
        while (!rest.empty()) {
            rest.remove_prefix(1);  // the %
            auto next = rest.substr(0, rest.find('%'));
            auto end = next.empty() ? line.size() : line.find(next, pos);
            if (end == std::string_view::npos) {
                ok = false;
                break;
            }
            found.push_back(line.substr(pos, end - pos));
            pos = end + next.size();
            rest.remove_prefix(next.size());
        }
        if (ok) return true;
        from = at + 1;
    }
}

std::string fill(std::string_view text, const std::vector<std::string_view>& found) {
    std::string out;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '$' && i + 1 < text.size() && text[i + 1] >= '1' && text[i + 1] <= '9') {
            auto n = static_cast<std::size_t>(text[++i] - '1');
            if (n < found.size()) out += found[n];
        } else {
            out += text[i];
        }
    }
    return out;
}

}  // namespace

std::optional<Tip> explain(std::string_view message) {
    std::string text = simplify(std::string(message.substr(0, 4000)));
    std::replace(text.begin(), text.end(), '`', '\'');  // linkers write `name'
    std::vector<std::string_view> found;
    for (auto& r : rules)
        for (auto patterns = r.pattern; !patterns.empty();) {
            auto end = patterns.find("||");
            if (matches(text, patterns.substr(0, end), found)) return Tip{fill(r.why, found), fill(r.fix, found)};
            if (end == std::string_view::npos) break;
            patterns.remove_prefix(end + 2);
        }
    return std::nullopt;
}

std::size_t explain_rule_count() { return std::size(rules); }

}  // namespace cppling
