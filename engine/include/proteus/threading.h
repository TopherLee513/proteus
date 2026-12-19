#ifndef PROTEUS_THREADING_H
#define PROTEUS_THREADING_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ProteusThread ProteusThread;
typedef struct ProteusMutex ProteusMutex;
typedef struct ProteusCondition ProteusCondition;
typedef int (*ProteusThreadFunction)(void *userdata);

typedef enum ProteusSyncResult {
    PROTEUS_SYNC_OK = 0,
    PROTEUS_SYNC_BUSY = 1,
    PROTEUS_SYNC_INVALID_ARGUMENT = 2,
    PROTEUS_SYNC_ERROR = 3
} ProteusSyncResult;

/** Suspend the calling thread for at least the requested number of
 * milliseconds. A zero duration yields the thread when supported by SDL.
 */
void proteus_thread_sleep_ms(uint32_t milliseconds);

/** Create an SDL-backed thread. The callback and userdata must remain valid
 * until the callback returns. A null name is allowed. Join or detach the
 * returned handle exactly once to release it.
 */
ProteusThread *proteus_thread_create(ProteusThreadFunction function,
                                     const char *name, void *userdata);
/** Wait for completion, consume the handle, and optionally return the callback
 * result. Returns INVALID_ARGUMENT for a null handle.
 */
ProteusSyncResult proteus_thread_join(ProteusThread *thread, int *result_out);
/** Detach and consume a thread handle without waiting for completion. */
ProteusSyncResult proteus_thread_detach(ProteusThread *thread);

/** Create a mutex. No SDL initialization call is required. */
ProteusMutex *proteus_mutex_create(void);
/** Destroy an unlocked mutex. The caller must ensure no thread is using it. */
void proteus_mutex_destroy(ProteusMutex *mutex);
/** Wait until the mutex is acquired. */
ProteusSyncResult proteus_mutex_lock(ProteusMutex *mutex);
/** Attempt to acquire without waiting; returns BUSY when already locked. */
ProteusSyncResult proteus_mutex_try_lock(ProteusMutex *mutex);
/** Release a mutex acquired by the calling thread. */
ProteusSyncResult proteus_mutex_unlock(ProteusMutex *mutex);
/** Create and destroy a condition variable. Destroy only when no thread is
 * waiting on it and no thread can signal it.
 */
ProteusCondition *proteus_condition_create(void);
void proteus_condition_destroy(ProteusCondition *condition);
/** Wait atomically releases the locked mutex and reacquires it before return.
 * Callers must recheck their predicate in a loop. The mutex must be locked by
 * the calling thread. */
ProteusSyncResult proteus_condition_wait(ProteusCondition *condition,
                                        ProteusMutex *mutex);
/** Wake one waiter or all current waiters. */
ProteusSyncResult proteus_condition_signal(ProteusCondition *condition);
ProteusSyncResult proteus_condition_broadcast(ProteusCondition *condition);
/** Return the last SDL thread/mutex error string. */
const char *proteus_threading_error(void);

#ifdef __cplusplus
}
#endif

#endif
