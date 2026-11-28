Set-Location "C:\LIFE PILOT"
Get-Process LifePilot -ErrorAction SilentlyContinue | Stop-Process

cmake -S backend -B build-mingw -G "MinGW Makefiles"
if ($LASTEXITCODE -ne 0) { Write-Host "Configure failed"; exit 1 }
cmake --build build-mingw
if ($LASTEXITCODE -ne 0) { Write-Host "Build failed"; exit 1 }

$mysql = "C:\Program Files\MySQL\MySQL Server 8.0"
Copy-Item "$mysql\lib\libmysql.dll","$mysql\bin\libssl*.dll","$mysql\bin\libcrypto*.dll" build-mingw -Force
$dll = Get-ChildItem backend\third_party\libsodium -Recurse -Filter libsodium-26.dll |
    Where-Object FullName -match 'win64' | Select-Object -First 1
if (-not $dll) { Write-Host "libsodium DLL not found"; exit 1 }
Copy-Item $dll.FullName build-mingw -Force

$secure = Read-Host "App DB password" -AsSecureString
$env:DB_PASSWORD = [System.Net.NetworkCredential]::new("", $secure).Password
Start-Process "http://localhost:8080/login.html"
Write-Host "Server starting... stop panna Ctrl + C"
.\build-mingw\LifePilot.exe
Write-Host "Server stopped. Exit code: $LASTEXITCODE"
