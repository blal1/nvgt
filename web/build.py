# Builds NVGT's website, including the documentation of the last public version and of the development version. See README.md in this directory.
# NVGT - NonVisual Gaming Toolkit (https://nvgt.dev)
# Copyright (c) 2022-2026 Sam Tupy
# license: zlib

import argparse
import html
import io
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import zipfile

web = Path(__file__).resolve().parent
root = web.parent
sys.path.insert(0, str(root / "doc"))
import check_links
import docgen

release_tag = re.compile(r"v?(\d+)\.(\d+)\.(\d+)(?:-(alpha|beta|rc|stable)\.?(\d*))?", re.ASCII)
suffixes = ("alpha", "beta", "rc", "stable")
download_link = re.compile(r'href="https?://[^/"]+/docs/(nvgt\.chm|nvgt-html\.zip|nvgt-markdown\.zip|nvgt\.txt)"')
page_base = "---\nlayout: default.liquid\ntitle: {title}\ndata:\n canonical: {canonical}\n---\n\n<p id=\"docs-version\">{notice}</p>\n{body}"
redirect_base = "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n<meta charset=\"utf-8\">\n<title>Page moved: {title}</title>\n<link rel=\"canonical\" href=\"{canonical}\">\n<meta http-equiv=\"refresh\" content=\"0; url={url}\">\n</head>\n<body>\n<main>\n<h1>Page moved</h1>\n<p>This page is now at <a href=\"{url}\">{title}</a>.</p>\n</main>\n</body>\n</html>\n"

class docs:
	"""The generated documentation of one version. Pages maps the path of each page, such as references/plugin/redis.html, to its topic, title and body."""
	def __init__(self, version, doc_dir):
		self.version = version
		self.doc_dir = doc_dir
		subprocess.run([sys.executable, "make_osl_document.py"], cwd = doc_dir / "OSL", check = True)
		previous = os.getcwd()
		os.chdir(doc_dir)
		try: self.pages = {path: (topic, title, body) for topic, path, title, body in docgen.main()}
		finally: os.chdir(previous)

def git(*args):
	return subprocess.run(["git", *args], cwd = root, check = True, stdout = subprocess.PIPE).stdout

def version_key(tag):
	"""Returns a key that sorts the tags of public versions, or None if the tag isn't one, such as latest, fallback or 1.0.0-dev."""
	m = release_tag.fullmatch(tag)
	if not m: return None
	return (int(m[1]), int(m[2]), int(m[3]), suffixes.index(m[4] or "stable"), int(m[5] or 0))

def latest_release(tags):
	return max((t for t in tags if version_key(t)), key = version_key, default = None)

def export(ref, name):
	"""Extracts the documentation of a git ref to build/website/name and returns that directory."""
	commit = git("rev-parse", "--verify", "--end-of-options", ref + "^{commit}").decode().strip()
	out = root / "build" / "website" / name
	if out.exists(): shutil.rmtree(out)
	with zipfile.ZipFile(io.BytesIO(git("archive", "--format=zip", commit, "doc", "version"))) as z: z.extractall(out)
	return out

def display_version(version):
	return version.strip().removeprefix("v").removesuffix("-stable")

def read_version(directory):
	return display_version((directory / "version").read_text())

def legacy_path(topic):
	"""The path that a page had when all pages were in one directory."""
	name = os.path.splitext(topic[4:])[0].replace(os.path.sep, "_").replace(" ", "_").replace(".", "_")
	return re.sub(r"[+()!@-]", "", name).lower() + ".html"

def relative_url(target, page):
	return os.path.relpath(target, os.path.dirname(page) or ".").replace(os.path.sep, "/")

