/* Unknown executable activation is deliberately opt-in. The known
   profiles remain regression references, not an address source. */
static int layout_activation(int known,int preflight,int allow_unknown){
 if(known)return 1;
 return preflight&&allow_unknown;
}
static const unsigned char layout_fname_head[]={0x41,0x57,0x41,0x56,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xec,0x30,0x08,0x00};
static const unsigned char layout_process_head[]={0x55,0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x53,0x48,0x81,0xec,0x18};
static int layout_heads(const unsigned char*f,const unsigned char*p){
 for(unsigned i=0;i<sizeof(layout_fname_head);i++)if(f[i]!=layout_fname_head[i]||p[i]!=layout_process_head[i])return 0;
 return 1;
}
