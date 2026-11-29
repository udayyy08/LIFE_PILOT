# LifePilot security test. Server odikittu irukkanum.
# Creates 2 dummy accounts (sectest_...) in your local database.

$base = "http://127.0.0.1:8080"
$script:passed = 0
$script:failed = 0

function Invoke-Api($method, $path, $session, $body) {
    $p = @{ Uri = "$base$path"; Method = $method; UseBasicParsing = $true }
    if ($session) { $p.WebSession = $session }
    if ($body) {
        $p.Body = ($body | ConvertTo-Json)
        $p.ContentType = "application/json"
    }
    try {
        $r = Invoke-WebRequest @p
        return @{ Code = [int]$r.StatusCode; Text = [string]$r.Content; Cookie = [string]$r.Headers["Set-Cookie"] }
    } catch {
        if ($_.Exception.Response) {
            return @{ Code = [int]$_.Exception.Response.StatusCode; Text = ""; Cookie = "" }
        }
        throw
    }
}

function Check($name, $ok) {
    if ($ok) {
        $script:passed++
        Write-Host "PASS  $name" -ForegroundColor Green
    } else {
        $script:failed++
        Write-Host "FAIL  $name" -ForegroundColor Red
    }
}

function New-Session($token) {
    $s = New-Object Microsoft.PowerShell.Commands.WebRequestSession
    $s.Cookies.Add((New-Object System.Net.Cookie("session", $token, "/", "127.0.0.1")))
    return $s
}

function New-TestUser($label) {
    $email = "sectest_${label}_$(Get-Random)@example.com"
    $password = "Dummy-$(Get-Random)-Pass"
    $user = @{ name = "Test $label"; email = $email; password = $password }

    $r = Invoke-Api "POST" "/api/register" $null $user
    Check "Register user $label" ($r.Code -eq 201)
    $r = Invoke-Api "POST" "/api/register" $null $user
    Check "Duplicate email rejected ($label)" ($r.Code -eq 400)

    $r = Invoke-Api "POST" "/api/login" $null @{ email = $email; password = "wrong-password" }
    Check "Wrong password rejected ($label)" ($r.Code -eq 401)

    $r = Invoke-Api "POST" "/api/login" $null @{ email = $email; password = $password }
    Check "Login user $label" ($r.Code -eq 200)
    Check "Cookie is HttpOnly + SameSite ($label)" (($r.Cookie -match "HttpOnly") -and ($r.Cookie -match "SameSite=Strict"))
    if ($r.Cookie -notmatch "session=([0-9a-f]{64})") { throw "No session cookie. Stopping." }
    $token = $Matches[1]
    return @{ Token = $token; Session = (New-Session $token) }
}

try { $health = Invoke-Api "GET" "/api/health" $null $null }
catch { Write-Host "Server not running. Start run.ps1 first." -ForegroundColor Red; return }

Write-Host "`n--- Login required ---"
foreach ($path in "/api/me", "/api/tasks", "/api/profile", "/api/tracking?date=2026-01-01") {
    $r = Invoke-Api "GET" $path $null $null
    Check "No login = 401 for $path" ($r.Code -eq 401)
}
$r = Invoke-Api "GET" "/api/me" (New-Session ("a" * 64)) $null
Check "Fake session token rejected" ($r.Code -eq 401)
$r = Invoke-Api "POST" "/api/login" $null @{ email = "' OR '1'='1"; password = "' OR '1'='1" }
Check "SQL injection login rejected" ($r.Code -eq 401)

Write-Host "`n--- Accounts ---"
$a = New-TestUser "A"
$b = New-TestUser "B"
$r = Invoke-Api "GET" "/api/profile" $a.Session $null
Check "Profile has no password data" (($r.Code -eq 200) -and ($r.Text -notmatch "password|argon2"))

Write-Host "`n--- User B cannot touch user A data ---"
$today = Get-Date -Format "yyyy-MM-dd"
$r = Invoke-Api "POST" "/api/tasks" $a.Session @{ task_name = "A private task"; task_date = $today }
Check "A creates task" ($r.Code -eq 201)
$taskId = ($r.Text | ConvertFrom-Json).task_id

$r = Invoke-Api "GET" "/api/tasks" $b.Session $null
Check "B cannot see A task" (($r.Code -eq 200) -and ($r.Text -notmatch "A private task"))
$hack = @{ task_name = "hacked"; task_date = $today; status = "Completed" }
$r = Invoke-Api "PUT" "/api/tasks/$taskId" $b.Session $hack
Check "B cannot edit A task" ($r.Code -eq 404)
$r = Invoke-Api "DELETE" "/api/tasks/$taskId" $b.Session $null
Check "B cannot delete A task" ($r.Code -eq 404)
$r = Invoke-Api "GET" "/api/tasks" $a.Session $null
Check "A task unchanged" (($r.Text -match "A private task") -and ($r.Text -notmatch "hacked"))

$track = @{ date = $today; water_glasses = 9; sleep_hours = 7; study_hours = 2; workout_done = $true }
$r = Invoke-Api "PUT" "/api/tracking" $a.Session $track
Check "A saves tracking" ($r.Code -eq 200)
$r = Invoke-Api "GET" "/api/tracking?date=$today" $b.Session $null
Check "B cannot see A tracking" (($r.Code -eq 200) -and (@(($r.Text | ConvertFrom-Json).history).Count -eq 0))

Write-Host "`n--- Bad input rejected ---"
$r = Invoke-Api "POST" "/api/tasks" $a.Session @{ task_name = "   "; task_date = $today }
Check "Empty task name" ($r.Code -eq 400)
$r = Invoke-Api "POST" "/api/tasks" $a.Session @{ task_name = ("x" * 151); task_date = $today }
Check "Task name too long" ($r.Code -eq 400)
$r = Invoke-Api "POST" "/api/tasks" $a.Session @{ task_name = "t"; task_date = "2026-13-45" }
Check "Impossible date" ($r.Code -eq 400)
$r = Invoke-Api "PUT" "/api/tasks/$taskId" $a.Session @{ task_name = "t"; task_date = $today; status = "Done" }
Check "Wrong task status" ($r.Code -eq 400)
$bad = $track.Clone(); $bad.water_glasses = -1
Check "Negative water" ((Invoke-Api "PUT" "/api/tracking" $a.Session $bad).Code -eq 400)
$bad = $track.Clone(); $bad.sleep_hours = 25
Check "Sleep above 24" ((Invoke-Api "PUT" "/api/tracking" $a.Session $bad).Code -eq 400)
$goals = @{ water_goal = 8; sleep_goal = 8; study_goal = 2; workout_goal = 8 }
Check "Workout goal above 7" ((Invoke-Api "PUT" "/api/goals" $a.Session $goals).Code -eq 400)

Write-Host "`n--- Private files and logout ---"
foreach ($path in "/run.ps1", "/backend/src/main.cpp") {
    Check "File not public: $path" ((Invoke-Api "GET" $path $null $null).Code -eq 404)
}
$r = Invoke-Api "POST" "/api/logout" $a.Session $null
Check "Logout" ($r.Code -eq 200)
$r = Invoke-Api "GET" "/api/me" (New-Session $a.Token) $null
Check "Old token dead after logout" ($r.Code -eq 401)

Write-Host "`nPassed: $script:passed   Failed: $script:failed"
