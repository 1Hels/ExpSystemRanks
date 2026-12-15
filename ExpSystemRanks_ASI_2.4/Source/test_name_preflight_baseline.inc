static int name(U id,char*out){FString f={0,0,0}; W buf[256]; U alloc=q(image+profile->gmalloc), vt=q(alloc), fre=q(vt+0x48); if(!names_ok||!alloc||!vt||!executable(fre)||!code_page(fre)||!native_entry_ready(0))return 0; int ok=0;
__try { ((void(*)(const U*,FString*))(image+profile->fname))(&id,&f);
if(f.data && f.num>0 && f.num<=256 && f.cap>=f.num && f.cap<65536 && rd((U)f.data,buf,(U)f.num*2) && buf[f.num-1]==0){int i;for(i=0;i<f.num-1;i++)out[i]=(buf[i]>=32&&buf[i]<127)?(char)buf[i]:'?';out[i]=0;ok=1;}
if(f.data){if(f.cap<=0||f.cap>=65536||f.num<0||f.num>f.cap||q(image+profile->gmalloc)!=alloc||q(alloc)!=vt||q(vt+0x48)!=fre||!code_page(fre)){str("FName ownership uncertain; further name calls disabled\r\n");names_ok=0;return 0;}((void(*)(void*,void*))fre)((void*)alloc,f.data);}
} __except(1) {str("FName exception; disabling further engine calls\r\n");names_ok=0;return 0;}return ok;}
