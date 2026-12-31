"""Materiales de Saldo Final. nombre: (tinte lineal, rugosidad, metal, suciedad, relieve, textura de color, textura de relieve, escala)"""
S = {
    'Asfalto': ((.62, .64, .7), .72, 0, .3, 1, 'Asfalto', 'Asfalto', 1), 'Terrazo': ((.72, .7, .68), .22, 0, .7, .8, 'Terrazo', 'Terrazo', 1), 'Terrazo2': ((.62, .66, .7), .2, 0, .75, .8, 'Terrazo', 'Terrazo', 1),
    'Baldosa': ((.8, .85, .84), .26, 0, .75, 1, 'Baldosa', 'Baldosa', 1), 'Ajedrez': ((.8, .78, .74), .24, 0, .75, 1, 'Ajedrez', 'Ajedrez', 1), 'Alfombra': ((.3, .12, .2), .95, 0, .6, 1, 'Alfombra', 'Alfombra', 1),
    'Madera': ((.62, .5, .42), .6, 0, .7, 1, 'Madera', 'Madera', 1), 'Techo': ((.62, .62, .6), .9, 0, .5, 1, 'Techo', 'Techo', 1), 'Pared': ((.58, .5, .4), .78, 0, .7, 1, 'Pared', 'Pared', 1),
    'ParedVino': ((.28, .075, .1), .75, 0, .6, 1, 'Pared', 'Pared', 1), 'ParedAzul': ((.09, .19, .26), .75, 0, .6, 1, 'Pared', 'Pared', 1), 'ParedVerde': ((.15, .27, .19), .75, 0, .6, 1, 'Pared', 'Pared', 1),
    'Tabique': ((.5, .36, .28), .8, 0, .6, .8, 'Pared', 'Pared', 1), 'Hormigon': ((.6, .6, .62), .85, 0, .6, 1, 'Hormigon', 'Hormigon', 1), 'Bloque': ((.6, .57, .52), .88, 0, .6, 1, 'Bloque', 'Bloque', 1),
    'Fachada': ((.66, .56, .43), .55, .1, .8, 1, 'Fachada', 'Fachada', .5), 'Chapa': ((.4, .43, .46), .5, .5, .8, 1, 'Chapa', 'Chapa', 1), 'Escalera': ((.8, .8, .8), .45, .5, .7, 1, 'Escalera', 'Escalera', 1),
    'Marquesina': ((.1, .11, .13), .4, .3, .7, .4, 'Fachada', 'Fachada', 1), 'Zocalo': ((.05, .055, .065), .4, .2, .8, .3, None, 'Pared', 1),
    'Rojo': ((.42, .035, .022), .42, 0, .7, .3, None, 'Pared', 1), 'Crema': ((.62, .5, .33), .5, 0, .8, .3, None, 'Pared', 1), 'Mostaza': ((.62, .3, .03), .45, 0, .8, .3, None, 'Pared', 1), 'Teal': ((.035, .22, .22), .42, 0, .7, .3, None, 'Pared', 1),
    'Rosa': ((.6, .16, .2), .45, 0, .6, .3, None, 'Pared', 1), 'Azul': ((.06, .12, .3), .42, 0, .7, .3, None, 'Pared', 1), 'Blanco': ((.7, .69, .64), .5, 0, .8, .3, None, 'Pared', 1), 'Lila': ((.26, .17, .4), .5, 0, .6, .3, None, 'Pared', 1),
    'Metal': ((.5, .51, .52), .34, .9, .8, .2, None, 'Pared', 1), 'Oscuro': ((.035, .037, .045), .5, .2, .7, .3, None, 'Pared', 1), 'Oro': ((.75, .45, .1), .3, .9, .5, .2, None, 'Pared', 1), 'Oxido': ((.22, .09, .035), .9, .2, 1, 1, None, 'Pared', 1),
    'Goma': ((.02, .02, .022), .75, 0, .5, .3, None, 'Pared', 1), 'PinturaBlanca': ((.6, .6, .55), .75, 0, 1, .6, 'Asfalto', 'Asfalto', 1), 'Baranda': ((.05, .16, .17), .12, .3, .5, .1, None, 'Pared', 1), 'Cinta': ((.05, .05, .055), .7, .1, .8, 1, 'Escalera', 'Escalera', 1),
    'Tela': ((.4, .09, .09), .9, 0, .5, 1, 'Tela', 'Tela', 4), 'TelaAzul': ((.09, .15, .28), .9, 0, .5, 1, 'Tela', 'Tela', 4), 'TelaMostaza': ((.52, .27, .05), .9, 0, .5, 1, 'Tela', 'Tela', 4), 'TelaClara': ((.62, .54, .42), .9, 0, .7, 1, 'Tela', 'Tela', 4), 'TelaVerde': ((.1, .25, .17), .9, 0, .5, 1, 'Tela', 'Tela', 4),
    'Hoja': ((.1, .2, .06), .65, 0, .6, .7, 'Hongo', 'Hongo', 1), 'Producto': ((.8, .8, .8), .42, 0, .4, .2, 'Producto', 'Pared', 1), 'Afiches': ((.85, .85, .85), .5, 0, .2, .3, 'AficheES', 'Pared', 1), 'Papel': ((.72, .69, .6), .85, 0, .8, .4, None, 'Pared', 1), 'Carton': ((.42, .27, .14), .85, 0, .7, .4, None, 'Pared', 1),
    'Maniqui': ((.66, .56, .47), .3, 0, .45, .2, None, 'Pared', 1),
    # criaturas: el tinte se cambia en el juego por variante
    'Piel': ((.36, .42, .3), .62, 0, .5, 1, 'Hongo', 'Hongo', 2), 'Ropa': ((.06, .32, .31), .88, 0, .6, 1, 'Tela', 'Tela', 4), 'RopaB': ((.1, .14, .3), .88, 0, .6, 1, 'Tela', 'Tela', 4), 'Pantalon': ((.055, .07, .13), .88, 0, .7, 1, 'Tela', 'Tela', 4),
    'Sombrero': ((.62, .07, .045), .34, 0, .35, .5, 'Hongo', 'Hongo', 1), 'Pecas': ((.78, .68, .52), .7, 0, .3, .8, 'Hongo', 'Hongo', 2), 'Tallo': ((.62, .54, .4), .7, 0, .5, 1, 'Hongo', 'Hongo', 2), 'Zapato': ((.06, .042, .04), .55, 0, .8, .4, None, 'Pared', 1), 'Boca': ((.045, .012, .02), .35, 0, 0, .3, None, 'Pared', 1), 'Diente': ((.72, .62, .4), .4, 0, .5, .3, None, 'Pared', 1),
}
# luminosos: (tinte, fuerza, parpadeo, estática)
L = {'Rotulo': ((1, .55, .22), 3.2, .5, 0), 'Neon': ((1, .06, .04), 5, .35, 0), 'NeonCian': ((.05, .75, .8), 4, .4, 0), 'Tubo': ((.75, .9, 1), 7, 0, 0), 'TuboApagado': ((.5, .55, .55), .05, 0, 0), 'TuboParpadea': ((.75, .9, 1), 7, 1, 0), 'LuzCalida': ((1, .5, .18), 5, 0, 0), 'Pantalla': ((.3, .8, .75), .9, .3, 1),
     'Ojo': ((1, .62, .16), 7, 0, 0), 'OjoRojo': ((1, .09, .03), 9, 0, 0), 'Laminas': ((1, .42, .16), .1, 0, 0), 'Verde': ((.12, 1, .4), 3, 0, 0), 'Espora': ((1, .45, .3), .14, 0, 0), 'Haz': ((1, .85, .6), 6, 0, 0)}
