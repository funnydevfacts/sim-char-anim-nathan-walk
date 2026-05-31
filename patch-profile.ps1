$ErrorActionPreference = 'Stop'
$gz = 'C:\N8RO\data\db\AstsimSchema\Profiles\Model\AnimationModelNathanHuman.json.gz'

# Backup once
$bak = $gz + '.bak'
if (-not (Test-Path $bak)) { Copy-Item $gz $bak; Write-Output "Backup created: $bak" } else { Write-Output "Backup already exists: $bak" }

# Decompress
$fs = [IO.File]::OpenRead($gz)
$gzs = New-Object IO.Compression.GzipStream($fs, [IO.Compression.CompressionMode]::Decompress)
$sr = New-Object IO.StreamReader($gzs)
$txt = $sr.ReadToEnd()
$sr.Close(); $gzs.Close(); $fs.Close()

if ($txt -match '"value":"Walk Cycle"') {
    Write-Output 'Walk Cycle already present - no change.'
    return
}

$idleBlock = '{"kind":"ref","id":"5d884eff-4e91-4d90-bfe4-92931d3cb1e1","owner":"","name":"animationClipMetadata","schemaId":"1a4d68ee-2151-48fb-bdef-88d5d66d95d1","schemaPath":"/datablocks/animationClipMetadata","fields":[{"kind":"text","id":"523ff18d-f377-4a96-87bd-6b0ccb2737d4","owner":"","name":"animationCode","value":"Idle Neutral"},{"kind":"text","id":"9bab40fc-3d44-463f-ab22-af3163209781","owner":"","name":"displayName","value":"Idle Neutral"},{"kind":"choice_enum","id":"4c20861d-509a-4a4f-aa6b-5f3d842067c8","owner":"","name":"loopDefault","selectedIndex":0,"fields":[{"kind":"text","id":"34cc3acb-f836-4b9a-8d03-654df9d0d12d","owner":"","name":"true"}]},{"kind":"real","id":"e1e8baa4-f880-4c21-aecb-b00882619dd1","owner":"","name":"speedScaleDefault","value":1.0},{"kind":"real","id":"86b98b66-0f55-4f10-b339-219df5f429de","owner":"","name":"blendSecondsDefault","value":0.15}]}'

if (-not $txt.Contains($idleBlock)) {
    Write-Output 'ERROR: Idle Neutral template block not found - aborting, file unchanged.'
    return
}

$walkBlock = $idleBlock.Replace('"value":"Idle Neutral"', '"value":"Walk Cycle"')
$newTxt = $txt.Replace($idleBlock, $idleBlock + ',' + $walkBlock)

if ($newTxt -eq $txt) { Write-Output 'ERROR: replace produced no change.'; return }

# Recompress and overwrite
$outFs = [IO.File]::Create($gz)
$outGz = New-Object IO.Compression.GzipStream($outFs, [IO.Compression.CompressionMode]::Compress)
$sw = New-Object IO.StreamWriter($outGz)
$sw.Write($newTxt)
$sw.Close(); $outGz.Close(); $outFs.Close()

Write-Output 'OK: Walk Cycle entry added to supportedAnimationList.'
Write-Output ('Walk Cycle count now: ' + ([regex]::Matches($newTxt, '"value":"Walk Cycle"')).Count)
