# Audio original de Bioprospectores

Los 261 archivos del banco Pulido se generaron mediante síntesis local en `Tools/GenerarPulido.py`. Usan osciladores, ruido filtrado, resonancias y envolventes. No contienen grabaciones, música ni muestras externas. No requieren atribución de bibliotecas de audio de terceros.

Se incluyen tres tomas por evento, en mono PCM de 16 bits a 32 kHz. Los grupos son Acechador, Archer, Cabina, Filo, Fundidor, Jugador, Mercado, Objetos, Pies, Polilla y UI. Esta nota solo cubre esos grupos. Combate y Nave son anteriores.

## Música de Veta-9

Los ocho temas MUS_ de Arte/Sonidos/Musica son composiciones originales sintetizadas localmente con Tools/ComponerVeta.py, sin grabaciones ni muestras externas. Tools/ImportarMusicaVeta.py importa los WAV a /Game/Audio/Musica y los asigna a SC_Musica. Los temas de exploración y derrota se llaman MUS_Mina y MUS_Derrota.

## Ambientes de exploración

Los cinco AMB_ de Entornos son síntesis original de Tools/CrearEntornos.py (Python y NumPy), sin grabaciones ni bibliotecas de muestras. Cada archivo contiene 42 s estéreo PCM a 24 kHz, con ruido filtrado periódico y reflexiones calculadas por canal. Tools/ImportarEntornos.py los importa en Unreal como bucles de SC_Ambiente. La música se controla aparte con SC_Musica. Las antiguas tomas Fondo_Gruta no se reproducen en exploración.

## Saldo Final

Los archivos de Arte/Sonidos/Saldo (voces, pasos, golpes, alarma, AMB_Saldo y MUS_Saldo) son síntesis original de Arte/SaldoFinal/sonidos.py con Python y NumPy, sin grabaciones ni muestras externas.
