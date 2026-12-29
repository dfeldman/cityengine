import json,subprocess,time,sys,os
d=list(json.load(open('dl/list.json')).items())
for i in sys.argv[1:]:
    f=f'dl/full/{i}.jpg'
    for n in range(6):
        if os.path.exists(f): break
        r=subprocess.run(["curl","-sL","--max-time","120","-A","photo-research-script/0.1","-o",f+'.p',"-w","%{http_code} %header{retry-after}",d[int(i)][1]['url'].split('?')[0]],capture_output=True,text=True).stdout
        if r.startswith('200'): os.rename(f+'.p',f); time.sleep(5); break
        print(i,r,flush=True); time.sleep(max(20,int((r.split()+['0','0'])[1]) if len(r.split())>1 else 0)*(n+1))
