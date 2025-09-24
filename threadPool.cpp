#include <queue>
#include <mutex>
#include <thread>
#include <chrono>
#include <vector>
#include <atomic>
#include <memory>
#include <future>
#include <iostream>
#include <functional>
#include <type_traits>
#include <condition_variable>


class ThreadPool{
public:
    ThreadPool(): Nthread{std::thread::hardware_concurrency()} {

        std::cout << "Hardware Threads : " << Nthread << std::endl;

        for(int i = 0; i < Nthread; ++i){
            workerThread.emplace_back([this]{
                while(1){
                    std::unique_lock<std::mutex> lock(mtx);

                    cv.wait(lock,[this]{
                        return stop || !taskQueue.empty();
                    });

                    if(stop && taskQueue.empty()){return;}

                    auto task{std::move(taskQueue.front())};
                    taskQueue.pop();

                    lock.unlock();
                    
                    task();
                }
            });
        }
    }

    ~ThreadPool(){
        stop.store(true);
        cv.notify_all();

        for(auto& thread : workerThread){
            thread.join();
        }
    }

    template <typename F, typename... Args>
    auto submit(F&& f, Args... args){

        using return_type = std::invoke_result_t<F,Args...>;
        
        auto func = std::bind(std::forward<F>(f),std::forward<Args>(args)...);

        auto taskptr = std::make_shared<std::packaged_task<return_type()>>(std::move(func));

        std::future<return_type> fut = taskptr->get_future();

        auto callable = [taskptr]{(*taskptr)();};

        {
            std::unique_lock lock(mtx);
            
            if(stop) throw std::runtime_error("ThreadPool::submit : Stopped thread pool.");

            taskQueue.emplace(callable);
            cv.notify_one();
        }
        
        return fut;
    }

private:
    std::queue<std::function<void()>> taskQueue;
    std::vector<std::thread> workerThread;

    std::condition_variable cv;
    std::mutex mtx;
    std::atomic<bool> stop{false};

    size_t Nthread;

};

int heavyTask(int id) {
    std::this_thread::sleep_for(std::chrono::milliseconds(500)); // 0.5 seconds work
    return id * id;
}

int main() {
    ThreadPool tp;

    const int TASK_COUNT = 8;

    // -------------------------------
    // ThreadPool execution
    // -------------------------------
    auto start_pool = std::chrono::steady_clock::now();

    std::vector<std::future<int>> futures;
    for (int i = 0; i < TASK_COUNT; ++i) {
        futures.push_back(tp.submit(heavyTask, i));
    }

    for (auto &f : futures) {
        f.get();
    }

    auto end_pool = std::chrono::steady_clock::now();
    auto duration_pool = std::chrono::duration_cast<std::chrono::microseconds>(end_pool - start_pool).count();

    std::cout << "ThreadPool total time: " << duration_pool << " ms\n";

    // -------------------------------
    // Direct sequential execution
    // -------------------------------
    auto start_direct = std::chrono::steady_clock::now();

    for (int i = 0; i < TASK_COUNT; ++i) {
        heavyTask(i);
    }

    auto end_direct = std::chrono::steady_clock::now();
    auto duration_direct = std::chrono::duration_cast<std::chrono::microseconds>(end_direct - start_direct).count();

    std::cout << "Direct execution total time: " << duration_direct << " ms\n";

    return 0;
}
