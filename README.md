# Testlib

## Intro

This project contains a C++ implementation of testlib. It is already being used in many programming contests in Russia, such as the Russian National Olympiad in Informatics and different stages of ICPC. Join!

The library's C++ code is tested for compatibility with standard C++11 and higher on different versions of `g++`, `clang++`, and Microsoft Visual C++.

This code has been used many times in Codeforces contests.

## Samples

### Checker

This sample checker expects the same integer in the output and the answer. It ignores all white-spaces. See more examples in the package.

```c++
#include "testlib.h"

int main(int argc, char * argv[]) {
    setName("compares two signed integers");
    registerTestlibCmd(argc, argv);
    int ja = ans.readInt();
    int pa = ouf.readInt();
    if (ja != pa)
        quitf(_wa, "expected %d, found %d", ja, pa);
    quitf(_ok, "answer is %d", ja);
}
```

### Interactor

This sample interactor reads pairs of numbers from the input file, sends them to another program, reads
the result, and writes it to an output file (to be verified later). Another option could be to terminate
the interactor with `quitf(_wa, <comment>)`.

```c++
#include "testlib.h"
#include <iostream>

using namespace std;

int main(int argc, char* argv[]) {
    setName("Interactor A+B");
    registerInteraction(argc, argv);

    // reads number of queries from test (input) file
    int n = inf.readInt();
    for (int i = 0; i < n; i++) {
        // reads query from test (input) file
        int a = inf.readInt();
        int b = inf.readInt();

        // writes query to the solution, endl makes flush
        cout << a << " " << b << endl;

        // writes output file to be verified by checker later
        tout << ouf.readInt() << endl;
    }

    // just message
    quitf(_ok, "%d queries processed", n);
}
```

### Validator

This code reads input from the standard input and checks that it contains only one integer between 1 and 100, inclusive. It also validates that the file ends with EOLN and EOF. On Windows, it expects #13#10 as EOLN, and it expects #10 as EOLN on other platforms. It does not ignore white-spaces, so it works very strictly. It will return a non-zero code in the case of illegal input and write a message to the standard output. See more examples in the package.

```c++
#include "testlib.h"

int main(int argc, char* argv[]) {
    registerValidation(argc, argv);
    inf.readInt(1, 100, "n");
    inf.readEoln();
    inf.readEof();
}
```

### Generator

Use `registerGen(argc, argv, 2)` for new generators. Version 2 uses SHAKE256
inside `testlib.h` and needs no additional libraries. The seed includes the
bytes and lengths of every argument after the executable name, in order.
The same arguments reproduce the same stream. A known or easily guessed seed
still makes the generated test predictable.

For integer `rnd.next(n)`, version 2 produces the same number and advances
the stream by the same amount for the same positive value of `n`, regardless
of its integer type. For example, changing `int(100)` to `size_t(100)` leaves
the sequence unchanged. All positive bounds and inclusive integer intervals
are supported, including `rnd.next(0ULL, ~0ULL)`. Evaluate draws in a fixed
order across platforms. C++ does not specify which argument of a function
is evaluated first. Floating-point functions such as `pow` can also vary.

Keep the original registration call when regenerating old tests. Versions 0
and 1 retain their original streams, and the two-argument call selects version 0.
The return type of `wnext(unsigned int, unsigned int, int)` is now
`unsigned int` in all versions so it can represent the full range. Check
code relying on the old `int` return type, including `auto`, formatting and
member function pointers. A `random_t` now stores a larger state. Copying it
copies the current position and produces an independent generator.

Version 2 samples integer partitions using random separators. With a negative
minimum, some mathematical partitions can contain parts too large for the
result type. In that case it redistributes the sum between pairs of parts
to stay within the type's limits. This fallback does not sample all valid
partitions uniformly.

This generator prints an integer from 1 to 10 and a random alphanumeric
string of length 1 to 1000. Change the command-line arguments to change
the seed.

```c++
#include "testlib.h"

int main(int argc, char* argv[]) {
    registerGen(argc, argv, 2);
    println(rnd.next(1, 10)); /* Random number in the range [1,10]. */
    println(rnd.next("[a-zA-Z0-9]{1,1000}")); /* Random word of length [1,1000]. */
}
```

This generator outputs a random permutation; the size is equal to the first command-line argument.

```c++
#include "testlib.h"

int main(int argc, char* argv[]) {
    registerGen(argc, argv, 2);
    
    int n = opt<int>(1);
    println(n);
    println(rnd.perm(n, 1));
}
```
