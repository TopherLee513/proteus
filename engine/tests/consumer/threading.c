#include <proteus/threading.h>

struct Work {
    ProteusMutex *mutex;
    int value;
};

static int run(void *userdata) {
    struct Work *work = (struct Work *)userdata;
    if (proteus_mutex_lock(work->mutex) != PROTEUS_SYNC_OK) return 1;
    work->value = 42;
    if (proteus_mutex_unlock(work->mutex) != PROTEUS_SYNC_OK) return 2;
    return 7;
}

int main(void) {
    ProteusMutex *mutex = proteus_mutex_create();
    struct Work work = {mutex, 0};
    ProteusThread *thread;
    int result = 0;
    if (!mutex) return 1;
    thread = proteus_thread_create(run, "installed-consumer", &work);
    if (!thread) { proteus_mutex_destroy(mutex); return 2; }
    if (proteus_thread_join(thread, &result) != PROTEUS_SYNC_OK ||
        result != 7 || work.value != 42) {
        proteus_mutex_destroy(mutex);
        return 3;
    }
    proteus_mutex_destroy(mutex);
    return 0;
}
