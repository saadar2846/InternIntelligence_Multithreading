#include <iostream>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <vector>
#include <chrono>

using namespace std;

struct Task {
    int priority;
    string description;
    void (*func)();
};

struct CompareTask {
    bool operator()(Task const& t1, Task const& t2) {
        return t1.priority < t2.priority;
    }
};

priority_queue<Task, vector<Task>, CompareTask> taskQueue;
mutex mtx;
condition_variable cv;
bool stopScheduler = false;

void schedulerWorker() {
    while (true) {
        unique_lock<mutex> lock(mtx);
        cv.wait(lock, [] { return !taskQueue.empty() || stopScheduler; });
        if (stopScheduler && taskQueue.empty()) break;
        Task task = taskQueue.top();
        taskQueue.pop();
        lock.unlock();
        cout << "Executing: " << task.description << " with priority " << task.priority << endl;
        task.func();
    }
}

void addTask(int priority, string description, void (*func)()) {
    lock_guard<mutex> lock(mtx);
    taskQueue.push(Task{priority, description, func});
    cv.notify_one();
}

void taskA() { this_thread::sleep_for(chrono::milliseconds(500)); cout << "Task A done\n"; }
void taskB() { this_thread::sleep_for(chrono::milliseconds(200)); cout << "Task B done\n"; }
void taskC() { this_thread::sleep_for(chrono::milliseconds(300)); cout << "Task C done\n"; }

int main() {
    thread worker(schedulerWorker);
    addTask(2, "Low priority task", taskA);
    addTask(5, "High priority task", taskB);
    addTask(3, "Medium priority task", taskC);
    this_thread::sleep_for(chrono::seconds(2));
    {
        lock_guard<mutex> lock(mtx);
        stopScheduler = true;
    }
    cv.notify_all();
    worker.join();
    return 0;
}
