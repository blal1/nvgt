// Finds the declarations in scripts and in the as.predefined files that NVGT generates. It accepts incomplete code, as it is used while somebody is typing, and doesn't check anything.
"use strict";

const MODIFIERS = new Set(["shared", "external", "abstract", "final", "mixin", "private", "protected", "import", "explicit"]);

// Returns tokens with the kinds id, number, string, operator and directive. Comments are left out.
function tokenize(text) {
	const tokens = [];
	const pattern = /\/\/[^\n]*|\/\*[^]*?(?:\*\/|(?![^]))|^[ \t]*#[^\n]*|"""[^]*?(?:"""|(?![^]))|"(?:\\[^\n]|[^"\\\n])*"?|'(?:\\[^\n]|[^'\\\n])*'?|[A-Za-z_\u0080-\uffff][\w\u0080-\uffff]*|\d(?:[\w]|\.\d)*|::|[^\s]/gm;
	for (let m; (m = pattern.exec(text));) {
		const value = m[0], first = value[0];
		if (value.startsWith("//") || value.startsWith("/*")) continue;
		const kind = first === '"' || first === "'" ? "string" : /[A-Za-z_\u0080-\uffff]/.test(first) ? "id" : /\d/.test(first) ? "number" : /^[ \t]*#./.test(value) ? "directive" : "operator";
		tokens.push({kind, value, start: m.index, end: m.index + value.length});
	}
	return tokens;
}

function join(tokens) {
	let result = "";
	for (let i = 0; i < tokens.length; i++) {
		const value = tokens[i].value, before = i ? tokens[i - 1].value : "";
		const word = /[\w"'\u0080-\uffff]$/.test(before) && /^[\w"'\u0080-\uffff]/.test(value);
		const space = word || value === "?" && /\w$/.test(before) || before === "," || value === "=" || before === "=" || /^[@>\]&]$/.test(before) && /^\w/.test(value) && !(before === "&" && /^(?:in|out|inout)$/.test(value)) || value === "&" && /[\w>\]@]$/.test(before);
		result += (i && space ? " " : "") + value;
	}
	return result;
}

