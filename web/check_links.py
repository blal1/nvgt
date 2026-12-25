# Checks the links between the pages of the built website, and that each page of the documentation says which version it documents. Links to other websites aren't followed.
# NVGT - NonVisual Gaming Toolkit (https://nvgt.dev)
# Copyright (c) 2022-2026 Sam Tupy
# license: zlib

from html.parser import HTMLParser
from pathlib import Path
import re
import sys
from urllib.parse import unquote, urljoin, urlsplit

separate_files = re.compile(r"\w+dev(_arm64)?\.zip") # The release workflow uploads the packages with the dependencies.

class page_parser(HTMLParser):
	def __init__(self, text):
		super().__init__()
		self.links = []
		self.ids = set()
		self.canonical = None
		self.redirect = None
		self.feed(text)
		self.close()

	def handle_starttag(self, tag, attrs):
		attrs = dict(attrs)
		if attrs.get("id"): self.ids.add(attrs["id"])
		if tag == "a" and attrs.get("name"): self.ids.add(attrs["name"])
		for name in ("href", "src"):
			if attrs.get(name): self.links.append(attrs[name])
		if tag == "link" and attrs.get("rel") == "canonical": self.canonical = attrs.get("href")
		if tag == "meta" and attrs.get("http-equiv") == "refresh": self.redirect = attrs["content"].partition("url=")[2]

def check(site, base_url):
	"""Prints the problems of the website in the directory site and returns whether there were none."""
	site = Path(site).resolve()
	base_url = base_url.rstrip("/")
	pages = {p: page_parser(re.sub(r"<\?php.*?\?>", "", p.read_text(encoding = "utf8"), flags = re.S)) for p in site.rglob("*") if p.suffix in (".html", ".php")}
	problems = []
	count = 0

	def find(url, page):
		"""Returns the file that a link leads to, or None if the link leaves the website. The file may not exist."""
		parts = urlsplit(urljoin(f"{base_url}/{page.relative_to(site).as_posix()}", url))
		path = f"{parts.scheme}://{parts.netloc}{parts.path}"
		if path != base_url and not path.startswith(base_url + "/"): return None
		target = site / unquote(path[len(base_url):]).lstrip("/")
		if target.is_dir(): target = next((target / i for i in ("index.html", "index.php") if (target / i).is_file()), target / "index.html")
		return target

	for page, data in pages.items():
		name = page.relative_to(site).as_posix()
		for link in data.links:
			target = find(link, page)
			if target is None or separate_files.fullmatch(target.relative_to(site).as_posix()): continue
			count += 1
			fragment = unquote(urlsplit(link).fragment)
			if not target.is_file(): problems.append(f"{name}: {link} doesn't exist")
			elif fragment and target in pages and fragment not in pages[target].ids: problems.append(f"{name}: {link} leads to a part of the page that doesn't exist")
		if not name.startswith("docs/"): continue
		if data.redirect:
			target = pages.get(find(data.redirect, page))
			if target and target.redirect: problems.append(f"{name}: redirects to another redirect")
		elif "docs-version" not in data.ids: problems.append(f"{name}: doesn't say which version it documents")
		if not data.canonical: problems.append(f"{name}: has no canonical link")
		elif (target := pages.get(find(data.canonical, page))) and target.redirect: problems.append(f"{name}: the canonical page is a redirect")
	for p in problems: print(p)
	print(f"Checked {count} links on {len(pages)} pages, {len(problems)} problems.")
	return not problems

if __name__ == "__main__":
	web = Path(__file__).resolve().parent
	config = (web / "_cobalt.yml").read_text(encoding = "utf8")
	sys.exit(0 if check(web / "public_html", re.search(r"^ base_url: *(\S+)", config, re.M)[1]) else 1)
