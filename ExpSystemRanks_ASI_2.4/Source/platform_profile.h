/* Exact supported PE identity; 0 means unrecognized.
   1 = GOG, 2 = Steam (2.1.0 and 2.1.1 builds). */
static int dcr_profile(unsigned size,unsigned stamp,unsigned checksum){
 if(size==0xb972000u && stamp==0x669e7755u && checksum==0xa6ccd68u)return 1;
 if(size==0xb954000u && stamp==0x2b1aeebfu && checksum==0xa6b31eeu)return 2;
 if(size==0xb95c000u && stamp==0xb3c6c8b4u && checksum==0xa6b1690u)return 2;
 return 0;
}
