#ifndef PROTEUS_DEBUG_PROTOCOL_H
#define PROTEUS_DEBUG_PROTOCOL_H

#include <stdint.h>

typedef struct ProteusNetSocket ProteusNetSocket;

#ifdef __cplusplus
extern "C" {
#endif

/** Version of the JSON control schema carried inside Proteus TCP frames. */
#define PROTEUS_DEBUG_PROTOCOL_VERSION 2u
#define PROTEUS_DEBUG_MAX_MESSAGE_SIZE 4096u
#define PROTEUS_DEBUG_PAIRING_TOKEN_MIN 16u
#define PROTEUS_DEBUG_LOG_TEXT_MAX 383u
#define PROTEUS_DEBUG_CHALLENGE_SIZE 32u
#define PROTEUS_DEBUG_AUTH_PROOF_SIZE 32u
#define PROTEUS_DEBUG_MAX_TELEMETRY_MESSAGES_PER_SECOND 120u

/** Message type values used with proteus_net_send_frame/receive_frame. */
typedef enum ProteusDebugMessageType {
    PROTEUS_DEBUG_MESSAGE_HELLO = 0x0100,
    PROTEUS_DEBUG_MESSAGE_WELCOME = 0x0101,
    PROTEUS_DEBUG_MESSAGE_LOG = 0x0102,
    PROTEUS_DEBUG_MESSAGE_PERFORMANCE = 0x0103,
    PROTEUS_DEBUG_MESSAGE_CHALLENGE = 0x0104,
    PROTEUS_DEBUG_MESSAGE_AUTH = 0x0105
} ProteusDebugMessageType;

typedef enum ProteusDebugLogSeverity {
    PROTEUS_DEBUG_LOG_TRACE = 0,
    PROTEUS_DEBUG_LOG_INFO = 1,
    PROTEUS_DEBUG_LOG_WARNING = 2,
    PROTEUS_DEBUG_LOG_ERROR = 3
} ProteusDebugLogSeverity;

typedef enum ProteusDebugProtocolResult {
    PROTEUS_DEBUG_PROTOCOL_OK = 0,
    PROTEUS_DEBUG_PROTOCOL_INVALID_ARGUMENT = 1,
    PROTEUS_DEBUG_PROTOCOL_INVALID_JSON = 2,
    PROTEUS_DEBUG_PROTOCOL_INVALID_MESSAGE = 3,
    PROTEUS_DEBUG_PROTOCOL_BUFFER_TOO_SMALL = 4,
    PROTEUS_DEBUG_PROTOCOL_IO_ERROR = 5,
    PROTEUS_DEBUG_PROTOCOL_SESSION_REJECTED = 6,
    PROTEUS_DEBUG_PROTOCOL_INVALID_STATE = 7,
    PROTEUS_DEBUG_PROTOCOL_RATE_LIMITED = 8
} ProteusDebugProtocolResult;

/** Opaque target-side debug client. It owns its network socket. */
typedef struct ProteusDebugClient ProteusDebugClient;
/** Opaque host-side accepted debugger session. It owns the accepted socket. */
typedef struct ProteusDebugSession ProteusDebugSession;

/** Client identity and supported protocol range. String arrays must be NUL
 * terminated. pairing_token is a local client secret and is never serialized.
 */
typedef struct ProteusDebugHello {
    uint16_t minimum_version;
    uint16_t maximum_version;
    char platform[32];
    char build_id[128];
    char sdk_id[64];
    char pairing_token[129];
} ProteusDebugHello;

/** Peer identity exposed to the host after negotiation. Pairing token omitted. */
typedef struct ProteusDebugIdentity {
    char platform[32];
    char build_id[128];
    char sdk_id[64];
} ProteusDebugIdentity;

/** Host response. A valid refusal is encoded with accepted=0 and a reason. */
typedef struct ProteusDebugWelcome {
    uint8_t accepted;
    uint16_t protocol_version;
    uint32_t session_id;
    char reason[160];
} ProteusDebugWelcome;

/** One bounded log record. Use timestamp_ms as a process-relative counter. */
typedef struct ProteusDebugLogRecord {
    uint32_t timestamp_ms;
    uint8_t severity;
    char category[32];
    char message[PROTEUS_DEBUG_LOG_TEXT_MAX + 1];
} ProteusDebugLogRecord;

/** Compact frame and memory sample; byte counts are 32-bit for console ABI. */
typedef struct ProteusDebugPerformanceSample {
    uint32_t frame_index;
    uint32_t frame_time_us;
    uint32_t draw_calls;
    uint32_t memory_used_bytes;
    uint32_t memory_budget_bytes;
} ProteusDebugPerformanceSample;

/** One validated inbound telemetry message. Only LOG and PERFORMANCE are
 * accepted by the first host session implementation. */
typedef struct ProteusDebugTelemetryMessage {
    uint16_t type;
    union {
        ProteusDebugLogRecord log;
        ProteusDebugPerformanceSample performance;
    } data;
} ProteusDebugTelemetryMessage;

/** Encode one bounded JSON hello payload. The local pairing token is excluded. */
ProteusDebugProtocolResult proteus_debug_encode_hello(
    const ProteusDebugHello *hello, uint8_t *output, uint32_t capacity,
    uint32_t *written);
/** Decode and validate one hello payload. Unknown JSON members are rejected. */
ProteusDebugProtocolResult proteus_debug_decode_hello(
    const uint8_t *payload, uint32_t payload_size, ProteusDebugHello *hello);
/** Create a session proof over nonce and bounded client identity using HMAC-SHA256.
 * The proof is domain-separated and binds the advertised protocol range.
 */
ProteusDebugProtocolResult proteus_debug_make_auth_proof(
    const ProteusDebugHello *hello, const char *pairing_token,
    const uint8_t nonce[PROTEUS_DEBUG_CHALLENGE_SIZE],
    uint8_t proof[PROTEUS_DEBUG_AUTH_PROOF_SIZE]);
/** Select a mutually supported version and validate a challenge proof. A valid
 * but incompatible or unauthorized hello returns OK with accepted=0.
 */
ProteusDebugProtocolResult proteus_debug_negotiate(
    const ProteusDebugHello *hello, const char *expected_pairing_token,
    const uint8_t nonce[PROTEUS_DEBUG_CHALLENGE_SIZE],
    const uint8_t proof[PROTEUS_DEBUG_AUTH_PROOF_SIZE],
    uint16_t host_version, uint32_t session_id, ProteusDebugWelcome *welcome);
ProteusDebugProtocolResult proteus_debug_encode_welcome(
    const ProteusDebugWelcome *welcome, uint8_t *output, uint32_t capacity,
    uint32_t *written);
ProteusDebugProtocolResult proteus_debug_decode_welcome(
    const uint8_t *payload, uint32_t payload_size, ProteusDebugWelcome *welcome);
/** Encode/decode one bounded log record for PROTEUS_DEBUG_MESSAGE_LOG. */
ProteusDebugProtocolResult proteus_debug_encode_log(
    const ProteusDebugLogRecord *record, uint8_t *output, uint32_t capacity,
    uint32_t *written);
ProteusDebugProtocolResult proteus_debug_decode_log(
    const uint8_t *payload, uint32_t payload_size, ProteusDebugLogRecord *record);
/** Encode/decode one bounded frame/memory sample for
 * PROTEUS_DEBUG_MESSAGE_PERFORMANCE. */
ProteusDebugProtocolResult proteus_debug_encode_performance(
    const ProteusDebugPerformanceSample *sample, uint8_t *output,
    uint32_t capacity, uint32_t *written);
ProteusDebugProtocolResult proteus_debug_decode_performance(
    const uint8_t *payload, uint32_t payload_size,
    ProteusDebugPerformanceSample *sample);

/** Connect and send HELLO. Network initialization must already be complete.
 * This call can block while opening the TCP connection. await_welcome handles
 * the challenge/proof exchange and receives the final WELCOME.
 */
ProteusDebugProtocolResult proteus_debug_client_start(
    const char *host, int port, const ProteusDebugHello *hello,
    ProteusDebugClient **client);
/** Receive and validate the host WELCOME. This call blocks until a frame or
 * disconnect. A refusal closes the client socket and returns SESSION_REJECTED.
 */
ProteusDebugProtocolResult proteus_debug_client_await_welcome(
    ProteusDebugClient *client, ProteusDebugWelcome *welcome);
/** Send one telemetry record after an accepted handshake. Calls can block. */
ProteusDebugProtocolResult proteus_debug_client_send_log(
    ProteusDebugClient *client, const ProteusDebugLogRecord *record);
ProteusDebugProtocolResult proteus_debug_client_send_performance(
    ProteusDebugClient *client, const ProteusDebugPerformanceSample *sample);
/** Close the socket and release the client handle. Safe to call with NULL. */
void proteus_debug_client_close(ProteusDebugClient *client);

/** Accept a ProteusNetSocket previously returned by proteus_net_accept,
 * consume ownership of it, validate HELLO, negotiate the token/version, and
 * send WELCOME. On every result the passed socket is closed or owned by the
 * returned session; caller must not use or close it afterward.
 */
ProteusDebugProtocolResult proteus_debug_session_accept(
    ProteusNetSocket *socket, const char *expected_pairing_token,
    uint16_t host_version, uint32_t session_id,
    ProteusDebugWelcome *welcome, ProteusDebugSession **session);
/** Receive and validate the next telemetry frame. Blocks until a frame or
 * disconnect; rejects unsupported message types and bad sequence numbers.
 */
ProteusDebugProtocolResult proteus_debug_session_receive(
    ProteusDebugSession *session, ProteusDebugTelemetryMessage *message);
/** Copy the validated peer identity from an active session. */
ProteusDebugProtocolResult proteus_debug_session_get_identity(
    const ProteusDebugSession *session, ProteusDebugIdentity *identity);
/** Close the accepted socket and release the host session. Safe with NULL. */
void proteus_debug_session_close(ProteusDebugSession *session);

#ifdef __cplusplus
}
#endif

#endif
