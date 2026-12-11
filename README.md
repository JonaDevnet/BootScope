# BootScope

[![build](https://github.com/JonaDevnet/BootScope/actions/workflows/build.yml/badge.svg)](https://github.com/JonaDevnet/BootScope/actions/workflows/build.yml)

**Analizador de arranque y estado para Windows 11/10, escrito en C.**

**Español** | [English](README.en.md)

BootScope mide dónde se va el tiempo cuando encendés la PC, inventaría servicios,
autoinicios, accesos remotos y hardware, y explica cada hallazgo con datos
medidos. Interfaz nativa Win32 (Nuklear sobre GDI)

> Estado: **v1.4.0 — ajustes modernos de Windows 11 y más privacidad.**

## Descargar

La release incluye `bootscope-vX.Y.Z-mingw-x64.exe`, `LICENSE.txt` y
`SHA256SUMS.txt`. Los binarios todavía **no están firmados** con Authenticode:
Windows puede mostrar SmartScreen. Verificá el hash antes de ejecutar y, si
querés, compilá desde el código fuente.

```powershell
# Comparar con SHA256SUMS.txt de la release
Get-FileHash .\bootscope-v1.4.0-mingw-x64.exe -Algorithm SHA256
```

El proceso de release y la política de firma están en
[docs/release.md](docs/release.md).

## Fases

| Versión | Contenido | Estado |
|---------|-----------|--------|
| 0.0.1 | Esqueleto Win32 + Nuklear, build y licencia | ✅ |
| 0.1.0 | Colectores (arranque, servicios, inicio, red, hardware) + JSON | ✅ |
| 0.2.0 | Dashboard, timeline e inventario con datos reales | ✅ |
| 0.3.0 | Motor de acciones: respaldo, aplicar, verificar, deshacer | ✅ |
| 0.4.0 | Perfiles del recomendador y documentación | ✅ |
| 0.4.1 – 0.5.0 | Clics, repintado, marcar con clic y columna "Al aplicar" | ✅ |
| 0.6.0 – 0.6.1 | Laboratorio Windows Sandbox + candados de seguridad | ✅ |
| 0.7.0 | Desglose de 9 fases, historial de arranques, impacto medido | ✅ |
| 0.8.0 | Catálogo de tweaks de privacidad con el mismo motor | ✅ |
| 0.9.0 | Tareas programadas, ajustes de sistema/explorador/gaming y filtros | ✅ |
| 0.10.0 | Limpieza medida (tamaño por objetivo, confirmación y MB liberados) | ✅ |
| 0.11.0 | Integraciones del menú contextual (Tomar posesión, Abrir con CMD) | ✅ |
| 0.12.0 | Buscador en tablas, barra de estado y pulido de UI | ✅ |
| 0.13.0 | DNS por interfaz y editor de HOSTS con respaldo/restauración | ✅ |
| 1.0.0 | Release estable, CI con pruebas y binarios con SHA256 | ✅ |
| 1.1.0 | Plan de cambios previo, `--dry-run` y más pruebas de interfaz | ✅ |
| 1.2.0 | Rediseño de interfaz, botones claros y flujo guiado | ✅ |
| 1.3.0 | Historial de respaldos, restauración selectiva y CLI | ✅ |
| 1.4.0 | Recall, anuncios, búsqueda web e iconos de la barra | ✅ |

---

## Qué mide

| Área | Datos |
|------|-------|
| **Arranque** | Tiempo de firmware/UEFI (`Kernel-Boot` 30), **desglose de 9 fases** del evento 100 (carga, PnP, drivers, dispositivos, smss, servicios, perfil, Explorer, post-arranque), **historial de arranques** con mediana/mejor/delta, **impacto medido** por app/servicio/driver (101/102/103), inicio rápido (29), apagados sucios (41/6008) y drivers que no cargaron (7026). |
| **Servicios** | Todos los servicios en inicio Automático con estado, tipo, retraso y ruta. Los de terceros se pueden pasar a Manual; los de Windows y los de seguridad quedan bloqueados. |
| **Inicio** | Claves `Run`/`RunOnce` (HKCU/HKLM/32 bits), carpetas Inicio, estado real según `StartupApproved` y **tareas programadas** con disparador de boot/logon (se pueden deshabilitar y revertir). |
| **Red y remoto** | Puertos en escucha, conexiones establecidas, RDP, Chrome Remote Desktop, TeamViewer/AnyDesk/RustDesk/VNC/ScreenConnect y Asistencia remota. En interfaces activas permite elegir DNS automático, Cloudflare, Google o Quad9 para IPv4/IPv6 (Windows 10 2004+); crea una copia de HOSTS antes de abrir el editor. Ambos cambios se pueden deshacer. |
| **Ajustes** | 42 entradas en 5 grupos filtrables: **Privacidad** (Cortana, Copilot, Recall, historial, anuncios, búsqueda web, telemetría), **Sistema** (backup del registro, SysMain, impresión), **Explorador** (extensiones, menús, Acceso rápido, anuncios, iconos Widgets/Chat), **Gaming** (DVR, captura, servicios Xbox) e **Integraciones** (Tomar posesión, Abrir con CMD). Ver [docs/tweaks.md](docs/tweaks.md). |
| **Limpieza** | Tamaño de temporales de usuario y Windows, caché de Update, volcados y papelera. Se aplica con confirmación (es la única parte **no reversible**) y reporta los MB liberados. |
| **Hardware** | BIOS y placa por SMBIOS, módulos de RAM (tamaño, velocidad, disparidad) y discos con tamaño, bus, medio y salud SMART NVMe. |

## Compilar

### MinGW-w64 (lo más rápido)

```bat
build-mingw.bat
```

### CMake (MSVC o MinGW)

```bat
cmake -S . -B build
cmake --build build --config Release
```

Requiere CMake 3.16+ y un compilador C11. Nuklear está vendorizado en `vendor/`,
sin dependencias externas.

## Uso

```bat
bootscope.exe                      :: interfaz grafica
bootscope.exe --scan               :: resumen por consola
bootscope.exe --report salida.json :: reporte JSON (redactado por defecto)
bootscope.exe --report salida.json --no-redact
bootscope.exe --apply-check priv.widgets --dry-run :: plan sin aplicar
bootscope.exe --list-backups          :: historial de respaldos
bootscope.exe --undo-backup <archivo> :: restaura un respaldo concreto
bootscope.exe --version
```

El reporte JSON es el formato pensado para adjuntar a un issue: oculta IPs y
datos del equipo salvo que se pida lo contrario.

## Cómo se usa

La app tiene tres momentos: **medir → marcar → aplicar**.

La barra superior muestra el flujo completo:
**1 Analizar → 2 Elegir → 3 Revisar → 4 Confirmar**. El botón del paso que
corresponde queda resaltado.

1. **Escanear equipo**: analiza el equipo y arma el inventario.
2. **Marcar seguros (N)**: marca lo que la app considera recomendado según el
   perfil. También podés marcar a mano haciendo clic sobre el **nombre de una
   fila** o su casilla. Las filas con `-` no se pueden cambiar (son de Windows o
   solo informativas) y la columna **"Acción"** dice exactamente qué va a pasar.
3. **Revisar y aplicar (N)** abre el **plan de cambios**: una lista de lo marcado
   con la acción, el riesgo y el antes/después. Recién al confirmar ejecuta
   **únicamente lo marcado**. Antes escribe un respaldo y después verifica cada
   cambio releyendo el estado real.
4. **Deshacer cambio** revierte el último respaldo de la sesión.
5. **Respaldos (N)** abre el historial: elegí un respaldo anterior y confirmá
   para volver a ese estado. También existe por CLI con `--list-backups` y
   `--undo-backup`.
6. **Exportar JSON** guarda el reporte redactado junto al ejecutable.

En **Red y remoto**, cada opción DNS afecta solo a la interfaz indicada. El
respaldo conserva la configuración previa de IPv4/IPv6 (incluidos servidores de
perfil cuando existen). **Automático** quita los servidores estáticos para que
Windows use DHCP cuando esté disponible. La opción **Editar archivo HOSTS**
crea una copia byte a byte junto al ejecutable y luego abre Notepad; *Deshacer*
restaura esa copia. Una VPN, DNS-over-HTTPS o una directiva de Windows puede
prevalecer sobre el DNS de una interfaz.

**Marcar seguros (N)** no aplica nada: solo **marca** los ítems que la app
considera seguros de cambiar, según el perfil de la barra lateral.

| Perfil | Qué marca |
|---|---|
| Conservador | solo riesgo bajo (pasar servicios a Manual) |
| Balanceado | + accesos remotos (Chrome Remote Desktop, etc.) |
| Agresivo | todo lo accionable |

Después de pulsarlo, revisá la selección y recién ahí **Aplicar**.

| Riesgo | Ejemplo | Protección |
|--------|---------|------------|
| Seguro | servicio Auto → Manual, quitar autoinicio | va al plan |
| Moderado | deshabilitar un servicio de acceso remoto | confirmación |
| Alto | bloquear RDP, deshabilitar Chrome Remote Desktop | confirmación + punto de restauración |

Nunca se ofrecen Defender, el firewall, RPC/DCOM ni los servicios críticos.

## Seguridad

- La herramienta **solo lee** hasta que apretás *Aplicar* con ítems seleccionados.
- Cada acción debe poder deshacerse; si un chequeo no implementa reversión, se
  muestra como *solo aviso* y nunca se aplica solo.
- Nunca se ofrecen Defender, el firewall, RPC/DCOM ni los servicios críticos.

## Limitaciones conocidas

- **SMART en discos SATA** no está disponible en todas las controladoras: si el
  driver rechaza el IOCTL, la app lo informa como *no disponible* en vez de
  inventar valores. El SMART NVMe sí funciona.
- El tiempo de firmware es el que reporta UEFI; no incluye el logo de la placa
  anterior al handoff.
- Sin privilegios de administrador se omiten SMART, el evento 100 de rendimiento
  y algunos servicios protegidos.

## Pruebas

```bat
build\bootscope.exe --selftest
```

Simula clics sobre la interfaz y verifica pestañas, checkbox, panel de detalle,
los tres perfiles, **Escanear**, **Exportar** y **Seleccionar todo**. Deja el
resultado en `%TEMP%\bootscope-selftest.log` y devuelve como código de salida la
cantidad de fallos (0 = todo bien).

El CI compila con MSVC y MinGW en cada push, ejecuta `--selftest` y publica los
binarios al crear un tag `v*`.

Variables de diagnóstico:

- `BS_DEBUG=1` registra los mensajes de entrada y el estado de cada frame en
  `%TEMP%\bootscope-input.log`.
- `BS_TAB=0..7` abre directamente una pestaña.
- `BS_BUSCAR=texto` precarga el buscador de la tabla.
- `BS_PLAN=1` abre el plan con los recomendados marcados (para revisar la UI).
- `BS_RESPALDOS=1` abre el historial de respaldos (para revisar la UI).

### Laboratorio descartable

Para probar cambios del sistema (servicios, RDP, DNS y HOSTS)
sin riesgo está `lab\sandbox.wsb`: un entorno de **Windows Sandbox** sin red que
corre la batería de pruebas y deja los resultados en `lab\resultados\`.

Ver [docs/laboratorio.md](docs/laboratorio.md).

## Documentación

- [Catálogo de chequeos](docs/checks.md): qué detecta cada `check_id`, su riesgo y si es reversible.
- [Arquitectura](docs/arquitectura.md): módulos y decisiones de diseño.
- [Release y firma](docs/release.md): cómo se publican y verifican los binarios.
- [Cómo contribuir](CONTRIBUTING.md).
- [Seguridad](SECURITY.md).

## Licencia

MIT — ver [LICENSE](LICENSE).

Hecho por [JonaDevnet](https://github.com/JonaDevnet).
