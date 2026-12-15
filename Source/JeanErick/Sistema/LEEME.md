# Sistema: GAS, daño y progresión

Base común del juego sobre **Gameplay Ability System (GAS)**. Todo es *data-driven*: un objeto nuevo es un
Data Asset en `Content/Datos/`, no código nuevo.

| Archivo | Qué es |
|---|---|
| `AtributosJE` | Atributos: Vida, VidaMax, Regeneracion, Defensa, MultDano, ProbCritico, MultCritico, VelocidadAtaque, VelocidadMov, MultSalto, ReduccionEnfriamiento (+ DanoEntrante como meta-atributo). Replicados. |
| `DanoJE` | `FInfoDanoJE` (un golpe), interfaz `IObjetivoDanoJE` (lo que puede recibir golpes) y `ULibreriaCombateJE` (calcular daño con multiplicador y crítico, aplicarlo y avisar eventos). |
| `DatosJE` | Data Assets: `UDatosReliquiaJE`, `UDatosCartaJE`, `UDatosPasivaJE`, `UDatosHabilidadJE`, `UDatosArmaJE`, `UDatosPersonajeJE`. Rareza, sinergias, restricciones, activaciones. |
| `ComponenteProgresionJE` | La única lógica de objetos: adquirir, quitar, apilar copias, sinergias, activaciones por evento y elegir al azar por rareza. |
| `EtiquetasJE` | Gameplay Tags nativas: `Evento.*`, `Ataque.*`, `Personaje.*`, `Estado.*`, `Elemento.*`. |

## Crear una reliquia (ejemplo: +15% de daño)

1. Content Browser > carpeta `Content/Datos/Reliquias` (créala si no está).
2. Clic derecho > Miscellaneous > Data Asset > `DatosReliquiaJE`. Nombre: `DA_Reliquia_PiedraAfilar`.
3. Ábrelo: Nombre, Descripción, Rareza, Icono.
4. En **Modificadores** agrega uno: Atributo `AtributosJE.MultDano`, Valor `0.15`.
5. Listo: `ComponenteProgresionJE->Adquirir(...)` la aplica, cada copia suma otro 15%, y `ElegirAlAzar("Reliquia", ...)` ya la puede sacar.

Efectos especiales ("al matar, explota"): crea un Blueprint hijo de `EfectoObjetoJE`, implementa **Activar** y ponlo en
**Activaciones** con el evento `Evento.Matar`, la probabilidad y el enfriamiento.

Las carpetas que se escanean están en `Config/DefaultGame.ini` (`/Game/Datos`).
