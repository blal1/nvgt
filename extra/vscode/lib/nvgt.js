// Finds NVGT and the files that belong to a script, and reads the messages of the compiler. Nothing here depends on Visual Studio Code.
"use strict";
const fs = require("fs");
const os = require("os");
const path = require("path");
const {includes, pragmaIncludes} = require("./parser");

const MAX_FILE_SIZE = 8 * 1024 * 1024;

function isFile(file) {
	try {
		return fs.statSync(file).isFile();
	} catch {
		return false;
	}
}

// Where the installers put NVGT, for editors that were started without its folder in the PATH.
function usualPlaces(platform) {
	return platform === "win32" ? ["C:\\nvgt\\nvgt.exe"] : platform === "darwin" ? ["/Applications/nvgt.app/Contents/MacOS/nvgt", path.join(os.homedir(), "Applications/nvgt.app/Contents/MacOS/nvgt")] : ["/usr/lib/nvgt/nvgt"];
}

// The full path of a program that is given by a path or by a name to be searched in PATH, or an empty string. A path that isn't complete is relative to folder.
function findProgram(name, {environment = process.env, platform = process.platform, folder = "", places = usualPlaces(platform)} = {}) {
	name = (name || "").trim().replace(/^"(.*)"$/, "$1") || "nvgt"; // Copy as path in Windows Explorer adds quotes.
	if (/^~[\\/]/.test(name)) name = path.join(os.homedir(), name.slice(2));
	const extensions = platform === "win32" && !/\.exe$/i.test(name) ? [".exe"] : [""];
	const variable = Object.keys(environment).find(k => k.toUpperCase() === "PATH");
	const hasDirectory = /[\\/]/.test(name);
	// Relative directories in PATH are ignored, or a folder that is only being looked at could contain the program.
	const directories = hasDirectory ? [folder] : (environment[variable] || "").split(platform === "win32" ? ";" : ":").map(d => d.replace(/^"(.*)"$/, "$1")).filter(d => path.isAbsolute(d));
	for (const directory of directories) {
		if (!directory && !path.isAbsolute(name)) continue;
		const file = path.resolve(directory, name);
		for (const extension of extensions) if (isFile(file + extension)) return consoleVersion(file + extension);
		const inside = path.join(file, "nvgt" + (platform === "win32" ? ".exe" : ""));
		if (hasDirectory && isFile(inside)) return inside;
	}
	return !hasDirectory && /^nvgt$/i.test(name) && places.find(isFile) || "";
}

// nvgtw.exe can't write into a terminal and shows windows instead, so the program next to it is used.
function consoleVersion(file) {
	const other = file.replace(/nvgtw\.exe$/i, "nvgt.exe");
	return other !== file && isFile(other) ? other : file;
}

// The folders of the scripts that come with NVGT.
function includeDirectories(program) {
	if (!program) return [];
	try {
		program = fs.realpathSync(program); // Packages for Linux and macOS create a link in a folder of the PATH.
	} catch {}
	return [path.join(path.dirname(program), "include"), path.join(path.dirname(program), "..", "Resources", "include")];
}

// The folders given to NVGT with the option -I.
function optionDirectories(options, directory) {
	const result = [];
	for (let i = 0; i < options.length; i++) {
		const m = /^(?:-I|--include-directory=)(.+)$/.exec(options[i]);
		if (m) result.push(m[1]);
		else if (/^(?:-I|--include-directory)$/.test(options[i]) && options[i + 1]) result.push(options[++i]);
	}
	return result.map(d => path.resolve(directory, d));
}

function debugArguments(options) { return ["--dap", ...options]; }
// Two dashes prevent NVGT from using the script's arguments itself.
function runArguments(options, script, args = []) { return [...options, script, ...(args.length ? ["--", ...args] : [])]; }
// With a script, NVGT compiles it before it writes the list of its functions, but doesn't start it.
function checkArguments(options, script, output) { return [...options, "--quiet", "--generate-predefined=" + output, script]; }
function compileArguments(options, script, platform, debug) { return [...options, "--platform=" + platform, debug ? "--compile-debug" : "--compile", script]; }

