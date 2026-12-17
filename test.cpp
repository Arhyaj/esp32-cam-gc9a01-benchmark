#include "main/stream.hpp"
#include <cassert>
#include <deque>
#include <vector>
int main(){
    std::vector<uint8_t> frame(320*240*2);
    for(size_t i=0;i<frame.size();++i) frame[i]=(i*17+i/251)%256;
    uint8_t a[7680],b[7680];
    uint8_t* buffers[]={a,b};
    for(int depth:{1,2}){
        std::deque<int> q;
        int row=0;
        stream240(frame.data(),320,240,buffers,depth,[&](int i){
            for(int j:q) assert(i!=j);
            q.push_back(i);
            assert(int(q.size())<=depth);
        },[&](){
            assert(!q.empty());
            for(int r=0;r<16;r++,row++)
                assert(!memcmp(buffers[q.front()]+480*r,frame.data()+640*row+80,480));
            q.pop_front();
        });
        assert(row==240 && q.empty());
    }
}
