# Compare la carte SD avec le dossier A_COPIER_SUR_LA_SD. Lecture seule : rien n'est modifié sur la carte.
# Lancé par Verifier_la_carte.bat. Facultatif : le dossier de la carte en argument.
param([string]$Carte = '')
[Console]::OutputEncoding = [Text.Encoding]::UTF8
$source = Join-Path (Split-Path $PSScriptRoot -Parent) 'A_COPIER_SUR_LA_SD'
function Get-Somme([string]$fichier) {
	$f = [IO.File]::OpenRead($fichier); $s = [Security.Cryptography.SHA256]::Create()
	try { return [BitConverter]::ToString($s.ComputeHash($f)) } finally { $f.Close(); $s.Dispose() }
}
Write-Host ''
Write-Host '  Vérification de la carte SD (rien ne sera modifié)'
Write-Host ''
if (-not (Test-Path -LiteralPath $source)) { Write-Host "  Le dossier A_COPIER_SUR_LA_SD est introuvable à côté de ce programme." -ForegroundColor Red; exit 2 }
if ($Carte) { $cartes = @($Carte) }
else { $cartes = @([IO.DriveInfo]::GetDrives() | Where-Object { $_.IsReady -and $_.Name -ne "$env:SystemDrive\" -and (Test-Path -LiteralPath (Join-Path $_.Name '_nds')) } | ForEach-Object { $_.Name }) }
if ($cartes.Count -eq 0) { Write-Host '  Aucune carte trouvée. Branchez la carte SD de la console, puis recommencez.' -ForegroundColor Yellow; exit 2 }
if ($cartes.Count -gt 1) { Write-Host "  Plusieurs cartes trouvées : $($cartes -join ', '). N'en laissez qu'une, puis recommencez." -ForegroundColor Yellow; exit 2 }
$carteSD = $cartes[0]; Write-Host "  Carte : $carteSD"; Write-Host ''
$racine = (Get-Item -LiteralPath $source).FullName.TrimEnd('\'); $mauvais = 0; $n = 0
foreach ($f in Get-ChildItem -LiteralPath $racine -Recurse -File -Force) {
	$nom = $f.FullName.Substring($racine.Length + 1); $sd = Join-Path $carteSD $nom; $etat = 'identique'
	try { if (-not (Test-Path -LiteralPath $sd)) { $etat = 'ABSENT' } elseif ((Get-Somme $sd) -ne (Get-Somme $f.FullName)) { $etat = 'DIFFÉRENT' } }
	catch { $etat = 'ILLISIBLE' }
	# Version « nightly » : TWiLight Menu++ ne s'en sert que si on l'a choisie dans ses réglages
	if ($etat -eq 'ABSENT' -and $nom -like '*nightly.nds') { Write-Host "  [--]  $nom : absent, facultatif"; continue }
	$n++; if ($etat -eq 'identique') { Write-Host "  [OK]  $nom" -ForegroundColor Green } else { $mauvais++; Write-Host "  [!!]  $nom : $etat" -ForegroundColor Red }
}
Write-Host ''
if ($n -eq 0) { Write-Host '  Le dossier A_COPIER_SUR_LA_SD est vide : rien à comparer.' -ForegroundColor Red; exit 2 }
if ($mauvais) {
	Write-Host "  $mauvais fichier(s) sur $n à recopier. Ne lancez pas la console tout de suite." -ForegroundColor Red
	Write-Host '  Recopiez-les, éjectez la carte, rebranchez-la, puis recommencez cette vérification.'
	Write-Host '  Si cela revient, changez de lecteur de carte.'
	exit 1
}
Write-Host "  Tout est bon : les $n fichiers sont identiques." -ForegroundColor Green
Write-Host "  À savoir : ce résultat compte seulement si la carte a été éjectée puis rebranchée après la copie."
Write-Host '  Seuls les fichiers du journal sont contrôlés, pas vos jeux ni vos sauvegardes.'
exit 0
