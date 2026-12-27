"""python SonarBlink.py. Escribe Archer_Blink_0..2 y Archer_BlinkListo_0..2 en Arte/Sonidos/Archer. Todo sintetizado, sin muestras externas."""
import wave
from pathlib import Path
import numpy as np
R = 48000
D = Path(__file__).resolve().parents[2]/'Sonidos'/'Archer'


def ruido(rng, n, f, ancho):
    h = np.fft.rfftfreq(n, 1/R)
    y = np.fft.irfft(np.fft.rfft(rng.standard_normal(n))*np.exp(-.5*((h-f)/ancho)**2), n)
    return y/y.std()


def tono(t, f0, f1, tau):
    return np.sin(2*np.pi*np.cumsum(f1+(f0-f1)*np.exp(-t/tau))/R)


def env(t, ini, sube, baja):
    u = np.maximum(0, t-ini)
    return (1-np.exp(-u/sube))*np.exp(-u/baja)*(t >= ini)


def guarda(nombre, y, pico):
    y = np.tanh(y/abs(y).max()*1.5)
    y *= pico/abs(y).max()
    y[-960:] *= np.linspace(1, 0, 960)
    with wave.open(str(D/(nombre+'.wav')), 'wb') as w:
        w.setparams((1, 2, R, 0, 'NONE', ''))
        w.writeframes((y*32767).astype('<i2').tobytes())


for i in range(3):
    rng = np.random.default_rng(910+i)
    k = [1, .95, 1.06][i]
    t = np.arange(int(.52*R))/R
    # Se rasga (aire que se cierra), hueco grave y salida con brillo.
    y = .5*ruido(rng, len(t), 2300*k, 1300)*np.minimum(1, t/.05)**2*np.exp(-np.maximum(0, t-.05)/.014)
    y += .95*tono(t, 240*k, 41, .05)*env(t, .052, .002, .11)
    y += .34*ruido(rng, len(t), 760*k, 420)*env(t, .055, .004, .085)
    y += .16*tono(t, 1900*k, 640*k, .06)*env(t, .06, .006, .10)
    y += .10*ruido(rng, len(t), 5200, 1700)*env(t, .07, .01, .13)
    guarda(f'Archer_Blink_{i}', y, .8)
    t = np.arange(int(.36*R))/R
    y = .5*tono(t, 330*k, 660*k, .07)*env(t, 0, .03, .09)+.3*tono(t, 990*k, 990*k, 1)*env(t, .07, .006, .09)
    y += .10*ruido(rng, len(t), 3000, 1400)*env(t, 0, .06, .05)
    guarda(f'Archer_BlinkListo_{i}', y, .55)
print('BLINK_WAV_OK')
