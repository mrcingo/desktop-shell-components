#ifndef SHARED_MEMORY_BUFFER_H
#define SHARED_MEMORY_BUFFER_H

#include <stddef.h>

#include <glib.h>

/** Anonymous memory shared with another process through a file descriptor.
 *
 * Used for wl_shm pixel buffers. The file is sealed against shrinking and
 * growing, so the other process can map it without risking SIGBUS.
 */

struct shared_memory_buffer {
    void  *mapped_bytes;
    size_t size_in_bytes;

    int file_descriptor; // -1 once closed
};

/** Creates and maps shared memory.
 *
 * \param size_in_bytes the size of the memory
 * \return the buffer, or NULL with a logged warning if the memory cannot be created;
 *         free with shared_memory_buffer_destroy()
 */
struct shared_memory_buffer *shared_memory_buffer_create(size_t size_in_bytes);

/** Closes the file descriptor and keeps the mapping.
 *
 * The descriptor is only needed until the other process has received it.
 *
 * \param buffer the buffer
 */
void shared_memory_buffer_close_file_descriptor(struct shared_memory_buffer *buffer);

/** Closes, unmaps and frees buffer. NULL is ignored. */
void shared_memory_buffer_destroy(struct shared_memory_buffer *buffer);

/** Hands the mapping to a GBytes and frees the buffer.
 *
 * Avoids copying large images.
 *
 * \param buffer the buffer; freed
 * \return the bytes, which unmap the memory when released
 */
GBytes *shared_memory_buffer_convert_to_bytes(struct shared_memory_buffer *buffer);

#endif
