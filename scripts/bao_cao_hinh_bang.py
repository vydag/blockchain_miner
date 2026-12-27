#!/usr/bin/env python3
# bao_cao_hinh_bang.py: sinh mọi biểu đồ và bảng số của báo cáo từ các tệp CSV trong results/
# Cách dùng (ở thư mục gốc dự án):  python3 scripts/bao_cao_hinh_bang.py [thu_muc_ra]
# Kết quả: <thu_muc_ra>/hinh/*.pdf và <thu_muc_ra>/bang/*.tex (mặc định: results/bao_cao)
import sys, os
import numpy as np, pandas as pd
import matplotlib; matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.ticker import FixedLocator, NullFormatter, FuncFormatter

R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'results') + os.sep
RA = sys.argv[1] if len(sys.argv) > 1 else R + 'bao_cao'
os.makedirs(RA + '/hinh', exist_ok=True); os.makedirs(RA + '/bang', exist_ok=True)
rd = lambda f: pd.read_csv(R + f)
raw = rd('raw/thuc_nghiem.csv')
sweep = {D: rd(f'raw/quet_D{D}.csv') for D in (5, 6, 7)}
ms = rd('raw/moi_so_luong.csv'); tn = rd('tai_nen/tai_nen.csv')
p1 = rd('phan_cung/p1_doc_lap.csv'); sha = rd('sha256/do_sha256.csv')
nb = {i: rd(f'nhieu_block/block_{i}.csv') for i in range(1, 11)}

plt.rcParams.update({'font.family':'DejaVu Sans','font.size':9,'axes.spines.top':False,'axes.spines.right':False,'axes.grid':True,'grid.alpha':.25,'grid.linewidth':.6,'pdf.fonttype':42,'savefig.transparent':True})
O = RA + '/hinh/'
med=lambda d,c,p,D: d[(d.che_do==c)&(d.so_luong==p)&(d.D==D)&(d.nhom=='B')].t_tinh_s.median()
Ts={D:raw[(raw.che_do=='seq')&(raw.D==D)].t_tinh_s.median() for D in (5,6,7,8)}
col={5:'#2a78d6',6:'#1baf7a',7:'#eda100',8:'#4a3aa7'}; mk={5:'o',6:'s',7:'^',8:'D'}
fig,ax=plt.subplots(1,2,figsize=(6.6,3.0),sharey=True)
for a,c,t in zip(ax,('xenke','lo'),('Xen kẽ tĩnh','Lô động')):
    a.plot([1,16],[1,16],'--',color='#888',lw=1,label='Lý tưởng')
    for D in (5,6,7,8):
        ps=[p for p in (1,2,4,8,12,16) if not np.isnan(med(raw,c,p,D))]
        t_ = lambda p: raw[(raw.che_do==c)&(raw.so_luong==p)&(raw.D==D)&(raw.nhom=='B')].t_tinh_s
        y = [Ts[D]/t_(p).median() for p in ps]
        err = [[y[i]-Ts[D]/t_(p).max() for i,p in enumerate(ps)], [Ts[D]/t_(p).min()-y[i] for i,p in enumerate(ps)]]
        a.errorbar([p+{5:-.27,6:-.09,7:.09,8:.27}[D] for p in ps], y, yerr=err, marker=mk[D], ms=4, lw=1.6 if D<8 else 1.2, elinewidth=.8, capsize=2, color=col[D], label=f'D = {D}')
    a.set_title(t,fontsize=10); a.set_xticks([1,2,4,8,12,16]); a.set_xlabel('Số luồng p'); a.set_ylim(0,16.5); a.set_yticks([0,4,8,12,16])
