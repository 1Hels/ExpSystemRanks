import ctypes as C
from pathlib import Path
root=Path(__file__).parent
L=C.CDLL('liblua5.4.so.0'); L.luaL_newstate.restype=C.c_void_p
for n,args,rest in [('luaL_openlibs',[C.c_void_p],None),('luaL_loadfilex',[C.c_void_p,C.c_char_p,C.c_char_p],C.c_int),('lua_pcallk',[C.c_void_p,C.c_int,C.c_int,C.c_int,C.c_longlong,C.c_void_p],C.c_int),('lua_tolstring',[C.c_void_p,C.c_int,C.c_void_p],C.c_char_p),('lua_close',[C.c_void_p],None)]:
 f=getattr(L,n);f.argtypes=args;f.restype=rest
for p,execute in [(next(root.glob('Stalker2/**/main.lua')),False),(root/'test_migration.lua',True)]:
 s=L.luaL_newstate();L.luaL_openlibs(s);rc=L.luaL_loadfilex(s,str(p).encode(),None)
 if not rc and execute:rc=L.lua_pcallk(s,0,0,0,0,None)
 if rc:raise RuntimeError(L.lua_tolstring(s,-1,None).decode())
 L.lua_close(s);print(p.name,'OK')
