#include <iostream>
#include <vector>
#include <chrono>

#include "ThreadPool.h"

int func(int i) {
        std::cout << "thread id: " << std::this_thread::get_id() << std::endl;
        int num = i * 10;
        return num;
}

int main()
{

    ThreadPool pool(4); 

    for(int i = 0; i < 10; i++) {
        auto res = pool.commit(func, i);
        std::cout <<  res.get() << " is exec result" << std::endl;
    }

    std::this_thread::sleep_for(std::chrono::seconds(3));

}