#!/bin/bash
# Installs the Debian package on a clean system, first from the file and then from a repository for apt that is signed with a temporary key, and uses NVGT each time. It changes the system, so it is meant for a container that is thrown away, and only runs if CI is set to true.
# usage: CI=true bash install/packages/test_linux.sh nvgt_<version>_<architecture>.deb
set -eo pipefail
if [[ "$CI" != true ]]; then
	echo "This installs and removes packages as root. Run it in a container, with CI=true."
	exit 2
fi
here="$(cd "$(dirname "$0")" && pwd)"
work="$(mktemp -d)"
chmod 755 "$work" # apt reads the package as another user.
cp "$1" "$work/nvgt.deb"
version="$(tr -d '\r\n' < "$here/../../version")"
version="${version%-stable}"
export DEBIAN_FRONTEND=noninteractive
server=""
export GNUPGHOME="$work/gpg"
finish() {
	if [[ -n "$server" ]]; then kill "$server" || true; fi
	if command -v gpgconf > /dev/null; then gpgconf --kill all || true; fi
	rm -r "$work"
}
trap finish EXIT
fail() {
	echo "FAILED: $1"
	exit 1
}

check_nvgt() {
	cd "$work"
	local output
	output="$(nvgt --version)"
	echo "$output"
	[[ "$output" == *"version $version,"* ]] || fail "nvgt --version doesn't tell $version"
	# The include proves that NVGT finds its files although it is started through a link.
	printf '#include "size.nvgt"\nvoid main() { println("works"); }\n' > hello.nvgt
	[[ "$(nvgt hello.nvgt)" == works ]] || fail "a script doesn't run"
	nvgt -c -q -p linux -s build.linux_bundle=0 hello.nvgt
	[[ "$(./hello)" == works ]] || fail "a compiled script doesn't run"
	rm hello hello.nvgt
	cd "$OLDPWD"
}
remove_nvgt() {
	apt-get remove -y nvgt
	if [[ -e /usr/bin/nvgt || -e /usr/lib/nvgt ]]; then fail "files are left after removing the package"; fi
}

echo "== Installing the file, without the recommended packages"
apt-get update
apt-get install -y --no-install-recommends "$work/nvgt.deb"
check_nvgt
remove_nvgt

echo "== Making a repository"
apt-get install -y --no-install-recommends ca-certificates curl gpg gpg-agent gpgconf python3
mkdir -m 700 "$GNUPGHOME"
gpg --batch --pinentry-mode loopback --passphrase "" --quick-generate-key "NVGT test <test@example.com>" rsa3072 sign 1d
APT_SIGNING_KEY="$(gpg --batch --armor --export-secret-keys)" python3 "$here/make_apt_repository.py" "$work/nvgt.deb" --url http://127.0.0.1:8123 --suite stable --output "$work/apt"
python3 -m http.server 8123 --bind 127.0.0.1 --directory "$work/apt" > "$work/server.log" 2>&1 &
server=$!
curl -fsS --retry 20 --retry-delay 1 --retry-connrefused -o /dev/null http://127.0.0.1:8123/nvgt.gpg

echo "== Installing from the repository, with the commands of the documentation"
install -d /etc/apt/keyrings
curl -fsSL http://127.0.0.1:8123/nvgt.gpg -o /etc/apt/keyrings/nvgt.gpg
curl -fsSL http://127.0.0.1:8123/nvgt-stable.sources -o /etc/apt/sources.list.d/nvgt.sources
apt-get -o APT::Update::Error-Mode=any update
apt-cache policy nvgt | grep -F http://127.0.0.1:8123 || fail "apt doesn't offer the package of the repository"
apt-get install -y nvgt # This time with what it recommends.
check_nvgt
remove_nvgt

echo "== Changing the repository without the key"
sed -i 's/^Origin: NVGT/Origin: Somebody else/' "$work/apt/dists/stable/InRelease"
sed -i 's/^Origin: NVGT/Origin: Somebody else/' "$work/apt/dists/stable/Release"
if apt-get -o APT::Update::Error-Mode=any update; then fail "apt accepted a repository whose signature is wrong"; fi
rm /etc/apt/sources.list.d/nvgt.sources /etc/apt/keyrings/nvgt.gpg

echo "== A release replaces its development builds"
dpkg --compare-versions 0.90.0~dev.9 lt 0.90.0~dev.10 || fail "the order of builds"
dpkg --compare-versions 0.90.0~dev.10 lt 0.90.0 || fail "the order of a release and its builds"
echo "Everything works"
