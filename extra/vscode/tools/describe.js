// Writes lib/descriptions.json, the sentences that completion and hovers show, from NVGT's documentation. It runs by itself when the extension is packaged.
"use strict";
const fs = require("fs");
const path = require("path");

const references = path.join(__dirname, "..", "..", "..", "doc", "src", "references"), output = path.join(__dirname, "..", "lib", "descriptions.json");

// Markdown is read out character by character by some screen readers, so only the words are kept.
function plain(text) {
	return text.replace(/!?\[([^\]]*)\]\([^)]*\)/g, "$1").replace(/`+/g, "").replace(/\*\*|__(?=\s|$)|(?<=^|\s)__(?=\S)/g, "").replace(/\s+/g, " ").trim();
}

// The first paragraph below the title, shortened to whole sentences.
function summary(text, limit = 300) {
	const lines = text.replace(/\r/g, "").replace(/^\uFEFF?\s*\/\*\*?/, "").replace(/\*\/[^]*$/, "").split("\n").map(l => l.trim());
	let i = 0;
	while (i < lines.length && (!lines[i] || /^#\s/.test(lines[i]))) i++;
	const paragraph = [];
	for (; i < lines.length && lines[i] && !/^(?:#|```|\* |\d+\. |`[^`]*;?`;?$)/.test(lines[i]); i++) {
		if (/;`?;?$/.test(lines[i])) break; // The declaration.
		paragraph.push(lines[i]);
	}
	const words = plain(paragraph.join(" "));
	let end = 0;
	for (const m of words.matchAll(/[.!?](?=\s+[A-Z]|$)/g)) {
		if (/\b(?:e\.g|i\.e|etc|vs)$/.test(words.slice(0, m.index))) continue;
		if (end && m.index + 1 > limit) break;
		end = m.index + 1;
	}
	return end ? words.slice(0, end) : words;
}

// Returns keys such as wait for a global name and sound.load for a member, from the place of a page.
function keyOf(file) {
	const parts = file.split("/"), clean = s => s.replace(/^[!+-]+/, "").replace(/\.(?:md|nvgt)$/i, ""), name = clean(parts[parts.length - 1]);
	const parent = clean(parts[parts.length - 2] || "");
	if (/^(?:methods|properties|constructors|operators)$/i.test(parent)) return clean(parts[parts.length - 3]) + "." + name;
	return name;
}

function collect(folder) {
	const result = {};
	const visit = relative => {
		for (const entry of fs.readdirSync(path.join(folder, relative), {withFileTypes: true})) {
			const file = relative ? relative + "/" + entry.name : entry.name;
			if (entry.isDirectory()) visit(file);
			else if (/\.(?:md|nvgt)$/i.test(entry.name)) {
				const key = keyOf(file), text = summary(fs.readFileSync(path.join(folder, file), "utf8"));
				if (/^[A-Za-z_][\w.]*$/.test(key) && text && !Object.hasOwn(result, key)) result[key] = text;
			}
		}
	};
	for (const part of ["builtin", "include", "plugin"]) visit(part);
	return Object.fromEntries(Object.entries(result).sort(([a], [b]) => a < b ? -1 : 1));
}

if (require.main === module) {
	if (!fs.existsSync(references)) console.log("NVGT's documentation was not found, so lib/descriptions.json stays as it is.");
	else {
		const text = JSON.stringify(collect(references), null, "\t") + "\n", old = fs.existsSync(output) ? fs.readFileSync(output, "utf8").replace(/\r/g, "") : "";
		if (text === old) console.log("lib/descriptions.json is up to date.");
		else if (process.argv.includes("--check")) {
			console.error("lib/descriptions.json is out of date. Run node tools/describe.js.");
			process.exitCode = 1;
		} else {
			fs.writeFileSync(output, text);
			console.log("lib/descriptions.json was updated.");
		}
	}
}

module.exports = {summary, keyOf, collect};
