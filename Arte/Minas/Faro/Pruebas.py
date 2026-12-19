"""Ejecutar con Python 3 desde cualquier carpeta. Compara los registros indicados en LEEME.md."""
import re
import sys
from pathlib import Path

def revisar(archivo):
    s=Path(archivo).read_text(encoding='utf8',errors='replace')
    assert 'LogExit: Exiting.' in s, archivo
    for fallo in ('Fatal error','Error:', 'Ensure condition failed', 'ok=0', 'VETA9 falta FO'):
        assert fallo not in s, (archivo,fallo)
    assert ('VETA9 FARO piezas=12' in s)==('-FaroOriginal' not in s),archivo
    if '-PruebaOperaciones' in s:
        assert s.count('ASCENSOR_QA uso=1')==2
        assert re.findall(r'VIAJE_QA piso=(\d+).*ok=1',s)==['3620','0']
        assert list(map(int,re.findall(r'PUENTE_QA tramo=(\d+).*ok=1',s)))==list(range(10))
        print('OPERACIONES_OK',archivo)
    elif '-PruebaSondeo' in s:
        inicio=float(re.search(r'SONDEO inicio ([\d.]+)',s)[1])
        fin=float(re.search(r'SONDEO fractura ([\d.]+)',s)[1])
        assert abs(fin-inicio-60)<.04
        assert all('FOTO_VIAJE '+f in s for f in ('Consola','Monitor','Roto'))
        print('SONDEO_OK',archivo,round(fin-inicio,3))
    elif '-FotosFaro' in s:
        fotos=list(map(int,re.findall(r'FOTO_VIAJE Faro(\d+)',s)))
        assert fotos==([] if '-MedirFaro' in s else list(range(12)))
        print('FARO_OK',archivo,len(fotos))
    else:raise ValueError('Falta la prueba de Faro en '+archivo)

if __name__=='__main__':
    if len(sys.argv)==1:sys.exit('Uso: python Pruebas.py archivo.log [otro.log ...]')
    for registro in sys.argv[1:]:
        revisar(registro)