class website:
	def __init__(self, public, development, moved, base_url):
		self.public = public # None if there is no public version yet.
		self.development = development
		self.moved = moved
		self.base_url = base_url
		self.out = web / "src" / "docs"

	def find(self, version, path):
		"""Returns the path that a page has in the given version, or None if that version doesn't have the page."""
		if version is None: return None
		if path in version.pages: return path
		for old, new in self.moved.items():
			if path == old and new in version.pages: return new
			if path == new and old in version.pages: return old
		return None

	def notice(self, path, dev):
		"""Returns the sentences at the top of a page that say which version it documents and link to the other version."""
		other = self.public if dev else self.development
		found = self.find(other, path)
		def link(target, text):
			url = relative_url(target, "dev/" + path) if dev else relative_url("dev/" + target, path)
			return f'<a href="{url}">{html.escape(text)}</a>.'
		dev_version = self.development.version
		if self.public and self.public.version == dev_version: dev_version = "after " + dev_version # The version number hasn't been raised since the release.
		if dev:
			text = f"<strong>Development version.</strong> This page documents the development version of NVGT ({html.escape(dev_version)})"
			if not self.public: return text + ". This website doesn't have the documentation of a public version yet."
			text += ", which can differ from the public version. "
			if found: return text + link(found, f"Read this page for the public version, {self.public.version}")
			return text + "The documentation of the public version doesn't have this page. " + link("index.html", f"Go to the documentation of the public version, {self.public.version}")
		text = f"This page documents the public version of NVGT, {html.escape(self.public.version)}. "
		if found: return text + link(found, f"Read this page for the development version ({dev_version})")
		return text + "The documentation of the development version doesn't have this page. " + link("index.html", f"Go to the documentation of the development version ({dev_version})")

	def write(self, path, text):
		path = self.out / path
		path.parent.mkdir(parents = True, exist_ok = True)
		path.write_text(text, encoding = "utf8")

	def write_version(self, version, dev):
		prefix = "dev/" if dev else ""
		for path, (topic, title, body) in version.pages.items():
			canonical = (self.find(self.public, path) if dev else None) or prefix + path
			body = download_link.sub(lambda m: f'href="{relative_url(m[1], path)}"', body) # Each version links to its own files.
			body = body.replace("{{", "&#123;&#123;").replace("{%", "&#123;%")
			title = json.dumps(title + (" (development version)" if dev else ""))
			self.write(prefix + os.path.splitext(path)[0] + ".liquid", page_base.format(title = title, canonical = json.dumps("/docs/" + canonical), notice = self.notice(path, dev), body = body))
		self.write_downloads(version, self.out / prefix)

	def write_downloads(self, version, out):
		out.mkdir(parents = True, exist_ok = True)
		shutil.make_archive(str(out / "nvgt-html"), "zip", version.doc_dir / "html")
		shutil.make_archive(str(out / "nvgt-markdown"), "zip", version.doc_dir / "md")
		shutil.copy(version.doc_dir / "nvgt.txt", out)
		if (version.doc_dir / "nvgt.chm").is_file(): shutil.copy(version.doc_dir / "nvgt.chm", out)
		else: print("There is no nvgt.chm, because the HTML help compiler isn't installed.")

	def write_redirects(self):
		"""Keeps every path working that a page has or had directly within /docs. It leads to the page in the public version if possible, otherwise in the development version."""
		paths = {}
		for version in (self.public, self.development):
			if version is None: continue
			for path, page in version.pages.items():
				paths.setdefault(path, path)
				if path != "index.html": paths.setdefault(legacy_path(page[0]), path)
		for old, new in self.moved.items(): paths.setdefault(old, new)
		for old, path in paths.items():
			if self.public and old in self.public.pages: continue
			target = self.find(self.public, path)
			if target: self.write_redirect(old, target, self.public.pages[target][1])
			elif target := self.find(self.development, path): self.write_redirect(old, "dev/" + target, self.development.pages[target][1])
		for old, new in self.moved.items():
			if old not in self.development.pages and new in self.development.pages: self.write_redirect("dev/" + old, "dev/" + new, self.development.pages[new][1])

	def write_redirect(self, path, target, title):
		self.write(path, redirect_base.format(title = html.escape(title), url = html.escape(relative_url(target, path)), canonical = html.escape(f"{self.base_url}/docs/{target}")))

	def build(self):
		if self.out.exists(): shutil.rmtree(self.out)
		if self.public: self.write_version(self.public, False)
		else: self.write_downloads(self.development, self.out)
		self.write_version(self.development, True)
		self.write_redirects()

def prune_sitemap(site, base_url):
	"""Removes the pages whose canonical page is another one from the sitemap, so that search engines get the public version."""
	sitemap = site / "sitemap.xml"
	def keep(m):
		url = html.unescape(m[1])
		page = site / url.removeprefix(base_url).lstrip("/")
		if not page.is_file(): return m[0]
		canonical = re.search(r'<link rel="canonical" href="([^"]*)">', page.read_text(encoding = "utf8"))
		return m[0] if not canonical or canonical[1] == url else ""
	sitemap.write_text(re.sub(r"<url>\s*<loc>([^<]*)</loc>.*?</url>\s*", keep, sitemap.read_text(encoding = "utf8"), flags = re.S), encoding = "utf8")

def main():
	parser = argparse.ArgumentParser(description = "Builds NVGT's website with the documentation of the last public version and of the development version.")
	parser.add_argument("--public", metavar = "REF", help = "git ref of the public version, or none. Default: the tag with the highest version number")
	parser.add_argument("--development", metavar = "REF", help = "git ref of the development version. Default: the files in the working directory")
	parser.add_argument("--cobalt", metavar = "PATH", help = "path of the cobalt program. Without it, only the sources of the pages are created in web/src/docs")
	args = parser.parse_args()
	public_ref = args.public or latest_release(git("tag", "--list").decode().split())
	if public_ref == "none": public_ref = None
	print(f"Public version: {public_ref}, development version: {args.development or 'working directory'}", flush = True)
	base_url = re.search(r"^ base_url: *(\S+)", (web / "_cobalt.yml").read_text(encoding = "utf8"), re.M)[1].rstrip("/")
	moved = json.loads((web / "moved_pages.json").read_text(encoding = "utf8"))
	public_dir = export(public_ref, "public") if public_ref else None
	dev_dir = export(args.development, "development") if args.development else root
	development = docs(read_version(dev_dir), dev_dir / "doc")
	public = None
	if public_dir: public = docs(display_version(public_ref) if version_key(public_ref) else read_version(public_dir), public_dir / "doc")
	website(public, development, moved, base_url).build()
	if not args.cobalt: return
	site = web / "public_html"
	if site.exists(): shutil.rmtree(site)
	subprocess.run([os.path.abspath(args.cobalt), "build"], cwd = web, check = True)
	prune_sitemap(site, base_url)
	if not check_links.check(site, base_url): sys.exit(1)

if __name__ == "__main__":
	main()
