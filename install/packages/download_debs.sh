#!/bin/bash
# Downloads the Debian packages of the releases and runs of the release workflow that the environment variable SOURCES names, and sorts them into the subdirectories stable and dev. Used by .github/workflows/apt_repository.yml.
# usage: SOURCES="0.90.0 0.91.0 123456789" GH_REPO=owner/nvgt bash install/packages/download_debs.sh <directory>
set -eo pipefail
output="$1"
mkdir -p "$output/stable" "$output/dev"
read -r -a sources <<< "$SOURCES"
if [[ ${#sources[@]} == 0 ]]; then
	echo "SOURCES names no release and no run."
	exit 1
fi
for source in "${sources[@]}"; do
	if [[ ! "$source" =~ ^[A-Za-z0-9][A-Za-z0-9._+/-]*$ ]]; then
		echo "$source is neither a tag nor the number of a run."
		exit 1
	fi
	new="$(mktemp -d)"
	if [[ "$source" =~ ^[0-9]+$ ]]; then gh run download "$source" --name linux_deb_package --dir "$new"
	else gh release download "$source" --pattern '*.deb' --dir "$new"
	fi
	for package in "$new"/*.deb; do
		version="$(dpkg-deb --field "$package" Version)"
		suite=stable
		if [[ "$version" == *"~"* ]]; then suite=dev; fi # A development version, see debian_version in make_deb.py.
		mv "$package" "$output/$suite/nvgt_${version}_$(dpkg-deb --field "$package" Architecture).deb" # Files of different builds have the same name.
		echo "$source: version $version for the suite $suite"
	done
	rmdir "$new"
done
