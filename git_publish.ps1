$ErrorActionPreference = "Stop"

Write-Host "===== Git Publish ====="

# Check repository
git rev-parse --show-toplevel
if ($LASTEXITCODE -ne 0) {
    throw "Not a git repository"
}

$branch = git branch --show-current
Write-Host "Branch: $branch"

# Check changes
Write-Host "`n===== File Changes ====="
$changes = git status --short
if ($LASTEXITCODE -ne 0) {
    throw "Git status failed"
}

if (-not $changes) {
    Write-Host "No changes found."
    exit
}

$changes

# Show tracked file differences
Write-Host "`n===== Diff ====="
git diff

# Confirm staging
$confirm = Read-Host "Stage all changes? (y/n)"
if ($confirm -ne "y") {
    Write-Host "Cancelled."
    exit
}

git add -A
if ($LASTEXITCODE -ne 0) {
    throw "Git add failed"
}

Write-Host "`n===== Staged Changes ====="
git status --short
git diff --cached --stat

# Commit message
$msg = Read-Host "Enter commit message"
if ([string]::IsNullOrWhiteSpace($msg)) {
    throw "Commit message cannot be empty"
}

$confirm = Read-Host "Commit and push? (y/n)"
if ($confirm -ne "y") {
    Write-Host "Cancelled. Changes remain staged."
    exit
}

git commit -m $msg
if ($LASTEXITCODE -ne 0) {
    throw "Git commit failed"
}

git push -u origin $branch
if ($LASTEXITCODE -ne 0) {
    throw "Git push failed"
}

Write-Host "`nPublish completed successfully!"
