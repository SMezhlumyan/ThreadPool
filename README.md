# ThreadPool Example in C++

This project demonstrates a **basic ThreadPool implementation in C++** along with a performance comparison against direct sequential execution of tasks.  

---

## Features

- Automatically detects the number of hardware threads and creates a thread pool.
- Accepts tasks with any callable signature using `submit()`.
- Supports tasks returning results via `std::future`.
- Safe and efficient task execution using `std::mutex` and `std::condition_variable`.
- Graceful shutdown of threads when the `ThreadPool` is destroyed.

---

## ThreadPool Overview

The `ThreadPool` class works as follows:

1. **Initialization**:
   - The constructor launches N worker threads (equal to the number of hardware threads).
   - Each thread waits for tasks to be submitted.

2. **Submitting Tasks**:
   - Tasks are submitted using `submit(F&& f, Args... args)`.
   - A `std::packaged_task` wraps the callable so the result can be retrieved via `std::future`.

3. **Execution**:
   - Worker threads continuously check the task queue.
   - When a task is available, a thread executes it.
   - Threads stop gracefully when the pool is destroyed.

4. **Thread Safety**:
   - Uses a mutex and condition variable to synchronize access to the task queue.

---

## Example Usage

```cpp
ThreadPool tp;

const int TASK_COUNT = 8;
std::vector<std::future<int>> futures;

for (int i = 0; i < TASK_COUNT; ++i) {
    futures.push_back(tp.submit(heavyTask, i));
}

for (auto &f : futures) {
    f.get(); // retrieve results
}
