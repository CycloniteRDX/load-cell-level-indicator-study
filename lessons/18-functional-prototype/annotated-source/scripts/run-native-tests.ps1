# COPIA DIDÁCTICA DE v1.0-functional-prototype
#
# Este script no forma parte del firmware que se graba en el ATmega328P. Es una
# herramienta de desarrollo ejecutada por PowerShell en el ordenador. Su misión
# es convertir ocho órdenes independientes de PlatformIO en una única regresión
# reproducible y con resultado global apto para automatización.
#
# La copia conserva todas las instrucciones efectivas del tag. Las líneas que
# comienzan por # son comentarios añadidos para el repositorio de estudio.

# CmdletBinding convierte el script en un script avanzado. En esta versión no
# se consumen parámetros, pero la pareja CmdletBinding/param deja explícita la
# cabecera y permite ampliar el contrato en el futuro sin reorganizar el cuerpo.
[CmdletBinding()]
param()

# StrictMode hace visibles errores que de otro modo PowerShell podría tolerar,
# como leer una variable no inicializada. "Latest" solicita las comprobaciones
# más estrictas que ofrezca la versión de PowerShell que ejecute el archivo.
Set-StrictMode -Version Latest

# Muchos cmdlets producen errores no terminantes por defecto. Al convertirlos
# en terminantes, un fallo de infraestructura no permite que el script siga
# mostrando una regresión aparentemente válida. Esta preferencia no sustituye
# la comprobación explícita de $LASTEXITCODE para programas nativos como pio.
$ErrorActionPreference = "Stop"


# PowerShell no exige declarar el tipo de retorno. Esta función devuelve por el
# pipeline una cadena: la ruta del ejecutable de PlatformIO localizada.
function Find-PlatformIO
{
    # Get-Command consulta la resolución normal del shell. CommandType limita la
    # búsqueda a aplicaciones y evita aceptar, por ejemplo, una función llamada
    # pio. SilentlyContinue permite probar la alternativa sin imprimir un error
    # cuando el programa no está en PATH.
    $command =
        Get-Command `
            -Name "pio" `
            -CommandType Application `
            -ErrorAction SilentlyContinue

    # $null representa ausencia de objeto. -ne significa "not equal". Si se
    # encontró la aplicación, Source contiene la ruta ejecutable resuelta.
    if ($null -ne $command)
    {
        return $command.Source
    }

    # Join-Path evita concatenar manualmente separadores. El fallback refleja la
    # instalación típica de PlatformIO creada por la extensión de VS Code en
    # Windows: <usuario>/.platformio/penv/Scripts/pio.exe.
    $defaultPath =
        Join-Path `
            $HOME `
            ".platformio\penv\Scripts\pio.exe"

    # LiteralPath trata la ruta exactamente como texto y no interpreta posibles
    # caracteres comodín. Si el archivo existe, la función devuelve esa ruta.
    if (Test-Path -LiteralPath $defaultPath)
    {
        return $defaultPath
    }

    # @" ... "@ es un here-string expandible: $defaultPath se sustituye por su
    # valor. throw produce un error terminante y evita intentar los tests sin
    # una herramienta conocida.
    throw @"
PlatformIO Core was not found.

Add PlatformIO to PATH or install the PlatformIO VS Code extension.

Expected fallback path:
$defaultPath
"@
}


# La salida de la función se asigna a una variable. No se invoca un proceso
# todavía; solo se conserva la ruta que después usará el operador &.
$platformIO =
    Find-PlatformIO

# @(... ) crea un array ordenado. Sus elementos son exactamente los nombres de
# entorno declarados en platformio.ini. El orden va desde módulos pequeños hasta
# capas más integradas; no altera la cobertura, pero hace la salida predecible.
$testEnvironments = @(
    "native_button",
    "native_hx711",
    "native_level_indicator",
    "native_operation_indicator",
    "native_scale",
    "native_calibration_storage",
    "native_console",
    "native_time_delay"
)

# completedSuites solo aumenta después de un exit code cero. Count procede del
# objeto array y vale ocho en esta versión.
$completedSuites = 0
$totalSuites = $testEnvironments.Count


# Write-Host se usa para interfaz humana. Estas líneas no son la evidencia de
# éxito: la evidencia automatizable será el código de salida final del proceso.
Write-Host ""
Write-Host "Load Cell Level Indicator"
Write-Host "Native regression"
Write-Host "PlatformIO: $platformIO"
Write-Host ""


# foreach recorre secuencialmente los ocho nombres. El diseño es fail-fast: una
# suite fallida detiene el proceso y las posteriores no se ejecutan en esa ronda.
foreach ($environment in $testEnvironments)
{
    # -f es el operador de formato. {0}, {1} y {2} reciben el número de suite,
    # el total y el nombre del entorno sin construir la cadena con múltiples +.
    Write-Host (
        "[{0}/{1}] Running {2}" -f
        ($completedSuites + 1),
        $totalSuites,
        $environment
    )

    # & es el call operator: ejecuta la ruta almacenada en $platformIO. Los
    # backticks continúan la misma orden en las líneas siguientes. Para cada
    # iteración la orden efectiva es: pio test -e <environment>.
    & $platformIO `
        test `
        -e $environment

    # $LASTEXITCODE contiene el código devuelto por el último programa nativo.
    # Se copia inmediatamente para que ningún otro ejecutable lo sustituya antes
    # de evaluarlo.
    $testExitCode =
        $LASTEXITCODE

    # Cualquier valor distinto de cero representa fallo del entorno, del build,
    # del runner o de al menos una prueba. El script no intenta adivinar cuál:
    # conserva el código original para el proceso que lo haya invocado.
    if ($testExitCode -ne 0)
    {
        Write-Host ""

        # Console.Error escribe en stderr. La concatenación se reparte para que
        # el mensaje incluya el nombre exacto y el código observado.
        [Console]::Error.WriteLine(
            "Native regression failed in environment " +
            "'$environment' with exit code $testExitCode."
        )

        exit $testExitCode
    }

    # El preincremento ocurre únicamente tras éxito. No cambia la lógica frente
    # a $completedSuites++, pero hace explícito el nuevo valor de la variable.
    ++$completedSuites

    Write-Host ""
}


# Llegar aquí demuestra que los ocho comandos devolvieron cero. La cifra 177 es
# un inventario esperado mostrado como texto; el script no analiza la salida de
# Unity para volver a contar casos individuales.
Write-Host "Native regression completed successfully."
Write-Host "Suites passed: $completedSuites/$totalSuites"
Write-Host "Expected project test inventory: 177 tests"
Write-Host ""

# Cero comunica éxito a PowerShell, VS Code, una terminal o un futuro CI.
exit 0
