
#define BTSTACK_FILE__ "xc_ring_buffer.h"
#include "usr_server.h"

#include <string.h>

#include "xc_ring_buffer.h"

#define ERROR_CODE_MEMORY_CAPACITY_EXCEEDED 0x07

uint32_t xc_min(uint32_t a, uint32_t b)
{
    return a < b ? a : b;
}

uint32_t xc_max(uint32_t a, uint32_t b)
{
    return a > b ? a : b;
}

// init ring buffer
void xc_ring_buffer_init(xc_ring_buffer_t *ring_buffer, uint8_t *storage, uint32_t storage_size)
{
    ring_buffer->storage = storage;
    ring_buffer->size = storage_size;
    xc_ring_buffer_reset(ring_buffer);
}

void xc_ring_buffer_reset(xc_ring_buffer_t *ring_buffer)
{
    ring_buffer->last_read_index = 0;
    ring_buffer->last_written_index = 0;
    ring_buffer->full = 0;
}

uint32_t xc_ring_buffer_bytes_available(xc_ring_buffer_t *ring_buffer)
{
    if (ring_buffer->full)
        return ring_buffer->size;
    int diff = ring_buffer->last_written_index - ring_buffer->last_read_index;
    if (diff >= 0)
        return diff;
    return diff + ring_buffer->size;
}

// test if ring buffer is empty
int xc_ring_buffer_empty(xc_ring_buffer_t *ring_buffer)
{
    return xc_ring_buffer_bytes_available(ring_buffer) == 0u;
}

//
__RAM_CODE uint32_t xc_ring_buffer_bytes_free(xc_ring_buffer_t *ring_buffer)
{
    return ring_buffer->size - xc_ring_buffer_bytes_available(ring_buffer);
}

// add byte block to ring buffer,
__RAM_CODE int xc_ring_buffer_write(xc_ring_buffer_t *ring_buffer, uint8_t *data, uint32_t data_length)
{
    if (xc_ring_buffer_bytes_free(ring_buffer) < data_length)
    {
        return ERROR_CODE_MEMORY_CAPACITY_EXCEEDED;
    }

    // simplify logic below by asserting data_length > 0
    if (data_length == 0u)
        return 0u;

    uint32_t remaining_data_length = data_length;
    const uint8_t *remaining_data = data;

    // copy first chunk
    unsigned int bytes_until_end = ring_buffer->size - ring_buffer->last_written_index;
    unsigned int bytes_to_copy = xc_min(bytes_until_end, remaining_data_length);
    (void)memcpy(&ring_buffer->storage[ring_buffer->last_written_index], remaining_data, bytes_to_copy);
    remaining_data_length -= bytes_to_copy;
    remaining_data += bytes_to_copy;

    // update last written index
    ring_buffer->last_written_index += bytes_to_copy;
    if (ring_buffer->last_written_index == ring_buffer->size)
    {
        ring_buffer->last_written_index = 0;
    }

    // copy second chunk
    if (remaining_data_length != 0)
    {
        (void)memcpy(&ring_buffer->storage[0], remaining_data, remaining_data_length);
        ring_buffer->last_written_index += remaining_data_length;
    }

    // mark buffer as full
    if (ring_buffer->last_written_index == ring_buffer->last_read_index)
    {
        ring_buffer->full = 1;
    }
    return 0;
}

// fetch data_length bytes from ring buffer
__RAM_CODE void xc_ring_buffer_read(xc_ring_buffer_t *ring_buffer, uint8_t *data, uint32_t data_length, uint32_t *number_of_bytes_read)
{
    // limit data to get and report
    uint32_t remaining_data_length = xc_min(data_length, xc_ring_buffer_bytes_available(ring_buffer));
    *number_of_bytes_read = remaining_data_length;

    // simplify logic below by asserting remaining_data_length > 0
    if (remaining_data_length == 0u)
        return;

    uint8_t *remaining_data = data;

    // copy first chunk
    unsigned int bytes_until_end = ring_buffer->size - ring_buffer->last_read_index;
    unsigned int bytes_to_copy = xc_min(bytes_until_end, remaining_data_length);
    (void)memcpy(remaining_data, &ring_buffer->storage[ring_buffer->last_read_index],
                 bytes_to_copy);
    remaining_data_length -= bytes_to_copy;
    remaining_data += bytes_to_copy;

    // update last read index
    ring_buffer->last_read_index += bytes_to_copy;
    if (ring_buffer->last_read_index == ring_buffer->size)
    {
        ring_buffer->last_read_index = 0;
    }

    // copy second chunk
    if (remaining_data_length != 0)
    {
        (void)memcpy(remaining_data, &ring_buffer->storage[0], remaining_data_length);
        ring_buffer->last_read_index += remaining_data_length;
    }

    // clear full flag
    ring_buffer->full = 0;
}
