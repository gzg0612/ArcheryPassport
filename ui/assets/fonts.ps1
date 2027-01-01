param([string]$Font="build-deps/medium.otf",[string]$Converter="build-deps/node_modules/.bin/lv_font_conv.cmd")
$all = ((Get-Content ui/model/*.cpp,ui/model/*.h,ui/pages/*.cpp,ui/pages/*.h,ui/widgets/*.h,platform/desktop/*.cpp,platform/windows/*.cpp -Raw -Encoding utf8) -join '') + "□"
$symbols = (($all.ToCharArray() | Where-Object { [int]$_ -gt 127 } | Sort-Object -Unique -CaseSensitive) -join '')
$symbols | Set-Content ui/assets/glyphs.txt -Encoding utf8
foreach ($size in 13,16,20,22,64) {
 $chars=if($size -ge 22){"0123456789MX.-"}else{$symbols}
 $range=if($size -ge 22){'32'}else{'32-126'}
 & $Converter --size $size --bpp 4 --format lvgl --font $Font -r $range --symbols $chars --no-compress --no-kerning -o "ui/fonts/ap$size.c"
 if($LASTEXITCODE){throw "font conversion failed"}
}
