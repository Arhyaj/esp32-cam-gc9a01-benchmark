#include "main/stream.hpp"
#include <cassert>
#include <deque>
#include <vector>
#include "display_config.hpp"
#include <cstdio>

static void checkFrame(int width){
    std::vector<uint8_t> frame(width*240*2);
    for(size_t i=0;i<frame.size();++i) frame[i]=(i*17+i/251)%256;
    uint8_t a[DisplayConfig::BLOCK_SIZE];
    uint8_t b[DisplayConfig::BLOCK_SIZE];
    uint8_t* buffers[]={a,b};
    for(int depth:{1,2}){
        std::deque<int> q;
        int row=0;
        stream240(frame.data(),width,240,buffers,depth,nullptr,[&](int i){
            for(int j:q) assert(i!=j);
            q.push_back(i);
            assert(int(q.size())<=depth);
        },[&](){
            assert(!q.empty());
            for (int r = 0;r < DisplayConfig::ROWS_PER_BLOCK; ++r, ++row) {

                assert(row < 240);

                const uint8_t* actual = buffers[q.front()] + DisplayConfig::BYTES_PER_ROW * r;

                const uint8_t* expected = frame.data() + 2 * width * row + (width - 240);

                assert(memcmp(actual, expected, 480) == 0);
            }
            q.pop_front();
        });
        assert(row==240 && q.empty());
        printf("PASS | Depth: %d | Rows: %d | Block: %d bytes | Blocks: %d\n",
        depth,
        DisplayConfig::ROWS_PER_BLOCK,
        DisplayConfig::BLOCK_SIZE,
        DisplayConfig::BLOCK_COUNT);
    }
}

int main() {
    checkFrame(240);
    checkFrame(320);
}
