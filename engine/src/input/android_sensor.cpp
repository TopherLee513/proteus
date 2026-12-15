#include "proteus/input_android.h"

#include <android/looper.h>
#include <android/sensor.h>

#include <new>

struct ProteusAndroidSensorQueue {
    ASensorManager* manager;
    ASensorEventQueue* events;
};

namespace {
int sensor_constant(ProteusAndroidSensorType type) {
    switch (type) {
    case PROTEUS_ANDROID_SENSOR_ACCELEROMETER: return ASENSOR_TYPE_ACCELEROMETER;
    case PROTEUS_ANDROID_SENSOR_GYROSCOPE: return ASENSOR_TYPE_GYROSCOPE;
    default: return -1;
    }
}

const ASensor* find_sensor(ProteusAndroidSensorQueue* queue,
                           ProteusAndroidSensorType type) {
    if (!queue || !queue->manager) return nullptr;
    const int native_type = sensor_constant(type);
    return native_type < 0 ? nullptr : ASensorManager_getDefaultSensor(queue->manager, native_type);
}
}

extern "C" ProteusAndroidSensorQueue* proteus_android_sensor_queue_create(
    void* android_looper, int32_t ident) {
    if (!android_looper || ident < 0) return nullptr;
    /* Use the legacy singleton, available at Proteus' Android API 24 floor. */
    ASensorManager* manager = ASensorManager_getInstance();
    if (!manager) return nullptr;
    ASensorEventQueue* events = ASensorManager_createEventQueue(
        manager, static_cast<ALooper*>(android_looper), ident, nullptr, nullptr);
    if (!events) return nullptr;
    ProteusAndroidSensorQueue* queue = new (std::nothrow) ProteusAndroidSensorQueue{manager, events};
    if (!queue) ASensorManager_destroyEventQueue(manager, events);
    return queue;
}

extern "C" void proteus_android_sensor_queue_destroy(ProteusAndroidSensorQueue* queue) {
    if (!queue) return;
    if (queue->manager && queue->events)
        ASensorManager_destroyEventQueue(queue->manager, queue->events);
    delete queue;
}

extern "C" int32_t proteus_android_sensor_available(
    ProteusAndroidSensorQueue* queue, ProteusAndroidSensorType type) {
    if (!queue || sensor_constant(type) < 0) return -1;
    return find_sensor(queue, type) ? 1 : 0;
}

extern "C" int32_t proteus_android_sensor_enable(
    ProteusAndroidSensorQueue* queue, ProteusAndroidSensorType type,
    int32_t sampling_period_us, int64_t max_batch_latency_us) {
    if (!queue || sampling_period_us <= 0 || max_batch_latency_us < 0) return -1;
    const ASensor* sensor = find_sensor(queue, type);
    if (!sensor) return sensor_constant(type) < 0 ? -1 : 1;
    if (max_batch_latency_us != 0) return 1;
    if (ASensorEventQueue_enableSensor(queue->events, sensor) < 0) return -1;
    if (ASensorEventQueue_setEventRate(queue->events, sensor, sampling_period_us) < 0) {
        ASensorEventQueue_disableSensor(queue->events, sensor);
        return -1;
    }
    return 0;
}

extern "C" int32_t proteus_android_sensor_disable(
    ProteusAndroidSensorQueue* queue, ProteusAndroidSensorType type) {
    if (!queue) return -1;
    const ASensor* sensor = find_sensor(queue, type);
    if (!sensor) return sensor_constant(type) < 0 ? -1 : 1;
    return ASensorEventQueue_disableSensor(queue->events, sensor) < 0 ? -1 : 0;
}

extern "C" int32_t proteus_android_sensor_read(
    ProteusAndroidSensorQueue* queue, ProteusAndroidSensorSample* samples,
    int32_t capacity) {
    if (!queue || !samples || capacity <= 0) return -1;
    int32_t count = 0;
    ASensorEvent event{};
    while (count < capacity) {
        const ssize_t read_count = ASensorEventQueue_getEvents(queue->events, &event, 1);
        if (read_count < 0) return count ? count : -1;
        if (read_count == 0) break;
        if (event.type != ASENSOR_TYPE_ACCELEROMETER && event.type != ASENSOR_TYPE_GYROSCOPE)
            continue;
        ProteusAndroidSensorSample& sample = samples[count++];
        sample.type = event.type;
        sample.sensor_id = event.sensor;
        sample.timestamp_ns = event.timestamp;
        sample.x = event.vector.x;
        sample.y = event.vector.y;
        sample.z = event.vector.z;
    }
    return count;
}
