#ifndef FRAMED_MESSAGE_STREAM_H
#define FRAMED_MESSAGE_STREAM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <gio/gio.h>

/** Framed messages over a connected socket.
 *
 * Each message is a fixed-size header that holds the payload length, then
 * the payload. Login daemons and compositors both speak protocols of this
 * shape; a framed_message_format describes how one protocol lays out its
 * header.
 */
enum {
    FRAMED_MESSAGE_MAXIMUM_HEADER_SIZE = 16,
};

struct framed_message_format {
    size_t   header_size_in_bytes; // at most FRAMED_MESSAGE_MAXIMUM_HEADER_SIZE
    uint32_t maximum_payload_size_in_bytes;
    /** Decodes one header.
     *
     * \param header_bytes   header_size_in_bytes bytes
     * \param payload_length receives the payload's length
     * \param message_type   receives the message type; may be left alone
     * \return false for a malformed header
     */
    bool (*decode_header)(const uint8_t *header_bytes, uint32_t *payload_length, uint32_t *message_type);
};

struct framed_message_stream_handler {
    /** A message arrived.
     *
     * \param user_data      the user_data given to framed_message_stream_create()
     * \param message_type   the type from the header
     * \param payload        the payload, NUL-terminated; only valid during the call
     * \param payload_length the payload's length in bytes
     */
    void (*handle_received_message)(void *user_data, uint32_t message_type, const char *payload, size_t payload_length);
    /** The stream closed: no more messages will arrive and sending does nothing.
     *
     * \param user_data the user_data given to framed_message_stream_create()
     * \param error     why it closed, or NULL if the peer hung up cleanly
     */
    void (*handle_stream_closed)(void *user_data, const GError *error);
};

struct framed_message_stream;

/** Creates the stream and starts reading at once.
 *
 * \param connection the connected socket; the stream holds a reference
 * \param format     how the protocol lays out its header; must outlive the stream
 * \param handler    receives messages and the end; must outlive the stream
 * \param user_data  passed to the handler
 * \return the stream; free it with framed_message_stream_destroy()
 */
struct framed_message_stream *framed_message_stream_create(
    GSocketConnection                          *connection,
    const struct framed_message_format         *format,
    const struct framed_message_stream_handler *handler,
    void                                       *user_data
);

/** Closes the socket immediately so the peer sees the end at once, and frees the stream.
 *
 * Safe to call from inside the handler's callbacks. NULL is ignored.
 */
void framed_message_stream_destroy(struct framed_message_stream *stream);

/** Queues a complete message, header included.
 *
 * Frames are written in order and each is released as soon as it has been
 * written, so a frame holding a secret can wipe it in its free function.
 *
 * \param stream the stream
 * \param frame  the message; ownership is taken
 */
void framed_message_stream_send_frame(struct framed_message_stream *stream, GBytes *frame);

/** Tells whether the stream has closed. */
bool framed_message_stream_is_closed(struct framed_message_stream *stream);

#endif
