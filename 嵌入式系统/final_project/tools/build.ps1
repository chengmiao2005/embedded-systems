param([Parameter(Mandatory=$true)][string]$CompilerRoot)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$build = Join-Path $root 'BuildCheck'
$compiler = Join-Path $CompilerRoot 'bin\armcl.exe'
if (!(Test-Path -LiteralPath $compiler)) { throw 'Supply -CompilerRoot with the TI ARM compiler folder.' }
[void][IO.Directory]::CreateDirectory($build)
$flags = @('-mv7M4','--code_state=16','--float_support=FPv4SPD16','-me','--abi=eabi','--gcc','--define=PART_TM4C123GH6PM','--define=TARGET_IS_BLIZZARD_RB1',"--include_path=$root","--include_path=$CompilerRoot\include","--obj_directory=$build",'-g')
$objects = foreach ($file in Get-ChildItem -LiteralPath $root -Filter '*.c' -File) {
    & $compiler @flags --compile_only $file.FullName | Out-Host
    if ($LASTEXITCODE) { throw "Compile failed: $($file.Name)" }
    Join-Path $build ($file.BaseName + '.obj')
}
& $compiler @flags -z --rom_model --heap_size=0 --stack_size=1024 "--output_file=$build\CardDealer_CCS.out" "--map_file=$build\CardDealer_CCS.map" "--search_path=$CompilerRoot\lib" @objects (Join-Path $root 'tm4c123gh6pm.cmd') (Join-Path $root 'driverlib\ccs\Debug\driverlib.lib') '--library=rtsv7M4_T_le_v4SPD16_eabi.lib'
if ($LASTEXITCODE) { throw 'Link failed.' }
Write-Output "Built $build\CardDealer_CCS.out"
