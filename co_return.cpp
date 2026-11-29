/*
 * Website:
 *      https://github.com/wo3kie/cpp-dojo
 *
 * Author:
 *      Lukasz Czerwinski (https://www.lukaszczerwinski.pl/)
 */

/*
 * main
 *  ├─ enumerate(values)
 *  │   ├─ get_return_object()                -> 1
 *  │   ├─ Generator ctor                     -> 2
 *  │   ├─ initial_suspend() -> always        -> 3
 *  │   └─ return to main
 *  │
 *  ├─ main/step                              -> 4
 *  │
 *  ├─ next()
 *  │   └─ resume()
 *  │       ├─ enumerate                      -> 5
 *  │       ├─ yield_value({0, 10}) -> always -> 6
 *  │       └─ return to main
 *  │
 *  ├─ main/step, value() -> {0, 10}          -> 7
 *  │
 *  ├─ next()
 *  │   └─ resume()
 *  │       ├─ yield_value({1, 20}) -> always -> 8
 *  │       └─ return to main
 *  │
 *  ├─ main/step, value() -> {1, 20}          -> 9
 *  │
 *  ├─ next()
 *  │   └─ resume()
 *  │       ├─ return_value({2, 30})          -> 10
 *  │       ├─ final_suspend() -> always      -> 11
 *  │       └─ return to main
 *  │
 *  └─ main/step, value() -> {2, 30}          -> 12
 */

#ifdef NDEBUG
#error "co_return relies on assert() side effects - build without NDEBUG"
#endif

#include <cassert>
#include <coroutine>
#include <cstddef>
#include <utility>
#include <vector>

/*
 * STEPS makes the coroutine's execution order visible and verifiable, the same
 * way as in co_yield.cpp.
 */

int STEPS = 0;

/*
 * Generator works like the one in co_yield.cpp, but the last value is
 * delivered by `co_return x` instead of `co_yield x`. Every resumption
 * therefore produces a value, and the coroutine is done right after the last
 * one.
 */

struct Generator {
  using Value = std::pair<std::size_t, int>;

  struct promise_type;
  using Handle = std::coroutine_handle<promise_type>;

  Handle _handle;

  explicit Generator(Handle h)
    : _handle(h) //
  {
    assert(++STEPS == 2);
  }

  Generator(const Generator&) = delete;
  Generator(Generator&&) = delete;

  Generator& operator=(const Generator&) = delete;
  Generator& operator=(Generator&&) = delete;

  ~Generator() {
    _handle.destroy();
  }

  /*
   * Resumes the coroutine until the next co_yield or co_return. Both produce a
   * value, so false means only that the previous value was the last one.
   */

  bool next() {
    if(_handle.done()) {
      return false;
    }

    _handle.resume();
    return true;
  }

  /*
   * After co_return the coroutine is done, but the frame is still alive
   * (final_suspend() suspends), so the last value can be read.
   */

  bool is_last() const {
    return _handle.done();
  }

  const Value& value() const {
    return _handle.promise()._value;
  }

  struct promise_type {
    Value _value;

    Generator get_return_object() {
      assert(++STEPS == 1);
      return Generator{Handle::from_promise(*this)};
    }

    std::suspend_always initial_suspend() {
      assert(++STEPS == 3);
      return {};
    }

    /*
     * Called once for every element but the last one.
     */

    std::suspend_always yield_value(Value value) {
      ++STEPS;
      assert(STEPS == 6 || STEPS == 8);
      _value = std::move(value);
      return {};
    }

    /*
     * `co_return x` is rewritten to `promise.return_value(x); goto final_suspend;`.
     * A promise may declare return_value() or return_void(), never both, so the
     * coroutine must end with `co_return x` on every path.
     */

    void return_value(Value value) {
      assert(++STEPS == 10);
      _value = std::move(value);
    }

    std::suspend_always final_suspend() noexcept {
      assert(++STEPS == 11);
      return {};
    }

    void unhandled_exception() {
      assert(false);
    }
  };
};

/*
 * Yields (index, value) pairs for all elements but the last one, which is
 * returned with co_return. `values` is a reference, so it must outlive the
 * generator. It must not be empty: there would be nothing to co_return.
 */

Generator enumerate(const std::vector<int>& values) {
  assert(! values.empty());
  assert(++STEPS == 5);

  const std::size_t last = values.size() - 1;

  for(std::size_t i = 0; i < last; ++i) {
    co_yield {i, values[i]};
  }

  co_return {last, values[last]};
}

int main() {
  std::vector<int> values = {10, 20, 30};

  auto generator = enumerate(values);

  /*
   * initial_suspend() returned suspend_always, so the body has not started.
   */

  assert(++STEPS == 4);

  assert(generator.next());
  assert(++STEPS == 7);
  assert(generator.value() == Generator::Value(0, 10));

  assert(generator.next());
  assert(++STEPS == 9);
  assert(generator.value() == Generator::Value(1, 20));

  assert(generator.next());
  assert(++STEPS == 12);
  assert(generator.value() == Generator::Value(2, 30));
}
