param([Parameter(Mandatory=$true)][string]$Message)
$ErrorActionPreference = "Continue"
Set-Location $PSScriptRoot

p4 sync ./...                # recupere le travail du camarade (ce dossier seulement)
p4 resolve -am               # fusion auto quand c'est possible
p4 reconcile ./...           # ouvre les fichiers ajoutes, modifies, supprimes
p4 submit -d "$Message"      # echoue s'il reste un conflit : le regler dans P4V puis relancer
if ($LASTEXITCODE -ne 0) { Write-Error "Submit Perforce rate, Git non touche"; exit 1 }

git add -A
git commit -m "$Message"
if ($LASTEXITCODE -ne 0) { Write-Error "Commit Git rate"; exit 1 }
git push origin main
