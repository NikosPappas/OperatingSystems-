#include <iostream>
#include <vector>
#include <algorithm> // For std::swap
#include <stdexcept> // For runtime_error
#include <list>      // For managing initial task list

using namespace std;

/**
 * @brief Represents a task in the system with scheduling parameters.
 * Note: 'running_time' now represents the REMAINING time.
 */
struct Task {
    int id;
    int arrival_time;
    int running_time;       // Remaining duration the task needs to run
    int initial_duration;   // Original total time required
    int stopped_time;       // Time the task was last paused or finished running (not strictly used in this model)
    int start_time = -1;    // Time the task first started running
    int finish_time = -1;   // Time the task finished
    int waiting_time = 0;   // Total time spent waiting

    // Constructor
    Task(int _id, int arrival, int run_time)
        : id(_id), arrival_time(arrival), running_time(run_time),
          initial_duration(run_time), stopped_time(0) {}

    // Overload the < operator for Min-Heap comparison (Min-Heap based on running_time)
    // Smallest remaining_time is highest priority (SRTF).
    bool operator<(const Task& other) const {
        // Primary criterion: Shortest Remaining Time First (Min-Heap logic)
        if (running_time != other.running_time) {
            return running_time < other.running_time; // Smaller time is higher priority
        }

        // Tie-breaker: If remaining times are equal, use ID (smaller ID goes first - lower index is higher priority)
        return id < other.id;
    }
};

class TaskMinPriorityQueue {
private:
    vector<Task> vec;
    int heap_size;

    /**
     * @brief Restores the min-heap property for the subtree rooted at index i.
     * Smallest element (highest priority) moves to the root.
     * @param arr The vector (passed by reference) representing the heap.
     * @param i The root index of the subtree to heapify.
     */
    void min_heapify(vector<Task>& arr, int i) {
        int left = 2 * i + 1;
        int right = 2 * i + 2;
        int smallest = i; // Assume current node is the smallest

        // 1. Check if left child exists and is smaller (higher priority) than the current smallest
        // Note: We check if arr[left] < arr[smallest] using the overloaded operator<
        if (left < heap_size && arr.at(left) < arr.at(smallest)) {
            smallest = left;
        }

        // 2. Check if right child exists and is smaller (higher priority) than the current smallest
        if (right < heap_size && arr.at(right) < arr.at(smallest)) {
            smallest = right;
        }

        // 3. If the smallest is not the current node, swap and recurse
        if (smallest != i) {
            swap(arr.at(i), arr.at(smallest));
            // Recursively call heapify on the affected subtree
            min_heapify(arr, smallest);
        }
    }

public:
    TaskMinPriorityQueue() : heap_size(0) {}

    void push(const Task& t) {
        vec.push_back(t);
        heap_size++;

        // Sift-up logic (maintains heap property after insertion)
        int i = heap_size - 1;
        int parent_i = (i - 1) / 2;

        // Compare child (i) with parent (parent_i). Since it's a Min-Heap,
        // we swap if the child is smaller than the parent.
        while (i > 0 && vec.at(i) < vec.at(parent_i)) {
            swap(vec.at(i), vec.at(parent_i));
            i = parent_i;
            parent_i = (i - 1) / 2;
        }
    }

    Task pop() {
        if (heap_size == 0) {
            throw runtime_error("Priority queue is empty");
        }

        Task min_task = vec.at(0);

        vec.at(0) = vec.at(heap_size - 1);
        vec.pop_back();
        heap_size--;

        if (heap_size > 0) {
             min_heapify(vec, 0);
        }

        return min_task;
    }

    Task peek() const {
        if (heap_size == 0) {
            throw runtime_error("Priority queue is empty");
        }
        return vec.at(0);
    }

    bool is_empty() const {
        return heap_size == 0;
    }
};

/**
 * @brief Manages the execution flow of tasks using a TaskMinPriorityQueue (SRTF).
 */
class TaskManager {
private:
    TaskMinPriorityQueue ready_queue;
    list<Task> initial_tasks;
    vector<Task> completed_tasks;
    int current_time;

public:
    TaskManager() : current_time(0) {}

