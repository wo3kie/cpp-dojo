### Copyright (C) 2015 Łukasz Czerwiński

# CxxDojo
Solutions to selected programming puzzles.  
  
## Website
https://github.com/wo3kie/cpp-dojo

## Requirements
C++20  
CMake and Boost (iostreams and filesystem)
  
## How to build it?
mkdir debug  
cd debug  
cmake ..  
cmake --build .  

## How to clean it?
rm -rf debug

## List of puzzles
  
### aho_corasick.cpp  
Implement the Aho-Corasick algorithm.
  
From [Wikipedia](https://en.wikipedia.org/wiki/Aho%E2%80%93Corasick_algorithm), the Aho-Corasick algorithm can be used to locate elements of a finite set of strings (the "dictionary") within an input text.
  
```
$ ./aho_corasick aho_corasick.dct aho_corasick.cpp
--------------------------------------------------------------------------------
>     auto const print = [](std::size_t const pos, std::string const & word ){
>     auto
>          const
>                  int
>                                       const
>                                                              const
>                                                                       or
--------------------------------------------------------------------------------
```
  
### allocator.cpp  
Implement a simple allocator. Follow `std::allocator` as an example.
  
### any_iterator.cpp  
A focused C++ dojo exploring zero‑overhead type erasure through a custom forward iterator implementation. The project demonstrates how to build a fully type‑erased iterator without virtual functions, dynamic allocation, std::function, or std::any — relying instead on a compact, statically generated erase‑vtable and inline storage. The goal is to provide a clear, minimalist reference for understanding how high‑performance type erasure works under the hood.
  
### apply.cpp  
Demonstrates usage of a custom `apply` function. From [cppreference](https://en.cppreference.com/w/cpp/utility/apply.html) `std::apply` function invokes a callable object `f` with the elements of the tuple `t` expanded to it as parameters.
  
```{r, engine='cpp'}
void f(int, float, char){ /* ... */ }
auto t = std::make_tuple(1, 2.2, '3');
apply(f, t);
```
  
### assert.cpp  
Implement an improved `assert` utility that accepts a simple conditional expression (`==`, `!=`, `<=`, `<`, `>=`, `>`) and, upon failure, prints both the _actual_ and _expected_ values.
  
```{r, engine='bash'}
$ cat assert.cpp
#include "./assert.hpp"
int main() {
  int a = 1;
  int b = 2;
  Assert(a == b);
}

$ make assert

$ ./bin/assert 
cxxDojo/assert.cpp:5 Assertion failed 1 == 2
```
  
### base64.cpp  
Implement a program to do _base64_ encoding/decoding. From [Wikipedia](https://en.wikipedia.org/wiki/Base64), _base64_ is an encoding scheme that transforms binary data into a sequence of printable characters, limited to a set of 64 unique characters.
  
```{r, engine='bash'}
$ ./base64.encode "Hello World"
SGVsbG8gV29ybGQ
  
$ ./base64.decode SGVsbG8gV29ybGQ
Hello World
```
  
### bayes.cpp  
Implement a simple program for _ham_/_spam_ messages classification. Use the naive Bayes approach.
  
From [Wikipedia](https://en.wikipedia.org/wiki/Naive_Bayes_classifier), naive Bayes classifiers are a family of simple probabilistic classifiers based on applying Bayes theorem with strong (naive) independence assumptions between the features.
  
### bloom_filter.cpp  
Implement a Bloom filter.

From [Wikipedia](https://en.wikipedia.org/wiki/Bloom_filter), a Bloom filter is a space-efficient probabilistic data structure with false positive matches possible but false negatives not.
  
From [Wikipedia](https://en.wikipedia.org/wiki/Box%E2%80%93Muller_transform), the Box-Muller algorithm can transform uniformly distributed random numbers into standard, normally distributed N(0, 1) (expected value 0, standard deviation 1) random numbers.
    
### chunk_view.cpp  
Implement a simple version of `std::chunk_view`. From [cppreference](https://en.cppreference.com/w/cpp/ranges/chunk_view.html) the `chunk_view` is a range adaptor that takes a view and produces a view of non-overlapping contiguous subranges (chunks) of a specified size. The last chunk may be smaller than the specified size if the underlying view's size is not a multiple of the chunk size.
  
### co_asio.cpp

Implement a minimal, traceable UDP server using `boost::asio` coroutines. The server is split into three steps, `receive()`, `process()` and `send()`, and
handles exactly one datagram, converting it to upper case, and then exits. This is intentional, it makes the control flow finite and verifiable.

- `co_spawn()` is the entry point into the coroutine world. It schedules
  `serve()` on the `io_context`, nothing runs until `io.run()` is called.
- `co_await` on `async_receive_from()` and `async_send_to()` suspends the
  coroutine and returns control to `io.run()`. Asio resumes the coroutine
  when the operation completes.
- The `STEPS` assertions, as in `co_await.cpp`, show the order of execution
  across `main`, `io.run()` and the coroutines.

```{r, engine='bash'}
$ ./bin/co_asio 9000
UDP server listening on port 9000

$ echo "hello" | nc -u -q1 127.0.0.1 9000
HELLO
```

### co_await.cpp

Implement a minimal, traceable `co_await` example without an executor,
thread pool, or additional coroutine library.

The example connects three small pieces:

- `Event` acts like a future value. It initially contains no result and may
  remember a suspended coroutine. Another part of the program can provide the
  result with `Event::set_value()`.
- `Awaiter` implements the `co_await` protocol through `await_ready()`,
  `await_suspend()`, and `await_resume()`. If the event is not ready, the
  awaiter stores the coroutine handle in `Event`. If it is already ready, no
  suspension is needed.
- `Task` owns the coroutine handle and its `promise_type` configures the
  coroutine to start immediately and remain suspended after completion.
     
### co_return.cpp

Implement a minimal, traceable `co_return` example: a lazy `Generator`, as in
`co_yield.cpp`, and an `enumerate()` coroutine that produces `(index, value)`
pairs of `{10, 20, 30}`.

- Every element but the last one is passed with `co_yield`. The last one is
  passed with `co_return`, so the coroutine is done right after producing it.
- `promise_type::return_value()` stores the result of `co_return x`. The frame
  stays alive after `final_suspend()`, so the last value can still be read.
- A promise declares either `return_value()` or `return_void()`, never both,
  so the coroutine must end with `co_return x` on every path. The input
  therefore must not be empty.
  
### co_yield.cpp

Implement a minimal, traceable `co_yield` example: a hand-written lazy
`Generator` and a `filter()` coroutine that yields only the even elements of
`{1, 2, 3}`.

- `Generator` owns the coroutine handle and exposes `next()` and `value()`.
  Its `promise_type` suspends before the body, so nothing runs until the first
  `next()`.
- `yield_value()` stores the value in the promise and suspends the coroutine.
  `co_yield x` is `co_await promise.yield_value(x)`.
- `filter()` skips elements, so the number of yielded values depends on the
  data. The coroutine completes through `return_void()` and `final_suspend()`.
  
### compare.cpp  
Implement examples for the three-way comparison operator (`<=>`).  
  
### concat_view.cpp  
Implement a simple version of `std::concat_view`. From [cppreference](https://en.cppreference.com/w/cpp/ranges/concat_view.html) the `concat_view` takes an arbitrary number of ranges as an argument list, and provides a view that starts at the first element of the first range, ends at the last element of the last range, with all range elements sequenced in between respectively in the order given in the arguments, effectively concatenating, or chaining together the argument ranges. 
  
### concepts.cpp  
Implement some C++ `std`-like concepts examples demonstrating some different syntax. 
  
### convert_base.cpp  
Implement a function that converts a number from one numeric base to another.
  
```
assert(convertBase("101010", 2, 8) == "52");
assert(convertBase("52", 8, 10) == "42");
assert(convertBase("42", 10, 16) == "2A");
assert(convertBase("2A", 16, 2) == "101010");
```
  
### crtp.cpp  
Implement the CRTP pattern example.  
  
From [Wikipedia](https://en.wikipedia.org/wiki/Curiously_recurring_template_pattern), the Curiously Recurring Template Pattern is a C++ idiom to express static polymorphism. More formally, it is known as F-bound polymorphism.
  
### ctad.cpp  
Implement some examples showing class template argument deduction (CTAD) usage.  
  
### demangle.cpp  
Implement a function to demangle C++ type names. From [cppreference](https://en.cppreference.com/w/cpp/types/type_info/name) the `std::type_info::name` function returns an implementation-defined string representing the type. In many implementations, this string is a mangled name, which is not human-readable. The demangling process converts the mangled name back into a human-readable form, making it easier to understand the type information.
  
### enumerate_view.cpp  
Implement a simple version of `std::enumerate_view`. From [cppreference](https://en.cppreference.com/w/cpp/ranges/enumerate_view.html) the `enumerate_view` is a range adaptor that takes a view and produces a view of tuples which holds: the value which is a zero-based index of the element of underlying sequence, and the reference to the underlying element.  
  
### filter_view.cpp  
Implement a simple version of `std::filter_view`. From [cppreference](https://en.cppreference.com/w/cpp/ranges/filter_view.html) the `filter_view` is a range adaptor that represents view of an underlying sequence with only the elements that satisfy the predicate. 
  
```{r, engine='cpp'}
// pseudocode
assert(filter_view({1, 2, 3, 4, 5}, isEven) == {2, 4});
```
  
### feq.cpp  
Create a function to compare two floating-point values within a given tolerance.
  
```{r, engine='cpp'}
assert(feq(0.1f + 0.2f, 0.3f));
assert(feq(0.1 + 0.2, 0.3));
assert(feq(0.1l + 0.2l, 0.3l));

assert(0.1f + 0.2f == approx(0.3f));
assert(0.1 + 0.2 == approx(0.3));
assert(0.1l + 0.2l == approx(0.3l));
```
  
### find_union.cpp  
Implement a find-union algorithm.  
    
### float_formatter.cpp  
Implement a function that formats a floating-point number to fit within a fixed number of characters.
  
```{r, engine='cpp'}
assert(FloatFormatter(0.0000001234, 6).toString() == " 1e-07");
assert(FloatFormatter(0.0000001234, 7).toString() == "1.2e-07");
assert(FloatFormatter(0.0000001234, 8).toString() == "1.23e-07");
assert(FloatFormatter(0.0000001234, 9).toString() == "0.0000001");
```
  
### fold_expression.cpp  
Implement simple examples that demonstrate how to use C++17 fold expressions.  
  
### functional.cpp  
Implement higher-order functions such as `fold`, `reduce`, and `filter`.
  
### gram_schmidt.cpp  
Implement the Gram-Schmidt process function. From [Wikipedia](https://en.wikipedia.org/wiki/Gram%E2%80%93Schmidt_process) the Gram-Schmidt algorithm is a way of finding a set of two or more vectors that are perpendicular to each other.
  
### group_by.cpp  
Implement a `group_by` function, for aggregating data into a dictionary by a given key.
  
### gzip.cpp  
Implement a function to compress and decompress text using the _gzip_ algorithm.
  
### hanoi.cpp  
Implement a program to solve the Tower of Hanoi problem.

```{r, engine='bash'}
$ ./hanoi 3
Move from 1 to 2
Move from 1 to 3
Move from 2 to 3
Move from 1 to 2
Move from 3 to 1
Move from 3 to 2
Move from 1 to 2
```
  
### heap.cpp  
Implement the heap data structure.
  
### in.cpp  
Implement _in_ operator in C++. Follow the idea of [named-operators](https://github.com/klmr/named-operator).

```{r, engine='cpp'}
assert(    1 <in> std::vector< int >{ 1 } );
assert( !( 2 <in> std::vector< int >{ 1 } ) );
```
  
### jaccard_index.cpp  
Implement a function to compute the Jaccard Index for two given sets. From [Wikipedia](https://en.wikipedia.org/wiki/Jaccard_index) the Jaccard index is used for comparing the similarity and diversity of sample sets.
  
### join.cpp  
Implement a function to join a collection of strings with a given separator. The function should also support an option to skip empty strings. Make variadic template and range-based versions.
      
### knuth_morris_pratt.cpp  
Implement the Knuth-Morris-Pratt text searching algorithm.

From [Wikipedia](https://en.wikipedia.org/wiki/Knuth%E2%80%93Morris%E2%80%93Pratt_algorithm), the Knuth-Morris-Pratt algorithm searches for occurrences of a "word" W within a main "text string" S by employing the observation that when a mismatch occurs, the word itself embodies sufficient information to determine where the next match could begin, thus bypassing re-examination of previously matched characters.

```
$ ./debug/bin/knuth_morris_pratt 5 3.14159265359
5 9 11
```
  
### levenshtein.cpp  
Implement the _Levenshtein distance_ function.

From [Wikipedia](https://en.wikipedia.org/wiki/Levenshtein_distance), the Levenshtein distance is a string metric for measuring the difference between two sequences. Informally, the Levenshtein distance between two words is the minimum number of single-character edits (i.e. insertions, deletions or substitutions) required to change one word into the other.
  
### linear_regression.cpp  
Implement a function to calculate linear regression using the least squares approach.

From [Wikipedia](https://en.wikipedia.org/wiki/Linear_regression) linear regression is an approach for modelling the relationship between a scalar dependent variable _Y_ and one or more explanatory variables (or independent variables) denoted _X_.
  
### literal.cpp  
Implement the user-defined literal _bin_ to convert a string of zeros and ones "1010101" into a decimal integer value.

```
assert( 561 == "1000110001"_bin );
assert( 561 == 1000110001_bin );
```
    
### mandelbrot.cpp  
Implement a program to print ASCII art of Mandelbrot set fractal.

```
...............................,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,....
.............................,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,..
............................,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,
..........................,,,,,,,,,,,,,,,,,,::::::::::::::::::,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,
.........................,,,,,,,,,,,,,::::::::::::::::::::::::::::::,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,
.......................,,,,,,,,,,:::::::::::::::::::::::;;;;;^;;;;;::::::,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,
......................,,,,,,,,::::::::::::::::::::::;;;;;;^*&.&*^^;;;;;:::::,,,,,,,,,,,,,,,,,,,,,,,,,,,,,
.....................,,,,,,::::::::::::::::::::::;;;;;;;^^^*& ^##.*;;;;;;::::::,,,,,,,,,,,,,,,,,,,,,,,,,,
....................,,,,,:::::::::::::::::::::;;;;;;;;;^^^^&&#.; #&*^;;;;;;::::::,,,,,,,,,,,,,,,,,,,,,,,,
...................,,,,:::::::::::::::::::::;;;;;;;;;^^^^*#..:. ^ @*^^^;;;;;:::::::,,,,,,,,,,,,,,,,,,,,,,
..................,,,,::::::::::::::::::::;;;;;;;;;^^^**&&@:     ;:#*^^^^^;;;;::::::,,,,,,,,,,,,,,,,,,,,,
.................,,,::::::::::::::::::::;;;;;;;;^^****&&&# ;      ,##&****^^;;;:::::::,,,,,,,,,,,,,,,,,,,
.................,,::::::::::::::::::;;;;;;;^^^^*# &^ @,;:&.    ###..@.#&&#^&^;;:::::::,,,,,,,,,,,,,,,,,,
................,,:::::::::::::::::;;;;;^^^^^^**&#.&  &              &.,:^.@.*^;;:::::::,,,,,,,,,,,,,,,,,
...............,,:::::::::::::::;;;^^^^^^^^^***&#@.*                       *#*^^;::::::::,,,,,,,,,,,,,,,,
...............,::::::::::::;;;^****^^^^^****&&  .,                       . #&*^;;::::::::,,,,,,,,,,,,,,,
...............::::::::;;;;;;^^*#;#&&&#@#&&&&##.^                          *;,&^;;;::::::::,,,,,,,,,,,,,,
..............,::::;;;;;;;^^^^**#;,^,.,#:# @@@ &                             .&^;;;::::::::,,,,,,,,,,,,,,
..............::;;;;;;;;^^^^^*&&#@*  @    &^,,;                             &,*^;;;:::::::::,,,,,,,,,,,,,
..............:;;;;;;;;^^^^^*##@,^,          &@                             :#*^;;;;::::::::,,,,,,,,,,,,,
..............;;;;;;;^****&&@*,&;#            ;                             @*^^;;;;::::::::,,,,,,,,,,,,,
..............^^**&@&## ##@,,#                                             #&*^^;;;;::::::::,,,,,,,,,,,,,
..............^^**&@&## ##@,,#                                             #&*^^;;;;::::::::,,,,,,,,,,,,,
..............;;;;;;;^****&&@*,&;#            ;                             @*^^;;;;::::::::,,,,,,,,,,,,,
..............:;;;;;;;;^^^^^*##@,^,          &@                             :#*^;;;;::::::::,,,,,,,,,,,,,
..............::;;;;;;;;^^^^^*&&#@*  @    &^,,;                             &,*^;;;:::::::::,,,,,,,,,,,,,
..............,::::;;;;;;;^^^^**#;,^,.,#:# @@@ &                             .&^;;;::::::::,,,,,,,,,,,,,,
...............::::::::;;;;;;^^*#;#&&&#@#&&&&##.^                          *;,&^;;;::::::::,,,,,,,,,,,,,,
...............,::::::::::::;;;^****^^^^^****&&  .,                       . #&*^;;::::::::,,,,,,,,,,,,,,,
...............,,:::::::::::::::;;;^^^^^^^^^***&#@.*                       *#*^^;::::::::,,,,,,,,,,,,,,,,
................,,:::::::::::::::::;;;;;^^^^^^**&#.&  &              &.,:^.@.*^;;:::::::,,,,,,,,,,,,,,,,,
.................,,::::::::::::::::::;;;;;;;^^^^*# &^ @,;:&.    ###..@.#&&#^&^;;:::::::,,,,,,,,,,,,,,,,,,
.................,,,::::::::::::::::::::;;;;;;;;^^****&&&# ;      ,##&****^^;;;:::::::,,,,,,,,,,,,,,,,,,,
..................,,,,::::::::::::::::::::;;;;;;;;;^^^**&&@:     ;:#*^^^^^;;;;::::::,,,,,,,,,,,,,,,,,,,,,
...................,,,,:::::::::::::::::::::;;;;;;;;;^^^^*#..:. ^ @*^^^;;;;;:::::::,,,,,,,,,,,,,,,,,,,,,,
....................,,,,,:::::::::::::::::::::;;;;;;;;;^^^^&&#.; #&*^;;;;;;::::::,,,,,,,,,,,,,,,,,,,,,,,,
.....................,,,,,,::::::::::::::::::::::;;;;;;;^^^*& ^##.*;;;;;;::::::,,,,,,,,,,,,,,,,,,,,,,,,,,
......................,,,,,,,,::::::::::::::::::::::;;;;;;^*&.&*^^;;;;;:::::,,,,,,,,,,,,,,,,,,,,,,,,,,,,,
.......................,,,,,,,,,,:::::::::::::::::::::::;;;;;^;;;;;::::::,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,
.........................,,,,,,,,,,,,,::::::::::::::::::::::::::::::,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,
..........................,,,,,,,,,,,,,,,,,,::::::::::::::::::,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,
............................,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,
.............................,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,..
...............................,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,....
```
  
### map_reduce_view.cpp  
Implement `map`, `reduce`, `filter` and `to` functions. Follow `std::ranges` and `std::views` patterns, that all can be composed in a pipeline expression.
  
```{r, engine='cpp'}
  // pseudocode

  list<int> list = {1, 2, 3};
  assert(list | Map(square) | Reduce(0) == 1 + 4 + 9);

  map<string, int> map{{"a", 1}, {"bb", 2}, {"ccc", 3}};
  assert(map | Map([](const auto& p) { return p.second; }) | To<std::vector>() == {1, 2, 3})
```
  
### matrix.cpp  
This task involves implementing a simple math vector and a matrix class and providing essential functionality.
  
### matrix_chain_multiplication.cpp  
From [Wikipedia](https://en.wikipedia.org/wiki/Matrix_chain_multiplication) _the matrix chain multiplication_ is an optimization problem that for given sequence of matrices, the goal is to find the most efficient way to multiply these matrices.
  
### matrix_mul_perf.cpp  
Design a performance benchmark for matrix multiplication, considering various loop nesting orders.

```
$ ./matrix.mul.perf
nmp: 743355µs
npm: 1925037µs
mnp: 721955µs
mpn: 793389µs
pnm: 1738803µs
pmn: 962802µs
```
    
### metasort.cpp  
Implement a program that demonstrates how to sort numbers inside a `TypeList` using template metaprogramming.  
  
### mt_map.cpp  
Implement a thread-safe map with a fixed number of buckets. The map should support concurrent access from multiple threads, allowing them to read and write key-value pairs without data races.  
  
```{r, engine='bash'}
$ ./mt_map
OneBucketPolicy: 195972µs
 AZBucketPolicy: 34203µs
```
  
### object_pool.cpp  
Implement a simple object pool. An object pool is a software design pattern that uses a set of initialized objects kept ready to use, rather than allocating and destroying them on demand. This can improve performance in situations where the cost of initializing a class instance is high, the rate of instantiation is high, and the number of instantiations in use at any one time is low.
  
### output.cpp  
Implement the output stream operator (`operator<<`) for basic STL containers such as `std::array`, `std::vector`, `std::list`...
  
### overload.cpp  
Create a dispatch mechanism for `overloaded` lambda expressions.
  
### parameter_pack.cpp  
Implement operations that work with template parameter pack—like `size`, `head`, `front`, `tail`, `back`, `any`, `all`, and `none`.
  
### partition.cpp  
Implement `partition` and `stable_partition` algorithms. 
  
### qr.cpp  
Implement a function to do a QR decomposition of a matrix. From [Wikipedia](https://en.wikipedia.org/wiki/QR_decomposition) QR decomposition is a decomposition of a matrix _A_ into a product _A_=_QR_ of an orthogonal matrix _Q_ and an upper triangular matrix _R_.  
  
### radix_sort.cpp
Implement a function to do a radix sort. Radix sort is a non-comparative integer sorting algorithm that sorts data with integer keys by grouping the keys by the individual digits which share the same significant position and value.

### reshuffle.cpp  
Implement a function to reshuffle elements in a container. The function should take a container, and the `stddev` parameter to control the amount of randomness in the reshuffling.  
  
```{r, engine='cpp'}
  // PSEUDOCODE
  reshuffle(v, 0) == {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19}
  reshuffle(v, 3) == {0, 1, 2, 5, 6, 4, 8, 3, 9, 7, 12, 10, 13, 15, 19, 16, 17, 11, 18, 14}
  reshuffle(v, 9) == {4, 19, 9, 7, 0, 3, 8, 12, 11, 1, 15, 5, 18, 6, 14, 10, 16, 2, 17, 13}
```
  
### reverse_words.cpp  
Implement a program that reverses the words in a given sentence.
  
### ring_buffer_test.cpp  
Implement a ring buffer data structure with four variants: `ring_buffer` (single-threaded), `ring_buffer_mutex` (multi-threaded with mutex synchronization), `ring_buffer_spsc` (single-producer single-consumer, lock-free), and `ring_buffer_spmc` (single-producer multiple-consumer, lock-free). Check the performance of all implementations.  

```{r, engine='bash'}
$ ./bin/ring_buffer_test 
RingBuffer<int, 2>: 403µs
RingBufferSPSC<int, 2>: 278µs
RingBufferSPMC<int, 2>: 448µs
RingBufferMT<int, 2>: 18ms

RingBuffer<int, 1023>: 9ms
RingBufferSPSC<int, 1023>: 15ms
RingBufferSPMC<int, 1023>: 21ms
RingBufferMT<int, 1023>: 527ms
```
    
### rotate_matrix.cpp  
Implement a program to rotate a matrix in place to the right by 90 degrees.

```{r, engine='bash'}
1 2 3    7 4 1
4 5 6 -> 8 5 2
7 8 9    9 6 3
```
  
### rotate.cpp  
Implement a function to rotate the contents of a container around a pivot element.  
  
```{r, engine='bash'}
  rotate_left([1 2'3 4 5 6 7]) == [3 4 5 6 7 1 2]
  rotate_right([1 2'3 4 5 6 7]) == [6 7 1 2 3 4 5]
```
  
### set_utils.cpp  
Implement `std::set` and `std::unordered_set` utility functions like _union_, _difference_, _intersection_ and _symmetric difference_.  
  
### scope_exit.cpp  
Implement a scope guard class.

From [open-std](http://www.open-std.org/jtc1/sc22/wg21/docs/papers/2014/n4189.pdf), a *scope_exit* is a generic RAII wrapper class which ties zero or one resource to a clean-up/completion routine which is bound by scope, ensuring execution at scope exit.

```{r, engine='cpp'}
{
  FILE * file = open("filename.txt", "r");
  auto fileGuard = make_scope_exit(
    [&file](){ close(file); }
  );
  ...
}
```
    
### store.cpp  
Implement `Store`, a single-value container that conditionally stores a new item based on user-provided predicates and a comparison with the currently stored value (if present). This enables incremental selection of a “best” value according to arbitrary user-defined policies (filters, ordering relations, scoring rules, etc.).
  
```{r, engine='cpp'}
  auto notZero = [](int value) { return value != 0; };
  auto isEven = [](int value) { return value % 2 == 0; };
  auto st = make_store<int>(std::greater<int>{}, notZero, isEven);
  assert((st << 0) == false);
  assert((st << 2) == true);
  assert((st << 1) == false);
  assert((st << 6) == true);
  assert((st << 4) == false);
  assert(st.value() == 6);
```
  
### task_executor.cpp  
Implement a simple task executor that can execute tasks in a separate thread returning a `std::future` to the result. The executor should support submitting tasks and stopping the executor thread gracefully. Consider using a single-producer single-consumer (SPSC) queue for task management to ensure thread safety and efficient communication between the producer and consumer threads.
  
### task_worker.cpp  
Implement a simple fire and forget task worker that can execute a `void` procedure in a separate thread. The worker should support pushing tasks to a queue and stopping the worker thread gracefully. Consider using a single-producer single-consumer (SPSC) queue for task management to ensure thread safety and efficient communication between the producer and consumer threads.
  
### timer.cpp  
Implement a function to measure the execution time of a piece of code.

```{r, engine='bash'}
$ ./timer
0
1
2
3
4
5
6
7
8
9
702µs
```
    
### trie.cpp  
Implement TRIE data structure.  
  
### tuple.cpp  
Implement simple example of a `tuple` class using either composition or inheritance. Next, add some `std::tuple` utilities like `head`, `tail`, `merge`, `foldl`, `foldr`, `hash`, `print`...
  
### type.cpp  
Implement _named type_ utility. The _named type_ is strongly-typed wrappers around existing types to improve code clarity, safety, and maintainability.  
  
```{r, engine='cpp'}
  typedef Type<int> Int;
  typedef Type<int> Age;

  static_assert(std::is_assignable<Int, Age>::value == false);
```
  
### visitor.cpp  
Implement an example of the visitor design pattern.
  
From [Wikipedia](https://en.wikipedia.org/wiki/Visitor_pattern) the visitor design pattern is a way of separating an algorithm from an object structure on which it operates.
  
### void_t.cpp  
What is `void_t` and how can it be useful?
  
### zip_view.cpp  
Implement a simple version of `std::zip_view`. From [cppreference](https://en.cppreference.com/w/cpp/ranges/zip_view.html), `zip_view` is a range adaptor that takes one or more views and produces a view whose *i*th element is a tuple-like value consisting of the *i*th elements of all views. The resulting range ends when the shortest input range ends.
  
```{r, engine='cpp'}
  // pseudocode

  list<int> lst = {1, 2, 3};
  deque<int> deq = {4, 5, 6};
  vector<int> vec = {7, 8, 9};
  assert(zip_view{lst, deq, vec} == {{1, 4, 7}, {2, 5, 8}, {3, 6, 9}});
```
  