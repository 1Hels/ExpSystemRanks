/* Conservative diagnostic classifier, not a disassembler.
   Exact leaf accessor: lea rax,[rcx+disp32]; ret. */
static int analytics_leaf(const unsigned char*b,unsigned n,unsigned size,unsigned*off){
 if(n<8||b[0]!=0x48||b[1]!=0x8d||b[2]!=0x81||b[7]!=0xc3)return 0;
 unsigned x=(unsigned)b[3]|((unsigned)b[4]<<8)|((unsigned)b[5]<<16)|((unsigned)b[6]<<24);
 if(x<0x28||x>=size)return 0;
 *off=x;return 1;
}
