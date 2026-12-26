// Puts into words what a name means, for screen readers and everybody else. Nothing here depends on Visual Studio Code.
"use strict";
const {commentAbove} = require("./parser");

let descriptions = null; // Written by tools/describe.js.
function described(key) {
	if (!descriptions) {
		try {
			descriptions = require("./descriptions.json");
		} catch {
			descriptions = {};
		}
	}
	return Object.hasOwn(descriptions, key) ? descriptions[key] : "";
}

// NVGT's documentation explains what several classes have in common only once.
const FAMILIES = [[/^physics_.*_shape$/, "physics_shape"], [/^physics_.*_shape$/, "physics_convex_shape"], [/^physics_.*_constraint$/, "physics_constraint"], [/^atomic_/, "atomic_T"], [/^http_(?:request|response)$|_header$/, "name_value_collection"], [/^random_/, "random_interface"], [/_socket$/, "socket"], [/^sound$/, "mixer"], [/^(?:audio_|mixer$|sound$|reverb3d$|microphone$)/, "audio_node"], [/(?:_reader|_writer|_encoder|_decoder|_encryptor|_decryptor|^file)$/, "datastream"]];

const WORDS = {function: "function", constructor: "constructor", destructor: "destructor", class: "class", interface: "interface", enum: "enumeration", enumValue: "constant", variable: "variable", property: "property", funcdef: "function type", typedef: "type"};

// The sentences of the documentation about something that NVGT contains, or the comment above it in a script. text is what the declaration is in, if it is a script.
function description(d, text) {
	if (text !== undefined) return commentAbove(text, d.start);
	const name = d.name;
	if (d.kind === "enumValue") return "";
	if (!d.owner) return described(name);
	if (d.kind === "constructor") return described(d.owner);
	for (const owner of [d.owner, ...FAMILIES.filter(f => f[0].test(d.owner)).map(f => f[1])]) {
		const found = described(owner + "." + name) || d.kind === "property" && (described(owner + ".get_" + name) || described(owner + ".set_" + name));
		if (found) return found;
	}
	return "";
}

// For example "Method of the class sound."
function kindOf(d) {
	if (!WORDS[d.kind]) return "";
	const word = d.owner && d.kind === "function" ? "method" : d.owner && d.kind === "variable" ? "property" : WORDS[d.kind];
	const place = d.kind === "enumValue" ? ` of the enumeration ${d.owner}` : d.owner && d.kind !== "constructor" && d.kind !== "destructor" ? ` of ${d.owner}` : d.namespace ? ` in the namespace ${d.namespace}` : "";
	return `${word[0].toUpperCase()}${word.slice(1)}${place}.`;
}

module.exports = {description, kindOf, described};
