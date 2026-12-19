"""QA de Brújula en la compilación Development de Unreal. Pasar las rutas a los .log."""
import re
import sys
from pathlib import Path

def revisar(archivo):
    s=Path(archivo).read_text(encoding='utf8',errors='replace')
    assert 'LogExit: Exiting.' in s, archivo
    for fallo in ('Fatal error','Error:', 'Ensure condition failed', 'missing usage flag', 'Failed to compile Material'):
        assert fallo not in s, (archivo,fallo)
    if '-ExecutePythonScript=' in s:
        assert 'BRUJULA_IMPORT_OK' in s
        assert len(set(re.findall(r'BRUJULA_LOD1 (\w+) ',s)))==11
        print('BRUJULA_IMPORT_REVISADO',archivo)
        return
    assert ('BRUJULA_INSTALADA piezas=13' in s)==('-BrujulaOriginal' not in s),archivo
    if '-FotosBrujula' in s:
        pasos=list(map(int,re.findall(r'BRUJULA_QA vista=(\d+) acceso=1',s)))
        assert pasos==list(range(14)),(archivo,pasos)
        fotos=list(map(int,re.findall(r'FOTO_NAVE Brujula(\d+)',s)))
        assert fotos==([] if '-MedirBrujula' in s else list(range(14)))
        print('BRUJULA_CAMARA_OK',archivo,len(fotos))
    elif '-FotosCarga' in s:
        pruebas=re.findall(r'PRUEBA_CARGA puesto=(-?\d+) acceso=1 guarda=1 retira=1',s)
        assert pruebas==['-1','0','1'],(archivo,pruebas)
        assert len(re.findall('PRUEBA_PILAR .*ok=1',s))==9
        print('BRUJULA_CARGA_OK',archivo,len(pruebas))
    elif '-FotosDistrito' in s:
        assert 'DISTRITO_FOTOS_FIN' in s
        assert s.count('FOTO_NAVE D')==29
        print('BRUJULA_DISTRITO_OK',archivo)
    else:
        assert re.search(r'FOTOS_NAVE_FIN creditos=\d+ instaladas=2 rumbo=\S+',s),archivo
        assert s.count('FOTO_NAVE ')==18
        print('BRUJULA_TERMINAL_OK',archivo)

if __name__=='__main__':
    if len(sys.argv)==1:sys.exit('Uso: python Pruebas.py archivo.log [otro.log ...]')
    for registro in sys.argv[1:]:
        revisar(registro)
