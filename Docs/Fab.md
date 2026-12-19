# Efectos de Fab en Unreal 5.9

Para reproducir todos los efectos de la versión de prueba, añade desde tu biblioteca de Fab los siguientes paquetes a un proyecto local. Conserva las rutas originales de Content.

- [Stylized Sword Trails](https://www.fab.com/listings/bd2ba790-7266-49f3-bb4f-8049f6797c01) — SwordTrailVFX
- [Free Niagara Pack](https://www.fab.com/listings/cc942f1c-1766-446a-bee2-3baabf95a71e) — FreeNiagaraPack
- [Niagara Examples](https://www.fab.com/listings/0e188eca-4e54-4fb2-a9ed-d8b8a565e600) — NiagaraExamples
- [Free Blood VFX](https://www.fab.com/listings/e91427a9-d3dd-448e-96ce-357a7c233107) — Vefects
- [Basic VFX Pack](https://www.fab.com/listings/75698e52-edfc-4f76-a86c-b4f26fcf5a29) — Basic_VFX

Cierra el editor y ejecuta desde la raíz de este repositorio en PowerShell, sustituyendo la ruta por la del proyecto que tiene los cinco paquetes.

    .\Tools\InstalarFab.ps1 -Origen "D:\Proyectos\CopiaConFab"

El script copia los .uasset locales, omite los mapas de ejemplo y se detiene ante archivos distintos con el mismo nombre. Las carpetas de terceros están excluidas de Git. Los sistemas se configuran en [EfectosFab] en Config/DefaultGame.ini.

Prueba la R de Filo en combate, el foco de Archer, la transición del salto a la entrada al planeta y el viento de arena de Veta-9.
