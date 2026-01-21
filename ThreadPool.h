#include <vector>
#include <queue>
#include <condition_variable>
#include <future>
#include <mutex>
#include <thread>
#include <iostream>
#include <atomic>
#include <functional>

class Noncopyable {
public:
    Noncopyable(){}
    ~Noncopyable(){}
private:
    Noncopyable(const Noncopyable& other) = delete;
    Noncopyable& operator=(const Noncopyable& other) = delete;
};

class ThreadPool : public Noncopyable {
public:
    using Task = std::packaged_task<void()>; 

    ThreadPool(unsigned int num = std::thread::hardware_concurrency()) 
        : stop_(false) {
        if (num <= 1) {
            threadNum_ = 2; // 至少启动两个线程, 默认是与核数相当
        } else {
            threadNum_ = num;
        }

        start();
    }

    ~ThreadPool() {
        stop();
    }

    // 投递任务接口, 为了任务的通用性, 实现为模板, 并且需要尾置类型推导
    template<class F, class ...Args>
    auto commit(F&& f, Args&&... args) 
        -> std::future<decltype(std::forward<F>(f)(std::forward<Args>(args)...))>{ 
            using RetType = decltype(std::forward<F>(f)(std::forward<Args>(args)...));
            if(this->stop_.load()) {
                return std::future<RetType>{};
            }
            // 封装任务类型
            auto task = std::make_shared<std::packaged_task<RetType()>>(
                std::bind(std::forward<F>(f), std::forward<Args>(args)...)
            );

            // 接收任务结果
            std::future<RetType>ret = task->get_future();

            // 插入任务队列, 需加锁
            {
                std::lock_guard<std::mutex> lck(mtx_);
                tasks_.emplace([task](){
                    (*task)(); // Task类型是void(void), 需要用lambda表达式来传入
                });
            }
            cv_.notify_one(); // 通知具体线程执行
            return ret;
    }
 
private:

    /* 
        返回值/参数都是void的一个"可调用对象", 注意其只支持移动构造
        执行后将完成状态(或异常) 放入一个std::future中
    */

    std::atomic_int             threadNum_; // 表示空闲线程数量
    std::atomic_bool            stop_;      // 表示线程池的运行状态
    std::vector<std::thread>    pool_;
    std::queue<Task>            tasks_;

    std::mutex                  mtx_;       // 控制任务队列并发
    std::condition_variable     cv_;        // 控制线程的休眠和唤醒

    void start() {
        for(int i = 0; i < threadNum_; ++i) {
            // 利用emplace_back直接调用线程类的构造函数, 传参为lambda表达式
            pool_.emplace_back([this]() {
                while(!this->stop_.load()) {
                    Task task;
                    {
                        std::unique_lock<std::mutex> lck(mtx_);
                        this->cv_.wait(lck, [this] {
                            return this->stop_.load() || !this->tasks_.empty();
                        });
                        if(this->tasks_.empty()) return;
                        
                        task = std::move(this->tasks_.front());
                        this->tasks_.pop();
                    }
                    this->threadNum_--;
                    task(); // Task类型作为函数对象执行
                    this->threadNum_++;
                }
            });
        }
    }

    void stop() {
        stop_.store(true);
        cv_.notify_all();
        for(auto& t : pool_) {
            if(t.joinable()) {
                std::cout << "join thread:" << t.get_id() << std::endl;
                t.join();
            }
        }
    }

};