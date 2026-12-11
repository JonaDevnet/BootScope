# Laboratorio descartable (Windows Sandbox)

Entorno para probar **cambios destructivos** de BootScope sin riesgo para el
equipo real: borrar servicios, desactivar autoinicios, tocar RDP, matar procesos
y romper el sistema a propósito.

## Requisitos

- Windows 11 **Pro** (o Enterprise/Education).
- Virtualización habilitada en BIOS (ya la usa WSL2/Hyper-V).
- La característica opcional **Windows Sandbox** habilitada:

```powershell
# como administrador, una sola vez
Enable-WindowsOptionalFeature -Online -FeatureName "Containers-DisposableClientVM" -All
# reiniciar
```

## Uso

1. Compilá en el host: `build-mingw.bat` (genera `build\bootscope.exe`,
   `build\test_lab.exe` y `build\test_actions.exe`).
2. Doble clic en `lab\sandbox.wsb`.
3. Esperá a que corra el script: deja los resultados en `lab\resultados\` y abre
   la app dentro del Sandbox para que la uses a mano.
4. En el host, leé los resultados:

```powershell
powershell -ExecutionPolicy Bypass -File lab\leer-resultados.ps1
```

## Qué prueba el script

| Paso | Qué hace | Criterio |
|---|---|---|
| 1 | Reporte inicial (`--report antes.json`) | JSON válido, admin = true |
| 2 | Motor: servicio, autoinicio, RDP, registro, tarea, DNS*, HOSTS e historial | cambios aplicados y revertidos |
| 3 | Catálogo: aplicar, verificar y deshacer tweaks | el valor original vuelve |
| 4 | Test de interfaz (`--selftest`) | 8 pestañas, plan, respaldos, buscador y 0 fallos |
| 5 | Reporte final (`--report despues.json`) | JSON válido |

En el motor, la prueba DNS elige un proveedor en una interfaz virtual y exige
que IPv4/IPv6 regresen al estado original. La prueba HOSTS agrega un comentario
temporal dentro del Sandbox y compara el hash del archivo tras restaurarlo.
*El perfil `lab\sandbox.wsb` desactiva la red y omite DNS si no hay una interfaz
activa; la validación completa de DNS se ejecutó en una instancia desechable
separada con networking habilitado.

## Límites del Sandbox

- **No se puede reiniciar**: no sirve para validar persistencia ni tiempos de
  arranque. Para eso hace falta una VM (Hyper-V) o el equipo real.
- El disco es virtual: la pestaña **Hardware** mostrará "sin datos" y no hay SMART.
- Sin red externa: la pestaña **Red** puede mostrar la interfaz virtual y el
  editor HOSTS; la prueba DNS se omite si Windows no presenta una interfaz activa.
- Todo cambio se descarta al cerrar la ventana. Esa es la gracia.
- No hay canal de comandos remoto: la comunicación es por la carpeta mapeada
  (`C:\lab` → `D:\proyectsVS\BootScope`).
- **No hay servicios de terceros**: en un Windows limpio no existe nada
  accionable, así que el test de interfaz marca `SKIP` en las pruebas de marcado
  (no son fallos). Se puede reproducir en el host con `BS_NOACTION=1`.
- Windows Sandbox admite **una sola instancia**: si queda una abierta, la
  siguiente no arranca. Cerrá la ventana antes de repetir.

## Seguridad

- `dentro.ps1` aborta si no detecta el usuario `WDAGUtilityAccount`.
- El Sandbox no toca el registro ni los servicios del host.
- La carpeta compartida está mapeada con escritura: el script solo escribe en
  `lab\resultados\` y en `C:\BootScope` (dentro del Sandbox).
