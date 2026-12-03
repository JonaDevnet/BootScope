# Release y firma

BootScope publica un binario por release, generado por CI a partir del tag. El
objetivo es que cualquiera pueda **verificar** lo que descarga sin confiar en
quien lo compiló.

## Qué incluye una release

| Archivo | Contenido |
|---|---|
| `bootscope-vX.Y.Z-mingw-x64.exe` | Binario Win32 x64 compilado con MinGW-w64 |
| `SHA256SUMS.txt` | Hash SHA256 del ejecutable |
| `LICENSE.txt` | Licencia MIT |

GitHub agrega automáticamente el código fuente del tag en `.zip` y `.tar.gz`.

El binario se genera con `build-mingw.bat`, el mismo script que se usa en
local. La release no incluye los artefactos de MSVC: esos quedan como
artefactos de CI para comparar compiladores, no como descarga principal.

## Verificar la descarga

```powershell
Get-FileHash .\bootscope-v1.0.0-mingw-x64.exe -Algorithm SHA256
Get-Content .\SHA256SUMS.txt
```

El hash debe coincidir exactamente (sin distinguir mayúsculas). Si no coincide,
no ejecutes el archivo.

También podés compilar desde el código fuente:

```bat
build-mingw.bat
build\bootscope.exe --version
```

## Cómo se corta una release

1. Actualizar `VERSION`, `CMakeLists.txt` y `CHANGELOG.md`.
2. Escribir las notas en `docs/release-notes/vX.Y.Z.md`. El workflow las usa
   como cuerpo de la release; si el archivo no existe, cae en las notas
   automáticas de GitHub.
3. Compilar y ejecutar las pruebas:

   ```bat
   build-mingw.bat
   build\bootscope.exe --selftest
   ```

4. Commit y push a `main`, esperando que el CI quede verde.
5. Crear y empujar el tag:

   ```bat
   git tag -a v1.0.0 -m "BootScope 1.0.0"
   git push origin v1.0.0
   ```

6. El workflow `build` detecta el tag, compila, corre `--selftest`, calcula el
   SHA256 y crea la release con las notas del paso 2.
7. Revisar la release publicada y probar el `.exe` descargado en un equipo o
   Sandbox.

Si el job de release falla después de crear el tag, se corrige el workflow y se
re-ejecuta; no hace falta borrar el tag salvo que el binario sea incorrecto.

## Firma de código

**Estado actual: los binarios no están firmados con Authenticode.** Por eso
Windows SmartScreen puede mostrar una advertencia y algunos antivirus marcan
herramientas que tocan servicios como PUA. La release publica el SHA256 para
que la descarga sea verificable, pero un hash no reemplaza una firma.

Opciones para firmar más adelante:

- **SignPath Foundation** (gratuito para proyectos open source): requiere
  solicitud y aprobación del proyecto.
- **Certificado Authenticode propio** (OV/EV): de pago, con validación de
  identidad.

Cuando haya certificado, el paso de firma va **después** de compilar y
**antes** de calcular el hash:

```powershell
signtool sign /fd SHA256 /tr http://timestamp.digicert.com /td SHA256 `
  /f certificate.pfx /p $env:CERT_PASSWORD dist\bootscope-vX.Y.Z-mingw-x64.exe
signtool verify /pa /v dist\bootscope-vX.Y.Z-mingw-x64.exe
```

El `.pfx` y su contraseña deben vivir en secrets del repositorio, nunca en el
código. Mientras no exista esa firma, la documentación y la release lo dicen
explícitamente: no se anuncia como firmado.

## Notas de seguridad

- El workflow usa `permissions: contents: read` por defecto y solo el job de
  release pide `contents: write`.
- La release se crea con el `GITHUB_TOKEN` efímero del runner.
- No se ejecutan scripts de terceros para publicar; se usa `gh`, preinstalado
  en los runners de GitHub.
