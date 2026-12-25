# Packaging NVGT for package managers
A package manager installs, updates and removes programs with a single command. The scripts in the directory install/packages make what several of them need from the files of a release. This page is for those who publish releases of NVGT or of a fork, and the results must still be published by hand.

The scripts only need Python 3.9 or later, and the one for apt repositories also needs gpg. Each of them explains its options with `--help`. To test them with made-up releases:

```bash
python3 install/packages/test_packages.py
```

## What the release workflow makes
The workflow in .github/workflows/release.yml uses the scripts like this:

* With every build, it makes a Debian package from the files for Linux. The package is an artifact called linux_deb_package, and is published together with the other files of the release.
* For a tag, or if somebody starts the workflow by hand, it makes an artifact called package_manifests, which contains the files for winget, Scoop and Homebrew.
* In the same cases, it makes an artifact called apt_repository if you have set up a signing key as described below.

If one of these steps fails, the release is published without its result.

The names in these files come from the owner of the repository. To use others, set these variables in the settings of the repository on GitHub:

* PACKAGE_MAINTAINER: who is responsible for the Debian package, in the form `Name <address>`. The address is public.
* PACKAGE_PUBLISHER: the publisher that winget shows.
* WINGET_PACKAGE_ID: the identifier for winget, such as `Publisher.NVGT`.

## The Debian package
You can also make the package from a directory that contains the unpacked .tar.gz file of a release:

```bash
python3 install/packages/make_deb.py release --maintainer "Name <name@example.com>"
sudo apt install ./nvgt_*.deb
```

NVGT is installed in /usr/lib/nvgt, with a link in /usr/bin, a manual page, and the file type of .nvgt files. Opening such a file in a file manager can then run it in a terminal.

The script finds out which packages NVGT depends on by reading the libraries that the program needs. If a new version needs a library that the script doesn't know, it stops and names it, and the package that contains it must be added to the list at the beginning of make_deb.py. Libraries that only plugins need, and those that NVGT can do without, are recommended instead of required, so `apt install --no-install-recommends` is enough for a server.

The version of a development build contains the number of the workflow run, as in 0.90.0~dev.123, so that apt recognizes newer builds. The release 0.90.0 replaces all of them.

## A repository for apt
With a repository, users get new versions of NVGT with the updates of their system. It consists of static files that any web server can offer. Consider that every version of the package takes more than 100 megabytes, which is more than GitHub Pages accepts in one file.

apt only trusts a repository that is signed. Create a key for this purpose only, and keep a copy in a safe place. If you lose it, all users must install a new one by hand:

```bash
gpg --quick-generate-key "NVGT packages <packages@example.com>" rsa4096 sign never
gpg --armor --export-secret-keys "NVGT packages"
```

Store the output of the second command as a secret called APT_SIGNING_KEY in the settings of the repository, and the password of the key, if it has one, as APT_SIGNING_PASSPHRASE. Then set the variable APT_REPOSITORY_URL to the address where the files will be. The key must never be committed.

The artifact only contains the version that was just built. To keep older ones, run the script yourself on a copy of the published directory. It adds the package, makes the indexes again and signs them:

```bash
export APT_SIGNING_KEY="$(gpg --armor --export-secret-keys "NVGT packages")"
python3 install/packages/make_apt_repository.py nvgt_0.90.0_amd64.deb --url https://example.com/apt --suite stable --output apt
```

To remove old versions, delete their files from the directory called pool, and run the script without a package. Releases belong to the suite stable, and development builds to dev.

These are the commands for users, if the repository is at https://example.com/apt:

```bash
sudo install -d /etc/apt/keyrings
sudo curl -fsSL https://example.com/apt/nvgt.gpg -o /etc/apt/keyrings/nvgt.gpg
sudo curl -fsSL https://example.com/apt/nvgt-stable.sources -o /etc/apt/sources.list.d/nvgt.sources
sudo apt update
sudo apt install nvgt
```

## winget, Scoop and Homebrew
The files for these contain the address and the SHA-256 hash of each file of the release. Only use those of a tag: the releases called latest and fallback are replaced with every build, after which the hashes are wrong.

To make them yourself, put the files of the release in a directory and run:

```bash
python3 install/packages/make_manifests.py directory --repository-url https://github.com/owner/nvgt --tag 0.90.0 --publisher "Publisher" --winget-id Publisher.NVGT
```

* winget: the 3 files belong in the [winget-pkgs](https://github.com/microsoft/winget-pkgs) repository, at the path where the script puts them. Check them with `winget validate <directory>` and try them with `winget install --manifest <directory>` before you make a pull request.
* Scoop: nvgt.json belongs in the directory called bucket of a repository of your own, or in one of the public buckets. Try it with `scoop install <path of nvgt.json>`. Scoop unpacks the installer without running it, so there are no file associations.
* Homebrew: nvgt.rb belongs in the directory Casks of a repository whose name begins with homebrew-, which is called a tap. Check it with `brew audit --cask` and `brew style`. It installs the app for Macs with Apple silicon, and the command nvgt. The builds of forks are not signed, so macOS refuses to open them until the user allows it.

## Directories that can't be written to
An installed copy of NVGT usually belongs to the administrator. NVGT never writes to its own directory, and on Linux and macOS it finds its include files, stubs and libraries when it is started through a symbolic link. Users who can't put the Android tools in the directory android-tools can set the configuration properties described in Toolkit Configuration instead.
