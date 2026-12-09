/* Heuristic member address references: x64 LEA reg,[reg+disp32].
   No SIB, no RIP-relative, no claims of decoded instruction boundaries. */
static unsigned opaque_member(const unsigned char *b,unsigned n){
 if(n<7||(b[0]&0xf8)!=0x48||b[1]!=0x8d||(b[2]&0xc0)!=0x80||(b[2]&7)==4)return 0;
 return (unsigned)b[3]|((unsigned)b[4]<<8)|((unsigned)b[5]<<16)|((unsigned)b[6]<<24);
}
static unsigned opaque_mask(unsigned off){
 switch(off){case 0x4e0:return 1;case 0x530:return 2;case 0x588:return 4;case 0x5d8:return 8;case 0x698:return 16;case 0x140:return 32;default:return 0;}
}
static int opaque_interesting(unsigned mask){return (mask&5)&&((mask&42)||((mask&5)==5));}
