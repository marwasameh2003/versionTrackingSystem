import csv, os, platform, random, statistics, subprocess, sys
from pathlib import Path
os.chdir(Path(__file__).resolve().parent.parent)
from datetime import datetime
import shutil
if not shutil.which('g++'):
    sys.exit('Install g++ or add it to PATH.')
out = Path('results') / datetime.now().strftime('local_%Y%m%d_%H%M%S_%f')
print('Results:', out, flush=True)
out.mkdir(parents=True)
with (out/'tests.txt').open('w') as log:
    for name in ['full_copy','delta_chain','persistent_tree','differential']:
        print('Testing', name,flush=True)
        binary=out.resolve()/('test_'+name+'.exe')
        subprocess.run(['g++','-std=c++17','-O2','tests/test_'+name+'.cpp','-o',str(binary)],check=True)
        check=subprocess.run([str(binary)],stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
        log.write(name+'\n'+check.stdout)
        binary.unlink()
        if check.returncode:
            sys.exit(check.stdout)
print('Tests passed. Starting benchmarks.',flush=True)
exe = out.resolve() / 'bench.exe'
cmd = ['g++','-O2','-std=c++17','-Wall','-Wextra','benchmarks/benchmark.cpp','-o',str(exe)]
if os.name == 'nt':
    cmd.append('-lpsapi')
    hardware = subprocess.getoutput('powershell -NoProfile -Command "(Get-CimInstance Win32_Processor).Name; (Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory"')
else:
    hardware = subprocess.getoutput("grep -m1 'model name' /proc/cpuinfo; grep MemTotal /proc/meminfo; cat /sys/fs/cgroup/memory.max /sys/fs/cgroup/cpu.max")
(out/'machine.txt').write_text('\n'.join([platform.platform(), hardware,subprocess.getoutput('g++ --version'),' '.join(cmd)]),encoding='utf8')
subprocess.run(cmd,check=True)
exe_path = str(exe)
base=(256,1024,0,0)
sweeps=[[32,256,1024,4096],[256,1024,4096],[0,90],[0,10,50]]
def case(i,x):
    c=list(base)
    c[i]=x
    return tuple(c)
configs=sorted({case(i,x) for i,values in enumerate(sweeps) for x in values})
stores=['Full','Delta','Tree']
jobs=[(c,s,seed) for c in configs for seed in [42,618,2026,7019,9301] for s in stores]
random.Random(618).shuffle(jobs)
fields=['keys','updates','hot_pct','branch_pct','store']
metrics='branches init_ns build_ms update_ns query_ns updates_per_s queries_per_s payload_bytes peak_bytes'.split()
groups={}
with (out/'raw.csv').open('w',newline='') as f:
    writer=csv.writer(f)
    writer.writerow(fields+['seed','order','status']+metrics)
    for order,(c,s,seed) in enumerate(jobs,1):
        if order%15==0: print(order, "/", len(jobs),flush=True)
        key=(*c,s)
        try:
            result=subprocess.run([exe_path,s,*map(str,c),str(seed)],capture_output=True,text=True,timeout=60,check=True)
            values=list(map(float,result.stdout.split(',')))
            if len(values)!=len(metrics): raise ValueError('Invalid output')
            groups.setdefault(key,[]).append(values)
            status='ok'
        except (subprocess.SubprocessError,ValueError) as e:
            status=str(e)+' '+str(getattr(e,'stderr',''))
            values=['']*len(metrics)
        writer.writerow([*key,seed,order,status,*values])
        f.flush()
exe.unlink()
if sum(map(len,groups.values()))!=len(jobs):
    sys.exit('Failed trial. See raw.csv before rerunning.')
summary={}
with (out/'summary.csv').open('w',newline='') as f:
    writer=csv.writer(f)
    writer.writerow(fields+[m+'_'+stat for m in metrics for stat in ['median','min','max']])
    for k,rows in sorted(groups.items()):
        stats=[(statistics.median(v),min(v),max(v)) for v in zip(*rows)]
        summary[k]=dict(zip(metrics,stats))
        writer.writerow([*k,*[x for triple in stats for x in triple]])
print(len(jobs),'validated trials')

import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
for i,title in enumerate(['Key capacity','Updates retained (plus V0)','Hot-write probability (%)','Branch probability (%)']):
    fig,axes=plt.subplots(2,2,figsize=(11,7))
    xs=list(range(len(sweeps[i])))
    for ax,(metric,label) in zip(axes.flat,[('update_ns','Update (ns/op)'),('query_ns','Historical read (ns/op)'),('payload_bytes','Estimated retained payload (bytes)'),('peak_bytes','Peak process RSS (bytes)')]):
        for j,s in enumerate(stores):
            points=[summary[(*case(i,x),s)][metric] for x in sweeps[i]]
            med,lo,hi=zip(*points)
            ax.errorbar([x+(j-1)*.055 for x in xs],med,yerr=[[a-b for a,b in zip(med,lo)],[b-a for a,b in zip(med,hi)]],label=s,color=['#1564a4','#b44910','#008475'][j],marker='os^'[j],capsize=3)
        ax.set_yscale('log')
        ax.set_xticks(xs)
        ax.set_xticklabels(sweeps[i])
        ax.set_title(label,loc='left')
        ax.grid(axis='y',alpha=.25)
    fig.suptitle(title+'   |   Median and range of 5 trials, log y-axis',fontsize=15)
    fig.legend(*axes[0,0].get_legend_handles_labels(),loc='lower center',ncol=3)
    fig.tight_layout(rect=(0,.06,1,.95))
    fig.savefig(out/(fields[i]+'.svg'))
    plt.close(fig)

archive=shutil.make_archive(str(out.resolve()),'zip',out)
print('Saved:',archive)
