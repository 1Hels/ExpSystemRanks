static int decode_campaign(const U8 *packed, U32 sz, U8 *decoded) {
 if(sz<12||sz>64u*1024u*1024u)return fail("save_size");
 U32 raw=u32(packed);if(raw<11||raw>52u*1024u*1024u)return fail("raw_size");
 if(crc(packed,sz-4)!=u32(packed+sz-4))return fail("crc_mismatch_retry");
 if(packed[4]!=0x8c||packed[5]!=6)return fail("unsupported_kraken_header");
 /* Original four-byte length and four-byte CRC are not part of the OOZ stream. */
 if(!DCR_DecodeOoz(packed+4,sz-8,decoded,raw))return fail("ooz_decode_failed");
 return parse(decoded,raw);
}
