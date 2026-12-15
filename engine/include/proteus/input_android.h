#ifndef PROTEUS_INPUT_ANDROID_H
#define PROTEUS_INPUT_ANDROID_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Android NDK sensor kinds supported by the Proteus phone-sensor adapter. */
typedef enum ProteusAndroidSensorType {
    PROTEUS_ANDROID_SENSOR_ACCELEROMETER = 1,
    PROTEUS_ANDROID_SENSOR_GYROSCOPE = 4
} ProteusAndroidSensorType;

/** Android NDK sensor sample. Acceleration is m/s^2; gyro is rad/s. */
typedef struct ProteusAndroidSensorSample {
    int32_t type;
    int32_t sensor_id;
    int64_t timestamp_ns; /**< Android elapsed-realtime monotonic clock domain. */
    float x;
    float y;
    float z;
} ProteusAndroidSensorSample;

/** Opaque queue bound to an application-owned Android ALooper. */
typedef struct ProteusAndroidSensorQueue ProteusAndroidSensorQueue;

/**
 * Create a queue attached to the supplied ALooper. `ident` must be
 * nonnegative. The application remains responsible for pumping the looper.
 */
ProteusAndroidSensorQueue* proteus_android_sensor_queue_create(
    void* android_looper, int32_t ident);
void proteus_android_sensor_queue_destroy(ProteusAndroidSensorQueue* queue);

/** Return 1 when the requested sensor exists, 0 when absent, or -1 on error. */
int32_t proteus_android_sensor_available(ProteusAndroidSensorQueue* queue,
                                         ProteusAndroidSensorType type);

/**
 * Enable a sensor with a sampling interval in microseconds. Returns 1 when a
 * requested nonzero batch latency is unavailable on the selected Android API,
 * -1 for invalid arguments or an NDK error, and 0 on success.
 */
int32_t proteus_android_sensor_enable(ProteusAndroidSensorQueue* queue,
                                      ProteusAndroidSensorType type,
                                      int32_t sampling_period_us,
                                      int64_t max_batch_latency_us);
int32_t proteus_android_sensor_disable(ProteusAndroidSensorQueue* queue,
                                       ProteusAndroidSensorType type);

/**
 * Read up to `capacity` queued sensor samples. Returns a sample count, zero
 * when no samples are waiting, or -1 on invalid arguments/NDK errors.
 */
int32_t proteus_android_sensor_read(ProteusAndroidSensorQueue* queue,
                                    ProteusAndroidSensorSample* samples,
                                    int32_t capacity);

#ifdef __cplusplus
}
#endif

#endif
