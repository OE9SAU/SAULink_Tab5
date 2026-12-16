$ErrorActionPreference = 'Stop'

Write-Host 'SAULink Tab5 v0.2.10'
Write-Host '1  Erstinstallation: Firmware, Einstellungen und Flash-Daten ueberschreiben'
Write-Host '2  App-Update: gespeicherte SAULink-Einstellungen behalten'
Write-Host 'Enter  Abbrechen'
$choice = Read-Host 'Auswahl'

switch ($choice) {
    '1' {
        $imageName = 'SAULink-Tab5-v0.2.10-merged.bin'
        $address = '0x0'
    }
    '2' {
        $imageName = 'SAULink-Tab5-v0.2.10-app.bin'
        $address = '0x10000'
    }
    default { return }
}

$image = Join-Path $PSScriptRoot $imageName
if (-not (Test-Path -LiteralPath $image -PathType Leaf)) {
    throw "BIN fehlt: $image"
}

$port = (Read-Host 'COM-Port des Tab5 laut Geraete-Manager, z. B. COM11').Trim()
if ($port -notmatch '^COM[1-9][0-9]*$') {
    throw 'COM-Port ungueltig.'
}

if ($choice -eq '1') {
    if ((Read-Host 'Die bisherige ESP32-P4-Firmware und ihre Daten werden ueberschrieben. LOESCHEN eingeben') -cne 'LOESCHEN') {
        return
    }
} else {
    if ((Read-Host 'Nur bei vorhandenem SAULink-Flashlayout und aktivem app0. APP0 zur Bestaetigung eingeben') -cne 'APP0') {
        return
    }
}

& py -m esptool --chip esp32p4 --port $port --baud 115200 write-flash $address $image
if ($LASTEXITCODE -ne 0) {
    throw "Esptool meldet Fehlercode $LASTEXITCODE."
}
