// Finds NVGT and the files that belong to a script. Nothing here depends on Visual Studio Code.
"use strict";
const fs = require("fs");
const path = require("path");
const {includes} = require("./parser");

// The full path of a program that is given by a path or by a name to be searched in PATH, or an empty string.
function findProgram(name, environment = process.env, platform = process.platform) {
	const extensions = platform === "win32" && !/\.exe$/i.test(name) ? [".exe"] : [""];
	const variable = Object.keys(environment).find(k => k.toUpperCase() === "PATH");
	const directories = /[\\/]/.test(name) ? [""] : (environment[variable] || "").split(platform === "win32" ? ";" : ":").filter(d => d);
	for (const directory of directories) {
		for (const extension of extensions) {
			const file = path.resolve(directory, name + extension);
			try {
				if (fs.statSync(file).isFile()) return file;
			} catch {}
		}
	}
	return "";
}

function debugArguments(options) { return ["--dap", ...options]; }
// Two dashes prevent NVGT from using the script's arguments itself.
function runArguments(options, script, args = []) { return [...options, script, ...(args.length ? ["--", ...args] : [])]; }

// Reads a script and everything it includes. read(file) returns a text or undefined.
function collectFiles(script, text, directories, read, limit = 300) {
	const files = new Map([[path.normalize(script), text]]), queue = [[script, text]];
	while (queue.length && files.size < limit) {
		const [file, content] = queue.shift();
		for (const include of includes(content)) {
			for (const directory of [path.dirname(file), ...directories]) {
				const candidate = path.normalize(path.resolve(directory, include));
				if (files.has(candidate)) break;
				const found = read(candidate);
				if (found === undefined) continue;
				files.set(candidate, found);
				queue.push([candidate, found]);
				break;
			}
		}
	}
	return files;
}

module.exports = {findProgram, debugArguments, runArguments, collectFiles};
