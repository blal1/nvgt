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

The workflow then installs the packages like a user. A failure of these tests turns the run red, but doesn't hold back the release either:

* With every build, test_linux.sh installs the Debian package on clean versions of Ubuntu and Debian, first from the file and then from a repository that is signed with a temporary key. It uses NVGT each time, and checks that apt refuses the repository after somebody else has changed it.
* For a tag, or if somebody starts the workflow by hand, test_windows.ps1 validates the manifest for winget and installs and removes NVGT with winget and Scoop, on x64 and ARM64. test_mac.sh does the same with the cask, after `brew style` and `brew audit`.

These scripts change the system, so they only run if the environment variable CI is set to `true`. Use a container or a virtual machine to run them yourself. For example, with Docker:

```bash
docker run --rm -e CI=true -v "$PWD:/nvgt" -w /nvgt ubuntu:24.04 bash install/packages/test_linux.sh nvgt_0.90.0_amd64.deb
```

Because the files of the release aren't published yet at that time, the tests download them from a server on the same computer. Only a real release shows that the addresses in the manifests are right.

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
With a repository, users get new versions of NVGT with the updates of their system. It consists of static files that any web server can offer.

apt only trusts a repository that is signed. Create a key for this purpose only, and keep a copy in a safe place. If you lose it, all users must install a new one by hand:

```bash
gpg --quick-generate-key "NVGT packages <packages@example.com>" rsa4096 sign never
gpg --armor --export-secret-keys "NVGT packages"
```

Store the output of the second command as a secret called APT_SIGNING_KEY in the settings of the repository, and the password of the key, if it has one, as APT_SIGNING_PASSPHRASE. Then set the variable APT_REPOSITORY_URL to the address where the files will be. The key must never be committed.

The artifact only contains the version that was just built.

### Publishing with GitHub Pages
The workflow in .github/workflows/apt_repository.yml makes a repository from several versions and can publish it. It never runs by itself, and publishes nothing unless you ask for it:

1. Create the key and the secrets as described above. You can leave out APT_REPOSITORY_URL, whose default is then https://owner.github.io/name for a repository called owner/name. If you use a domain of your own for GitHub Pages, set it.
2. In the settings of the repository, open Pages, and choose GitHub Actions as the source. A repository has only one such website, which is replaced completely, so don't do this if you use it for anything else.
3. In Actions, choose "apt repository" and "Run workflow". Enter the tags of all releases that the repository shall contain, separated by spaces, such as `0.90.0 0.91.0`. The number of a run of the release workflow, which is at the end of its address, stands for the package that it has built. This is how to use packages of a fork, where the workflow publishes no releases, but artifacts are deleted after some time.
4. Leave "publish" off the first time, download the artifact called apt_repository and look at it. Then run the workflow again with "publish" on.
5. Install NVGT on another computer with the commands below.

Each run makes the whole repository again, so versions that you don't name disappear from it. GitHub Pages accepts at most 1 gigabyte, which is enough for a few versions as each takes more than 100 megabytes, and has a soft limit of 100 gigabytes of downloads per month. If you need more, use another server.

### Publishing on another server
To keep older versions, run the script yourself on a copy of the published directory. It adds the package, makes the indexes again and signs them:

```bash
export APT_SIGNING_KEY="$(gpg --armor --export-secret-keys "NVGT packages")"
python3 install/packages/make_apt_repository.py nvgt_0.90.0_amd64.deb --url https://example.com/apt --suite stable --output apt
```

To remove old versions, delete their files from the directory called pool, and run the script without a package. Releases belong to the suite stable, and development builds to dev.

### Installing from the repository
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
* Homebrew: nvgt.rb belongs in the directory Casks of a repository whose name begins with homebrew-, which is called a tap. Check it with `brew audit --cask` and `brew style`. For a tap called owner/homebrew-nvgt, users run `brew tap owner/nvgt`, `brew trust owner/nvgt` and `brew install --cask nvgt`, as Homebrew only uses taps that the user trusts. It installs the app for Macs with Apple silicon, and the command nvgt. The builds of forks are not signed, so macOS refuses to open them until the user allows it.

## The shared library
The workflow also builds NVGT as a shared library for Linux, macOS and Windows, see Using NVGT from Other Languages. For each system, make_library.py packs it with its header, the include files, the examples and the bindings for other languages into a file such as nvgt_0.90.0_library_linux.tar.gz, and test_library.py unpacks this file and tests what is in it. Only libraries that pass are added to the release.

They are separate files because only programmers who embed NVGT in a program of their own need them. The library contains the whole engine once more, about 11 megabytes on Windows or 5 when compressed, which would otherwise make every download of NVGT larger.

To make such a file yourself on Linux:

```bash
bash build/build_linux.sh ci library
python3 -m pip install -r doc/requirements.txt
(cd doc/OSL && python3 make_osl_document.py)
python3 install/packages/make_library.py linux
python3 install/packages/test_library.py nvgt_*_library_linux.tar.gz
```

On macOS, use build/build_macos.sh and the platform mac. On Windows, the option `--import-library` must name the file nvgt.lib in the build directory.

## Directories that can't be written to
An installed copy of NVGT usually belongs to the administrator. NVGT never writes to its own directory, and on Linux and macOS it finds its include files, stubs and libraries when it is started through a symbolic link. Users who can't put the Android tools in the directory android-tools can set the configuration properties described in Toolkit Configuration instead.
