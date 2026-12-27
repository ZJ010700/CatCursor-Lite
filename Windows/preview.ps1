$root=Split-Path $PSScriptRoot
$publish=Join-Path $root "dist"
New-Item -ItemType Directory -Path $publish -Force|Out-Null
function Read-CatSource($file) { [IO.File]::ReadAllText((Join-Path $root $file)) }
$license=Read-CatSource 'LICENSE'
$desktop=(Read-CatSource 'Resources/desktop.js').Replace('innerWidth','field.clientWidth').Replace('innerHeight','field.clientHeight').Replace('document.body.append(ballCanvas)','field.append(ballCanvas)').Replace('webkit.messageHandlers.status.postMessage','reportFrame')
$js = "/* $license */`nfunction reportFrame(m) { if (!/^(fps |ready|drawn|nap|wake)/.test(m)) console.error(m) }`n" + (Read-CatSource 'Resources/cat.js') + "`n" + (Read-CatSource 'Resources/coats.js') + [Environment]::NewLine + (Read-CatSource 'Resources/yarn.js') + "`n" + $desktop
[IO.File]::WriteAllText("$publish/离线试玩.html",(Read-CatSource 'preview.html').Replace('// EMBED',$js))

