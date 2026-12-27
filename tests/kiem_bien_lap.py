import subprocess,hashlib,sys,collections
b=dict(x.rstrip('\r\n').split('=',1) for x in open(sys.argv[1]) if '=' in x and x[0]!='#'); n=bad=0; d=collections.Counter()
for D in (1,2,3):
    for m,t in (('xenke','1'),('xenke','1000'),('lo','1'),('lo','50')):
        for _ in range(150):
            r=subprocess.run(['./par',sys.argv[1],str(D),'16',m,t],capture_output=True,text=True); f=r.stdout.strip().split(',')
            h=hashlib.sha256(f"{b['timestamp']}|{b['prev_hash']}|{b['data']}|{f[5]}".encode()).hexdigest(); n+=1; bad+= r.returncode!=0 or h!=f[11] or not h.startswith('0'*D); d[D,f[5]]+=1
print('dua ghi ket qua:',n,'sai',bad,'so nonce khac nhau theo D',{D:len([k for k in d if k[0]==D]) for D in (1,2,3)})
