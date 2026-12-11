# BootScope - pruebas dentro de Windows Sandbox
#
# Corre automaticamente al abrir sandbox.wsb. NO debe ejecutarse en el equipo
# real: modifica servicios, autoinicios, RDP y tweaks a proposito.

$ErrorActionPreference = 'Continue'

$marca = "=== BootScope lab $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss') ==="

if ($env:USERNAME -ne 'WDAGUtilityAccount') {
    Write-Host ""
    Write-Host "  ESTE SCRIPT ES SOLO PARA WINDOWS SANDBOX." -ForegroundColor Red
    Write-Host "  Detectado usuario: $env:USERNAME"
    Write-Host "  Abortado sin tocar nada."
    Write-Host ""
    exit 1
}

$raiz = 'C:\BootScope'
$res  = 'C:\lab\lab\resultados'
$log  = Join-Path $res 'sesion.txt'

New-Item -ItemType Directory -Force -Path $raiz, $res | Out-Null
Set-Content -Path $log -Value $marca -Encoding UTF8

function Log($texto) {
    Write-Host $texto
    Add-Content -Path $log -Value $texto -Encoding UTF8
}

Log "Windows Sandbox detectado. Preparando entorno..."
$env:BS_LAB = '1'

# 1) copiar binarios
$exes = @('bootscope.exe', 'test_lab.exe', 'test_actions.exe')
foreach ($e in $exes) {
    $origen = Join-Path 'C:\lab\build' $e
    if (Test-Path $origen) {
        Copy-Item $origen (Join-Path $raiz $e) -Force
        Log "  copiado $e"
    } else {
        Log "  AVISO: falta $origen (compilar con build-mingw.bat en el host)"
    }
}

function CorrerApp($argumentos) {
    $salida = Join-Path $env:TEMP 'bs-out.txt'
    Remove-Item $salida -ErrorAction SilentlyContinue
    Start-Process -FilePath (Join-Path $raiz 'bootscope.exe') -ArgumentList $argumentos `
        -Wait -NoNewWindow -RedirectStandardOutput $salida | Out-Null
    return (Get-Content $salida -ErrorAction SilentlyContinue)
}

function ValorReg($ruta, $nombre) {
    try { (Get-ItemProperty -Path $ruta -Name $nombre -ErrorAction Stop).$nombre }
    catch { 'AUSENTE' }
}

# 2) estado inicial
Log ""
Log "[1/6] Reporte inicial"
if (Test-Path (Join-Path $raiz 'bootscope.exe')) {
    Start-Process -FilePath (Join-Path $raiz 'bootscope.exe') `
        -ArgumentList "--report `"$res\antes.json`"" -Wait -WindowStyle Hidden
    Log "  escrito antes.json"
}

# 3) motor de acciones (servicio, autoinicio, RDP, registro, respaldo)
Log ""
Log "[2/6] Motor de acciones"
$motor = Join-Path $raiz 'test_lab.exe'
$codigo = -1
if (Test-Path $motor) {
    $salida = Join-Path $res 'motor.txt'
    $p = Start-Process -FilePath $motor -Wait -PassThru -NoNewWindow `
        -RedirectStandardOutput $salida
    $codigo = $p.ExitCode
    Log "  exit code = $codigo"
    if (Test-Path $salida) { Get-Content $salida | ForEach-Object { Log "  $_" } }
} else {
    Log "  AVISO: falta test_lab.exe"
}

# 4) catalogo de privacidad: aplicar, verificar, deshacer
Log ""
Log "[3/6] Catalogo de privacidad"
$cat = Join-Path $res 'catalogo.txt'
Remove-Item $cat -ErrorAction SilentlyContinue
function LogCat($t) { Add-Content -Path $cat -Value $t -Encoding UTF8; Log "  $t" }

LogCat "== priv.errores (HKLM, DWORD) =="
LogCat ("  antes:     " + (ValorReg 'HKLM:\SOFTWARE\Microsoft\Windows\Windows Error Reporting' 'Disabled'))
CorrerApp '--apply-check priv.errores' | Where-Object { $_ } | ForEach-Object { LogCat "  $_" }
LogCat ("  despues:   " + (ValorReg 'HKLM:\SOFTWARE\Microsoft\Windows\Windows Error Reporting' 'Disabled'))
CorrerApp '--undo-last' | Where-Object { $_ } | ForEach-Object { LogCat "  $_" }
LogCat ("  restaurado:" + (ValorReg 'HKLM:\SOFTWARE\Microsoft\Windows\Windows Error Reporting' 'Disabled'))

LogCat "== priv.widgets (HKLM, politica) =="
LogCat ("  antes:     " + (ValorReg 'HKLM:\SOFTWARE\Policies\Microsoft\Dsh' 'AllowNewsAndInterests'))
CorrerApp '--apply-check priv.widgets' | Where-Object { $_ } | ForEach-Object { LogCat "  $_" }
LogCat ("  despues:   " + (ValorReg 'HKLM:\SOFTWARE\Policies\Microsoft\Dsh' 'AllowNewsAndInterests'))
CorrerApp '--undo-last' | Where-Object { $_ } | ForEach-Object { LogCat "  $_" }
LogCat ("  restaurado:" + (ValorReg 'HKLM:\SOFTWARE\Policies\Microsoft\Dsh' 'AllowNewsAndInterests'))

