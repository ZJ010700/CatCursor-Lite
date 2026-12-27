param([string]$Zig='zig',[string]$Include='')
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$root=Split-Path $PSScriptRoot
$build=Join-Path $root 'dist'
New-Item -ItemType Directory -Path $build -Force|Out-Null
$env:ZIG_GLOBAL_CACHE_DIR=Join-Path $build 'cache'
$env:ZIG_LOCAL_CACHE_DIR=Join-Path $build 'local'
if(!$Include){
 $pkg="$build\webview2.zip"
 Invoke-WebRequest "https://api.nuget.org/v3-flatcontainer/microsoft.web.webview2/1.0.3719.77/microsoft.web.webview2.1.0.3719.77.nupkg" -OutFile $pkg
 if((Get-FileHash $pkg).Hash -ne "2F6BE3A10A1A8D6D1FDE986AF4131DAB344F8181FFFE75590824E0F4B037ED73"){throw 'NuGet hash mismatch'}
 Expand-Archive -LiteralPath $pkg -DestinationPath "$build\wv" -Force
 $Include="$build\wv\build\native\include"
}
function Run-Zig { & $Zig @args; if($LASTEXITCODE){throw 'Zig failed'} }
$doc=Get-Content 'shell.html' -Raw -Encoding UTF8
foreach($part in @('cat','coats','yarn','desktop','checks')){
 $doc=$doc.Replace("/*$part*/",[IO.File]::ReadAllText("$root\Resources\$part.js"))
}
[IO.File]::WriteAllText("$build\index.html",$doc)
$lic=Get-Content "$root\LICENSE","$root\WebView2-LICENSE.txt","$root\WebView2-NOTICE.txt" -Raw -Encoding UTF8
[IO.File]::WriteAllText("$build\credits.txt",($lic -join "`r`n"))
Run-Zig rc /fo ../dist/cat.res cat.rc
Run-Zig cc -c cat.cpp -o ../dist/cat.obj -std=c++17 -fms-extensions -DCAT_DIRECT -fno-threadsafe-statics -fno-exceptions -fno-rtti -nostdinc++ -I. "-I$Include" -Wno-pragma-pack -Os
$libs=@()
foreach ($dll in (Get-Content imports.json -Raw|ConvertFrom-Json)){
 $name=$dll.name
 $file="$build\$name"
 @("LIBRARY $name","EXPORTS")+$dll.items | Set-Content -Encoding ascii "$file.def"
 Run-Zig dlltool -m i386:x86-64 -d "$file.def" -l "$file.lib"
 $libs+="$file.lib"
}
Run-Zig lld-link /out:../dist/CatCursorLite.exe /subsystem:windows /entry:StartCat /opt:ref /nodefaultlib ../dist/cat.obj ../dist/cat.res @libs
Get-FileHash ../dist/CatCursorLite.exe
