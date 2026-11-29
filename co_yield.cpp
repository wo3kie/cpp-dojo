/*
 * Website:
 *      https://github.com/wo3kie/cpp-dojo
 *
 * Author:
 *      Lukasz Czerwinski (https://www.lukaszczerwinski.pl/)
 */

/*
 * main
 *  ├─ filter(values, is_even)
 *  │   ├─ get_return_object()              -> 1
 *  │   ├─ Generator ctor                   -> 2
 *  │   ├─ initial_suspend() -> always      -> 3
 *  │   └─ return to main
 *  │
 *  ├─ main/step                            -> 4
 *  │
 *  ├─ next()
 *  │   └─ resume()
 *  │       ├─ filter                       -> 5
 *  │       ├─ 1 -> skipped
 *  │       ├─ yield_value(2) -> always     -> 6
 *  │       └─ return to main, next() -> true
 *  │
 *  ├─ main/step, value() -> 2              -> 7
 *  │
 *  ├─ next()
 *  │   └─ resume()
 *  │       ├─ 3 -> skipped
 *  │       ├─ return_void()                -> 8
 *  │       ├─ final_suspend() -> always    -> 9
 *  │       └─ return to main, next() -> false
 *  │
 *  └─ main/step                            -> 10
 */

#ifdef NDEBUG
  #error "co_yield relies on assert() side effects - build without NDEBUG"
#endif

#include <cassert>
#include <coroutine>
#include <vector>


/*
 * STEPS makes the coroutine's execution order visible and verifiable, the same
 * way as in co_await.cpp.
 */

int STEPS = 0;


/*
 * Generator owns the coroutine frame and lets the caller pull values one at a
 * time. Unlike Task in co_await.cpp, it is lazy: nothing runs until next().
 */

struct Generator {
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
   * Resumes the coroutine until the next co_yield or until it completes.
   * Must not be called once it returned false.
   */

  bool next() {
    _handle.resume();
    return ! _handle.done();
  }

  int value() const {
    return _handle.promise()._value;
  }

  struct promise_type {
    int _value = 0;

    Generator get_return_object() {
      assert(++STEPS == 1);
      return Generator{Handle::from_promise(*this)};
    }

    /*
     * Suspend before the body: the caller decides when the first element is
     * computed.
     */

    std::suspend_always initial_suspend() {
      assert(++STEPS == 3);
      return {};
    }

    /*
     * `co_yield x` is rewritten to `co_await promise.yield_value(x)`.
     */

    std::suspend_always yield_value(int value) {
      assert(++STEPS == 6);
      _value = value;
      return {};
    }

    void return_void() {
      assert(++STEPS == 8);
    }

    std::suspend_always final_suspend() noexcept {
      assert(++STEPS == 9);
      return {};
    }

    void unhandled_exception() {
      assert(false);
    }
  };
};


/*
 * Yields only the elements accepted by the predicate. How many values are
 * yielded depends on the data: here two elements are skipped and one is yielded.
 * `values` is a reference, so it must outlive the generator. `pred` is copied
 * into the coroutine frame.
 */

template<typename Pred>
Generator filter(const std::vector<int>& values, Pred pred) {
  assert(++STEPS == 5);

  for (int x : values) {
    if (pred(x)) {
      co_yield x;
    }
  }
}

int main() {
  std::vector<int> values = {1, 2, 3};

  auto is_even = [](int x) {
    return x % 2 == 0;
  };

  auto generator = filter(values, is_even);

  /*
   * initial_suspend() returned suspend_always, so the body has not started.
   */

  assert(++STEPS == 4);
  assert(generator.next());
  assert(++STEPS == 7);
  assert(generator.value() == 2);
  assert(! generator.next());
  assert(++STEPS == 10);
}
