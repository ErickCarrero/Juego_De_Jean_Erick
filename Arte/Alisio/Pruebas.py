"""Revisar logs de una tanda de Alisio en Unreal. Indicar uno o más archivos de registro."""
from pathlib import Path
import sys,re

def revisar(f):
    s=Path(f).read_text(encoding='utf8',errors='replace')
    for mal in ['Error:', 'Fatal error', 'Ensure condition failed','missing usage flag','Failed to compile Material']:
        assert mal not in s,(f,mal)
    assert 'LogExit: Exiting.' in s,f
    if '-ExecutePythonScript=' in s:
        assert 'ALISIO_IMPORT_OK' in s and len(set(re.findall(r'ALISIO_LOD1 (\w+)',s)))==8,f
        print('ALISIO_IMPORTACION_REVISADA',f)
        return
    if '-RedQA' in s:
        assert 'ALISIO_NAVE piezas=10' in s and 'ALISIO_ATRAQUE' in s,f
        final='saldos=20,10 aportes=240,60 bodega=1 valor=35'
        if '-ReanudarQA' in s:
            assert 'REANUDAR_QA '+final+' estado=0' in s,f
            print('ALISIO_REANUDAR_OK',f)
            return
        assert '-RedEconomiaQA' in s and '-GuardarQA' in s,f
        assert 'CUOTA_QA '+final in s,f
        if '?listen' in s:
            assert 'PUERTO_ESPERA bloqueo=1' in s and 'PUERTO_RAMPA_QA acceso=1' in s,f
            assert re.findall(r'PUERTO_ATRAQUE puerto=(\d+)',s)==['1','0'],f
            for arquero in (0,1):
                pasos=re.findall(rf'PUERTO_PASO archer={arquero} desde=(\d+) zona=(\d+)',s)
                assert pasos==[('0','1'),('1','2'),('2','1'),('1','0')],(f,arquero,pasos)
            print('ALISIO_IDA_VUELTA_DUO_OK',f)
        else:
            assert 'PUERTO_QA fase=18' in s,f
            print('ALISIO_INVITADO_OK',f)
        return
    assert '-FotosViaje' in s and 'FOTOS_VIAJE despegar=1' in s,f
    assert 'FOTOS_VIAJE llegada mundo=1' in s,f
    antes='-AlisioOriginal' in s
    for clave,n in [('ALISIO_NAVE piezas=10',2),('ALISIO_SALTO estelas=170',1),('ALISIO_ATRAQUE',1)]:
        assert s.count(clave)==(0 if antes else n),(f,clave)
    if '-FotosAlisio' in s:
        vistas=list(map(int,re.findall(r'ALISIO_QA vista=(\d+) acceso=1',s)))
        assert vistas==list(range(12)),(f,vistas)
        assert 'ALISIO_RETORNO dentro=1' in s,f
        if '-MedirAlisio' in s:
            assert 'FOTO_VIAJE ' not in s,f
        else:
            assert s.count('FOTO_VIAJE ')==20 and 'FOTO_VIAJE AlisioEmbarque' in s,f
        print('ALISIO_EMBARQUE_OK',f,len(vistas))
    else:
        for clave in ['FOTOS_VIAJE volver=1','FOTOS_VIAJE vuelta mundo=0','FOTOS_VIAJE_FIN mundo=0','FOTO_VIAJE 19_tienda']:
            assert clave in s,(f,clave)
        assert int(re.search(r'FOTOS_VIAJE plataforma z_jugador=(-?\d+)',s)[1]) < -400,f
        print('ALISIO_VIAJE_OK',f,s.count('FOTO_VIAJE '))
if __name__=='__main__':
    if not sys.argv[1:]:sys.exit('Uso: python Pruebas.py archivo.log [otro.log ...]')
    for archivo in sys.argv[1:]:
        revisar(archivo)
