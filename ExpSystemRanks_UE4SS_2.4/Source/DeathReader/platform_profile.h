/* Exact supported PE identity; 0 means unrecognized. */
static int dcr_profile(unsigned size,unsigned stamp,unsigned checksum){
 if(size==0xb972000u && stamp==0x669e7755u && checksum==0xa6ccd68u)return 1;
 if(size==0xb954000u && stamp==0x2b1aeebfu && checksum==0xa6b31eeu)return 2;
 return 0;
}
