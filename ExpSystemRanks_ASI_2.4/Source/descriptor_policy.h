/* Observed 20-byte descriptors. First dword is an unresolved token,
   not assumed to be a FName or SID. Only validate the observed shape. */
static int descriptor20(const unsigned char*b,unsigned n,unsigned*id){
 if(n<20)return 0;
 if(b[4]||b[5]||b[6]||b[7]||b[8]||b[9]||b[10]||b[11])return 0;
 if(b[12]!=255||b[13]!=255||b[14]!=255||b[15]!=255||b[16]!=2||b[17]||b[18]||b[19])return 0;
 *id=(unsigned)b[0]|((unsigned)b[1]<<8)|((unsigned)b[2]<<16)|((unsigned)b[3]<<24);
 return *id!=0;
}
