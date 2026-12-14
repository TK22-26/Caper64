#include "common.h"
#include "sdk/pak_block.h"
#include "sdk/memory.h"

s32 pfs_read_block(MessageQueue *queue, s32 port, u16 address, void *block)
{
    s32 retries = 2;
    s32 result;

    acquire_serial_lock();
    do {
        u8 *data = (u8 *)&gPakCommandBuffer;
        s32 i;

        if (gLastPadCommand != PAD_READ_BLOCK || gPakPort != port) {
            gLastPadCommand = PAD_READ_BLOCK;
            gPakPort = port;
            for (i = 0; i < port; i++) {
                *data++ = 0;
            }
            gPakCommandBuffer.status = 1;
            PAK_REQUEST(data)->dummy = PAD_NOP;
            PAK_REQUEST(data)->tx = 3;
            PAK_REQUEST(data)->rx = 33;
            PAK_REQUEST(data)->command = PAD_READ_BLOCK;
            PAK_REQUEST(data)->crc = PAD_NOP;
            data[sizeof(PakBlock)] = PAD_END;
        } else {
            data += port;
        }
        PAK_REQUEST(data)->addressHigh = address >> 3;
        PAK_REQUEST(data)->addressLow = (address << 5) | pak_address_crc(address);
        serial_start_dma(DMA_WRITE, &gPakCommandBuffer);
        receive_message(queue, NULL, BLOCK);
        serial_start_dma(DMA_READ, &gPakCommandBuffer);
        receive_message(queue, NULL, BLOCK);
        result = PAD_ERROR(*PAK_REQUEST(data));
        if (!result) {
            if (pak_page_crc(PAK_REQUEST(data)->data) != PAK_REQUEST(data)->crc) {
                result = pfs_status(queue, port);
                if (result) {
                    break;
                }
                result = PAK_TRANSFER_ERROR;
            } else {
                copy_memory_blocks(PAK_REQUEST(data)->data, block, PAK_BLOCK_SIZE);
            }
        } else {
            result = PAK_MISSING;
        }
    } while (result == PAK_TRANSFER_ERROR && retries-- >= 0);
    release_serial_lock();
    return result;
}