// The text of a file, unless it is something else such as a device, or too large to be a script.
function readText(file) {
	try {
		const information = fs.statSync(file);
		return information.isFile() && information.size <= MAX_FILE_SIZE ? fs.readFileSync(file, "utf8").replace(/^\uFEFF/, "") : undefined;
	} catch {
		return undefined;
	}
}

function matching(pattern) {
	const directory = path.dirname(pattern), name = new RegExp("^" + path.basename(pattern).replace(/[.+^${}()|[\]\\]/g, "\\$&").replace(/\*/g, ".*").replace(/\?/g, ".") + "$", "i");
	try {
		return fs.readdirSync(directory).filter(n => name.test(n)).sort().map(n => path.join(directory, n));
	} catch {
		return [];
	}
}

// Reads a script and everything it includes. read(file) returns a text or undefined.
function collectFiles(script, text, directories, read, limit = 300) {
	const files = new Map([[path.normalize(script), text]]), queue = [[script, text]];
	// Opening a script must not connect to a computer in the network that the script chooses, which would send it the user's name and password hash on Windows.
	const network = p => /^[\\/]{2}/.test(p), roots = new Set([script, ...directories].map(p => path.parse(path.resolve(p)).root.toLowerCase()));
	const allowed = p => !network(p) || roots.has(path.parse(p).root.toLowerCase());
	const own = [];
	const add = file => {
		if (files.has(file)) return true;
		const found = files.size < limit ? read(file) : undefined;
		if (found === undefined) return false;
		files.set(file, found);
		queue.push([file, found]);
		return true;
	};
	while (queue.length) {
		const [file, content] = queue.shift();
		for (const directory of pragmaIncludes(content)) own.unshift(path.resolve(path.dirname(script), directory));
		for (const include of includes(content)) {
			const candidates = [path.dirname(file), ...own, ...directories].map(d => path.resolve(d, include)).filter(allowed);
			if (!candidates.some(add) && /[*?]/.test(path.basename(include))) candidates.some(c => matching(c).filter(add).length > 0);
		}
	}
	return files;
}

// Reads what NVGT prints when a script can't be compiled. Lines and columns start at 1, and are 0 if there is none.
function parseMessages(text) {
	const result = [], known = new Set();
	const pattern = /file: (.*)\nline: (\d+)(?: \((\d+)\))?\n(ERROR|WARNING|INFO): ([^]*?)(?=\n\s*\n|\s*$)/g;
	for (let m; (m = pattern.exec(text.replace(/\r*\n/g, "\n")));) {
		if (m[4] === "INFO" && /^Compiling /.test(m[5])) continue; // Only tells which function the next message is about.
		if (known.has(m[0])) continue;
		known.add(m[0]);
		result.push({file: m[1].trim(), line: +m[2], column: +(m[3] || 0), severity: m[4].toLowerCase(), message: m[5].trim()});
	}
	return result;
}

// Where a message points to in a line, both counted from 0. NVGT counts bytes, an editor counts UTF-16 units.
function columnRange(line, column) {
	const start = column > 0 ? Buffer.from(line, "utf8").subarray(0, column - 1).toString("utf8").length : line.length - line.trimStart().length;
	const word = /^(?:[\w\u0080-\uffff]+|"(?:\\.|[^"\\])*"|\S)/.exec(line.slice(start));
	return [Math.min(start, line.length), Math.min(start + (word ? word[0].length : 1), line.length)];
}

// One or two sentences to be read out, such as "2 errors. main.nvgt, line 4: Expected ';'"
function describeMessages(messages) {
	const errors = messages.filter(m => m.severity === "error"), warnings = messages.filter(m => m.severity === "warning"), first = errors[0] || warnings[0];
	const count = (n, word) => n ? [`${n} ${word}${n > 1 ? "s" : ""}`] : [];
	const parts = [...count(errors.length, "error"), ...count(warnings.length, "warning")];
	return first ? `${parts.join(" and ")}. ${path.basename(first.file)}${first.line ? ", line " + first.line : ""}: ${first.message}` : "";
}

module.exports = {findProgram, includeDirectories, optionDirectories, debugArguments, runArguments, checkArguments, compileArguments, readText, collectFiles, parseMessages, columnRange, describeMessages};
