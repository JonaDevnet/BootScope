# Catálogo de tweaks

Cada fila es una entrada del catálogo (`src/core/tweaks.c`). Todos son
**reversibles**: el motor guarda el valor previo y lo restaura al deshacer.

> Inspirado en la lista de tweaks de [Optimizer](https://github.com/hellzerg/optimizer)
> (GPL-3.0). Implementación propia: no se reutilizó código de ese proyecto.

## Privacidad y telemetría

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
| `priv.svc.diagtrack` | Deshabilita el servicio DiagTrack | servicio `DiagTrack` | moderado |
| `priv.svc.dmwappush` | Deshabilita WAP push | servicio `dmwappushservice` | moderado |

## Cómo se comportan en la app

- **Sin aplicar**: aparece accionable (checkbox disponible).
- **Aplicado**: se muestra con estado "Aplicado" y sin acción, para no repetir.
- **Deshacer**: restaura el valor previo exacto (o lo elimina si no existía).

Los tweaks **no afectan el puntaje**: son preferencias opcionales, no problemas
de arranque.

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
