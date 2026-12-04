/* Original live slot must still point at verified Tick entry. Only the two
 observed Steam jump destinations are supported; no arbitrary hook target. */
static int steam_tick_kind(unsigned long long base,unsigned long long entry,unsigned long long original,const unsigned char*b,int target_executable){
 static const unsigned char expected[32]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0xe8,0x0,0x0,0x0,0xf,0x29,0xbc,0x24,0xd0,0x0,0x0,0x0,0xf,0x29,0xb4,0x24,0xc0};
 if(original!=entry)return 0;
 unsigned i=0;while(i<32&&b[i]==expected[i])i++;if(i==32)return 1;
 if(b[0]!=0xe9||!target_executable)return 0;
 for(i=5;i<32;i++)if(b[i]!=expected[i])return 0;
 unsigned rel=(unsigned)b[1]|((unsigned)b[2]<<8)|((unsigned)b[3]<<16)|((unsigned)b[4]<<24);
 unsigned long long dst=entry+5+(int)rel;
 return (dst==base-0xf02cULL||dst==base-0xf06cULL)?2:0;
}
