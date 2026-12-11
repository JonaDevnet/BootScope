# Changelog

Todos los cambios relevantes de BootScope. El formato sigue
[Keep a Changelog](https://keepachangelog.com/es-ES/1.1.0/) y el proyecto usa
[SemVer](https://semver.org/lang/es/).

## [1.4.0] - 2026-12-11

### Añadido

- **8 ajustes modernos** con el mismo motor reversible:
  - `priv.recall`: desactiva las capturas de Windows Recall (24H2+).
  - `priv.bing.start`: quita los resultados web de Bing en Inicio.
  - `priv.search.highlights`: quita los destacados de la búsqueda.
  - `priv.ads.settings`: quita sugerencias de Configuración.
  - `priv.feedback`: silencia los pedidos de opinión.
  - `exp.ads.explorer`: quita anuncios/avisos del Explorador.
  - `exp.widgets.taskbar`: oculta el icono de Widgets.
  - `exp.chat.taskbar`: oculta el icono de Chat/Teams.
- El catálogo pasa a **42 entradas** (40 tweaks + 2 integraciones).
- Pruebas de laboratorio para `priv.recall` y `exp.ads.explorer` con
  aplicar → verificar → deshacer.

## [1.3.0] - 2026-12-11

### Añadido

- **Historial de respaldos**: lista los `bootscope-backup-*.txt` junto al
  ejecutable con fecha, cantidad de cambios y tamaño.
- Botón **Respaldos (N)** en la barra superior, con modal para elegir un
  respaldo anterior y restaurarlo con confirmación.
- CLI `--list-backups` y `--undo-backup <archivo>` para soporte y automatización.
- Se puede restaurar un respaldo sin depender de que sea el último.
- Prueba de laboratorio `[9/9]`: aplica dos cambios, restaura el respaldo
  anterior y verifica que el valor vuelva al estado original.

### Corregido

- `build-mingw.bat` ahora falla si `test_actions.exe` o `test_lab.exe` no
  compilan, en vez de continuar con un aviso.

## [1.2.0] - 2026-12-11

### Añadido

- Rediseño completo de la interfaz: paleta oscura moderna, tarjetas, jerarquía
  tipográfica, botones primarios/secundarios y barra de estado.
- Flujo guiado visible: **1 Analizar → 2 Elegir → 3 Revisar → 4 Confirmar**.
  El botón del paso actual queda resaltado.
- Botones con verbos claros: **Escanear equipo**, **Marcar seguros**,
  **Revisar y aplicar**, **Deshacer cambio** y **Exportar JSON**.
- `BS_PLAN=1` para abrir el plan con los recomendados marcados.
- El `--selftest` ahora también comprueba el buscador y el botón de confirmación
  del plan.

### Cambiado

- El panel lateral muestra el estado por categoría con puntos de color y ya no
  duplica el pie de licencia (se movió a la barra inferior).
- Los perfiles se llaman **Perfil de Marcar seguros**.
- Las tarjetas de resumen y el modal del plan se ajustaron para evitar recortes.

## [1.1.0] - 2026-12-03

### Añadido

- **Plan de cambios previo**: al pulsar *Aplicar* se abre una lista con cada
  cambio seleccionado, su acción, su riesgo y el antes/después. Se confirma o
  se cancela (también con `Esc`) sin tocar el sistema.
- El plan avisa cuántos cambios son de riesgo alto y cuántos son no reversibles.
- `--dry-run` junto a `--apply-check <id>` imprime el plan por consola sin
  aplicar ni crear respaldo.
- El `--selftest` verifica que *Aplicar* abra el plan y que *Cancelar* lo cierre.

### Cambiado

- *Aplicar* ya no ejecuta directamente: primero muestra el plan y pide
  confirmación. El botón de la tabla ahora dice *Ver plan: N cambios*.

## [1.0.0] - 2026-12-03

Primera versión estable. El foco de esta entrega es la **publicación
verificable**: CI que compila, prueba y adjunta binarios, más documentación de
release y checksums.

### Añadido

- Release automática al crear un tag `v*`: binario MinGW x64, `LICENSE.txt` y
  `SHA256SUMS.txt`.
- Job de CI con MSVC usando el generador de Visual Studio instalado en el
  runner (sin fijar una versión que puede desaparecer).
- `--selftest` como puerta de calidad en CI.
- `CHANGELOG.md`, `README.en.md` y `docs/release.md`.

### Corregido

- El job MSVC fallaba al pedir Visual Studio 17 2022 en runners que ya no lo
  tienen.
- Se eliminó `tv.c`, un archivo de prueba que había quedado versionado.

## [0.13.0] - 2026-12-03

### Añadido

- DNS por interfaz (IPv4/IPv6): automático, Cloudflare, Google y Quad9, usando
  `SetInterfaceDnsSettings`.
- Respaldo del estado DNS previo y restauración con *Deshacer*.
- Rechazo de dos proveedores DNS para la misma interfaz en una sola transacción.
- Editor de HOSTS con copia byte a byte junto al ejecutable y restauración.
- Pruebas de laboratorio para DNS y HOSTS.

## [0.12.0] - 2026-12-03

### Añadido

- Buscador en vivo en las tablas (título, detalle, objeto y `check_id`).
- Barra de estado fija con totales, marcados, versión y perfil.
- `BS_BUSCAR` para precargar el filtro en pruebas.

## [0.11.0] - 2026-12-02

### Añadido

- Integraciones del menú contextual: *Tomar posesión* y *Abrir con CMD*.
- Las integraciones se verifican releyendo el verbo y se pueden quitar.

## [0.10.1] - 2026-12-02

### Añadido

- `--yes` para automatizar la aplicación sin diálogo de confirmación.

### Corregido

- La limpieza ya no deja un respaldo vacío cuando no hay acciones reversibles.
- Prueba de limpieza dentro del laboratorio.

## [0.10.0] - 2026-12-02

### Añadido

- Limpieza medida: temporales de usuario y Windows, caché de Update, volcados y
  papelera, con tamaño, confirmación y MB liberados.
- La limpieza no afecta el puntaje y se marca como no reversible.

## [0.9.0] - 2026-12-02

### Añadido

- Tareas programadas con disparador de boot/logon, deshabilitables y reversibles.
- Ajustes de Sistema, Explorador y Gaming (32 tweaks en 4 grupos).
- Filtros por grupo en la pestaña de ajustes.

## [0.8.0] - 2026-12-02

### Añadido

- Catálogo declarativo de tweaks de privacidad (16 ajustes) con el mismo motor
  de respaldo, verificación y reversión.

## [0.7.0] - 2026-12-02

### Añadido

- Desglose de 9 fases del arranque a partir del evento 100.
- Historial de arranques con mediana, mejor y delta.
- Impacto medido por app, driver y servicio (eventos 101/102/103).
- Aviso cuando el registro de rendimiento no está midiendo.

## [0.6.0] - 2026-12-02

### Añadido

- Laboratorio descartable de Windows Sandbox con candados de seguridad.
- Pruebas del motor de acciones (servicios, autoinicio, RDP, registro y tareas).

## [0.5.0] - 2026-12-02

### Añadido

- Selección con clic en la fila y columna "Al aplicar".
- Correcciones de repintado e interacción.

## [0.4.0] - 2026-12-02

### Añadido

- Perfiles Conservador, Balanceado y Agresivo para el botón Recomendados.
- Documentación inicial de arquitectura, chequeos y seguridad.

## [0.3.0] - 2026-12-02

### Añadido

- Motor de acciones con respaldo de texto, verificación posterior y *Deshacer*.
- Punto de restauración best-effort para cambios de riesgo alto.

## [0.2.0] - 2026-12-02

### Añadido

- Dashboard, línea de tiempo de arranque e inventario con datos reales.

## [0.1.0] - 2026-12-02

### Añadido

- Colectores de arranque, servicios, inicio, red y hardware.
- Reporte JSON con redacción de IPs y datos del equipo.

## [0.0.1] - 2026-12-02

### Añadido

- Esqueleto Win32 + Nuklear, build con MinGW/CMake y licencia MIT.

[1.4.0]: https://github.com/JonaDevnet/BootScope/releases/tag/v1.4.0
[1.3.0]: https://github.com/JonaDevnet/BootScope/releases/tag/v1.3.0
[1.2.0]: https://github.com/JonaDevnet/BootScope/releases/tag/v1.2.0
[1.1.0]: https://github.com/JonaDevnet/BootScope/releases/tag/v1.1.0
[1.0.0]: https://github.com/JonaDevnet/BootScope/releases/tag/v1.0.0
[0.13.0]: https://github.com/JonaDevnet/BootScope/compare/v0.12.0...v0.13.0
[0.12.0]: https://github.com/JonaDevnet/BootScope/compare/v0.11.0...v0.12.0
[0.11.0]: https://github.com/JonaDevnet/BootScope/compare/v0.10.1...v0.11.0
[0.10.1]: https://github.com/JonaDevnet/BootScope/compare/v0.10.0...v0.10.1
[0.10.0]: https://github.com/JonaDevnet/BootScope/compare/v0.9.0...v0.10.0
[0.9.0]: https://github.com/JonaDevnet/BootScope/compare/v0.8.0...v0.9.0
[0.8.0]: https://github.com/JonaDevnet/BootScope/compare/v0.7.0...v0.8.0
[0.7.0]: https://github.com/JonaDevnet/BootScope/compare/v0.6.0...v0.7.0
[0.6.0]: https://github.com/JonaDevnet/BootScope/compare/v0.5.0...v0.6.0
[0.5.0]: https://github.com/JonaDevnet/BootScope/compare/v0.4.0...v0.5.0
[0.4.0]: https://github.com/JonaDevnet/BootScope/compare/v0.3.0...v0.4.0
[0.3.0]: https://github.com/JonaDevnet/BootScope/compare/v0.2.0...v0.3.0
[0.2.0]: https://github.com/JonaDevnet/BootScope/compare/v0.1.0...v0.2.0
[0.1.0]: https://github.com/JonaDevnet/BootScope/compare/v0.0.1...v0.1.0
