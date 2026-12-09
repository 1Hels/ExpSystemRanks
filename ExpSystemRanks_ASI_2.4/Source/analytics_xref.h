/* Heuristic x64 byte candidates, NOT an instruction decoder.
   Restrict to REX.W MOV/LEA with base RCX and disp32, no SIB.
   No candidate is ever used for a memory access. */
static int analytics_disp_candidate(const unsigned char *b,unsigned n,unsigned *off){
 if(n<7||(b[0]!=0x48&&b[0]!=0x4c)||(b[1]!=0x8b&&b[1]!=0x8d&&b[1]!=0x89)||(b[2]&0xc7)!=0x81)return 0;
 *off=(unsigned)b[3]|((unsigned)b[4]<<8)|((unsigned)b[5]<<16)|((unsigned)b[6]<<24);
 return 1;
}
