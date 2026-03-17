# UR5 Digital Twin Build Script

param (
    [switch]$Clean,
    [switch]$Run,
    [switch]$Verbose
)

$ErrorActionPreference = "Stop"

# Configuration
$PresetName = "windows-msvc-vcpkg"
$ExeName = "UR5_DigitalTwin.exe"

function Print-Msg ($Text, $Color="Green") {
    Write-Host ">>> $Text" -ForegroundColor $Color
}

# 1. Check CMake
if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) {
    Print-Msg "Error: cmake not found" "Red"
    exit 1
}

# 2. Clean
$BuildDir = "build/$PresetName"
if ($Clean -and (Test-Path $BuildDir)) {
    Print-Msg "Cleaning..." "Yellow"
    Remove-Item -Path $BuildDir -Recurse -Force
}

# 3. Configure
Print-Msg "Step 1/3: Configuring..."
try {
    cmake --preset $PresetName
    if ($LASTEXITCODE -ne 0) { throw "Config failed" }
} catch {
    Print-Msg "Config failed" "Red"
    exit 1
}

# 4. Build
Print-Msg "Step 2/3: Building..."
try {
    if ($Verbose) {
        cmake --build --preset $PresetName --verbose
    } else {
        cmake --build --preset $PresetName
    }  
  
    if ($LASTEXITCODE -ne 0) { throw "Build failed" }
} catch {
    Print-Msg "Build failed" "Red"
    exit 1
}

Print-Msg "Build Success"

# 5. Run
if ($Run) {    
    $PossiblePaths = @(  
        "$BuildDir/$ExeName",
        "$BuildDir/Debug/$ExeName",
        "$BuildDir/Release/$ExeName"  
    )

    $ExePath = $null
    foreach ($path in $PossiblePaths) {
        if (Test-Path $path) {
            $ExePath = $path
            break
        }
    }

    if ($ExePath) {
        Print-Msg "Step 3/3: Running" "Cyan"
        
        # Add DLL paths to environment PATH
         $QtBinPath = "D:\QT\6.7.3\msvc2022_64\bin"
         $QtPluginPath = "D:\QT\6.7.3\msvc2022_64\plugins"
         $RtdeBinPath = "$BuildDir\3rdparty\ur_rtde\Debug"
         if ($ExePath -like "*Release*") {
             $RtdeBinPath = "$BuildDir\3rdparty\ur_rtde\Release"
         }
         
         $OldPath = $env:PATH
         $OldPluginPath = $env:QT_QPA_PLATFORM_PLUGIN_PATH
         $env:PATH = "$QtBinPath;$RtdeBinPath;$env:PATH"
         $env:QT_QPA_PLATFORM_PLUGIN_PATH = "$QtPluginPath\platforms"
         
         try {
             Start-Process $ExePath -Wait
         } finally {
             $env:PATH = $OldPath
             $env:QT_QPA_PLATFORM_PLUGIN_PATH = $OldPluginPath
         }
    } else {
        Print-Msg "Warning: Not found" "Yellow"
    }
}
