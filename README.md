## ThreadPool
This is a simple C++11 thread pool implementaion

basic usage:
```c++
// get pool instance, default workers = CPU cores
Thread pool(10);

// commit task and store future
auto res = pool.commit(func, args...);

// get result from future
res.get(); 

```

### 线程池的特点
1. 一个线程池应该包含: 一个线程队列和一个任务队列;
2. 线程池启动时创建一定数量的线程, 放入线程队列;
3. 有任务时, 分配空闲线程执行该任务;
4. 无任务时, 线程应该进入睡眠状态, 即通过cv.wait(), 减少CPU资源的占用;
5. 基础线程池之上的改进:
- 给任务设置优先级
- 提供此时正工作的线程数量的接口, 过高时可以选择不投递任务

### 为什么需要线程池?
1. 提高性能: 创建线程的开销
2. 控制并发量: 限制并发线程的数量
3. 简化线程管理: 分离任务的提交和执行, 简化线程的生命周期管理

### 实现思路
1. 首先不允许拷贝构造和拷贝赋值
解决:
- 以Noncopyable类作为基类继承
- 提供一个静态成员函数, 返回静态的局部实例(局部静态变量只会在第一次调用时初始化, 且C++11保证其线程安全)

2. 析构和构造函数: 都是线程池处理任务的逻辑
- 构造函数: 主要是两个队列的构造, 并以lamdba表达式的方式传入线程函数(start()方法)
    tasks_ 用 `queue<package_task<void()>>`  
    pool_ 用 `vector<thread>`, 并且用emplace_back创建规定数量的线程对象

- 析构函数: 设置一个stop(), 设置bool值并且向所有线程发送停止信号, 注意线程资源不能泄露 `.join()`

3. 向外部提供往线程池投递任务的接口(难点)
    **任务的功能/参数/返回值均可能不同, 如何将执行的函数绑定为线程池支持的task类型, 即void(void)?**
    使用 `std::bind` 进行参数绑定, 再通过
    C++的伪闭包: 通过lambda表达式去捕获外部的值(可以是可调用对象)
    **投递后怎么获取任务是否完成?**
    通过future配合package_task使用.
    **怎么实现更通用的commit tast函数?**
    模板+尾置类型推导+完美转发


### 测试结果
```shell
(base) root@ROG:~/threadPool# ./test 
thread id: 140188440377024
0 is exec result
thread id: 140188457162432
10 is exec result
thread id: 140188448769728
20 is exec result
thread id: 140188465555136
30 is exec result
thread id: 140188440377024
40 is exec result
thread id: 140188457162432
50 is exec result
thread id: 140188448769728
60 is exec result
thread id: 140188465555136
70 is exec result
thread id: 140188440377024
80 is exec result
thread id: 140188457162432
90 is exec result
join thread:140188465555136
join thread:140188457162432
join thread:140188448769728
join thread:140188440377024
```