ax[0].set_ylabel('Speedup (lần)'); ax[0].legend(frameon=False,fontsize=8)
plt.gcf().set_size_inches(plt.gcf().get_size_inches()[0], 3.6); plt.tight_layout(); plt.savefig(O+'speedup.pdf'); plt.close()
# hardware limit: throughput ratios
base=ms[ms.che_do=='seq'].toc_do_hash_s.median()
p=list(range(1,17))
fig,a=plt.subplots(figsize=(6.2,3.0))
a.plot([1,16],[1,16],'--',color='#888',lw=1,label='Lý tưởng')
for c,lab,cl,m in (('xenke','OpenMP, xen kẽ (D = 7)','#2a78d6','o'),('lo','OpenMP, lô động (D = 7)','#1baf7a','s')):
    g_=[ms[(ms.che_do==c)&(ms.so_luong==k)].toc_do_hash_s/base for k in p]; y=[v.median() for v in g_]
    a.errorbar(p,y,yerr=[[m_-v.min() for m_,v in zip(y,g_)],[v.max()-m_ for m_,v in zip(y,g_)]],marker=m,ms=4,lw=1.6,elinewidth=.8,capsize=2,color=cl,label=lab)
g=p1.groupby('n_tien_trinh').tong_hash_s.median()
a.plot(g.index,g/g.iloc[0],marker='X',ms=8,ls='none',color='#e34948',label='Tiến trình độc lập (D = 6)')
a.set_xticks(p); a.set_yticks([0,4,8,12,16]); a.set_xlabel('Số luồng (OpenMP) hoặc số tiến trình'); a.set_ylabel('Tốc độ băm so với 1 luồng (lần)')
a.legend(frameon=False,fontsize=8); plt.tight_layout(); plt.savefig(O+'gioi_han.pdf'); plt.close()
# K/C
fig,ax=plt.subplots(1,2,figsize=(6.6,2.9),sharey=True)
for a,c,xl,t in zip(ax,('xenke','lo'),('K (số lần thử giữa hai lần đọc cờ)','C (số Nonce mỗi lô)'),('Xen kẽ tĩnh','Lô động')):
    for D in (5,6,7):
        md=sweep[D][sweep[D].che_do==c].groupby('tham_so').t_tinh_s.median()
        gr=sweep[D][sweep[D].che_do==c].groupby('tham_so').t_tinh_s
        a.errorbar(md.index,md/md.min(),yerr=[(md-gr.min())/md.min(),(gr.max()-md)/md.min()],marker=mk[D],ms=3.5,lw=1.4,elinewidth=.7,capsize=1.8,color=col[D],label=f'D = {D}')
    a.set_xscale('log'); a.set_yscale('log'); a.set_title(t,fontsize=10); a.set_xlabel(xl,fontsize=8.5)
    a.set_xticks([1,100,10000,1000000]); a.xaxis.set_major_formatter(FuncFormatter(lambda v,_: {1:'1',100:'100',10000:'10⁴',1000000:'10⁶'}.get(v,'')))
    a.axvline(1000 if c=='xenke' else 10000,color='#999',lw=1,ls=':')
ax[0].yaxis.set_major_locator(FixedLocator([1,2,4,8,16])); ax[0].yaxis.set_major_formatter(FuncFormatter(lambda v,_:f'{v:g}')); [a.yaxis.set_minor_formatter(NullFormatter()) for a in ax]
ax[0].set_ylim(.95,18); ax[0].set_ylabel('Thời gian / thời gian nhỏ nhất'); ax[0].legend(frameon=False,fontsize=8)
plt.tight_layout(); plt.savefig(O+'kc.pdf'); plt.close()

O = RA + '/bang/'
def vn(x,d=2): 
    s=f'{x:,.{d}f}'; return s.replace(',','§').replace('.','{,}').replace('§','.')
def vi(x): return f'{int(round(x)):,}'.replace(',','.')
def w(n,s): open(O+n+'.tex','w').write(s)
B=lambda c,D,p: raw[(raw.che_do==c)&(raw.D==D)&(raw.so_luong==p)&(raw.nhom=='B')]
S=lambda D: raw[(raw.che_do=='seq')&(raw.D==D)]
# workload
r=''
for D in (5,6,7,8):
    s=S(D); n=s.so_lan_thu.iloc[0]
    r+=f"{D} & {vi(s.nonce.iloc[0])} & {vi(n)} & {vn(n/16**D)} \\\\\n"
