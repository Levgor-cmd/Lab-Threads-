// Вариант 4 - Горлинский Л.С.

#include <iostream>
#include <thread>
#include <chrono>
#include <mutex>
#include <ctime>
#include <cstdlib>
#include <string>
#include <condition_variable>

std::mutex print_mutex;
std::mutex cv_mtx;
std::condition_variable cv;
int finished = 0;

void sort_bubble(double* arr, int left, int right, const std::string& thread_name, int delay_ms)
{
    for (int j = 0; j < right - left; j++)
    {
        for(int i = left; i < right - j; i++)
        {
            if (arr[i] > arr[i+1])
            {
                std::swap(arr[i+1], arr[i]);
            }
        }
    }
    for (int i = left; i <= right; i++)
    {
        {
            std::lock_guard<std::mutex> lock(print_mutex);
            std::cout << thread_name << " " << arr[i] << std::endl;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(delay_ms));
    }
    {
        std::lock_guard<std::mutex> lock(cv_mtx);
        finished++;
        std::cout << "[Main thread] An alert was received from " << thread_name
        << " Number of ended threads: " << finished << std::endl;
    }
    cv.notify_one();
}

void sort_bubble_unique(double* arr, int left, int right, const std::string& thread_name, int delay_ms)
{
    for (int j = 0; j < right - left; j++)
    {
        for(int i = left; i < right - j; i++)
        {
            if (arr[i] > arr[i+1])
            {
                std::swap(arr[i+1], arr[i]);
            }
        }
    }
    for (int i = left; i <= right; i++)
    {
        {
            std::unique_lock<std::mutex> lock(print_mutex);
            std::cout << thread_name << " " << arr[i] << std::endl;
            lock.unlock(); // демонстрация раннего освобождения
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(delay_ms));
    }
    {
        std::lock_guard<std::mutex> lock(cv_mtx);
        finished++;
        std::cout << "[Main thread] An alert was received from " << thread_name
        << " Number of ended threads: " << finished << std::endl;
    }
    cv.notify_one();
}

double* copy_array(const double* source, int size) {
    double* dest = new double[size];
    for (int i = 0; i < size; i++) {
        dest[i] = source[i];
    }
    return dest;
}

void print_array(const double* arr, int size, const std::string& message) {
    std::cout << message;
    for (int i = 0; i < size; i++) {
        std::cout << arr[i] << " ";
    }
    std::cout << std::endl;
}

int main()
{
    srand(time(nullptr));
    const int N = 20;
    double* original_arr = new double[N];

    for (int i = 0; i < N; i++)
    {
        original_arr[i] = (rand() % 1000) / 1000.0;
    }

    std::cout << "Original array:" << std::endl;
    print_array(original_arr, N, "");
    std::cout << std::endl;

    std::cout << "1: lock_guard" << std::endl;

    double* arr1 = copy_array(original_arr, N);
    finished = 0;

    std::thread t1(sort_bubble, arr1, 0, N/2 - 1, "thread1", 10);
    std::thread t2(sort_bubble, arr1, N/2, N-1, "thread2", 10);

    t1.join();
    t2.join();

    std::thread t3(sort_bubble, arr1, 0, N-1, "thread3", 10);
    t3.join();

    {
        std::unique_lock<std::mutex> lock(cv_mtx);
        cv.wait(lock, []{ return finished == 3; });
    }

    std::cout << "\nResult of sort (first run):" << std::endl;
    print_array(arr1, N, "");
    std::cout << std::endl;

    delete[] arr1;
    std::cout << "2: unique_lock" << std::endl;

    double* arr2 = copy_array(original_arr, N);
    finished = 0;

    std::thread t4(sort_bubble_unique, arr2, 0, N/2 - 1, "thread1", 10);
    std::thread t5(sort_bubble_unique, arr2, N/2, N-1, "thread2", 10);

    t4.join();
    t5.join();

    std::thread t6(sort_bubble_unique, arr2, 0, N-1, "thread3", 10);
    t6.join();

    {
        std::unique_lock<std::mutex> lock(cv_mtx);
        cv.wait(lock, []{ return finished == 3; });
    }

    std::cout << "\nResult of sort (second run):" << std::endl;
    print_array(arr2, N, "");
    std::cout << std::endl;

    delete[] arr2;
    delete[] original_arr;

    std::cout << "All threads are completed" << std::endl;
    return 0;
}
