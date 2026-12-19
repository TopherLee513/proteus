#include <proteus/threading.h>

#include <cstdlib>
#include <iostream>
#include <atomic>
#include <chrono>
#include <thread>

namespace {
struct Work {
    ProteusMutex *mutex;
    int value;
};

struct HoldWork {
    ProteusMutex *mutex;
    std::atomic<int> state{0};
};

struct ConditionWork {
    ProteusMutex *mutex;
    ProteusCondition *condition;
    std::atomic<bool> waiting{false};
    bool ready = false;
};

int wait_for_condition(void *userdata) {
    auto *work = static_cast<ConditionWork *>(userdata);
    if (proteus_mutex_lock(work->mutex) != PROTEUS_SYNC_OK) return 1;
    while (!work->ready) {
        work->waiting.store(true);
        if (proteus_condition_wait(work->condition, work->mutex) !=
            PROTEUS_SYNC_OK) {
            proteus_mutex_unlock(work->mutex);
            return 2;
        }
    }
    return proteus_mutex_unlock(work->mutex) == PROTEUS_SYNC_OK ? 0 : 3;
}

int hold_mutex(void *userdata) {
    auto *work = static_cast<HoldWork *>(userdata);
    if (proteus_mutex_lock(work->mutex) != PROTEUS_SYNC_OK) {
        work->state.store(-1);
        return 1;
    }
    work->state.store(1);
    while (work->state.load() == 1) std::this_thread::yield();
    return proteus_mutex_unlock(work->mutex) == PROTEUS_SYNC_OK ? 0 : 2;
}

int increment(void *userdata) {
    auto *work = static_cast<Work *>(userdata);
    for (int i = 0; i < 10000; ++i) {
        if (proteus_mutex_lock(work->mutex) != PROTEUS_SYNC_OK) return 1;
        ++work->value;
        if (proteus_mutex_unlock(work->mutex) != PROTEUS_SYNC_OK) return 2;
    }
    return 42;
}

void require(bool condition, const char *message) {
    if (!condition) {
        std::cerr << message << ": " << proteus_threading_error() << '\n';
        std::exit(1);
    }
}
}

int main() {
    const auto sleep_start = std::chrono::steady_clock::now();
    proteus_thread_sleep_ms(2);
    require(std::chrono::steady_clock::now() - sleep_start >=
                std::chrono::milliseconds(1),
            "thread sleep returned before its requested delay");
    ProteusMutex *mutex = proteus_mutex_create();
    require(mutex != nullptr, "mutex creation failed");
    require(proteus_mutex_try_lock(mutex) == PROTEUS_SYNC_OK,
            "try-lock did not acquire a free mutex");
    require(proteus_mutex_unlock(mutex) == PROTEUS_SYNC_OK, "mutex unlock failed");

    HoldWork hold{mutex};
    ProteusThread *holder = proteus_thread_create(hold_mutex, "mutex-holder", &hold);
    require(holder != nullptr, "mutex holder thread creation failed");
    while (hold.state.load() == 0) std::this_thread::yield();
    require(hold.state.load() == 1, "mutex holder could not acquire the mutex");
    require(proteus_mutex_try_lock(mutex) == PROTEUS_SYNC_BUSY,
            "try-lock did not report a mutex held by another thread");
    hold.state.store(2);
    int holder_result = -1;
    require(proteus_thread_join(holder, &holder_result) == PROTEUS_SYNC_OK &&
                holder_result == 0,
            "mutex holder thread did not finish cleanly");

    Work work{mutex, 0};
    ProteusThread *thread = proteus_thread_create(increment, "proteus-sync-test", &work);
    require(thread != nullptr, "thread creation failed");
    int result = 0;
    require(proteus_thread_join(thread, &result) == PROTEUS_SYNC_OK,
            "thread join failed");
    require(result == 42 && work.value == 10000,
            "thread result or synchronized counter was incorrect");
    ProteusCondition *condition = proteus_condition_create();
    require(condition != nullptr, "condition creation failed");
    ConditionWork condition_work{mutex, condition};
    ProteusThread *waiter = proteus_thread_create(
        wait_for_condition, "condition-waiter", &condition_work);
    require(waiter != nullptr, "condition waiter creation failed");
    while (!condition_work.waiting.load()) std::this_thread::yield();
    require(proteus_mutex_lock(mutex) == PROTEUS_SYNC_OK,
            "condition producer mutex lock failed");
    condition_work.ready = true;
    require(proteus_condition_signal(condition) == PROTEUS_SYNC_OK,
            "condition signal failed");
    require(proteus_mutex_unlock(mutex) == PROTEUS_SYNC_OK,
            "condition producer mutex unlock failed");
    result = -1;
    require(proteus_thread_join(waiter, &result) == PROTEUS_SYNC_OK && result == 0,
            "condition waiter did not finish cleanly");
    require(proteus_condition_broadcast(condition) == PROTEUS_SYNC_OK,
            "condition broadcast failed");
    require(proteus_condition_wait(nullptr, mutex) ==
                PROTEUS_SYNC_INVALID_ARGUMENT,
            "null condition wait was accepted");
    proteus_condition_destroy(condition);
    require(proteus_thread_join(nullptr, nullptr) == PROTEUS_SYNC_INVALID_ARGUMENT,
            "null thread join was accepted");
    proteus_mutex_destroy(mutex);
    require(proteus_mutex_lock(nullptr) == PROTEUS_SYNC_INVALID_ARGUMENT,
            "null mutex lock was accepted");
    return EXIT_SUCCESS;
}
