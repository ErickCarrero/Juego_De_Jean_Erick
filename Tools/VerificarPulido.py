"""Ejecutar con Python 3 y los logs de las pruebas como argumentos."""
from collections import Counter
from pathlib import Path
import re
import sys


def revisar(ruta):
    raw = ruta.read_bytes()
    texto = raw.decode('utf-16' if raw.startswith(b'\xff\xfe') else 'utf-8',errors='replace')
    assert not re.search(r'Fatal error:|Ensure condition failed:|Log\w+: Error:', texto), ruta
    eventos = re.findall(r'SONIDO_JE evento=(\S+) toma=(\d+) fuente=(\S+) cuadro=(\d+)',texto)
    ultimo = {}
    dobles = Counter()
    for evento,toma,fuente,cuadro in eventos:
        assert ultimo.get(evento)!=toma, (evento,cuadro,'variación repetida')
        ultimo[evento]=toma
        dobles[evento,fuente,cuadro]+=1
    cuenta = Counter(e for e,t,f,c in eventos)
    print(ruta.name, len(eventos),'eventos',len(cuenta),'tipos',dict(cuenta))
    posibles = [k for k,v in dobles.items() if v>1]
    print('Coincidencias de evento, fuente y cuadro',posibles[:10])
    if 'PULIDO_FIN' in texto:
        assert texto.count('PULIDO_REVIVIR')==12 and texto.count(' ok=1')>=12
        assert 'PULIDO_SALIDA tiempo=0.000' in texto and 'PULIDO_MENU tiempo=0.000' in texto
        assert cuenta['Jugador_Revivir']==cuenta['Jugador_Morir']==12
    elif 'PRUEBA_ARCHER_FIN' in texto:
        assert 'PULIDO_NODACHI universal=1' in texto
        assert cuenta['Archer_Soltar']==texto.count('UMBRAL disparo')==cuenta['Archer_Vuelo']>0
    elif 'COMBATE_PRUEBA_FIN' in texto:
        assert cuenta['Filo_AbrirCorte'] and cuenta['Filo_Ligero']
    elif 'PRUEBA_FIN' in texto:
        assert cuenta['Jugador_Morir']==cuenta['Jugador_Revivir']==1
        assert any(e.startswith('Pies_') for e in cuenta)
    else:
        assert 'INTERFAZ_FIN' in texto
    return not posibles


if __name__=='__main__':
    assert len(sys.argv)>1, 'Indica los logs'
    resultados=[revisar(Path(p)) for p in sys.argv[1:]]
    sys.exit(0 if all(resultados) else 1)
