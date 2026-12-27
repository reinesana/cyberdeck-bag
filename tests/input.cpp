#include "../Cyberdeck/Input.h"
#include <cassert>
#include <string>
using namespace bag;
int main() {
    Editor e;
    for (int i=0;i<2;i++) e.key('4',100+i*110);
    assert(!strcmp(e.text,"H"));
    for (int i=0;i<3;i++) e.key('4',860+i*100);
    e.key('0',1100);
    e.key('1',1200);
    assert(!strcmp(e.text,"HI ."));
    e.key('<',1210);
    e.key('<',1220);
    assert(!strcmp(e.text,"HI"));
    e.clear();
    e.key('2',UINT32_MAX-10);
    e.key('2',30);
    assert(!strcmp(e.text,"B"));
    for (int i=1;i<maxText;i++) e.key('9',i*1000);
    e.key('9',(maxText-1)*1000+20);
    e.key('5',maxText*1000);
    assert(strlen(e.text)==maxText && e.text[maxText-1]=='X');

    HidKeys h;
    std::string events;
    auto push=[&](char ch){ events+=ch; };
    uint8_t frame[]={1,0,0,0x59,0,0,0,0,0};
    h.receive(frame,9,push);
    h.receive(frame,9,push);
    h.receive(frame,3,push);
    frame[3]=0;
    h.receive(frame+1,8,push);
    frame[3]=0x59;
    h.receive(frame+1,8,push);
    frame[3]=0x58;
    h.receive(frame+1,8,push);
    assert(events=="11E");
    assert(usage(0x62)=='0' && usage(0x61)=='9' && usage(0x2a)=='<');
    assert(usage(0x51)=='D' && usage(0x52)=='U' && usage(0x57)=='+');
}
