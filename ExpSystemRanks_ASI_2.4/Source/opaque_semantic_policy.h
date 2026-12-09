/* Observed sequence: LEA r8,[rsi+field]; MOV rcx,[rdi+28];
   LEA rdx,[rip+static]; CALL rel32. Field and RIP displacements vary.
   Candidate only: does not prove ownership or meaning. */
static int opaque_semantic_match(const unsigned char *b,unsigned n){
 return n>=23&&b[0]==0x4c&&b[1]==0x8d&&b[2]==0x86&&
 b[7]==0x48&&b[8]==0x8b&&b[9]==0x4f&&b[10]==0x28&&
 b[11]==0x48&&b[12]==0x8d&&b[13]==0x15&&b[18]==0xe8;
}
static unsigned opaque_semantic_u32(const unsigned char*b){
 return (unsigned)b[0]|((unsigned)b[1]<<8)|((unsigned)b[2]<<16)|((unsigned)b[3]<<24);
}
static int opaque_semantic_target(unsigned at,unsigned end,unsigned disp,unsigned size,unsigned*out){
 long long t=(long long)at+end+(int)disp;
 if(t<0x1000||t>=size)return 0;
 *out=(unsigned)t;return 1;
}
