#include "common.h"
#include "sdk/pi.h"

#define DISK_STATUS 0x05000508
#define DISK_CONTROL 0x05000510

void pi_device_worker(void *argument)
{
    DeviceManager *manager = argument;
    DeviceMessage *request = NULL;
    void *access;
    void *event;
    u32 status;
    PiHandle *handle;
    DiskBlock *block;
    DiskTransfer *transfer;
    s32 secondBlock;
    s32 result;

    for (;;) {
        receive_message(manager->commands, (void **)&request, BLOCK);
        handle = request->handle;
        if (handle && handle->type == 2 && handle->transfer.command < 2) {
            handle->transfer.sector = -1;
            transfer = &handle->transfer;
            block = &transfer->blocks[transfer->block];
            if (handle->transfer.mode != 3) {
                block->dram -= block->sectorSize;
            }
            secondBlock = 0;
            if (handle->transfer.mode == 2 && request->handle->transfer.command == 0) {
                secondBlock = 1;
            }
            receive_message(manager->access, &access, BLOCK);
            clear_interrupt_mask(0x100401);
            pi_handle_write_word(request->handle, DISK_CONTROL,
                                 handle->transfer.control | 0x80000000);
        wait_disk:
            receive_message(manager->events, &event, BLOCK);
            handle = request->handle;
            transfer = &handle->transfer;
            block = &transfer->blocks[transfer->block];
            if (block->error == 29) {
                pi_handle_write_word(handle, DISK_CONTROL, handle->transfer.control | 0x10000000);
                pi_handle_write_word(request->handle, DISK_CONTROL, handle->transfer.control);
                pi_handle_read_word(request->handle, DISK_STATUS, &status);
                if (status & 0x02000000) {
                    pi_handle_write_word(request->handle, DISK_CONTROL,
                                         handle->transfer.control | 0x01000000);
                }
                block->error = 4;
                PI_STATUS = 2;
                enable_interrupt_mask(0x100C01);
            }
            send_message(request->reply, request, NO_BLOCK);
            if (secondBlock == 1) {
                secondBlock = 0;
                if (!request->handle->transfer.blocks[0].error) {
                    goto wait_disk;
                }
            }
            send_message(manager->access, NULL, NO_BLOCK);
            if (request->handle->transfer.block == 1) {
                yield_running_thread();
            }
            continue;
        }

        switch (request->type) {
        case DEVICE_READ:
            receive_message(manager->access, &access, BLOCK);
            result = manager->dma(DMA_READ, request->device, request->dram, request->size);
            break;
        case DEVICE_WRITE:
            receive_message(manager->access, &access, BLOCK);
            result = manager->dma(DMA_WRITE, request->device, request->dram, request->size);
            break;
        case DEVICE_HANDLE_READ:
            receive_message(manager->access, &access, BLOCK);
            result = manager->handleDma(request->handle, DMA_READ, request->device,
                                        request->dram, request->size);
            break;
        case DEVICE_HANDLE_WRITE:
            receive_message(manager->access, &access, BLOCK);
            result = manager->handleDma(request->handle, DMA_WRITE, request->device,
                                        request->dram, request->size);
            break;
        case DEVICE_LOOPBACK:
            send_message(request->reply, request, NO_BLOCK);
            /* fall through */
        default:
            result = -1;
        }
        if (result == 0) {
            receive_message(manager->events, &event, BLOCK);
            send_message(request->reply, request, NO_BLOCK);
            send_message(manager->access, NULL, NO_BLOCK);
        }
    }
}
