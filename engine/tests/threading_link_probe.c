#include <proteus/threading.h>

int main(void) {
    void (*sleep_ms)(uint32_t) = proteus_thread_sleep_ms;
    ProteusThread *(*create)(ProteusThreadFunction, const char *, void *) =
        proteus_thread_create;
    ProteusSyncResult (*join)(ProteusThread *, int *) = proteus_thread_join;
    ProteusSyncResult (*detach)(ProteusThread *) = proteus_thread_detach;
    ProteusMutex *(*mutex_create)(void) = proteus_mutex_create;
    ProteusCondition *(*condition_create)(void) = proteus_condition_create;
    void (*mutex_destroy)(ProteusMutex *) = proteus_mutex_destroy;
    ProteusSyncResult (*lock)(ProteusMutex *) = proteus_mutex_lock;
    ProteusSyncResult (*try_lock)(ProteusMutex *) = proteus_mutex_try_lock;
    ProteusSyncResult (*unlock)(ProteusMutex *) = proteus_mutex_unlock;
    ProteusSyncResult (*wait)(ProteusCondition *, ProteusMutex *) =
        proteus_condition_wait;
    ProteusSyncResult (*signal)(ProteusCondition *) = proteus_condition_signal;
    ProteusSyncResult (*broadcast)(ProteusCondition *) =
        proteus_condition_broadcast;
    const char *(*error)(void) = proteus_threading_error;
    (void)sleep_ms; (void)create; (void)join; (void)detach; (void)mutex_create;
    (void)condition_create; (void)mutex_destroy;
    (void)lock; (void)try_lock; (void)unlock;
    (void)wait; (void)signal; (void)broadcast; (void)error;
    return 0;
}