    void add_task(const Task& t) {
        initial_tasks.push_back(t);
        cout << "Task " << t.id << " added. Arrival: " << t.arrival_time << ", Duration: " << t.running_time << endl;
    }

    void run_simulation() {
        cout << "\n--- Starting SRTF Preemptive Simulation ---" << endl;
        current_time = 0;

        Task *running_task = nullptr; // Pointer to the task currently on the CPU

        while (!ready_queue.is_empty() || !initial_tasks.empty() || running_task != nullptr) {

            // 1. Check for newly arrived tasks and move them to the ready queue
            for (auto it = initial_tasks.begin(); it != initial_tasks.end(); ) {
                if (it->arrival_time <= current_time) {
                    ready_queue.push(*it);
                    it = initial_tasks.erase(it);
                } else {
                    ++it;
                }
            }

            // 2. Preemption Check / Fetch Next Task
            if (running_task != nullptr) {
                // If a task is running, check if a higher priority task has arrived
                if (!ready_queue.is_empty() && ready_queue.peek().running_time < running_task->running_time) {
                    // Preemption occurs!
                    cout << "[Time " << current_time << "]: Task " << running_task->id << " PREEMPTED (Remaining: "
                         << running_task->running_time << "). New highest priority: " << ready_queue.peek().id << endl;

                    // Put the preempted task back into the ready queue
                    ready_queue.push(*running_task);
                    running_task = nullptr;
                }
            }

            // 3. Select a task if CPU is idle or preemption just occurred
            if (running_task == nullptr && !ready_queue.is_empty()) {
                Task next_task = ready_queue.pop();

                // If this is the first time running, record start time
                if (next_task.start_time == -1) {
                    next_task.start_time = current_time;
                }

                // Set the new running task
                running_task = new Task(next_task); // Use dynamic allocation for running task

                cout << "[Time " << current_time << "]: CPU starts running Task " << running_task->id
                     << " (Remaining: " << running_task->running_time << ")" << endl;
            }

            // 4. Run the current task for 1 unit of time
            if (running_task != nullptr) {
                // Task runs for one unit
                running_task->running_time--;

                // Check for completion
                if (running_task->running_time == 0) {
                    running_task->finish_time = current_time + 1; // Finished at end of this time unit
                    running_task->waiting_time = running_task->finish_time - running_task->arrival_time - running_task->initial_duration;

                    completed_tasks.push_back(*running_task);
                    cout << "[Time " << running_task->finish_time << "]: Task " << running_task->id << " FINISHED. Wait Time: "
                         << running_task->waiting_time << endl;

                    delete running_task;
                    running_task = nullptr;
                }
            } else if (!initial_tasks.empty() && ready_queue.is_empty()) {
                // CPU is idle, but more tasks are expected to arrive later.
                cout << "[Time " << current_time << "]: CPU Idle, waiting for next task to arrive." << endl;
            }

            // Advance time
            current_time++;
        }

        cout << "\nSimulation Ended at Time " << current_time - 1 << "." << endl;

        if (completed_tasks.size() > 0) {
            double total_wait = 0;
            for (const auto& t : completed_tasks) {
                total_wait += t.waiting_time;
            }
            cout << "Average Waiting Time: " << total_wait / completed_tasks.size() << endl;
        }
    }
};

// --- Main execution ---
int main() {
    // 1. Create tasks (ID, Arrival Time, Running Time)
    // SRTF Min-Heap prioritizes tasks with the shortest remaining_time.
    // Classic SRTF example:
    // T1: Arrival 0, Run 8
    // T2: Arrival 1, Run 4
    // T3: Arrival 2, Run 9
    // T4: Arrival 3, Run 5

    Task t1(1, 0, 8);
    Task t2(2, 1, 4);
    Task t3(3, 2, 9);
    Task t4(4, 3, 5);

    // 2. Instantiate Task Manager
    TaskManager manager;

    // 3. Add tasks to the queue
    manager.add_task(t1);
    manager.add_task(t2);
    manager.add_task(t3);
    manager.add_task(t4);

    // 4. Run simulation (SRTF Preemptive)
    manager.run_simulation();

    return 0;
}
