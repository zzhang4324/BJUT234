param(
    [string]$GroupId = "XXXX"
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$docPath = Join-Path $root "report\PGM_Index_Track2_Report.docx"
$pdfPath = Join-Path $root "report\$GroupId-report.pdf"

if ($GroupId -eq "XXXX") {
    Write-Warning "No -GroupId supplied; exporting XXXX-report.pdf. Pass -GroupId <id> for the final submission."
}

$word = New-Object -ComObject Word.Application
$word.Visible = $false
$word.DisplayAlerts = 0

try {
    $doc = $word.Documents.Open($docPath)
    $doc.Fields.Update() | Out-Null
    if ($doc.TablesOfContents.Count -gt 0) {
        $doc.TablesOfContents.Item(1).Update() | Out-Null
    }
    $doc.Save()
    $doc.ExportAsFixedFormat($pdfPath, 17) | Out-Null
    $doc.Close($false)
    Write-Output "Exported $pdfPath"
}
finally {
    $word.Quit()
}
