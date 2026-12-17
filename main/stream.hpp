#pragma once
#include <stdint.h>
#include <string.h>
#include "display_config.hpp"

// wait() retires the oldest outstanding transfer in FIFO order.
template<class Submit, class Wait>
void stream240(const uint8_t* src, int width, int height, uint8_t** buffers,int depth, const uint8_t* internalImage, Submit submit, Wait wait) 
{
    const int x0 = (width - DisplayConfig::WIDTH) / 2;

    const int y0 = (height - DisplayConfig::HEIGHT) / 2;

    const int offset =(y0 * width + x0) * DisplayConfig::BYTES_PER_PIXEL;

    src += offset;

    int pending = 0;
    for (int i = 0; i < DisplayConfig::BLOCK_COUNT; ++i) {
        if (pending == depth) { wait(); --pending; }
        int slot = i % depth;
        for (int r = 0; r < DisplayConfig::ROWS_PER_BLOCK; ++r) {
            const int sourceRow = i * DisplayConfig::ROWS_PER_BLOCK + r;

            const uint8_t* source = src + sourceRow * width * DisplayConfig::BYTES_PER_PIXEL;

            uint8_t* destination = buffers[slot] + r * DisplayConfig::BYTES_PER_ROW;

            if constexpr (DisplayConfig::INTERNAL_MEMORY_TEST) {

                const int blockIndex = i % DisplayConfig::TEST_BLOCKS;

                const uint8_t* internalSource = internalImage + blockIndex * DisplayConfig::BLOCK_SIZE + r * DisplayConfig::BYTES_PER_ROW;

                memcpy(destination, internalSource, DisplayConfig::BYTES_PER_ROW);

            } else if constexpr (DisplayConfig::SYNTHETIC_IMAGE) {

                memset(destination, 0xFF, DisplayConfig::BYTES_PER_ROW);

            } else {

                memcpy(destination, source,DisplayConfig::BYTES_PER_ROW);
            }
        }
        submit(slot);
        ++pending;
    }
    while (pending > 0) { wait(); --pending; }
}