w('khoiluong',r)
# times
r=''
for D in (5,6,7,8):
    cells=[]
    d=3 if D<=6 else 2
    for x in (S(D),B('xenke',D,16),B('lo',D,16)):
        t=x.t_tinh_s; d2=3 if D<=6 else 2 if D==7 else 1
        cells.append(f"{vn(t.median(),d2)} & {vn(t.min(),d2)}--{vn(t.max(),d2)}")
    r+=f"{D} & "+' & '.join(cells)+" \\\\\n"
w('thoigian',r)
# speedup
r=''
for p in (1,2,4,8,12,16):
    cells=[]
    for D in (5,6,7,8):
        for c in ('xenke','lo'):
            x=B(c,D,p)
            if len(x):
                sp=S(D).t_tinh_s.median()/x.t_tinh_s.median(); cells.append(f"{vn(sp)} ({sp/p*100:.0f})")
            else: cells.append('--')
    r+=f"{p} & "+' & '.join(cells)+" \\\\\n"
w('speedup',r)
# phases
r=''
for D in (5,6,7,8):
    first=True
    for lab,x in (('Tuần tự',S(D)),('Xen kẽ',B('xenke',D,16)),('Lô động',B('lo',D,16))):
        tot=(x.t_io_s+x.t_khoi_tao_s+x.t_tinh_s).median()
        ttot=(S(D).t_io_s+S(D).t_khoi_tao_s+S(D).t_tinh_s).median()
        d=3 if D<=6 else 2
        r+=f"{D if first else ''} & {lab} & {vn(x.t_io_s.median()*1000,1)} & {vn(x.t_khoi_tao_s.median()*1000,3)} & {vn(x.t_tinh_s.median(),3)} & {vn(tot,3)} & {vn(ttot/tot,1)} \\\\\n"; first=False
    r+='\\midrule\n' if D<8 else ''
w('phamvi',r)
# hardware
gg=p1.groupby('n_tien_trinh').tong_hash_s; g=gg.median(); base=ms[ms.che_do=='seq'].toc_do_hash_s.median()
r=''
for n in (1,2,4,8,12,16):
    a=ms[(ms.che_do=='xenke')&(ms.so_luong==n)].toc_do_hash_s.median(); b=ms[(ms.che_do=='lo')&(ms.so_luong==n)].toc_do_hash_s.median()
    r+=f"{n} & {vn(g[n]/1e6,1)} & {vn(gg.min()[n]/1e6,1)}--{vn(gg.max()[n]/1e6,1)} & {vn(g[n]/g[1])} & {vn(a/1e6,1)} & {vn(a/base)} & {vn(b/1e6,1)} & {vn(b/base)} \\\\\n"
w('phancung',r)
# load
r=''
for L in (0,8,16):
    for c,lab in (('xenke','Xen kẽ'),('lo','Lô động')):
        x=tn[(tn.so_tai==L)&(tn.che_do==c)]; t=x.t_tinh_s; n=x.so_lan_thu/1e6
        r+=f"{L if c=='xenke' else ''} & {lab} & {vn(t.median())} & {vn(t.min())}--{vn(t.max())} & {vn(t.std()/t.median()*100,1)} & {(vn(n.min(),0)+'--'+vn(n.max(),0)) if round(n.min())!=round(n.max()) else chr(36)+chr(92)+'approx'+chr(36)+' '+vn(n.min(),0)} \\\\\n"
    r+='\\midrule\n' if L<16 else ''
w('tainen',r)
# blocks
r=''; X=[];Y=[]
for i in range(1,11):
    q=nb[i]; g_=lambda c:q[q.che_do==c].t_tinh_s.median(); n=q.so_lan_thu[q.che_do=='seq'].iloc[0]
    X.append(g_('seq')/g_('xenke')); Y.append(g_('seq')/g_('lo'))
    mm=lambda c: f"{vn(g_(c))} ({vn(q[q.che_do==c].t_tinh_s.min())}--{vn(q[q.che_do==c].t_tinh_s.max())})"
    r+=f"T{i} & {vn(n/1e6,1)} & {mm('seq')} & {mm('xenke')} & {mm('lo')} & {vn(X[-1],1)} & {vn(Y[-1],1)} \\\\\n"
