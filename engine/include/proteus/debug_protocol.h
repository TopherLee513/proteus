#ifndef PROTEUS_DEBUG_PROTOCOL_H
#define PROTEUS_DEBUG_PROTOCOL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Version of the JSON control schema carried inside Proteus TCP frames. */
#define PROTEUS_DEBUG_PROTOCOL_VERSION 1u
#define PROTEUS_DEBUG_MAX_MESSAGE_SIZE 4096u
#define PROTEUS_DEBUG_PAIRING_TOKEN_MIN 16u

/** Message type values used with proteus_net_send_frame/receive_frame. */
typedef enum ProteusDebugMessageType {
    PROTEUS_DEBUG_MESSAGE_HELLO = 0x0100,
    PROTEUS_DEBUG_MESSAGE_WELCOME = 0x0101
} ProteusDebugMessageType;

typedef enum ProteusDebugProtocolResult {
    PROTEUS_DEBUG_PROTOCOL_OK = 0,
    PROTEUS_DEBUG_PROTOCOL_INVALID_ARGUMENT = 1,
    PROTEUS_DEBUG_PROTOCOL_INVALID_JSON = 2,
    PROTEUS_DEBUG_PROTOCOL_INVALID_MESSAGE = 3,
    PROTEUS_DEBUG_PROTOCOL_BUFFER_TOO_SMALL = 4
} ProteusDebugProtocolResult;

/** Client identity and supported protocol range. String arrays must be NUL
 * terminated. Pairing tokens are per-session values of 16 to 128 bytes.
 */
typedef struct ProteusDebugHello {
    uint16_t minimum_version;
    uint16_t maximum_version;
    char platform[32];
    char build_id[128];
    char sdk_id[64];
    char pairing_token[129];
} ProteusDebugHello;

/** Host response. A valid refusal is encoded with accepted=0 and a reason. */
typedef struct ProteusDebugWelcome {
    uint8_t accepted;
    uint16_t protocol_version;
    uint32_t session_id;
    char reason[160];
} ProteusDebugWelcome;

/** Encode one bounded JSON hello payload for a Proteus network frame. */
ProteusDebugProtocolResult proteus_debug_encode_hello(
    const ProteusDebugHello *hello, uint8_t *output, uint32_t capacity,
    uint32_t *written);
/** Decode and validate one hello payload. Unknown JSON members are rejected. */
ProteusDebugProtocolResult proteus_debug_decode_hello(
    const uint8_t *payload, uint32_t payload_size, ProteusDebugHello *hello);
/** Select a mutually supported version and compare the session pairing token.
 * A valid but incompatible or unauthorized hello returns OK with accepted=0.
 */
ProteusDebugProtocolResult proteus_debug_negotiate(
    const ProteusDebugHello *hello, const char *expected_pairing_token,
    uint16_t host_version, uint32_t session_id, ProteusDebugWelcome *welcome);
ProteusDebugProtocolResult proteus_debug_encode_welcome(
    const ProteusDebugWelcome *welcome, uint8_t *output, uint32_t capacity,
    uint32_t *written);
ProteusDebugProtocolResult proteus_debug_decode_welcome(
    const uint8_t *payload, uint32_t payload_size, ProteusDebugWelcome *welcome);

#ifdef __cplusplus
}
#endif

#endif
