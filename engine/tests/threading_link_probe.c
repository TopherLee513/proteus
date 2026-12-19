#include <proteus/threading.h>

int main(void) {
    ProteusThread *(*create)(ProteusThreadFunction, const char *, void *) =
        proteus_thread_create;
    ProteusSyncResult (*join)(ProteusThread *, int *) = proteus_thread_join;
    ProteusSyncResult (*detach)(ProteusThread *) = proteus_thread_detach;
    ProteusMutex *(*mutex_create)(void) = proteus_mutex_create;
    void (*mutex_destroy)(ProteusMutex *) = proteus_mutex_destroy;
    ProteusSyncResult (*lock)(ProteusMutex *) = proteus_mutex_lock;
    ProteusSyncResult (*try_lock)(ProteusMutex *) = proteus_mutex_try_lock;
    ProteusSyncResult (*unlock)(ProteusMutex *) = proteus_mutex_unlock;
    const char *(*error)(void) = proteus_threading_error;
    (void)create; (void)join; (void)detach; (void)mutex_create;
    (void)mutex_destroy; (void)lock; (void)try_lock; (void)unlock; (void)error;
    return 0;
}
