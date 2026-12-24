param(
	[Parameter(Mandatory = $false)]
	[string]$InstallDir = $PSScriptRoot,
	[switch]$Uninstall
)

$ErrorActionPreference = "Stop"

# Windows 11 is build 22000 or newer. On Windows 10, classic registry verbs already appear in the primary context menu.
$osBuild = [Environment]::OSVersion.Version.Build
if ($osBuild -lt 22000) {
	exit 0
}

$packageName = "SamTupy.NVGT"

if ($Uninstall) {
	# The uninstaller runs elevated, possibly as a different account than the one that registered the package, so remove it for every user. This needs administrator rights.
	$principal = [Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()
	$scope = @{}
	if ($principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) { $scope.AllUsers = $true }
	$pkgs = Get-AppxPackage @scope -Name $packageName -ErrorAction SilentlyContinue
	foreach ($pkg in $pkgs) {
		Remove-AppxPackage @scope -Package $pkg.PackageFullName -ErrorAction SilentlyContinue
	}
	exit 0
}

$msixPath = Join-Path $InstallDir "nvgt_shell.msix"
if (-not (Test-Path -LiteralPath $msixPath)) {
	Write-Warning "Sparse package not found at $msixPath; skipping Windows 11 context menu registration."
	exit 0
}

# Remove any older registration first so upgrades cleanly point to the current external location.
$existing = Get-AppxPackage -Name $packageName -ErrorAction SilentlyContinue
foreach ($pkg in $existing) {
	Remove-AppxPackage -Package $pkg.PackageFullName -ErrorAction SilentlyContinue
}

Add-AppxPackage -Path $msixPath -ExternalLocation $InstallDir
