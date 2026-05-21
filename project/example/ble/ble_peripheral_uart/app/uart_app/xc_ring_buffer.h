#ifndef XC_RING_BUFFER_H
#define XC_RING_BUFFER_H

#if defined __cplusplus
extern "C"
{
#endif

#include <stdint.h>

    typedef struct xc_ring_buffer
    {
        uint8_t *storage;
        uint32_t size;
        uint32_t last_read_index;
        uint32_t last_written_index;
        uint8_t full;
    } xc_ring_buffer_t;

    /* API_START */

    /**
     * Init ring buffer
     * @param ring_buffer object
     * @param storage
     * @param storage_size in bytes
     */
    void xc_ring_buffer_init(xc_ring_buffer_t *ring_buffer, uint8_t *storage, uint32_t storage_size);

    /**
     * Reset ring buffer to initial state (empty)
     * @param ring_buffer object
     */
    void xc_ring_buffer_reset(xc_ring_buffer_t *ring_buffer);

    /**
     * Check if ring buffer is empty
     * @param ring_buffer object
     * @return TRUE if empty
     */
    int xc_ring_buffer_empty(xc_ring_buffer_t *ring_buffer);

    /**
     * Get number of bytes available for read
     * @param ring_buffer object
     * @return number of bytes available for read
     */
    uint32_t xc_ring_buffer_bytes_available(xc_ring_buffer_t *ring_buffer);

    /**
     * Get free space available for write
     * @param ring_buffer object
     * @return number of bytes available for write
     */
    uint32_t xc_ring_buffer_bytes_free(xc_ring_buffer_t *ring_buffer);

    /**
     * Write bytes into ring buffer
     * @param ring_buffer object
     * @param data to store
     * @param data_length
     * @return 0 if ok, ERROR_CODE_MEMORY_CAPACITY_EXCEEDED if not enough space in buffer
     */
    int xc_ring_buffer_write(xc_ring_buffer_t *ring_buffer, uint8_t *data, uint32_t data_length);

    /**
     * Read from ring buffer
     * @param ring_buffer object
     * @param buffer to store read data
     * @param length to read
     * @param number_of_bytes_read
     */
    void xc_ring_buffer_read(xc_ring_buffer_t *ring_buffer, uint8_t *buffer, uint32_t length, uint32_t *number_of_bytes_read);

    /* API_END */

#if defined __cplusplus
}
#endif

#endif
