#include <proteus/threading.h>

#include <SDL.h>

#include <new>

struct ProteusThread {
    SDL_Thread *thread = nullptr;
};

struct ProteusMutex {
    SDL_mutex *mutex = nullptr;
};

struct ProteusCondition {
    SDL_cond *condition = nullptr;
};

extern "C" void proteus_thread_sleep_ms(uint32_t milliseconds) {
    SDL_Delay(milliseconds);
}

extern "C" ProteusThread *proteus_thread_create(
    ProteusThreadFunction function, const char *name, void *userdata) {
    if (!function) {
        SDL_SetError("thread creation requires a callback");
        return nullptr;
    }
    auto *handle = new (std::nothrow) ProteusThread;
    if (!handle) {
        SDL_SetError("unable to allocate thread handle");
        return nullptr;
    }
    handle->thread = SDL_CreateThread(function, name, userdata);
    if (!handle->thread) {
        delete handle;
        return nullptr;
    }
    return handle;
}

extern "C" ProteusSyncResult proteus_thread_join(
    ProteusThread *thread, int *result_out) {
    if (result_out) *result_out = 0;
    if (!thread || !thread->thread) return PROTEUS_SYNC_INVALID_ARGUMENT;
    int callback_result = 0;
    SDL_WaitThread(thread->thread, &callback_result);
    thread->thread = nullptr;
    delete thread;
    if (result_out) *result_out = callback_result;
    return PROTEUS_SYNC_OK;
}

extern "C" ProteusSyncResult proteus_thread_detach(ProteusThread *thread) {
    if (!thread || !thread->thread) return PROTEUS_SYNC_INVALID_ARGUMENT;
    SDL_DetachThread(thread->thread);
    thread->thread = nullptr;
    delete thread;
    return PROTEUS_SYNC_OK;
}

extern "C" ProteusMutex *proteus_mutex_create(void) {
    auto *handle = new (std::nothrow) ProteusMutex;
    if (!handle) {
        SDL_SetError("unable to allocate mutex handle");
        return nullptr;
    }
    handle->mutex = SDL_CreateMutex();
    if (!handle->mutex) {
        delete handle;
        return nullptr;
    }
    return handle;
}

extern "C" void proteus_mutex_destroy(ProteusMutex *mutex) {
    if (!mutex) return;
    if (mutex->mutex) SDL_DestroyMutex(mutex->mutex);
    delete mutex;
}

extern "C" ProteusSyncResult proteus_mutex_lock(ProteusMutex *mutex) {
    if (!mutex || !mutex->mutex) return PROTEUS_SYNC_INVALID_ARGUMENT;
    return SDL_LockMutex(mutex->mutex) == 0 ? PROTEUS_SYNC_OK : PROTEUS_SYNC_ERROR;
}

extern "C" ProteusSyncResult proteus_mutex_try_lock(ProteusMutex *mutex) {
    if (!mutex || !mutex->mutex) return PROTEUS_SYNC_INVALID_ARGUMENT;
    const int result = SDL_TryLockMutex(mutex->mutex);
    if (result == 0) return PROTEUS_SYNC_OK;
    if (result == SDL_MUTEX_TIMEDOUT) return PROTEUS_SYNC_BUSY;
    return PROTEUS_SYNC_ERROR;
}

extern "C" ProteusSyncResult proteus_mutex_unlock(ProteusMutex *mutex) {
    if (!mutex || !mutex->mutex) return PROTEUS_SYNC_INVALID_ARGUMENT;
    return SDL_UnlockMutex(mutex->mutex) == 0 ? PROTEUS_SYNC_OK : PROTEUS_SYNC_ERROR;
}

extern "C" ProteusCondition *proteus_condition_create(void) {
    auto *handle = new (std::nothrow) ProteusCondition;
    if (!handle) {
        SDL_SetError("unable to allocate condition handle");
        return nullptr;
    }
    handle->condition = SDL_CreateCond();
    if (!handle->condition) {
        delete handle;
        return nullptr;
    }
    return handle;
}

extern "C" void proteus_condition_destroy(ProteusCondition *condition) {
    if (!condition) return;
    if (condition->condition) SDL_DestroyCond(condition->condition);
    delete condition;
}

extern "C" ProteusSyncResult proteus_condition_wait(
    ProteusCondition *condition, ProteusMutex *mutex) {
    if (!condition || !condition->condition || !mutex || !mutex->mutex)
        return PROTEUS_SYNC_INVALID_ARGUMENT;
    return SDL_CondWait(condition->condition, mutex->mutex) == 0
               ? PROTEUS_SYNC_OK
               : PROTEUS_SYNC_ERROR;
}

extern "C" ProteusSyncResult proteus_condition_signal(
    ProteusCondition *condition) {
    if (!condition || !condition->condition)
        return PROTEUS_SYNC_INVALID_ARGUMENT;
    return SDL_CondSignal(condition->condition) == 0 ? PROTEUS_SYNC_OK
                                                      : PROTEUS_SYNC_ERROR;
}

extern "C" ProteusSyncResult proteus_condition_broadcast(
    ProteusCondition *condition) {
    if (!condition || !condition->condition)
        return PROTEUS_SYNC_INVALID_ARGUMENT;
    return SDL_CondBroadcast(condition->condition) == 0 ? PROTEUS_SYNC_OK
                                                         : PROTEUS_SYNC_ERROR;
}

extern "C" const char *proteus_threading_error(void) {
    return SDL_GetError();
}
