param([string]$Folder)
$ErrorActionPreference='Stop'
$ProgressPreference='SilentlyContinue'
$root=$PSScriptRoot
$utf8=New-Object System.Text.UTF8Encoding($false)

function Resolve-Tools {
    $tools=Join-Path $env:LOCALAPPDATA 'StreamPad/Tools'
    $ff=Join-Path $tools 'ffmpeg.exe'
    $probe=Join-Path $tools 'ffprobe.exe'
    if ((Test-Path -LiteralPath $ff -PathType Leaf) -and (Test-Path -LiteralPath $probe -PathType Leaf)) { return @($ff,$probe) }
    $a=Get-Command ffmpeg -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
    $b=Get-Command ffprobe -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($a -and $b) { return @($a.Source,$b.Source) }
    Write-Host 'Downloading FFmpeg and FFprobe (one-time setup)...'
    [Net.ServicePointManager]::SecurityProtocol=[Net.SecurityProtocolType]::Tls12
    $url='https://www.gyan.dev/ffmpeg/builds/ffmpeg-release-essentials.zip'
    $archive=Join-Path $work 'tools.zip'
    $client=New-Object Net.WebClient
    try {
        $digest=[regex]::Match($client.DownloadString($url+'.sha256'),'(?i)\b[0-9a-f]{64}\b').Value
        if (!$digest) { throw 'Missing FFmpeg checksum.' }
        $client.DownloadFile($url,$archive)
        if ((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne $digest) { throw 'FFmpeg checksum mismatch. Please retry.' }
    } finally { $client.Dispose() }
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    [void][IO.Directory]::CreateDirectory($tools)
    $zip=[IO.Compression.ZipFile]::OpenRead($archive)
    try {
        foreach ($target in @($ff,$probe)) {
            if (Test-Path -LiteralPath $target -PathType Leaf) { continue }
            $leaf=[IO.Path]::GetFileName($target)
            $entry=$zip.Entries | Where-Object { $_.Name -eq $leaf } | Select-Object -First 1
            if (!$entry) { throw "Missing $leaf in FFmpeg archive." }
            $temp=Join-Path $work $leaf
            [IO.Compression.ZipFileExtensions]::ExtractToFile($entry,$temp)
            [IO.File]::Move($temp,$target)
        }
    } finally { $zip.Dispose() }
    return @($ff,$probe)
}

function Write-JsonFile($path,$object) {
    $temp=Join-Path $work 'next.json'
    [IO.File]::WriteAllText($temp,(ConvertTo-Json -InputObject $object -Depth 6),$utf8)
    if ([IO.File]::Exists($path)) { [IO.File]::Replace($temp,$path,(Join-Path $work 'previous.json')) }
    else { [IO.File]::Move($temp,$path) }
}

function Encode-Media([string[]]$options) {
    & $encoder -nostdin -v error -y -protocol_whitelist file @options
    if ($LASTEXITCODE -ne 0) { throw "FFmpeg could not process $($file.Name)." }
}

function Convert-Wallpaper($file) {
    $full=Join-Path $work 'full.mp4'
    $small=Join-Path $work 'small.mp4'
    $thumb=Join-Path $work 'thumb.jpg'
    $video=@('-map','0:v:0','-an','-sn','-dn','-map_metadata','-1','-map_chapters','-1','-c:v','libx264','-preset','medium','-pix_fmt','yuv420p','-movflags','+faststart')
    $read=@('-i',$file.FullName)
    $rate=30
    if ($file.Extension -in '.jpg','.jpeg','.png','.bmp') {
        $rate=2
        $read=@('-loop','1','-framerate','2')+$read+@('-t','2')
    }
    $scale="fps=$rate,scale='min(iw,1920)':'min(ih,1080)':force_original_aspect_ratio=decrease:force_divisible_by=2,setsar=1"
    Encode-Media ($read+$video+@('-vf',$scale,'-crf','21',$full))
    $size=(Get-Item -LiteralPath $full).Length
    if ($size -gt 90MB) { throw "Shorten $($file.Name) to fit the 90 MiB limit." }
    $hash=(Get-FileHash -Algorithm SHA256 -LiteralPath $full).Hash.ToLowerInvariant()
    $key=$hash+'.v.mp4'
    $info=& $probe -v error -select_streams v:0 -show_entries stream=width,height -of json $full
    if ($LASTEXITCODE -ne 0) { throw 'Cannot verify encoded wallpaper.' }
    $stream=($info -join [Environment]::NewLine | ConvertFrom-Json).streams[0]
    if (!$stream.width -or !$stream.height) { throw 'Invalid wallpaper size.' }
    Encode-Media (@('-i',$full)+$video+@('-vf',"fps=15,scale='min(iw,640)':'min(ih,360)':force_original_aspect_ratio=decrease:force_divisible_by=2,setsar=1",'-crf','29','-t','8',$small))
    Encode-Media @('-i',$full,'-frames:v','1','-vf','thumbnail=10,scale=360:-2',$thumb)
    [IO.File]::Copy($full,(Join-Path $root "files/$key"),$true)
    [IO.File]::Copy($small,(Join-Path $root "previews/$key"),$true)
    [IO.File]::Copy($thumb,(Join-Path $root "thumbs/$hash.jpg"),$true)
    return [ordered]@{key=$key;width=$stream.width;height=$stream.height;size=$size}
}

$work=$null
try {
    if (!$Folder) {
        $Folder=Join-Path $root 'Originals'
        [void][IO.Directory]::CreateDirectory($Folder)
    }
    $source=Get-Item -LiteralPath $Folder
    $sep=[IO.Path]::DirectorySeparatorChar
    if (!$source.PSIsContainer -or ($root+$sep).StartsWith($source.FullName+$sep,[StringComparison]::OrdinalIgnoreCase)) { throw 'Choose a folder containing your original wallpapers.' }
    foreach ($dir in 'files','previews','thumbs') {
        $out=Join-Path $root $dir
        if (($source.FullName+$sep).StartsWith($out+$sep,[StringComparison]::OrdinalIgnoreCase)) { throw 'Choose the original media folder.' }
    }
    $list=@(Get-ChildItem -LiteralPath $source.FullName -Recurse -File | Where-Object { $_.Extension -in '.gif','.mp4','.mov','.webm','.m4v','.jpg','.jpeg','.png','.bmp' } | Sort-Object FullName)
    if (!$list.Count) { throw "Add images or videos to $($source.FullName) inside category folders, then run build.bat again." }
    $work=Join-Path $root ('.build-'+[guid]::NewGuid().ToString('N'))
    [void][IO.Directory]::CreateDirectory($work)
    $encoder,$probe=Resolve-Tools
    foreach ($dir in 'files','previews','thumbs') { [void][IO.Directory]::CreateDirectory((Join-Path $root $dir)) }
    $cache=Join-Path $root '.cache.json'
    $known=@{}
    if ([IO.File]::Exists($cache)) {
        try {
            $old=[IO.File]::ReadAllText($cache) | ConvertFrom-Json
            foreach ($prop in $old.PSObject.Properties) { $known[$prop.Name]=$prop.Value }
        } catch { Write-Host 'Rebuilding the wallpaper cache.' }
    }
    $records=[ordered]@{}
    $index=0
    foreach ($file in $list) {
        $name=$file.BaseName.Trim()
        $category=if ($file.DirectoryName -eq $source.FullName) { 'General' } else { $file.Directory.Name.Trim() }
        if (!$name -or !$category -or $utf8.GetByteCount($name) -gt 240 -or $utf8.GetByteCount($category) -gt 128) { throw "Shorten the name of $file or its folder." }
        $index++
        Write-Host "[$index/$($list.Count)] $category / $name"
        $id=(Get-FileHash -Algorithm SHA256 -LiteralPath $file.FullName).Hash.ToLowerInvariant()
        $item=$known[$id]
        $key=[string]$item.key
        if ($key -notmatch '^[0-9a-f]{64}\.v\.mp4$' -or ![IO.File]::Exists((Join-Path $root "files/$key")) -or ![IO.File]::Exists((Join-Path $root "previews/$key")) -or ![IO.File]::Exists((Join-Path $root ('thumbs/'+$key.Substring(0,64)+'.jpg')))) {
            $item=Convert-Wallpaper $file
            $known[$id]=$item
        }
        if (!$records.Contains($item.key)) {
            $records[$item.key]=[ordered]@{name=$name;category=$category;key=$item.key;width=$item.width;height=$item.height;size=$item.size}
        }
        if ($records.Count -gt 3000) { throw 'The catalog supports up to 3000 unique wallpapers.' }
    }
    Write-JsonFile $cache $known
    Write-JsonFile (Join-Path $root 'catalog.json') ([ordered]@{version=1;items=@($records.Values)})
    Write-Host "Ready. $($records.Count) wallpapers." -ForegroundColor Green
} catch {
    Write-Host $_.Exception.Message -ForegroundColor Red
    exit 1
} finally {
    if ($work -and [IO.Directory]::Exists($work)) { [IO.Directory]::Delete($work,$true) }
}
