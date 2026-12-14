#ifndef COMPOSITOR_IPC_MESSAGE_FORMAT_H
#define COMPOSITOR_IPC_MESSAGE_FORMAT_H

#include <stdint.h>

#include <glib.h>

#include "framing.h"

/** The wire format of the i3-compatible compositor IPC that sway speaks.
 *
 * See sway-ipc(7): the magic string "i3-ipc", a 32-bit payload length and a
 * 32-bit message type, both in native byte order, then a JSON payload.
 * Events have the high bit of their type set.
 */

enum {
    COMPOSITOR_IPC_MAGIC_SIZE           = 6,
    COMPOSITOR_IPC_HEADER_SIZE          = COMPOSITOR_IPC_MAGIC_SIZE + 2 * sizeof(uint32_t),
    COMPOSITOR_IPC_MAXIMUM_PAYLOAD_SIZE = 64 << 20,
};

enum compositor_ipc_request_type {
    COMPOSITOR_IPC_REQUEST_RUN_COMMAND         = 0,
    COMPOSITOR_IPC_REQUEST_SUBSCRIBE_TO_EVENTS = 2,
    COMPOSITOR_IPC_REQUEST_GET_OUTPUTS         = 3,
    COMPOSITOR_IPC_REQUEST_GET_WINDOW_TREE     = 4,
    COMPOSITOR_IPC_REQUEST_GET_BAR_CONFIG      = 6,
    COMPOSITOR_IPC_REQUEST_GET_CONFIGURATION   = 9,
    COMPOSITOR_IPC_REQUEST_SEND_TICK           = 10,
    COMPOSITOR_IPC_REQUEST_GET_INPUTS          = 100,
};

/** Event types.
 *
 * Macros, as C11 enumerators cannot exceed INT_MAX.
 */
#define COMPOSITOR_IPC_EVENT_TYPE_BIT                 UINT32_C(0x80000000)
#define COMPOSITOR_IPC_EVENT_WORKSPACE_CHANGED        UINT32_C(0x80000000)
#define COMPOSITOR_IPC_EVENT_OUTPUT_CHANGED           UINT32_C(0x80000001)
#define COMPOSITOR_IPC_EVENT_WINDOW_CHANGED           UINT32_C(0x80000003)
#define COMPOSITOR_IPC_EVENT_KEY_BINDING_TRIGGERED    UINT32_C(0x80000005)
#define COMPOSITOR_IPC_EVENT_COMPOSITOR_SHUTTING_DOWN UINT32_C(0x80000006)
#define COMPOSITOR_IPC_EVENT_TICK                     UINT32_C(0x80000007)
#define COMPOSITOR_IPC_EVENT_INPUT_CHANGED            UINT32_C(0x80000015)

extern const struct framed_message_format compositor_ipc_message_format;

/** Encodes one message.
 *
 * \param message_type the message type, such as a request type
 * \param payload      the JSON payload, or NULL for an empty payload
 * \return the framed message, ready to write
 */
GBytes *compositor_ipc_encode_message(uint32_t message_type, const char *payload);

/** Returns whether message_type is an event rather than a reply. */
bool compositor_ipc_message_type_is_event(uint32_t message_type);

#endif
