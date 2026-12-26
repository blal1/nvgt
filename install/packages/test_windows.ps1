# Checks the manifests for winget and Scoop and installs NVGT with both, with a server on this computer in place of GitHub. It changes the system and needs administrator rights, so it only runs if CI is set to true.
# usage: $env:CI = "true"; install/packages/test_windows.ps1 -Packages <directory with the installers> -RepositoryUrl <address of the repository on GitHub> -Manager winget or scoop
param(
	[Parameter(Mandatory = $true)][string]$Packages,
	[Parameter(Mandatory = $true)][string]$RepositoryUrl,
	[Parameter(Mandatory = $true)][ValidateSet("winget", "scoop")][string]$Manager
)
$ErrorActionPreference = "Stop"
if ($env:CI -ne "true") { throw "This installs and removes programs. Use a virtual machine, and set the environment variable CI to true." }
$version = (Get-Content "$PSScriptRoot/../../version" -Raw).Trim() -replace "-stable$", ""
$temporary = if ($env:RUNNER_TEMP) { $env:RUNNER_TEMP } else { [IO.Path]::GetTempPath() }
$work = Join-Path $temporary "nvgt_packages_$PID"
$files = "$work/www/releases/download/test"
New-Item -ItemType Directory -Path $files | Out-Null
Get-ChildItem $Packages -Recurse -Filter "nvgt_*.exe" | Copy-Item -Destination $files

function Invoke-Program([string]$Program, [string[]]$Arguments) {
	Write-Host "+ $Program $Arguments"
	& $Program @Arguments | Out-Host
	if ($LASTEXITCODE -ne 0) { throw "$Program failed with exit code $LASTEXITCODE" }
}
function New-Manifests([string]$Url, [string]$Tag, [string]$Output) { Invoke-Program "python" @("$PSScriptRoot/make_manifests.py", "$work/www", "--repository-url", $Url, "--tag", $Tag, "--publisher", "Test", "--winget-id", "Test.NVGT", "--output", $Output) }
function Test-NVGT([string]$Program) {
	$output = (& $Program --version) -join "`n"
	Write-Host $output
	if (-not $output.Contains("version $version,")) { throw "nvgt --version doesn't tell $version" }
	Set-Content "$work/hello.nvgt" "#include `"size.nvgt`"`nvoid main() { println(`"works`"); }"
	$output = (& $Program "$work/hello.nvgt") -join "`n"
	if ($output.Trim() -ne "works") { throw "a script doesn't run: $output" }
}

New-Manifests $RepositoryUrl $version "$work/real"
New-Manifests "http://127.0.0.1:8123" "test" "$work/local"
$server = Start-Process python -ArgumentList "-m", "http.server", "8123", "--bind", "127.0.0.1", "--directory", "`"$work/www`"" -PassThru -NoNewWindow -RedirectStandardError "$work/server.log" -RedirectStandardOutput "$work/server_output.log"
try {
	for ($i = 0; ; $i++) {
		try { Invoke-WebRequest "http://127.0.0.1:8123/" -UseBasicParsing | Out-Null; break } catch { if ($i -ge 20) { throw }; Start-Sleep 1 }
	}
	if ($Manager -eq "winget") {
		$real = (Get-ChildItem "$work/real/winget" -Recurse -Filter "Test.NVGT.yaml").DirectoryName
		$local = (Get-ChildItem "$work/local/winget" -Recurse -Filter "Test.NVGT.yaml").DirectoryName
		Invoke-Program "winget" @("--version")
		Invoke-Program "winget" @("validate", "--manifest", $real, "--disable-interactivity")
		Invoke-Program "winget" @("settings", "--enable", "LocalManifestFiles")
		# The default downloader of winget is a service of the system, which may refuse a server on this computer.
		$settings = "$env:LOCALAPPDATA/Packages/Microsoft.DesktopAppInstaller_8wekyb3d8bbwe/LocalState"
		New-Item -ItemType Directory -Force -Path $settings | Out-Null
		Set-Content "$settings/settings.json" '{"network": {"downloader": "wininet"}}'
		Invoke-Program "winget" @("install", "--manifest", $local, "--silent", "--accept-package-agreements", "--accept-source-agreements", "--disable-interactivity")
		Test-NVGT "C:/nvgt/nvgt.exe"
		# This also proves that winget recognizes the installed program.
		Invoke-Program "winget" @("uninstall", "--manifest", $local, "--silent", "--accept-source-agreements", "--disable-interactivity")
		if (Test-Path "C:/nvgt/nvgt.exe") { throw "NVGT is still installed" }
	} else {
		# A copy of Scoop for this test only. Its bucket main contains the program that unpacks the installer.
		$env:SCOOP = "$work\scoop"
		Invoke-Program "git" @("clone", "--quiet", "--depth", "1", "--branch", "v0.6.0", "https://github.com/ScoopInstaller/Scoop", "$env:SCOOP/apps/scoop/current")
		Invoke-Program "git" @("clone", "--quiet", "--depth", "1", "https://github.com/ScoopInstaller/Main", "$env:SCOOP/buckets/main")
		$scoop = "$env:SCOOP/apps/scoop/current/bin/scoop.ps1"
		# Scoop often reports success although something failed, so what it did is checked instead.
		& $scoop install "$work/local/scoop/nvgt.json" | Out-Host
		Test-NVGT "$env:SCOOP/shims/nvgt.exe"
		if (Test-Path "$env:SCOOP/apps/nvgt/current/unins000.exe") { throw "the installer was run instead of being unpacked" }
		& $scoop uninstall nvgt | Out-Host
		if (Test-Path "$env:SCOOP/apps/nvgt/current") { throw "NVGT is still installed" }
	}
} finally { Stop-Process -Id $server.Id -ErrorAction SilentlyContinue }
Write-Host "Everything works"
exit 0
