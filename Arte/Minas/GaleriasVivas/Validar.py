"""Verifica registros y originales, sin modificar partidas."""
import sys, re, wave
from pathlib import Path
root=Path(__file__).resolve().parents[3]
sys.path.insert(0,str(root/'Tools'))
from ProbarVersion import validate
saved=root/'Saved'
def check(job, photos=()):
    s=(saved/(job+'.log')).read_text(encoding='utf8',errors='replace')
    assert 'Log file closed' in s,job
    bad=re.findall(r'^.*(?:Fatal error|: Error:|Ensure condition failed|Assertion failed|Failed to load .*SM_GV_|Failed to load .*Audio/Sondeo).*$',s,re.M|re.I)
    assert not bad,bad[:3]
    for name in photos:
        assert (saved/job/'Saved'/'FotosViaje'/(name+'.png')).stat().st_size>20000,name
    return s
for name,duration in [('Barrena',60),('Fractura',5)]:
    with wave.open(str(root/'Arte'/'Sonidos'/'Sondeo'/(name+'.wav')),'rb') as f:
        assert f.getnchannels()==1 and f.getnframes()==duration*f.getframerate()
s=check('GVDrill',['Monitor','Descargas','Fractura','Esquirlas','Roto'])
def instant(event):
    t=re.findall(r'SONDEO '+event+r' ([\d.]+)',s)
    assert len(t)==1,(event,t)
    return float(t[0])
dt=instant('fractura')-instant('inicio')
assert abs(dt-60)<.35,dt
assert instant('audio motor')==60 and instant('audio fractura')==5
print('DRILL_OK',dt)
for job in ['GVBase','GVNew']:
    s=check(job,[f'GV{i}_{step}' for i in (5,8,10) for step in range(3)])
    assert s.count('GALERIA_VIVA ')==(3 if job=='GVNew' else 0)
s=check('GVRuta',['Pozo6'])
for n in [481,1499,741]:assert f'muestras={n} fallos=0' in s
assert abs(float(re.search(r'Pozo6 altura=([\d.-]+)',s)[1])-96)<25
s=check('GVTarde')
assert s.count('TARDIO_QA')==2 and s.count('ok=1')>=2 and 'SONDEO audio' not in s
assert len(re.findall('TARDIO_QA .*ok=1',s))==2
errors=validate('viaje',saved/'GVViaje.log')
assert not errors,errors
print('GV_OK')
