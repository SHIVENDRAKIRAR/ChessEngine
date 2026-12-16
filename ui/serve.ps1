param([ValidateRange(0,65535)][int]$Port = 0, [switch]$OpenBrowser)

$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$hash = [Security.Cryptography.SHA256]::Create()
$id = [BitConverter]::ToString($hash.ComputeHash([Text.Encoding]::UTF8.GetBytes($root.ToLowerInvariant()))).Replace('-','').Substring(0,16)
$cache = Join-Path $env:LOCALAPPDATA "ChessEngine\$id"
New-Item -ItemType Directory -Force $cache | Out-Null
$address = Join-Path $cache 'port.txt'
function Open-Board($url) {
    $browsers = @("$env:ProgramFiles\Google\Chrome\Application\chrome.exe",
        "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe",
        "$env:LOCALAPPDATA\Google\Chrome\Application\chrome.exe")
    foreach ($browser in $browsers) {
        if (Test-Path $browser) {
            Start-Process $browser -ArgumentList @("--user-data-dir=`"$(Join-Path $cache browser)`"", '--no-proxy-server','--no-first-run', "--app=$url")
            return
        }
    }
    Start-Process $url
}
$mutex = [Threading.Mutex]::new($false,"Local\ChessBoard-$id")
try { $owner = $mutex.WaitOne(0) } catch [Threading.AbandonedMutexException] { $owner = $true }
if (!$owner) {
    for ($i=0; $i -lt 100; $i++) {
        if (Test-Path $address) {
            $existing = Get-Content $address -ErrorAction SilentlyContinue
            if ($existing -match '^\d+\z') {
                $url = "http://127.0.0.1:${existing}/"
                $probe = [Net.WebClient]::new()
                $probe.Proxy = $null
                try { $valid = $probe.DownloadString($url).Contains('<title>ChessEngine Board</title>') } catch { $valid = $false } finally { $probe.Dispose() }
                if ($valid) {
                    if ($OpenBrowser) { Open-Board $url }
                    Write-Host "Board already running at $url"
                    return
                }
            }
        }
        Start-Sleep -Milliseconds 300
    }
    throw 'The existing board server did not finish starting.'
}
$engine = Join-Path $cache 'engine.exe'
$listener = $null
function Get-BoardState($fen, $move) {
    $ErrorActionPreference = 'Continue'
    if ($move) {
        $fen = & $engine --play-move $move --fen $fen 2>$null
        if ($LASTEXITCODE) { return }
    }
    $status = & $engine --status $fen 2>$null
    if ($LASTEXITCODE) { return }
    $moves = @(& $engine --moves --fen $fen 2>$null)
    if ($LASTEXITCODE -eq 0) { return @{fen = $fen; moves = $moves; check = ($status -eq "check")} }
}

try {
    Remove-Item -LiteralPath $address -ErrorAction SilentlyContinue
    $compiler = (Get-Command g++ -ErrorAction SilentlyContinue).Source
    if (!$compiler) { $compiler = 'C:\msys64\ucrt64\bin\g++.exe' }
    if (!(Test-Path $compiler)) { throw 'Install MSYS2 UCRT64 g++ or add g++ to PATH.' }
    $env:Path = (Split-Path $compiler) + ';' + $env:Path
    $include = Join-Path $root 'include'
    $sources = Get-ChildItem (Join-Path $root 'src') -Filter *.cpp
    $inputs = @($sources) + @(Get-ChildItem $include -Filter *.hpp)
    if (!(Test-Path $engine) -or ($inputs | Where-Object LastWriteTimeUtc -gt (Get-Item $engine).LastWriteTimeUtc)) {
        $pending = Join-Path $cache 'building.exe'
        & $compiler -std=c++17 -O2 -I $include @($sources.FullName) -o $pending
        if ($LASTEXITCODE) { throw 'Compilation failed. See compiler output above.' }
        Move-Item -Force $pending $engine
    }
    $listener = [Net.Sockets.TcpListener]::new([Net.IPAddress]::Loopback,$Port)
    try { $listener.Start() } catch [Net.Sockets.SocketException] {
        $listener.Stop()
        $listener = [Net.Sockets.TcpListener]::new([Net.IPAddress]::Loopback,0)
        $listener.Start()
    }
    $Port = $listener.LocalEndpoint.Port
    $url = "http://127.0.0.1:${Port}/"
    Set-Content $address $Port
    if ($OpenBrowser) { Open-Board $url }
    Write-Host "Chess board is at $url (Ctrl+C to stop)"
    while ($true) {
        $client = $listener.AcceptTcpClient()
        try {
            $stream = $client.GetStream()
            $stream.ReadTimeout = 2000
            $stream.WriteTimeout = 2000
            $reader = [IO.StreamReader]::new($stream)
            $line = $reader.ReadLine()
            $hostHeader = $null
            for ($i = 0; $i -lt 60; $i++) {
                $header = $reader.ReadLine()
                if (!$header) { break }
                if ($header -match '^Host: (.+)$') { $hostHeader = $Matches[1] }
            }
            $status = '400 Bad Request'
            $kind = 'text/plain'
            $body = 'Invalid request.'
            if ($hostHeader -eq "127.0.0.1:${Port}" -and $line.Length -le 2048 -and
                $line -match '^GET (/[A-Za-z0-9%?&=+._/-]*) HTTP/1\.[01]$') {
                $target = $Matches[1]
                if ($target -eq '/') {
                    $status = '200 OK'
                    $kind = 'text/html'
                    $body = Get-Content -LiteralPath (Join-Path $PSScriptRoot board.html) -Raw -Encoding UTF8
                } elseif ($target -match '^/moves\?') {
                    $query = @{}
                    foreach ($pair in $target.Substring(7).Split('&')) {
                        $key, $value = $pair -split '=', 2
                        if ($value) { $query[$key] = [Net.WebUtility]::UrlDecode($value) }
                    }
                    $fen = $query['fen']
                    $move = $query['move']
                    $depth = $query['depth']
                    if (!$query.ContainsKey('depth')) { $depth = '4' }
                    $body = 'Invalid position or illegal move.'
                    if ($depth -cmatch '^[1-8]\z' -and $fen -and $fen.Length -le 128 -and
                        $fen -match '^[PNBRQKpnbrqk1-8/]+ [wb] [KQkq-]+ (-|[a-h][36]) [0-9]+ [0-9]+\z' -and
                        (!$move -or $move -cmatch '^[a-h][1-8][a-h][1-8][nbrq]?\z')) {
                        $state = Get-BoardState $fen $move
                        if ($state -and $query['analyze'] -eq '1' -and $state.moves.Count) {
                            $answer = & $engine --bench-stats-tt $depth --fen $state.fen
                            if ($LASTEXITCODE) { throw 'Search failed' }
                            $moveText,$score,$nodes,$probes,$hits,$cutoffs,$ns,$bytes = $answer -split ' '
                            $state.best = $moveText
                            $state.analysis = @{depth=[int]$depth; nodes=[long]$nodes;
                                ms=[math]::Round([long]$ns / 1e6,1); score=[int]$score}
                        }
                        if ($state) {
                            $status = '200 OK'
                            $kind = 'application/json'
                            $body = $state | ConvertTo-Json -Compress
                        }
                    }
                } else {
                    $status = '404 Not Found'
                    $body = 'Not found.'
                }
            }
            $bytes = [Text.Encoding]::UTF8.GetBytes($body)
            $crlf = [string][char]13 + [char]10
            $headers = [Text.Encoding]::ASCII.GetBytes((@("HTTP/1.1 $status",
                "Content-Type: $kind; charset=utf-8", "Content-Length: $($bytes.Length)",
                'Connection: close', '', '') -join $crlf))
            $stream.Write($headers, 0, $headers.Length)
            $stream.Write($bytes, 0, $bytes.Length)
        } catch {
            Write-Verbose $_
        } finally {
            $client.Dispose()
        }
    }
} finally {
    if ($listener) { $listener.Stop() }
    Remove-Item -LiteralPath $address -ErrorAction SilentlyContinue
    Remove-Item -LiteralPath (Join-Path $cache building.exe) -ErrorAction SilentlyContinue
    $mutex.ReleaseMutex()
    $mutex.Dispose()
}
