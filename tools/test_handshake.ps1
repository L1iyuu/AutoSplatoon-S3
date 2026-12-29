<#
.SYNOPSIS
    Test the AutoSplatoon-S3 serial handshake (and optionally button frames).

.DESCRIPTION
    Opens the serial port at 19200 8N1, performs the AutoSplatoon
    "Chocolate" handshake and reports the received bytes.

    By default only neutral (blank) state frames are sent, so no button is
    pressed. Use -SendTestInputs to additionally send an A press and a D-pad
    right press (which will move the cursor on a connected Switch).

.PARAMETER PortName
    Serial port of the ESP32-S3 CH343 interface, for example COM3.

.PARAMETER Baud
    Serial baud rate, 19200 by default.

.PARAMETER SendTestInputs
    Also send A and D-pad right test frames. Off by default for safety.

.EXAMPLE
    .\test_handshake.ps1 -PortName COM3

.EXAMPLE
    .\test_handshake.ps1 -PortName COM3 -SendTestInputs
#>
param(
    [string]$PortName = "COM3",
    [int]$Baud = 19200,
    [switch]$SendTestInputs
)

function Get-Crc8([byte]$crc, [byte]$b) {
    [int]$data = $crc -bxor $b
    for ($i = 0; $i -lt 8; $i++) {
        if ($data -band 0x80) { $data = (($data -shl 1) -band 0xFF) -bxor 0x07 }
        else { $data = ($data -shl 1) -band 0xFF }
    }
    return [byte]$data
}

function New-Frame([byte]$high, [byte]$low, [byte]$hat) {
    $f = [byte[]]@($high, $low, $hat, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00)
    $c = [byte]0
    for ($i = 0; $i -lt 8; $i++) { $c = Get-Crc8 $c $f[$i] }
    $f[8] = $c
    return $f
}

function Read-Bytes($sp, [int]$totalMs = 800) {
    $sw = [System.Diagnostics.Stopwatch]::StartNew()
    $list = New-Object System.Collections.Generic.List[byte]
    while ($sw.ElapsedMilliseconds -lt $totalMs) {
        if ($sp.BytesToRead -gt 0) {
            $buf = New-Object byte[] $sp.BytesToRead
            $n = $sp.Read($buf, 0, $buf.Length)
            for ($i = 0; $i -lt $n; $i++) { $list.Add($buf[$i]) }
        }
        Start-Sleep -Milliseconds 10
    }
    return $list.ToArray()
}

function Format-Hex($arr) {
    if ($null -eq $arr -or $arr.Count -eq 0) { return "(no bytes)" }
    return (($arr | ForEach-Object { $_.ToString("X2") }) -join " ")
}

$sp = [System.IO.Ports.SerialPort]::new($PortName, $Baud, [System.IO.Ports.Parity]::None, 8, [System.IO.Ports.StopBits]::One)
$sp.ReadTimeout = 100
$sp.WriteTimeout = 1000

try {
    $sp.Open()
    $sp.DiscardInBuffer(); $sp.DiscardOutBuffer()
    "Opened $PortName at $Baud"

    # Step 1: initial FF*10
    $sync = [byte[]](@(0xFF) * 10)
    $sp.Write($sync, 0, $sync.Length)
    $r = Read-Bytes $sp 500
    "1) after FF*10 -> " + (Format-Hex $r)

    # Step 2: FF -> expect FF
    $sp.Write([byte[]]@(0xFF), 0, 1)
    $r = Read-Bytes $sp 400
    "2) after FF    -> " + (Format-Hex $r)

    # Step 3: 0x44 -> expect 0xEE
    $sp.Write([byte[]]@(0x44), 0, 1)
    $r = Read-Bytes $sp 400
    "3) after 44    -> " + (Format-Hex $r)

    # Step 4: 0xEE -> expect 0x03
    $sp.Write([byte[]]@(0xEE), 0, 1)
    $r = Read-Bytes $sp 400
    "4) after EE    -> " + (Format-Hex $r)

    # Step 5: blank frames (neutral) are always safe.
    $frames = @(
        @{Name="blank"; High=0x00; Low=0x00; Hat=0x08}
    )
    if ($SendTestInputs) {
        $frames += @(
            @{Name="A pressed"; High=0x00; Low=0x04; Hat=0x08},
            @{Name="D-pad right"; High=0x00; Low=0x00; Hat=0x02}
        )
    }
    $frames += @(
        @{Name="neutral"; High=0x00; Low=0x00; Hat=0x08}
    )

    foreach ($fr in $frames) {
        $f = New-Frame $fr.High $fr.Low $fr.Hat
        $sp.Write($f, 0, $f.Length)
        "5) sent $($fr.Name): " + (Format-Hex $f)
        Start-Sleep -Milliseconds 150
    }
    $r = Read-Bytes $sp 300
    "6) returned data (expect none): " + (Format-Hex $r)
    "TEST DONE"
}
catch {
    "ERR: $($_.Exception.Message)"
}
finally {
    if ($sp.IsOpen) { $sp.Close() }
    $sp.Dispose()
}
