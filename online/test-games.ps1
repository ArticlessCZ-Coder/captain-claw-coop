# Exercise the release binaries through SDL's regular keyboard event path.
param([Parameter(Mandatory=$true)][string]$Endpoint)
$ErrorActionPreference='Stop'
if ($Endpoint -notmatch '^http://127\.0\.0\.1:\d+$') {throw 'Local test only'}
Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public class GameKeys {
    delegate bool Callback(IntPtr window, IntPtr ignored);
    [DllImport("user32.dll")] static extern bool EnumWindows(Callback callback,IntPtr data);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr window,out uint process);
    [DllImport("user32.dll")] static extern bool PostMessage(IntPtr window,int msg,int key,int info);
    [DllImport("user32.dll")] static extern uint MapVirtualKey(uint key,uint mode);
    [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr window,System.Text.StringBuilder text,int max);
    public static void Tap(int game,int key) {
        bool sent=false;
        EnumWindows(delegate(IntPtr window,IntPtr ignored) {
            uint process; GetWindowThreadProcessId(window,out process);
            if (process!=game) return true;
            var text=new System.Text.StringBuilder(100);
            GetClassName(window,text,100);
            if(text.ToString()!="SDL_app")return true;
            int bits = ((int)MapVirtualKey((uint)key,0)<<16)|1;
            if(key==40)bits|=1<<24; // extended down arrow
            sent=PostMessage(window,256,key,bits) && PostMessage(window,257,key,bits|unchecked((int)0xc0000000));
            return false;
        },IntPtr.Zero);
        if(!sent)throw new Exception("Test window not available");
    }
}
'@
$src = (Resolve-Path "$PSScriptRoot\..\Build_Release").Path
# A running checkout may lock the game binary. Allow an isolated build.
if ($env:CLAW_TEST_SOURCE) {$src=(Resolve-Path -LiteralPath $env:CLAW_TEST_SOURCE).Path}
$root = (Resolve-Path ([IO.Path]::GetTempPath())).Path
$name='claw-room-'+[guid]::NewGuid().ToString('N')
$dir=(New-Item -ItemType Directory -Path (Join-Path $root $name)).FullName
$games=@()
function Wait-GameLog($side,$pattern){
    $limit=[DateTime]::UtcNow.AddSeconds(35)
    do {
        if ($games[$side].HasExited) {throw "Game $side exited"}
        Start-Sleep -Milliseconds 100
        $log=Get-Content "$dir\$side\log.txt" -Raw -ErrorAction SilentlyContinue
        if ($log -match $pattern) {return}
    } while ([DateTime]::UtcNow -lt $limit)
    throw "Timeout $side waiting for $pattern"
}
function Send-GameKey($side,[int]$key){
    [GameKeys]::Tap($games[$side].Id,$key)
    Start-Sleep -Milliseconds 110
}
try {
    foreach ($side in 0,1) {
        $dst=(New-Item -ItemType Directory -Path "$dir\$side").FullName
        Get-ChildItem -LiteralPath $src -File | Where-Object {
            $_.Extension -in '.dll','.ttf','.rez','.zip','.tga' -or
            $_.Name -in 'config.xml','MENU.xml','MidiProc.exe','openclaw-coop.exe','claw-link.exe'
        } | Copy-Item -Destination $dst
        Copy-Item "$src\scarlet-frames" -Destination $dst -Recurse
        foreach ($folder in 'scarlet-voice','duo-voice'){
            Copy-Item "$src\$folder" -Destination $dst -Recurse
        }
        Set-Content -LiteralPath "$dst\online-service.txt" -Value $Endpoint -Encoding ASCII
        if ($side -eq 0) {
            # Only the host has unlocked Battlements.
            $save='<GameSaves><Level><LevelNumber>2</LevelNumber><LevelName>Test</LevelName><Checkpoint><CheckpointNumber>0</CheckpointNumber><Score>0</Score><Health>100</Health><Lives>3</Lives><BulletCount>10</BulletCount><MagicCount>5</MagicCount><DynamiteCount>3</DynamiteCount><ScarletHealth>100</ScarletHealth><ScarletWeapon>0</ScarletWeapon></Checkpoint></Level></GameSaves>'
            Set-Content -LiteralPath "$dst\COOP-SAVES.XML" -Value $save -Encoding ASCII
        }
        $games+=Start-Process "$dst\openclaw-coop.exe" -WorkingDirectory $dst -WindowStyle Hidden -PassThru
    }
    foreach ($side in 0,1) {
        Wait-GameLog $side 'Changing to: 3'
        Send-GameKey $side 77 # M
        Wait-GameLog $side 'MenuPage_Multiplayer'
        Send-GameKey $side 79 # O
        Wait-GameLog $side 'MenuPage_OnlineCoop'
    }
    Send-GameKey 0 72 # Host
    Send-GameKey 1 74 # Join
    $pending=[Console]::In.ReadLineAsync()
    if (!$pending.Wait(15000)) {throw 'No room created'}
    $code=$pending.Result
    if ($code -notmatch '^[A-HJ-NP-Z2-9]{8}$'){throw 'Invalid test room'}
    foreach ($c in $code.ToCharArray()) {Send-GameKey 1 ([int]$c)}
    Send-GameKey 1 13
    $route = if ($env:CLAW_FORCE_RELAY -eq '1') {'Relay connected'} else {'WebRTC connected'}
    Wait-GameLog 0 $route
    Wait-GameLog 1 $route
    Wait-GameLog 0 'MenuPage_LocalCoop'
    Send-GameKey 0 13
    Wait-GameLog 0 'MenuPage_SinglePlayer_NewGame'
    Send-GameKey 0 40
    Send-GameKey 0 13
    Wait-GameLog 0 'Partner joined'
    Wait-GameLog 1 'Received 20 complete frames'
    Wait-GameLog 0 'Scarlet regrouped'
    Wait-GameLog 1 'Remote voice played'
    Wait-GameLog 0 'First RTT'
    foreach ($side in 0,1) {
        Send-GameKey $side 114 # F3
        Wait-GameLog $side 'Stats on'
        Send-GameKey $side 114
        Wait-GameLog $side 'Stats off'
    }
    Send-GameKey 0 17 # Left Ctrl attacks
    Wait-GameLog 1 'Remote effect played'
    foreach ($side in 0,1){Wait-GameLog $side 'Level name: Claw - Level 2'}
    if(Test-Path "$dir\1\COOP-SAVES.XML"){throw 'Guest wrote saves'}
    # Guest Escape must close the link, not the application.
    Send-GameKey 1 27
    foreach ($side in 0,1) {Wait-GameLog $side '(?s)Changing to: 5.*Changing to: 3'}
    "PASS two Windows games via Host Game, Join Game, $route and guest exit"
} finally {
    foreach ($p in $games) {
        if (!$p.HasExited){$p.Kill();$p.WaitForExit()}
        $p.Dispose()
    }
    Start-Sleep -Milliseconds 700
    foreach($side in 0,1){
        Get-Content "$dir\$side\log.txt" -ErrorAction SilentlyContinue | Select-String '\[ONLINE\]|\[MENU\]|Changing to:|FATAL|ERROR' | Select-Object -Last 14
    }
    Get-Process MidiProc,claw-link -ErrorAction SilentlyContinue | Where-Object {
        $_.Path -and $_.Path.StartsWith($dir+'\',[StringComparison]::OrdinalIgnoreCase)
    } | ForEach-Object {$_.Kill();$_.WaitForExit()}
    if ((Resolve-Path -LiteralPath $dir).Path -eq (Join-Path $root $name)){
        Remove-Item -LiteralPath $dir -Recurse -Force
    }
}