class Parser {
	constructor(text, predefined) {
		this.tokens = tokenize(text).filter(t => t.kind !== "directive");
		this.predefined = predefined;
		this.i = 0;
	}
	value(offset = 0) { const t = this.tokens[this.i + offset]; return t && t.kind !== "string" ? t.value : t ? "\"" : undefined; }
	// With this.i at an opening bracket, moves behind the closing one.
	skip() {
		const close = {"(": ")", "{": "}", "[": "]"}, stack = [];
		for (; this.i < this.tokens.length; this.i++) {
			const v = this.value();
			if (close[v]) stack.push(close[v]);
			else if (v === stack[stack.length - 1]) stack.pop();
			else if (v === "}" && stack.includes("}")) while (stack.pop() !== "}"); // A bracket is missing within the block.
			if (!stack.length) { this.i++; return; }
		}
	}
	name() { // Possibly with namespaces.
		let name = "";
		while (this.tokens[this.i] && (this.tokens[this.i].kind === "id" || this.value() === "::")) {
			if (name && !name.endsWith("::") && this.value() !== "::") break;
			name += this.tokens[this.i++].value;
		}
		return name;
	}
	parse() {
		const result = [];
		while (this.i < this.tokens.length) {
			this.block(result, "", null);
			this.i++; // A closing brace too much.
		}
		return result;
	}
	block(result, namespace, owner) {
		while (this.i < this.tokens.length && this.value() !== "}") {
			const before = this.i;
			this.declaration(result, namespace, owner);
			if (this.i === before) this.i++;
		}
	}
	declaration(result, namespace, owner) {
		const start = this.i;
		let visibility = "";
		for (;;) {
			if (this.value() === "[") this.skip(); // Metadata.
			else if (MODIFIERS.has(this.value()) && this.tokens[this.i + 1] && this.value(1) !== "(") {
				if (/^pr/.test(this.value())) visibility = this.value();
				this.i++;
			} else break;
		}
		const make = (kind, nameToken, extra) => {
			const last = this.tokens[Math.min(this.i, this.tokens.length) - 1] || nameToken;
			return Object.assign({kind, name: nameToken.value, namespace, owner: owner ? owner.name : "", start: this.tokens[start].start, nameStart: nameToken.start, end: last.end}, visibility ? {visibility} : {}, extra);
		};
		const word = this.value(), next = this.tokens[this.i + 1];
		if (word === ";" || word === undefined) { this.i++; return; }
		if (word === "namespace" && next && next.kind === "id") {
			this.i++;
			const name = this.name();
			if (this.value() !== "{") return;
			this.i++;
			this.block(result, namespace ? namespace + "::" + name : name, null);
			this.i++;
			return;
		}
		if (word === "enum" && next && next.kind === "id") {
			this.i += 2;
			while (this.value() !== undefined && !["{", ";"].includes(this.value())) this.i++;
			const values = [];
			if (this.value() === "{") {
				this.i++;
				while (this.i < this.tokens.length && this.value() !== "}") {
					const t = this.tokens[this.i], from = this.i;
					while (this.i < this.tokens.length && ![",", "}"].includes(this.value())) ["(", "["].includes(this.value()) ? this.skip() : this.i++;
					if (t.kind === "id") values.push({kind: "enumValue", name: t.value, type: next.value, namespace, owner: next.value, start: t.start, nameStart: t.start, end: this.tokens[this.i - 1].end, detail: next.value + " " + join(this.tokens.slice(from, this.i))});
					if (this.value() === ",") this.i++;
				}
				this.i++;
			}
			result.push(make("enum", next, {members: values, detail: "enum " + next.value}));
			return;
		}
		if ((word === "class" || word === "interface") && next && next.kind === "id") {
			this.i += 2;
			let parameters = [];
			if (this.value() === "<") {
				while (this.value() !== undefined && this.value() !== ">") { if (this.tokens[this.i].kind === "id") parameters.push(this.value()); this.i++; }
				this.i++;
			}
			const bases = [];
			while (this.value() !== undefined && !["{", ";"].includes(this.value())) { if (this.tokens[this.i].kind === "id") bases.push(this.name()); else this.i++; }
			const members = [], detail = word + " " + next.value + (parameters.length ? "<" + parameters.join(", ") + ">" : "") + (bases.length ? " : " + bases.join(", ") : "");
			if (this.value() === "{") {
				this.i++;
				this.block(members, namespace, {name: next.value, isInterface: word === "interface"});
				this.i++;
			}
			result.push(make(word, next, {members, bases, parameters, detail}));
			return;
		}
		if (word === "typedef") {
			const from = ++this.i;
			while (this.value() !== undefined && this.value() !== ";") this.i++;
			const name = this.tokens[this.i - 1];
			if (this.i - from >= 2) result.push(make("typedef", name, {type: join(this.tokens.slice(from, this.i - 1)), detail: join(this.tokens.slice(from - 1, this.i))}));
			return;
		}
		const isFuncdef = word === "funcdef";
		if (isFuncdef) this.i++;
		const typeStart = this.i;
		for (let depth = 0; this.i < this.tokens.length; this.i++) {
			const v = this.value();
			if (v === "<") depth++;
			else if (v === ">") depth--;
			else if (["(", "{", "}", ";", "="].includes(v) || v === "," && depth < 1) break;
			else if (v === "[") { this.skip(); this.i--; }
		}
		const nameToken = this.tokens[this.i - 1];
		if (this.i <= typeStart || !nameToken || nameToken.kind !== "id") { // Not a declaration.
			if (this.value() === "{" || this.value() === "(") this.skip();
			return;
		}
		const destructor = this.value(-2) === "~";
		const type = join(this.tokens.slice(typeStart, this.i - (destructor ? 2 : 1)));
		if (this.value() === "{") { // A property with accessors.
			this.skip();
			if (type) result.push(make("property", nameToken, {type, detail: type + " " + nameToken.value}));
			return;
		}
		if (this.value() === "(") {
			const from = this.i;
			this.skip();
			const parameters = this.tokens.slice(from + 1, this.i - 1), suffix = [];
			while (["const", "override", "final", "property", "explicit", "delete"].includes(this.value())) suffix.push(this.tokens[this.i++].value);
			const body = this.value() === "{";
			const isFunction = body || isFuncdef || this.predefined || owner && (owner.isInterface || !type) || suffix.length > 0;
			if (isFunction) {
				const bodyStart = body ? this.tokens[this.i].start : undefined;
				if (body) this.skip();
				const isConstructor = !type && !!owner;
				if (!type && !owner) return;
				const kind = isFuncdef ? "funcdef" : destructor ? "destructor" : isConstructor ? "constructor" : "function";
				const text = splitParameters(parameters);
				const accessor = suffix.includes("property") && /^([gs]et)_(.+)$/.exec(nameToken.value);
				const detail = (isFuncdef ? "funcdef " : "") + (type ? type + " " : destructor ? "~" : "") + nameToken.value + "(" + text.join(", ") + ")" + (suffix.includes("const") ? " const" : "");
				result.push(make(kind, nameToken, Object.assign({type, params: text, detail, bodyStart}, accessor ? {hidden: true} : {})));
				if (accessor) result.push(make("property", nameToken, {name: accessor[2], type: accessor[1] === "get" ? type : text.length ? text[text.length - 1].replace(/\s*&\s*in\b.*|\s+\w+$/, "") : "", detail: (accessor[1] === "get" ? type : text.join(", ")) + " " + accessor[2], accessor: accessor[1]}));
				return;
			}
		}
		// Variables, of which there can be several.
		let name = nameToken;
		for (;;) {
			while (this.value() !== undefined && ![",", ";", "}"].includes(this.value())) ["(", "{", "["].includes(this.value()) ? this.skip() : this.i++;
			if (type) result.push(make("variable", name, {type, detail: type + " " + name.value}));
			if (this.value() !== "," || !this.tokens[this.i + 1] || this.tokens[this.i + 1].kind !== "id") return;
			name = this.tokens[++this.i];
			this.i++;
		}
	}
}

