# Catálogo de tweaks

Cada fila es una entrada del catálogo (`src/core/tweaks.c`). Todos son
**reversibles**: el motor guarda el valor previo y lo restaura al deshacer.

> Inspirado en la lista de tweaks de [Optimizer](https://github.com/hellzerg/optimizer)
> (GPL-3.0). Implementación propia: no se reutilizó código de ese proyecto.

## Privacidad y telemetría

_El catálogo completo (40 entradas) está en `src/core/tweaks.c`; acá van las de cada grupo._

### Privacidad

| id | Qué hace | Clave | Riesgo |
|---|---|---|---|
| `priv.cortana` | Desactiva Cortana | `HKLM\...\Windows Search\AllowCortana=0` | seguro |
| `priv.copilot` | Quita el botón de Copilot | `HKCU\...\WindowsCopilot\TurnOffWindowsCopilot=1` | seguro |
| `priv.widgets` | Desactiva Widgets | `HKLM\...\Dsh\AllowNewsAndInterests=0` | seguro |
| `priv.recomendaciones` | Sin recomendaciones en Inicio | `...\Advanced\Start_IrisRecommendations=0` | seguro |
| `priv.consejos` | Sin consejos de Windows | `...\ContentDeliveryManager\SoftLandingEnabled=0` | seguro |
| `priv.apps.sugeridas` | Sin apps sugeridas | `...\SubscribedContent-338388Enabled=0` | seguro |
| `priv.historial` | Sin historial de actividad | `HKLM\...\System\EnableActivityFeed=0` | seguro |
| `priv.historial.subida` | No sube actividades | `...\System\UploadUserActivities=0` | seguro |
| `priv.portapapeles` | Sin portapapeles en la nube | `...\System\AllowCrossDeviceClipboard=0` | seguro |
| `priv.busqueda.web` | Búsqueda sin resultados web | `HKCU\...\Explorer\DisableSearchBoxSuggestions=1` | seguro |
| `priv.edge.metricas` | Sin telemetría de Edge | `HKLM\...\Edge\MetricsReportingEnabled=0` | seguro |
| `priv.office.telemetria` | Sin telemetría de Office | `HKLM\...\ClientTelemetry\SendTelemetry=3` | seguro |
| `priv.publicidad` | Sin ID de publicidad | `HKLM\...\AdvertisingInfo\DisabledByGroupPolicy=1` | seguro |
| `priv.errores` | Sin informes de errores | `HKLM\...\Windows Error Reporting\Disabled=1` | seguro |
| `priv.recall` | Sin capturas para Windows Recall (24H2+) | `HKLM\...\WindowsAI\DisableAIDataAnalysis=1` | moderado |
| `priv.bing.start` | Inicio sin resultados web de Bing | `HKCU\...\Search\BingSearchEnabled=0` | seguro |
| `priv.search.highlights` | Sin destacados en la búsqueda | `HKCU\...\SearchSettings\IsDynamicSearchBoxEnabled=0` | seguro |
| `priv.ads.settings` | Configuración sin sugerencias | `HKCU\...\ContentDeliveryManager\SubscribedContent-338393Enabled=0` | seguro |
| `priv.feedback` | Sin pedidos de opinión frecuentes | `HKCU\...\Siuf\Rules\NumberOfSIUFInPeriod=0` | seguro |
| `priv.svc.diagtrack` | Deshabilita el servicio DiagTrack | servicio `DiagTrack` | moderado |
| `priv.svc.dmwappush` | Deshabilita WAP push | servicio `dmwappushservice` | moderado |

### Sistema

| id | Qué hace | Clave | Riesgo |
|---|---|---|---|
| `sys.backup.registro` | Reactiva el respaldo periódico del registro cada 10 días | `HKLM\...\Configuration Manager\EnablePeriodicBackup=1` | seguro |
| `sys.svc.sysmain` | Deshabilita SysMain (Superfetch) | servicio `SysMain` | moderado |
| `sys.svc.print` | Deshabilita la cola de impresión | servicio `Spooler` | moderado |
| `sys.svc.fax` | Deshabilita el servicio Fax | servicio `Fax` | seguro |

### Explorador

| id | Qué hace | Clave | Riesgo |
|---|---|---|---|
| `exp.extensiones` | Muestra las extensiones de archivo | `HKCU\...\Advanced\HideFileExt=0` | seguro |
| `exp.menus` | Menús más rápidos (400 → 100 ms) | `HKCU\Control Panel\Desktop\MenuShowDelay="100"` | seguro |
| `exp.acceso.recientes` | Quita recientes del Acceso rápido | `HKCU\...\Explorer\ShowRecent=0` | seguro |
| `exp.acceso.frecuentes` | Quita frecuentes del Acceso rápido | `HKCU\...\Explorer\ShowFrequent=0` | seguro |
| `exp.transparencia` | Desactiva la transparencia | `HKCU\...\Personalize\EnableTransparency=0` | seguro |
| `exp.reloj.segundos` | Reloj con segundos | `HKCU\...\Advanced\ShowSecondsInSystemClock=1` | seguro |
| `exp.compacto` | Modo compacto del Explorador | `HKCU\...\Advanced\UseCompactMode=1` | seguro |
| `exp.ads.explorer` | Sin anuncios ni avisos de sincronización | `HKCU\...\Advanced\ShowSyncProviderNotifications=0` | seguro |
| `exp.widgets.taskbar` | Oculta el icono de Widgets | `HKCU\...\Advanced\TaskbarDa=0` | seguro |
| `exp.chat.taskbar` | Oculta el icono de Chat/Teams | `HKCU\...\Advanced\TaskbarMn=0` | seguro |

### Gaming

| id | Qué hace | Clave | Riesgo |
|---|---|---|---|
| `game.dvr` | Desactiva Game DVR | `HKCU\System\GameConfigStore\GameDVR_Enabled=0` | seguro |
| `game.captura` | Desactiva la captura en segundo plano | `HKCU\...\GameDVR\AppCaptureEnabled=0` | seguro |
| `game.modo` | Desactiva el modo juego | `HKCU\...\GameBar\AutoGameModeEnabled=0` | seguro |
| `game.svc.xboxgip` | Deshabilita Xbox Input | servicio `XboxGipSvc` | moderado |
| `game.svc.xblauth` | Deshabilita autenticación Xbox Live | servicio `XblAuthManager` | moderado |

## Integraciones (menú contextual)

| id | Qué agrega | Claves | Reversible |
|---|---|---|---|
| `int.takeown` | "Tomar posesión" en archivos y carpetas (takeown + icacls) | `HKLM\SOFTWARE\Classes\*\shell\BootScopeTakeOwn` y `...\Directory\shell\...` | sí (borra el árbol) |
| `int.cmd` | "Abrir con CMD" en carpetas | `HKLM\SOFTWARE\Classes\Directory\shell\BootScopeCmd` | sí |

Se verifican releyendo el valor `command` de cada verbo. Si ya existen, se
muestran como *Aplicada* y no se tocan.

## Tareas programadas

La pestaña **Inicio** incluye las tareas con disparador de arranque, logon o
registro (49 en un equipo típico). Se pueden deshabilitar y revertir:

- Inventario con `schtasks /Query` + lectura del XML de la tarea.
- Acción: `schtasks /Change /DISABLE`, verificada releyendo el XML.
- Reversión con `/ENABLE`.
- Se marcan como recomendadas las tareas de telemetría conocidas
  (`ProgramDataUpdater`, `Compatibility Appraiser`, `Proxy`, `Consolidator`,
  `DmClient`, `QueueReporting`).

## Cómo se comportan en la app

- **Sin aplicar**: aparece accionable (checkbox disponible).
- **Aplicado**: se muestra con estado "Aplicado" y sin acción, para no repetir.
- **Deshacer**: restaura el valor previo exacto (o lo elimina si no existía).

Los tweaks **no afectan el puntaje**: son preferencias opcionales, no problemas
de arranque.

`priv.recall` solo tiene efecto en Windows 11 24H2 o posterior. En versiones
anteriores la clave es inocua y se puede deshacer igual. Recall puede borrar
capturas existentes al activar la política, por eso figura como **moderado**.

## Cómo agregar uno

1. Agregá una fila a `CATALOGO[]` en `src/core/tweaks.c`:
   ```c
   { "priv.mi.tweak", "Titulo", "Detalle para el usuario",
     1, L"Software\\Policies\\...", L"ValueName",
     0, 1, NULL, BS_RIESGO_SEGURO, 1 },
   ```
   `tipo 0` = DWORD (usar `dword`), `tipo 1` = SZ (usar `texto`).
2. Si el valor es seguro y reversible, poné `recomendado = 1`.
3. Documentalo en esta tabla.
4. Si es de riesgo alto (rompe una función), usá `BS_RIESGO_ALTO`: la app pedirá
   confirmación y creará un punto de restauración.

## Lo que no entra al catálogo

Desactivar Defender, firewall, SmartScreen, VBS/HVCI, Windows Update o System
Restore; borrar Prefetch o registros de eventos; "tweaks" de red sin medición.
Ver la sección "Lo que no vamos a agregar" del README.
