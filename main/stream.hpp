#pragma once
#include <stdint.h>
#include <string.h>

// wait() retires the oldest outstanding transfer in FIFO order.
template<class Submit, class Wait>
void stream240(const uint8_t* src, int width, int height, uint8_t** buffers,
               int depth, Submit submit, Wait wait) {
    src += ((height-240)/2*width + (width-240)/2)*2;
    int pending = 0;
    for (int i=0; i<15; ++i) {
        if (pending == depth) { wait(); --pending; }
        int slot = i % depth;
        for (int r=0; r<16; ++r)
            memcpy(buffers[slot]+480*r, src+(16*i+r)*width*2, 480);
        submit(slot);
        ++pending;
    }
    while (pending > 0) { wait(); --pending; }
}
