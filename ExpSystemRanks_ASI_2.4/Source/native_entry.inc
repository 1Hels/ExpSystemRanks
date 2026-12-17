/* Known original entry head plus masked discovery tail. This is a conservative
   admission check, not a proof of arbitrary detours or a complete function ABI. */
static const unsigned char native_0_bytes[]={0x41,0x57,0x41,0x56,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xEC,0x30,0x08,0x00,0x00,0x48,0x89,0xD6,0x48,0x89,0xCF,0x48,0x8B,0x05,0,0,0,0,0x48,0x31,0xE0,0x48,0x89,0x84,0x24,0x28,0x08,0x00,0x00,0x83,0x79,0x04,0x00,0x0F,0x85,0,0,0,0,0x8B,0x3F,0x80,0x3D,0,0,0,0,0x00,0x0F,0x84,0,0,0,0,0x89,0xF8,0xC1,0xE8,0x10,0x48,0x8D,0x0D,0,0,0,0,0x48,0x8B};
static const unsigned char native_0_mask[]={1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,1,1,1,1,0,0,0,0,1,1,1,0,0,0,0,1,1,1,1,1,1,1,1,0,0,0,0,1,1};
static const unsigned char native_1_bytes[]={0x55,0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x53,0x48,0x81,0xEC,0x18,0x02,0x00,0x00,0x48,0x8D,0xAC,0x24,0x80,0x00,0x00,0x00,0x0F,0x29,0xB5,0x80,0x01,0x00,0x00,0x4D,0x89,0xC5,0x48,0x89,0xD3,0x49,0x89,0xCF,0x48,0x8B,0x05,0,0,0,0,0x48,0x31,0xE8,0x48,0x89,0x85,0x78,0x01,0x00,0x00,0x8B,0x41,0x0C,0x39,0x05,0,0,0,0,0x0F,0x8E,0,0,0,0,0x0F,0xB7,0xC8,0x48,0x8B};
static const unsigned char native_1_mask[]={1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,1,1,0,0,0,0,1,1,1,1,1};
static U native_u32(const unsigned char *p){return (U)p[0]|((U)p[1]<<8)|((U)p[2]<<16)|((U)p[3]<<24);}
static U native_u64(const unsigned char *p){U v=0;for(int i=7;i>=0;i--)v=(v<<8)|p[i];return v;}
static int native_bytes_match(const unsigned char *b,const unsigned char *e,const unsigned char *m,unsigned n){
 for(unsigned i=0;i<n;i++)if(m[i]&&b[i]!=e[i])return 0;
 return 1;
}
/* Other loaders (notably UE4SS with HookUObjectProcessEvent) detour the first
   <=16 prologue bytes of UObject::ProcessEvent. The original signature from
   byte 16 onward must stay intact, and the replacement prologue must be a
   recognized transfer to executable memory (fail closed otherwise). */
static int native_process_hook_ready(U off,const unsigned char *b,unsigned n){
 if(n<16)return 0;
 if(n>sizeof(native_1_mask))n=sizeof(native_1_mask);
 for(unsigned i=16;i<n;i++)if(native_1_mask[i]&&b[i]!=native_1_bytes[i])return 0;
 long long base=(long long)(image+off);U target=0;
 if(b[0]==0xE9)target=(U)(base+5+(long long)(int)native_u32(b+1));
 else if(b[0]==0xEB)target=(U)(base+2+(long long)(signed char)b[1]);
 else if(b[0]==0xFF&&b[1]==0x25){
  U at=(U)(base+6+(long long)(int)native_u32(b+2));
  if(!rd(at,&target,8))return 0;
 }else if(b[0]==0x48&&(b[1]==0xB8||b[1]==0xB9||b[1]==0xBA)&&b[10]==0xFF&&
     ((b[1]==0xB8&&b[11]==0xE0)||(b[1]==0xB9&&b[11]==0xE1)||(b[1]==0xBA&&b[11]==0xE2))){
  target=native_u64(b+2);
 }else return 0;
 if(!target||target==image+off||!code_page(target))return 0;
 return 1;
}
static int native_entry_ready(int process){
 if(!profile||!layout_profile||!ed_reference_matches(profile,layout_profile))return 0;
 const unsigned char *expected=process?native_1_bytes:native_0_bytes,*mask=process?native_1_mask:native_0_mask;
 unsigned n=process?sizeof(native_1_bytes):sizeof(native_0_bytes);
 U off=process?profile->process:profile->fname;
 unsigned char b[96];
 if(off<0x1000||off>=profile->size||n>profile->size-off||!code_page(image+off)||!code_page(image+off+n-1)||!rd(image+off,b,n))return 0;
 if(native_bytes_match(b,expected,mask,n))return 1;
 return process&&native_process_hook_ready(off,b,n);
}
static int native_process_call(U o,U f,void *args){
 if(!o||!f||!native_entry_ready(1))return 0;
 ((void(*)(U,U,void*))(image+profile->process))(o,f,args);return 1;
}
