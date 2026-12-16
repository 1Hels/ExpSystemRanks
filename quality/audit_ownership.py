#!/usr/bin/env python3
"""Conservative source ownership inventory for ESR-010.
Use Clang's actual Windows-target translation unit, not regex guesses.
Direct calls and references to globals/function-local statics are tracked.
Escaped addresses and array decay are conservative possible mutations.
Indirect engine calls/aliasing through raw addresses require separate review.
"""
import json
from pathlib import Path
import subprocess
import sys
from collections import defaultdict

def require_worker_root(functions):
    if "worker_overrun_sample" not in functions:
        raise ValueError("worker_overrun_sample missing; ownership gate cannot run")

if "--self-test" in sys.argv[1:]:
    try:
        require_worker_root({})
    except ValueError:
        pass
    else:
        raise SystemExit("FAIL ownership gate self-test: missing function was accepted")
    require_worker_root({"worker_overrun_sample": {}})
    print("PASS ownership gate self-test: missing worker_overrun_sample rejected")
    sys.exit(0)

root=Path(__file__).resolve().parents[1]
src=root/"ExpSystemRanks_ASI_2.4"/"Source"
if not src.is_dir():
    src=root/"Source"
ast=json.loads(subprocess.check_output([
    "clang","--target=x86_64-pc-windows-msvc","-ffreestanding",
    "-fsyntax-only","-Xclang","-ast-dump=json","probe.c"
],cwd=src))
globals_by_id={}
functions={}
def children(n):
    return n.get("inner",[])
def register(n,owner=None):
    k=n.get("kind")
    if k=="FunctionDecl":
        owner=n.get("name")
        if any(c.get("kind")=="CompoundStmt" for c in children(n)):
            functions[owner]=n
    if k=="VarDecl" and (owner is None or n.get("storageClass")=="static"):
        name=n.get("name")
        if name:
            globals_by_id[n["id"]]=((owner+"::") if owner else "")+name
    for c in children(n):
        register(c,owner)
register(ast)
try:
    require_worker_root(functions)
except ValueError as err:
    print("OWNERSHIP GATE FAIL",err,flush=True)
    sys.exit(1)
edges=defaultdict(set)
refs=defaultdict(lambda:defaultdict(set))
indirect=defaultdict(int)
def descendants(n):
    yield n
    for c in children(n):
        yield from descendants(c)
def scan(n,fn,mode="read"):
    k=n.get("kind")
    cs=children(n)
    if k=="DeclRefExpr":
        d=n.get("referencedDecl",{})
        ident=d.get("id")
        if ident in globals_by_id:
            refs[fn][globals_by_id[ident]].add(mode)
    if k=="CallExpr":
        targets={d.get("referencedDecl",{}).get("name") for d in descendants(cs[0]) if d.get("kind")=="DeclRefExpr" and d.get("referencedDecl",{}).get("kind")=="FunctionDecl"} if cs else set()
        if targets:
            edges[fn].update(t for t in targets if t in functions)
        else:
            indirect[fn]+=1
    if k in ("BinaryOperator","CompoundAssignOperator") and (n.get("opcode")=="=" or k=="CompoundAssignOperator") and cs:
        scan(cs[0],fn,"write")
        for c in cs[1:]:
            scan(c,fn,"read")
        return
    if k=="UnaryOperator" and n.get("opcode") in ("++","--","&"):
        mode="escape" if n.get("opcode")=="&" else "write"
    if k=="ImplicitCastExpr" and n.get("castKind")=="ArrayToPointerDecay" and mode=="read":
        mode="escape"
    for c in cs:
        scan(c,fn,mode)
for fn,n in functions.items():
    for c in children(n):
        if c.get("kind")=="CompoundStmt":
            scan(c,fn)
def closure(roots):
    visited=set()
    todo=list(roots)
    while todo:
        fn=todo.pop()
        assert fn in functions, fn
        if fn in visited:
            continue
        visited.add(fn)
        todo.extend(edges[fn]-visited)
    accesses=defaultdict(lambda:defaultdict(set))
    for fn in visited:
        for var,modes in refs[fn].items():
            for mode in modes:
                accesses[var][mode].add(fn)
    return visited,accesses
worker_roots=["worker_overrun_sample"]
w,wa=closure(worker_roots)
g,ga=closure(["rank_tick"])
shared={}
for var in sorted(wa.keys() & ga.keys()):
    shared[var]={"worker":{k:sorted(v) for k,v in sorted(wa[var].items())},
                 "game":{k:sorted(v) for k,v in sorted(ga[var].items())}}
report={"worker_roots":worker_roots,"worker_functions":sorted(w),
        "game_functions":sorted(g),"shared_globals":shared,
        "worker_indirect_calls":{f:indirect[f] for f in sorted(w) if indirect[f]},
        "game_indirect_calls":{f:indirect[f] for f in sorted(g) if indirect[f]},
        "limitations":"direct call graph only; escaped array addresses conservatively flagged; engine/WinAPI indirect calls and raw address aliasing require separate manual proof"}
out=root/"quality"/"ownership-report.json"
out.write_text(json.dumps(report,indent=2)+"\n")
print(f"OWNERSHIP INVENTORY: worker={len(w)} functions game={len(g)} functions shared={len(shared)}")
for var,m in shared.items():
    print("SHARED",var,"worker="+",".join(m["worker"]),"game="+",".join(m["game"]))
    for side in ("worker","game"):
        for mode,fs in m[side].items():
            if mode!="read":
                print("  ",side,mode,",".join(fs))
print("WORKER INDIRECT",report["worker_indirect_calls"])
print("GAME INDIRECT",report["game_indirect_calls"])

# Regression guard for the narrowly scoped overrun path. Thread-dependent str()
# branches are conservatively merged by this AST analysis; the logger has a
# separate real host producer/consumer test. Nothing else may be written or
# address-escaped by either closure except immutable tables/path and the ticket.
allowed={"game_log_head","game_log_tail","game_log_dropped","game_log_partial","game_log_oversize","game_log_ring","request_ticket","path","locales"}
unexpected={v:m for v,m in shared.items() if v not in allowed and any("write" in modes or "escape" in modes for modes in m.values())}
if unexpected or report["worker_indirect_calls"]:
    print("OWNERSHIP GATE FAIL",unexpected,report["worker_indirect_calls"])
    sys.exit(1)
print("OWNERSHIP GATE PASS: no unreviewed mutable/escaped intersection, no indirect worker calls")
