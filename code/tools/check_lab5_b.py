#!/usr/bin/env python3
"""Run B component tests in a fresh /tmp tree. No source changes in the checkout.

The harness provides fail-fast boundaries for unimplemented A/C interfaces.
It validates fork/COW via real Sv39 translations and S-mode store faults.
It does not validate the full U-mode exec/fork/wait/exit lifecycle.
"""
import os, shutil, subprocess, tempfile
from pathlib import Path
base=Path(__file__).resolve().parent
repo=base.parent
logs=Path(tempfile.mkdtemp(prefix='lab5-b-results-'))
print('Logs:', logs, flush=True)
tmp=Path(tempfile.mkdtemp(prefix='lab5-b-'))
shutil.copytree(repo,tmp/'code',ignore=shutil.ignore_patterns('bin','obj','.git'))
code=tmp/'code'
env=dict(os.environ,PATH='/opt/riscv/riscv64-unknown-elf-toolchain-10.2.0-2020.12.8-x86_64-linux-ubuntu14/bin:/opt/riscv/qemu-4.1.1/bin:/usr/bin:/bin')
def run(args,name,seconds=60):
    r=subprocess.run(args,cwd=code,env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=seconds)
    (logs/name).write_bytes(r.stdout)
    print(name,r.returncode,r.stdout.decode(errors='replace')[-2100:],flush=True)
    return r
run(['make','-j4'],'team-build.log') # Reports current integration dependencies before isolation.
p=code/'kern/process/proc.c';p.write_text(p.read_text()+'\n'+(base/'test_lab5_b.c').read_text())
p=code/'kern/mm/pmm.c';p.write_text(p.read_text()+'\nvoid print_pgdir(void) { panic("A print_pgdir boundary reached"); }\n')
r=run(['make','-j4'],'component-build.log')
if r.returncode: raise SystemExit(r.returncode)
r=run(['timeout','20','qemu-system-riscv64','-machine','virt','-nographic','-bios','default','-device','loader,file=bin/ucore.img,addr=0x80200000'],'component-run.log',25)
assert b'[B ALL COMPONENT TESTS] PASS' in r.stdout and r.returncode == 0
print('Validation tree',tmp,flush=True)
