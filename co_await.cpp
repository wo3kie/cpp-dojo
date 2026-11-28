/*
 * Website:
 *      https://github.com/wo3kie/cpp-dojo
 *
 * Author:
 *      Lukasz Czerwinski (https://www.lukaszczerwinski.pl/)
 */

/*
 * main
 *  ├─ coroutine(event)
 *  │   ├─ get_return_object()              -> 1
 *  │   ├─ Task ctor                        -> 2
 *  │   ├─ initial_suspend() -> never       -> 3
 *  │   ├─ coroutine                        -> 4
 *  │   ├─ await_ready() -> false           -> 5
 *  │   ├─ await_suspend() -> true          -> 6
 *  │   └─ return to main
 *  │
 *  ├─ main/step                            -> 7
 *  │
 *  ├─ set_value(42)
 *  │   └─ resume()
 *  │       ├─ await_resume() -> 42         -> 8
 *  │       ├─ coroutine                    -> 9
 *  │       ├─ return_void()                -> 10
 *  │       └─ final_suspend() -> always    -> 11
 *  │
 *  └─ main/step                            -> 12
 */

#ifdef NDEBUG
  #error "co_await relies on assert() side effects - build without NDEBUG"
#endif

#include <cassert>
#include <coroutine>
#include <optional>
#include <utility>


/*
 * STEPS makes the coroutine's execution order visible and verifiable.
 * Each assertion marks a specific point in the control flow, including the
 * transition from the caller to the coroutine and back to the caller.
 */

int STEPS = 0;


/*
 * Event is a deliberately small, future-like shared state. The value may not
 * exist yet, while a suspended coroutine may already be waiting for it.
 */

struct Event {
  std::optional<int> _value;
  std::coroutine_handle<> _handle;

  /*
   * Once the value is present, an await does not need to suspend.
   */

  bool ready() const {
    return _value.has_value();
  }

  /*
   * Remember who must be resumed when the value eventually becomes available.
   */

  void wait(std::coroutine_handle<> handle) {
    _handle = handle;
  }

  void set_value(int value) {
    _value = value;

    /*
     * A producer or another part of the program can call set_value().
     * Clearing the saved handle before resuming prevents a second resume and
     * also makes re-entry safer. resume() continues the suspended coroutine
     * immediately, at await_resume().
     */

    if (_handle) {
      std::exchange(_handle, {}).resume(/* Execute steps 8, 9, 10, 11 */);
    }
  }

  int get() const {
    return _value.value();
  }
};


/*
 * Awaiter adapts Event to the three-part protocol used by co_await. In a
 * simplified view, it represents a future value: it may already be ready, or
 * the expression may have to suspend while somebody else produces the value.
 */

struct Awaiter {
  Event& _event;

  /*
   * If this returns true, the value is ready and await_suspend() is skipped.
   */

  bool await_ready() {
    assert(++STEPS == 5);
    return _event.ready();
  }

  /*
   * This receives the handle of the coroutine whose execution is being
   * suspended. Returning true asks the compiler to transfer control back to
   * the caller instead of continuing the coroutine immediately.
   */

  bool await_suspend(std::coroutine_handle<> handle) {
    assert(++STEPS == 6);
    _event.wait(handle);
    return true;
  }

  /*
   * This runs after the coroutine is resumed and produces the result of the
   * whole co_await expression.
   */

  int await_resume() {
    assert(++STEPS == 8);
    return _event.get();
  }
};


/*
 * Task owns the coroutine frame. The coroutine is stateful, and the handle is
 * the indirection through which the frame can be resumed or destroyed.
 */

struct Task {
  struct promise_type;
  using Handle = std::coroutine_handle<promise_type>;

  Handle _handle;

  explicit Task(Handle h)
    : _handle(h) //
  {
    assert(++STEPS == 2);
  }

  Task(const Task&) = delete;
  Task(Task&&) = delete;

  Task& operator=(const Task&) = delete;
  Task& operator=(Task&&) = delete;

  ~Task() {
    /*
     * final_suspend() leaves the completed coroutine suspended, so destroying
     * its handle here safely releases the coroutine frame.
     */

    _handle.destroy();
  }

  /*
   * The promise controls construction, suspension, completion, and errors.
   */

  struct promise_type {
    Task get_return_object() {
      assert(++STEPS == 1);
      return Task{Handle::from_promise(*this)};
    }

    /*
     * Start executing the coroutine body as soon as coroutine() is called.
     */

    std::suspend_never initial_suspend() {
      assert(++STEPS == 3);
      return {};
    }

    void return_void() {
      assert(++STEPS == 10);
    }

    /*
     * Keep a completed coroutine suspended so Task can safely own and later
     * destroy its frame. The frame is not destroyed automatically here.
     */

    std::suspend_always final_suspend() noexcept {
      assert(++STEPS == 11);
      return {};
    }

    void unhandled_exception() {
      assert(false);
    }
  };
};

Task coroutine(Event& event) {
  assert(++STEPS == 4);

  /*
   * The compiler invokes await_ready(), await_suspend(), and, after a later
   * resume, await_resume(). In this example the Event is initially empty, so
   * execution stops inside co_await and returns to main().
   */

  auto awaiter = Awaiter{event};
  assert(42 == co_await std::move(awaiter));
  assert(++STEPS == 9);
}

int main() {
  Event event;


  /*
   * initial_suspend() returns suspend_never, so the call enters the body
   * immediately and runs until await_suspend() pauses it at step 6.
   */

  auto task = coroutine(event);
  assert(++STEPS == 7);

  /*
   * Deliver the future value. set_value() finds the saved coroutine handle
   * and resumes it synchronously, so steps 8 through 11 happen before main
   * reaches the final assertion.
   */
  
  event.set_value(42);
  assert(++STEPS == 12);
}