LogCat "== priv.svc.diagtrack (servicio) =="
LogCat ("  antes:     " + (Get-Service DiagTrack).StartType)
CorrerApp '--apply-check priv.svc.diagtrack' | Where-Object { $_ } | ForEach-Object { LogCat "  $_" }
LogCat ("  despues:   " + (Get-Service DiagTrack).StartType)
CorrerApp '--undo-last' | Where-Object { $_ } | ForEach-Object { LogCat "  $_" }
LogCat ("  restaurado:" + (Get-Service DiagTrack).StartType)

LogCat "== priv.recall (HKLM, politica) =="
$claveRecall = 'HKLM:\SOFTWARE\Policies\Microsoft\Windows\WindowsAI'
LogCat ("  antes:     " + (ValorReg $claveRecall 'DisableAIDataAnalysis'))
CorrerApp '--apply-check priv.recall' | Where-Object { $_ } | ForEach-Object { LogCat "  $_" }
LogCat ("  despues:   " + (ValorReg $claveRecall 'DisableAIDataAnalysis'))
CorrerApp '--undo-last' | Where-Object { $_ } | ForEach-Object { LogCat "  $_" }
LogCat ("  restaurado:" + (ValorReg $claveRecall 'DisableAIDataAnalysis'))

LogCat "== exp.ads.explorer (HKCU, Explorador) =="
$claveExp = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer\Advanced'
LogCat ("  antes:     " + (ValorReg $claveExp 'ShowSyncProviderNotifications'))
CorrerApp '--apply-check exp.ads.explorer' | Where-Object { $_ } | ForEach-Object { LogCat "  $_" }
LogCat ("  despues:   " + (ValorReg $claveExp 'ShowSyncProviderNotifications'))
CorrerApp '--undo-last' | Where-Object { $_ } | ForEach-Object { LogCat "  $_" }
LogCat ("  restaurado:" + (ValorReg $claveExp 'ShowSyncProviderNotifications'))

LogCat "== clean.wintemp (limpieza, no reversible) =="
$rutaTemp = 'C:\Windows\Temp'
$archivo = Join-Path $rutaTemp 'bootscope-lab.bin'
try {
    [IO.File]::WriteAllBytes($archivo, (New-Object byte[] (5MB)))
    LogCat ("  archivo de prueba: creado (5 MB)")
} catch {
    LogCat ("  archivo de prueba: no se pudo crear ($($_.Exception.Message))")
}
CorrerApp '--apply-check clean.wintemp --yes' | Where-Object { $_ } | ForEach-Object { LogCat "  $_" }
LogCat ("  archivo despues:   " + (Test-Path $archivo))

LogCat "== int.takeown (menu contextual) =="
$clave = 'HKLM:\SOFTWARE\Classes\*\shell\BootScopeTakeOwn'
LogCat ("  antes:     " + (Test-Path -LiteralPath $clave))
CorrerApp '--apply-check int.takeown --yes' | Where-Object { $_ } | ForEach-Object { LogCat "  $_" }
LogCat ("  despues:   " + (Test-Path -LiteralPath $clave))
CorrerApp '--undo-last' | Where-Object { $_ } | ForEach-Object { LogCat "  $_" }
LogCat ("  restaurado:" + (Test-Path -LiteralPath $clave))

$fallosCat = (Get-Content $cat -ErrorAction SilentlyContinue | Select-String 'FALLO|no existe').Count
Log "  fallos del catalogo: $fallosCat"

# 5) interfaz
Log ""
Log "[4/6] Test de interfaz"
if (Test-Path (Join-Path $raiz 'bootscope.exe')) {
    Start-Process -FilePath (Join-Path $raiz 'bootscope.exe') -ArgumentList '--selftest' `
        -Wait -WindowStyle Hidden
    $uiLog = Join-Path $env:TEMP 'bootscope-selftest.log'
    if (Test-Path $uiLog) {
        Copy-Item $uiLog (Join-Path $res 'ui.txt') -Force
        Get-Content $uiLog | ForEach-Object { Log "  $_" }
    }
}

# 6) estado final
Log ""
Log "[5/6] Reporte final"
if (Test-Path (Join-Path $raiz 'bootscope.exe')) {
    Start-Process -FilePath (Join-Path $raiz 'bootscope.exe') `
        -ArgumentList "--report `"$res\despues.json`"" -Wait -WindowStyle Hidden
    Log "  escrito despues.json"
}

$resumen = Join-Path $res 'resumen.txt'
@(
    $marca,
    "equipo: $env:COMPUTERNAME",
    "usuario: $env:USERNAME",
    "motor: exit code = $codigo",
    "catalogo: fallos = $fallosCat",
    "reportes: antes.json / despues.json",
    "log completo: sesion.txt"
) | Set-Content -Path $resumen -Encoding UTF8

Log ""
Log "[6/6] Listo. Resultados en C:\lab\lab\resultados"
Write-Host ""
Write-Host "  Abriendo BootScope dentro del Sandbox..." -ForegroundColor Cyan
Start-Process -FilePath (Join-Path $raiz 'bootscope.exe')