function splitParameters(tokens) {
	const result = [];
	let current = [], depth = 0;
	for (const t of tokens) {
		if ("([{<".includes(t.value)) depth++;
		else if (")]}>".includes(t.value)) depth--;
		if (t.value === "," && depth === 0) {
			result.push(join(current));
			current = [];
		} else current.push(t);
	}
	if (current.length && !(current.length === 1 && current[0].value === "void")) result.push(join(current));
	return result;
}

function parse(text, predefined = false) { return new Parser(text, predefined).parse(); }

// The files that a script includes, as they are written.
function includes(text) {
	const result = [], pattern = /^[ \t]*#include[ \t]+(?:"([^"\n]+)"|'([^'\n]+)')/gm;
	for (let m; (m = pattern.exec(text));) result.push(m[1] || m[2]);
	return result;
}

// The folders that a script adds with #pragma include.
function pragmaIncludes(text) {
	return [...text.matchAll(/^[ \t]*#pragma[ \t]+include[ \t]+(.+?)[ \t\r]*$/gm)].map(m => m[1].replace(/^"(.*)"$/, "$1"));
}

// The comment right above a declaration, as one paragraph.
function commentAbove(text, start) {
	const before = text.slice(0, start).replace(/\r/g, ""), block = /(?:^|\n)[ \t]*\/\*((?:(?!\*\/)[^])*)\*\/[ \t]*\n?[ \t]*$/.exec(before);
	const lines = [];
	if (block) lines.push(...block[1].split("\n").map(l => l.replace(/^\s*\*+/, "")));
	else {
		const all = before.split("\n");
		if (all.pop().trim()) return "";
		for (let m; (m = /^\s*\/\/+(.*)$/.exec(all.pop() || ""));) lines.unshift(m[1]);
	}
	return lines.map(l => l.trim()).filter(l => /[^\W_]/.test(l)).join(" ");
}

module.exports = {tokenize, parse, includes, pragmaIncludes, commentAbove, join};
