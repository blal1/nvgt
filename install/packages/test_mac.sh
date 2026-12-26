#!/bin/bash
# Checks the cask for Homebrew and installs the app from it, with a server on this computer in place of GitHub. It changes the system, so it only runs if CI is set to true.
# usage: CI=true bash install/packages/test_mac.sh <directory with nvgt_<version>.dmg> <address of the repository on GitHub>
set -eo pipefail
if [[ "$CI" != true ]]; then
	echo "This installs and removes an app with Homebrew. Use a virtual machine, with CI=true."
	exit 2
fi
here="$(cd "$(dirname "$0")" && pwd)"
work="$(mktemp -d)"
version="$(tr -d '\r\n' < "$here/../../version")"
version="${version%-stable}"
export HOMEBREW_NO_AUTO_UPDATE=1
server=""
tapped=""
finish() {
	if [[ -n "$server" ]]; then kill "$server" || true; fi
	if [[ -n "$tapped" ]]; then brew untap --force nvgt/test || true; fi
	rm -r "$work"
}
trap finish EXIT
fail() {
	echo "FAILED: $1"
	exit 1
}

mkdir -p "$work/www/releases/download/test"
find "$1" -name 'nvgt_*.dmg' -exec cp {} "$work/www/releases/download/test" \;
python3 "$here/make_manifests.py" "$work/www" --repository-url "$2" --tag "$version" --publisher Test --winget-id Test.NVGT --output "$work/real"
python3 "$here/make_manifests.py" "$work/www" --repository-url http://127.0.0.1:8123 --tag test --publisher Test --winget-id Test.NVGT --output "$work/local"
brew tap-new --no-git nvgt/test
tapped=1
tap="$(brew --repository nvgt/test)"
mkdir -p "$tap/Casks"
brew trust nvgt/test

echo "== Checking the cask that would be published"
cp "$work/real/homebrew/Casks/nvgt.rb" "$tap/Casks"
brew style nvgt/test
brew audit --cask nvgt/test/nvgt

echo "== Installing"
cp "$work/local/homebrew/Casks/nvgt.rb" "$tap/Casks"
python3 -m http.server 8123 --bind 127.0.0.1 --directory "$work/www" > "$work/server.log" 2>&1 &
server=$!
curl -fsS --retry 20 --retry-delay 1 --retry-connrefused -o /dev/null http://127.0.0.1:8123/
brew install --cask nvgt/test/nvgt
xattr -dr com.apple.quarantine /Applications/nvgt.app # What a user allows in the settings of the system. The builds of forks aren't signed.
output="$(nvgt --version)"
echo "$output"
[[ "$output" == *"version $version,"* ]] || fail "nvgt --version doesn't tell $version"
printf '#include "size.nvgt"\nvoid main() { println("works"); }\n' > "$work/hello.nvgt"
[[ "$(nvgt "$work/hello.nvgt")" == works ]] || fail "a script doesn't run"
brew uninstall --cask nvgt/test/nvgt
if [[ -e /Applications/nvgt.app ]]; then fail "the app is still there"; fi
echo "Everything works"
