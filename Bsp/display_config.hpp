#pragma once

namespace DisplayConfig{
    constexpr int WIDTH = 240;
    constexpr int HEIGHT = 240;
    
    constexpr int BYTES_PER_PIXEL = 2;

    constexpr int ROWS_PER_BLOCK = 4;

    constexpr bool SYNTHETIC_IMAGE = false;

    constexpr bool INTERNAL_MEMORY_TEST = false;

    constexpr int BYTES_PER_ROW = WIDTH * BYTES_PER_PIXEL;

    constexpr int BLOCK_SIZE = BYTES_PER_ROW * ROWS_PER_BLOCK;

    constexpr int BLOCK_COUNT = HEIGHT / ROWS_PER_BLOCK;

    constexpr int TEST_BLOCKS = BLOCK_COUNT;

    constexpr int TEST_BUFFER_SIZE = BLOCK_SIZE * TEST_BLOCKS;

    static_assert(TEST_BLOCKS > 0);

    static_assert(TEST_BLOCKS <= BLOCK_COUNT);

    static_assert(ROWS_PER_BLOCK > 0);

    static_assert(HEIGHT % ROWS_PER_BLOCK == 0, "Invalid block size");
}