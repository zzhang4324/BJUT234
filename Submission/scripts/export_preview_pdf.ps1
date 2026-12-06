$ErrorActionPreference = "Stop"
$root = "C:\Users\Lenovo\Desktop\5003-Project\pgm-repro"
$docPath = Join-Path $root "report\_preview.docx"
$pdfPath = Join-Path $root "report\_preview.pdf"
$word = New-Object -ComObject Word.Application
$word.Visible = $false
$word.DisplayAlerts = 0
$word.AutomationSecurity = 3
try {
    $doc = $word.Documents.Open($docPath, $false, $true)
    $doc.ExportAsFixedFormat($pdfPath, 17) | Out-Null
    $doc.Close($false)
    Write-Output "Exported preview"
}
finally { $word.Quit() }
