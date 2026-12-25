# NVGT's website

The website is built with [cobalt](https://cobalt-org.github.io) from the files in `src`. The script `build.py` adds the documentation, runs cobalt, and checks the result.

## The two versions of the documentation

* `/docs` contains the documentation of the last public version. This is the version that visitors and search engines get by default.
* `/docs/dev` contains the documentation of the development version, which comes from the main branch.

The first line of each page says which version it documents and links to the same page of the other version, or to the index of the other version if the page doesn't exist there. A page of the development version names the page of the public version as its canonical address, and isn't in the sitemap if there is such a page.

The public version is the tag with the highest version number, such as `0.89.1-beta`, `v0.90.0` or `1.0.0-rc1`. An alpha, beta or rc version comes before the final version with the same number. Other tags, such as `latest`, `fallback` and names that end with `-dev`, aren't public versions. The script takes only the documentation sources from the tag. The pages are always created by the documentation generator of the main branch, so tags that are older than this system work as well.

If there is no such tag, for example in a fork that was made without tags, only the documentation of the development version exists, and all addresses in `/docs` lead to it. If the documentation of the tag exists but can't be built, the script fails and the website stays as it was.

### Old addresses

An address in `/docs` that has worked once should keep working:

* A page that only the development version has is a redirect in `/docs`. It becomes a normal page with the next release that contains it.
* The addresses from the time when all pages were in one directory, such as `/docs/references_builtin_audio.html`, are redirects as well.
* If you rename or move a page that has its own address, add its old and new path to `moved_pages.json`. This also connects the page with its counterpart in the other version. Paths are those of the created pages, relative to `/docs`.

The redirects are plain HTML pages, so they don't depend on the web server or on JavaScript.

## Building the website

You need Python 3.9 or later, git, and [the version of cobalt that the workflow uses](https://nvgt.dev/ci/static/cobalt.exe). In the root of the repository, type:

```
pip install -r doc/requirements.txt
python web/build.py --cobalt path/to/cobalt.exe
```

The website is then in `web/public_html`. To test the documentation of certain versions, give the script any git refs: `--public 0.89.1-beta --development main`. With `--public none`, it behaves as if there were no public version. Without `--cobalt`, only the sources of the pages are created in `web/src/docs`. The script needs a few minutes if the HTML help compiler is installed.

At the end, the script prints the links between pages that lead nowhere, and fails if there are any. `python web/check_links.py` repeats only this check.

## Publishing the website

The workflow `.github/workflows/web_update.yml` builds and uploads the website when the documentation, the website or the version number changes on the main branch, after each release, and when it's started by hand.

In a fork, nothing is uploaded. The workflow attaches the website to its run as an artifact called website. To host it, set `base_url` in `_cobalt.yml` to your address, which is used for the canonical addresses and the sitemap.

## Making a release

1. Set the version number in the file `version` in the root of the repository. It always has a type at its end, such as `0.90.0-beta` or `0.90.0-stable`.
2. Check that the changelog, `doc/src/appendix/Changelog.md`, describes the version, and that the workflows on the main branch have succeeded.
3. Create a tag with the same version number on that commit and push it. The type `-stable` can be left out of the tag. The message of the tag becomes the text of the release on GitHub:

	```
	git tag -a 0.90.0-beta
	git push origin 0.90.0-beta
	```

4. The release workflow builds the packages, publishes them on the downloads page and on GitHub, and then updates the website. The documentation of the new version becomes the default without any further step.
5. Set the file `version` to the next development version, such as `0.91.0-dev`. Until then, the website calls the development version "after 0.90.0-beta".

If the release workflow fails, correct the problem soon or delete the tag: each update of the website uses the newest tag, even if its packages haven't been published.

To correct the documentation of a public version, make a new release, because the pages always come from the tag. If only the website itself must be built again, start the website update workflow by hand.
