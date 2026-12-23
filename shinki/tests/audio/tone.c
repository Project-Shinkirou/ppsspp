extern int mode(int,int,int),frame(int,int,int,int),reserve(int,int,int),output(int,int,short*),delay(int);
static short wave[1024];
void _start(void) {
  mode(0,480,272);
  frame(0x04000000,512,3,0);
  int ch=reserve(-1,512,0);
  for(int i=0;i<512;i++)wave[2*i]=wave[2*i+1]=(i%128-64)*50;
  for(int k=0;;k++){
    for(int i=0;i<512*272;i++) ((volatile unsigned*)0x04000000)[i]=0xff204060+(k%128);
    if(ch>=0)output(ch,0x8000,wave); else delay(10000);
  }
}
