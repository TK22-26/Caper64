#include "common.h"
#include "sdk/pak_block.h"
#include "sdk/memory.h"

s32 pfs_write_block(MessageQueue *queue, s32 port, u16 address, const void *block, s32 force)
{
    s32 retries = 2;
    s32 result;
    u8 crc;

    if (force != 1 && address < 7 && address != 0) {
        return 0;
    }
    acquire_serial_lock();
    do {
        u8 *data = (u8 *)&gPakCommandBuffer;
        s32 i;

        if (gLastPadCommand != PAD_WRITE_BLOCK || gPakPort != port) {
            gLastPadCommand = PAD_WRITE_BLOCK;
            gPakPort = port;
            for (i = 0; i < port; i++) {
                *data++ = 0;
            }
            gPakCommandBuffer.status = 1;
            PAK_REQUEST(data)->dummy = PAD_NOP;
            PAK_REQUEST(data)->tx = 35;
            PAK_REQUEST(data)->rx = 1;
            PAK_REQUEST(data)->command = PAD_WRITE_BLOCK;
            PAK_REQUEST(data)->crc = PAD_NOP;
            data[sizeof(PakBlock)] = PAD_END;
        } else {
            data += port;
        }
        PAK_REQUEST(data)->addressHigh = address >> 3;
        PAK_REQUEST(data)->addressLow = (address << 5) | pak_address_crc(address);
        copy_memory_blocks(block, PAK_REQUEST(data)->data, PAK_BLOCK_SIZE);
        serial_start_dma(DMA_WRITE, &gPakCommandBuffer);
        crc = pak_page_crc(block);
        receive_message(queue, NULL, BLOCK);
        serial_start_dma(DMA_READ, &gPakCommandBuffer);
        receive_message(queue, NULL, BLOCK);
        result = PAD_ERROR(*PAK_REQUEST(data));
        if (!result) {
            if (crc != PAK_REQUEST(data)->crc) {
                result = pfs_status(queue, port);
                if (result) {
                    break;
                }
                result = PAK_TRANSFER_ERROR;
            }
        } else {
            result = PAK_MISSING;
        }
    } while (result == PAK_TRANSFER_ERROR && retries-- >= 0);
    release_serial_lock();
    return result;
}