w('block',r)
# sha
r=''
for p in (1,2,4,8,16):
    cells=[]
    for c in ('SHA256','EVP','Init_Update_Final'):
        x=sha[(sha.cach==c)&(sha.so_luong==p)]
        cells.append(f"{vn(x.thoi_gian_s.median(),3)} & {vn(x.toc_do_hash_s.median()/1e6,1)}")
    r+=f"{p} & "+' & '.join(cells)+" \\\\\n"
w('sha',r)

# phụ lục: độ phân tán của mọi cấu hình chính
r=''
for D in (5,6,7,8):
    for p in (1,2,4,8,12,16):
        cells=[]
        for c in ('xenke','lo'):
            x=raw[(raw.che_do==c)&(raw.D==D)&(raw.so_luong==p)&(raw.nhom=='B')].t_tinh_s
            if len(x): cells.append(f"{vn(x.median(),3)} & {vn(x.min(),3)}--{vn(x.max(),3)} & {vn(x.std()/x.median()*100,1)}")
        if cells: r+=f"{D} & {p} & "+' & '.join(cells)+" \\\\\n"
    if D<8: r+='\\midrule\n'
w('phantan',r)

# phụ lục: độ phân tán của phép quét 1..16 luồng (D = 7) và phép đo SHA-256
r=''
for p in range(1,17):
    cells=[]
    for c in ('xenke','lo'):
        x=ms[(ms.che_do==c)&(ms.so_luong==p)].t_tinh_s
        cells.append(f"{vn(x.median(),3)} & {vn(x.min(),3)}--{vn(x.max(),3)}")
    r+=f"{p} & "+' & '.join(cells)+" \\\\\n"
w('phantan_ms',r)
r=''
for p in (1,2,4,8,16):
    cells=[]
    for c in ('SHA256','EVP','Init_Update_Final'):
        x=sha[(sha.cach==c)&(sha.so_luong==p)].thoi_gian_s
        cells.append(f"{vn(x.min(),3)}--{vn(x.max(),3)}")
    r+=f"{p} & "+' & '.join(cells)+" \\\\\n"
w('phantan_sha',r)

# phụ lục: phép quét K và C (16 luồng), trung vị và min--max
qs={D:pd.read_csv(f'results/raw/quet_D{D}.csv') for D in (5,6,7)}
for che_do,ten in (('xenke','phantan_k'),('lo','phantan_c')):
    vals=sorted(qs[5][qs[5].che_do==che_do].tham_so.unique())
    r=''
    for v in vals:
        cells=[]
        for D in (5,6,7):
            x=qs[D][(qs[D].che_do==che_do)&(qs[D].tham_so==v)].t_tinh_s
            cells.append(f"{vn(x.median(),3)} & {vn(x.min(),3)}--{vn(x.max(),3)}")
        r+=f"{int(v):,}".replace(',','.')+' & '+' & '.join(cells)+" \\\\\n"
    w(ten,r)

# đào chuỗi 5 block, D = 7 (miner_chain); mốc speedup là xen kẽ 1 luồng
ch=rd('raw/chain.csv'); v0=ch[(ch.che_do=='xenke')&(ch.so_luong==1)].toc_do_hash_s.median()
f1=lambda x,n=1: f'{x:.{n}f}'.replace('.','{,}')
goc=ch[ch.so_luong==1].hash_cuoi.iloc[0]
with open(RA+'/bang/chuoi.tex','w') as f:
    for p_ in (1,2,4,8,12,16):
        o=[str(p_)]
        for c in ('xenke','lo'):
            d=ch[(ch.che_do==c)&(ch.so_luong==p_)]; v=d.toc_do_hash_s.median()
            o+=[f1(v/1e6),f1(v/v0,2),f1(d.t_tinh_s.median()),f1(d.t_tinh_s.min())+'--'+f1(d.t_tinh_s.max()),f'{(d.hash_cuoi!=goc).sum()}/{len(d)}']
        f.write(' & '.join(o)+r' \\'+'\n')
