$root = "C:\Users\Lenovo\Desktop\5003-Project\pgm-repro"
$word = New-Object -ComObject Word.Application
$word.Visible = $false
$word.DisplayAlerts = 0
try {
    $doc = $word.Documents.Open((Join-Path $root "report\_smoke.docx"))
    $doc.ExportAsFixedFormat((Join-Path $root "report\_smoke.pdf"), 17) | Out-Null
    $doc.Close($false)
    "smoke exported"
}
finally { $word.Quit() }
