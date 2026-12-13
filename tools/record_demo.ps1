[CmdletBinding()]
param(
    [string]$Exe = (Join-Path $PSScriptRoot '..\build\Release\tee3d.exe'),
    [string]$FrameDir = (Join-Path $PSScriptRoot '..\build\motion'),
    [string]$OutputDir = (Join-Path $PSScriptRoot '..\captures')
)
$ErrorActionPreference = 'Stop'
$encoder = (Get-Command 'ffmpeg.exe' -CommandType Application).Source
$renderer = (Resolve-Path -LiteralPath $Exe).Path
$frames = [IO.Directory]::CreateDirectory($FrameDir).FullName
$out = [IO.Directory]::CreateDirectory($OutputDir).FullName
$result = Start-Process -FilePath $renderer -ArgumentList @('--motion', ('"{0}"' -f $frames)) -WindowStyle Hidden -Wait -PassThru
if ($result.ExitCode -ne 0) {
    throw "Rendering failed ($($result.ExitCode)). See $frames\capture.log"
}

# Recorder writes one completion line per clip, in playback order.
# Use it as the playlist so new scenes cannot be left out of the reel.
$parts = @()
foreach ($line in Get-Content -LiteralPath (Join-Path $frames 'capture.log')) {
    if ($line -notmatch '^([a-z0-9_-]+): (\d+) frames$') { continue }
    $name = $Matches[1]
    $count = [int]$Matches[2]
    if ($name -in $parts -or $count -lt 1) { throw "Invalid clip entry: $line" }
    $target = Join-Path $out "$name.mp4"
    $source = Join-Path $frames "$name-%04d.png"
    $pcm = Join-Path $frames "$name.s16le"
    if ((Get-Item -LiteralPath $pcm).Length -ne $count * (48000 / 30) * 2 * 2) {
        throw "Audio/video frame count mismatch for $name"
    }
    # Limit only the input sequence: -frames:v on the output may drop the
    # final audio packets when the video encoder finishes before the muxer.
    $duration = ($count / 30.0).ToString('F9', [Globalization.CultureInfo]::InvariantCulture)
    & $encoder -hide_banner -loglevel error -y `
        -framerate 30 -start_number 0 -t $duration -i $source `
        -f s16le -ar 48000 -ac 2 -i $pcm -map 0:v:0 -map 1:a:0 `
        -c:v libx264 -crf 16 -preset fast -pix_fmt yuv420p `
        -c:a aac -b:a 192k -movflags +faststart $target
    if ($LASTEXITCODE -ne 0) { throw "Encoding failed for $name" }
    Write-Output "$target ($count frames)"
    $parts += $name
}
if (!$parts.Count) { throw "Missing clips. Check $frames\capture.log" }

# Use a single time base for the reel. Join the original stereo tracks
# at exact video-frame boundaries instead of concatenating AAC padding.
$inputs = @()
$graph = ''
$streams = ''
for ($i=0; $i -lt $parts.Count; ++$i) {
    $name = $parts[$i]
    $inputs += @('-threads','1','-i', (Join-Path $out "$name.mp4"))
    $graph += "[$i`:a]aresample=48000,apad,atrim=end_sample=$([int]((Get-Item -LiteralPath (Join-Path $frames "$name.s16le")).Length / 4))[a$i];"
    $streams += "[$i`:v][a$i]"
}
$graph += $streams + "concat=n=$($parts.Count):v=1:a=1[v][a]"
$reel=Join-Path $out "Tee3D-demo.mp4"
& $encoder -hide_banner -loglevel error -y @inputs -filter_complex $graph -map '[v]' -map '[a]' `
    -c:v libx264 -crf 16 -preset fast -pix_fmt yuv420p -c:a aac -b:a 192k -movflags +faststart $reel
if ($LASTEXITCODE -ne 0) { throw "Demo encoding failed" }
Write-Output $reel
