import os,sys,subprocess,ctypes,json
from pathlib import Path
ctypes.windll.kernel32.SetErrorMode(0x8003)
base=Path(__file__).parent
wd=base/'oracle'
env=os.environ.copy()
env['DOGSC_SWIFT_TEST_DIR']=str(wd)
env['PATH']=str(base/'swift/sdk')+';'+str(Path('work/qt/6.10.3/msvc2022_64/bin').resolve())+';'+env['PATH']
env['PATH']=str(Path('work/bin64').resolve())+';'+env['PATH']
windows='dogsc_interchange_tests.exe'
def run(*args):
 res=subprocess.run(['rtk','proxy',*args],env=env,cwd=wd,capture_output=True)
 text=(res.stdout+res.stderr).decode('utf8',errors='ignore')
 print('\n'.join(l for l in text.splitlines() if l.strip() and 'rtk]' not in l and ('PASS' not in l or 'swiftInterchange' in l))[:1900],flush=True)
 if res.returncode:sys.exit(res.returncode)
def win(step):
 env['DOGSC_SWIFT_TEST_STEP']=step
 run(windows,*(['swiftInterchange'] if step!='write' else []))
def swift(input,output,edit=False):
 run(wd/'oracle.exe',input,output, *(['--edit'] if edit else []))
def compare(a,b,key=''):
 if type(a)!=type(b) and not (isinstance(a,(int,float)) and isinstance(b,(int,float))):
  print('DIFF',key,type(a),type(b));return
 if isinstance(a,dict):
  for k in sorted(set(a)|set(b)):
   if k not in a or k not in b:print('DIFF',key+'.'+k,str(a.get(k))[:65],str(b.get(k))[:65])
   else:compare(a[k],b[k],key+'.'+k)
 elif isinstance(a,list):
  if len(a)!=len(b):print('SIZE',key,len(a),len(b))
  for i,(j,k) in enumerate(zip(a,b)):compare(j,k,key+'['+str(i)+']')
 elif a!=b and key!='.title':print('DIFF',key,str(a)[:40],str(b)[:40])
if __name__=='__main__':
 win('write')
 swift('windows-write.json','swift-read.json',True)
 win('read')
 swift('windows-read.json','swift-verify.json')
 win('verify')
 a,b=[json.loads((wd/f).read_text('utf8')) for f in ['swift-read.json','swift-verify.json']]
 compare(a,b)
 a['title']=b['title']
 assert a==b,'Swift format values changed during round trip'
 print('Verified Swift decoded values after both edits')

