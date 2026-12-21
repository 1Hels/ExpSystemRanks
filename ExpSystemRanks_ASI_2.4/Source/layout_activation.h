/* Known vectors preserve the tested runtime path. Unknown vectors activate
   via the validated dynamic path after read-only ABI preflight succeeds unless
   explicitly disabled; structural ABI checks still gate every subsystem. */
static inline int layout_activation(int known){return known!=0;}
static int layout_dynamic_activation(int allow_unknown,int preflight){return allow_unknown&&preflight;}
static const unsigned char layout_fname_head[]={0x41,0x57,0x41,0x56,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0x30,0x08,0x00};
static const unsigned char layout_process_head[]={0x55,0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x53,0x48,0x81,0xec,0x18};
static int layout_fname_head_ok(const unsigned char*f){
 for(unsigned i=0;i<sizeof(layout_fname_head);i++)if(f[i]!=layout_fname_head[i])return 0;
 return 1;
}
static int layout_heads(const unsigned char*f,const unsigned char*p){
 if(!layout_fname_head_ok(f))return 0;
 for(unsigned i=0;i<sizeof(layout_process_head);i++)if(p[i]!=layout_process_head[i])return 0;
 return 1;
}
