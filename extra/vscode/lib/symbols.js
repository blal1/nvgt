// Answers what a name in a script means, for completion, hovers and the parameters of functions.
"use strict";
const {tokenize, join} = require("./parser");

const KEYWORDS = ["and", "auto", "bool", "break", "case", "cast", "catch", "class", "const", "continue", "default", "do", "double", "else", "enum", "false", "float", "for", "foreach", "funcdef", "if", "int", "int8", "int16", "int64", "interface", "is", "mixin", "namespace", "not", "null", "or", "override", "private", "protected", "return", "shared", "super", "switch", "this", "true", "try", "uint", "uint8", "uint16", "uint64", "void", "while", "xor"];
const NOT_TYPES = new Set(["return", "else", "case", "new", "and", "or", "xor", "not", "is", "in", "out", "inout", "if", "while", "do", "break", "continue", "delete"]);

// Turns a written type into {name, item}, where item is what an array contains.
function readType(type) {
	let text = (type || "").replace(/&\s*(?:in|out|inout)?\s*$/, "").replace(/\bconst\b/g, "").replace(/@/g, "").trim();
	const list = /^(.*?)\s*\[\s*\]$/.exec(text);
	if (list) return {name: "array", item: list[1].trim()};
	const template = /^([\w:]+)\s*<(.*)>$/.exec(text);
	if (template) return {name: template[1], item: template[2].trim()};
	return {name: text, item: ""};
}

class Symbols {
	constructor(...lists) {
		this.types = new Map();
		this.globals = new Map();
		this.namespaces = new Map();
		for (const list of lists) for (const d of list) this.add(d);
	}
	add(d) {
		const put = (map, key, value) => { const list = map.get(key); if (list) list.push(value); else map.set(key, [value]); };
		if (d.members) {
			this.types.set((d.namespace ? d.namespace + "::" : "") + d.name, d);
			if (!this.types.has(d.name)) this.types.set(d.name, d);
			if (d.kind === "enum") for (const v of d.members) this.add(v);
		} else if (d.kind === "typedef" || d.kind === "funcdef") this.types.set(d.name, d);
		put(this.globals, d.name, d);
		put(this.namespaces, d.namespace, d);
	}
	type(name) {
		let d = this.types.get(name) || this.types.get(name.replace(/^.*::/, ""));
		for (let i = 0; d && d.kind === "typedef" && i < 5; i++) d = this.types.get(d.type);
		return d;
	}
	// The members of a type and of those it inherits from.
	members(type, seen = new Set()) {
		const {name, item} = typeof type === "string" ? readType(type) : type;
		const d = this.type(name);
		if (!d || !d.members || d.kind === "enum" || seen.has(d)) return [];
		seen.add(d);
		let result = d.members;
		if (d.parameters && d.parameters.length && item) {
			const parameter = new RegExp("\\b" + d.parameters[0] + "\\b", "g"), replace = s => s && s.replace(parameter, item);
			result = result.map(m => Object.assign({}, m, {type: replace(m.type), detail: replace(m.detail), params: m.params && m.params.map(replace)}));
		}
		for (const base of d.bases || []) result = result.concat(this.members(base, seen).filter(m => !["constructor", "destructor"].includes(m.kind) && m.visibility !== "private"));
		return result;
	}
	inNamespace(name) {
		const type = this.type(name);
		if (type && type.kind === "enum") return type.members;
		const result = (this.namespaces.get(name) || []).slice();
		for (const other of this.namespaces.keys()) if (other.startsWith(name + "::")) result.push({kind: "namespace", name: other.slice(name.length + 2).split("::")[0], detail: "namespace " + other});
		return result;
	}
	hasNamespace(name) { return [...this.namespaces.keys()].some(n => n === name || n.startsWith(name + "::")); }
}

// The declaration of the function or class around a position.
function enclosing(declarations, offset) {
	const result = {func: null, type: null};
	for (const d of declarations) {
		if (offset < d.start || offset > d.end) continue;
		if (d.kind === "class" || d.kind === "interface") {
			result.type = d;
			for (const m of d.members) if (m.bodyStart !== undefined && offset > m.start && offset <= m.end) result.func = m;
		} else if (d.bodyStart !== undefined) result.func = d;
	}
	return result;
}

// Reads backwards from the end of tokens what a member is accessed of. Returns null or a list such as [{name: "player"}, {name: "items", index: true}], outermost first.
function chain(tokens) {
	const parts = [];
	let i = tokens.length - 1;
	for (;;) {
		const part = {name: "", call: false, index: 0, scope: ""};
		while (i >= 0 && (tokens[i].value === ")" || tokens[i].value === "]")) {
			const close = tokens[i].value, open = close === ")" ? "(" : "[";
			let depth = 0, end = i;
			for (; i >= 0; i--) {
				if (tokens[i].kind === "string") continue;
				if (tokens[i].value === close) depth++;
				else if (tokens[i].value === open && --depth === 0) break;
			}
			if (i < 0) return null;
			i--;
			if (close === "]") part.index++;
			else if (i >= 0 && tokens[i].value === ">") { // cast<type>(value) and similar.
				let from = i;
				while (from >= 0 && tokens[from].value !== "<") from--;
				if (from < 1 || tokens[from - 1].value !== "cast") return null;
				part.cast = join(tokens.slice(from + 1, i));
				i = from - 1;
				break;
			} else if (i < 0 || tokens[i].kind !== "id") { // Only brackets around an expression.
				const inner = chain(tokens.slice(i + 2, end));
				return inner && !parts.length ? inner : null;
			} else part.call = true;
		}
		if (i >= 0 && tokens[i].kind === "string") part.literal = "string";
		else if (i < 0 || tokens[i].kind !== "id") return null;
		part.name = tokens[i--].value;
		while (i >= 1 && tokens[i].value === "::" && tokens[i - 1].kind === "id") {
			part.scope = tokens[i - 1].value + (part.scope ? "::" + part.scope : "");
			i -= 2;
		}
		parts.unshift(part);
		if (i < 1 || tokens[i].value !== ".") return parts;
		i--;
	}
}

class Document {
	// declarations are those of the script itself, symbols also know what it includes and what NVGT contains.
	constructor(text, declarations, symbols) {
		this.text = text;
		this.declarations = declarations;
		this.symbols = symbols;
	}
	context(offset) { return enclosing(this.declarations, offset); }
	// Local variables and parameters before a position, the closest first.
	locals(offset) {
		const {func} = this.context(offset);
		if (!func) return [];
		const tokens = tokenize(this.text.slice(func.nameStart, offset)), result = [];
		for (let i = 1; i < tokens.length; i++) {
			if (tokens[i].kind !== "id" || i + 1 < tokens.length && !["=", ";", ",", ")", "(", ":", "&"].includes(tokens[i + 1].value)) continue;
			let from = i - 1;
			if (["in", "out", "inout"].includes(tokens[from].value) && from > 0 && tokens[from - 1].value === "&") from -= 2;
			else if (tokens[from].value === "&") from--;
			const last = from;
			while (from >= 0 && (tokens[from].value === "@" || tokens[from].value === "const" && from !== last)) from--;
			while (from >= 1 && tokens[from].value === "]" && tokens[from - 1].value === "[") from -= 2;
			while (from >= 0 && tokens[from].value === "@") from--;
			if (from >= 0 && tokens[from].value === ">") {
				while (from >= 0 && tokens[from].value !== "<") from--;
				from--;
			}
			if (from < 0 || tokens[from].kind !== "id" || NOT_TYPES.has(tokens[from].value)) {
				const comma = tokens[i - 1].value === "," && this.listType(tokens, i - 1);
				if (comma) result.unshift({kind: "variable", name: tokens[i].value, type: comma, detail: comma + " " + tokens[i].value});
				continue;
			}
			while (from >= 2 && tokens[from - 1].value === "::" && tokens[from - 2].kind === "id") from -= 2;
			const type = join(tokens.slice(from, last + 1)), name = tokens[i].value;
			if (type === "auto" || type === "auto@") { // Only determined if somebody asks, as it can depend on others of the same sort.
				const find = () => this.autoType(tokens, i, func.nameStart + tokens[i].start) || "auto";
				result.unshift({kind: "variable", name, get type() { return find(); }, get detail() { return find() + " " + name; }});
			} else result.unshift({kind: "variable", name, type, detail: type + " " + name});
		}
		return result;
	}
	// For the second and later names in declarations such as "int a = 1, b".
	listType(tokens, comma) {
		let i = comma, depth = 0;
		for (; i >= 0; i--) {
			const v = tokens[i].value;
			if (")]}".includes(v)) depth++;
			else if ("([{".includes(v) && --depth < 0) return "";
			else if (v === ";") break;
		}
		const m = /^((?:const )?[A-Za-z_][\w:]*(?:<[^=]*?>)?(?:\[\])*@?) ?([A-Za-z_]\w*)(?=\s*(?:[=,(]|$))/.exec(join(tokens.slice(i + 1, comma)));
		return m && !NOT_TYPES.has(m[1]) ? m[1] : "";
	}
	autoType(tokens, i, offset) {
		if (i + 1 >= tokens.length || ![":", "="].includes(tokens[i + 1].value)) return "";
		const each = tokens[i + 1].value === ":";
		let end = i + 2, depth = 0;
		for (; end < tokens.length; end++) {
			if ("([{".includes(tokens[end].value)) depth++;
			else if (")]}".includes(tokens[end].value) && --depth < 0) break;
			else if (depth === 0 && [";", ","].includes(tokens[end].value)) break;
		}
		const value = tokens.slice(i + 2, end);
		if (value[0] && value[0].value === "@") value.shift();
		const parts = value.length && chain(value);
		if (!parts || parts[0].name === tokens[i].value) return "";
		const type = this.resolve(parts, offset);
		return each ? readType(type).item : type;
	}
	// What a name without anything in front can refer to at a position. Everything with this name is returned, as functions can be overloaded.
	lookup(name, offset) {
		const {type} = this.context(offset);
		const local = this.locals(offset).find(v => v.name === name);
		if (local) return [local];
		if (type) {
			const members = this.symbols.members(type.name).filter(m => m.name === name && m.kind !== "constructor" && m.kind !== "destructor");
			if (members.length) return members;
		}
		return this.symbols.globals.get(name) || [];
	}
	find(part, owner, offset) {
		if (owner !== null) return this.symbols.members(owner).filter(m => m.name === part.name);
		if (part.scope) return this.symbols.inNamespace(part.scope).filter(m => m.name === part.name);
		return this.lookup(part.name, offset);
	}
	// The type of an expression given as a chain, or an empty string if it isn't known.
	resolve(parts, offset) {
		let type = null;
		for (const part of parts) {
			if (part.cast) type = part.cast;
			else if (part.literal) type = part.literal;
			else if (part.name === "this" && type === null) type = (this.context(offset).type || {name: ""}).name;
			else {
				const found = this.find(part, type, offset);
				const d = found.find(m => part.call ? ["function", "class"].includes(m.kind) : ["variable", "property", "enumValue"].includes(m.kind)) || found[0];
				if (!d) return "";
				type = d.kind === "class" ? d.name : d.type || "";
			}
			for (let i = 0; i < part.index; i++) {
				const read = readType(type);
				type = read.name === "array" ? read.item : (this.symbols.members(type).find(m => m.name === "opIndex" || m.name === "get_opIndex") || {type: ""}).type;
			}
			if (!type) return "";
		}
		return type || "";
	}
	complete(offset) {
		const tokens = tokenize(this.text.slice(0, offset));
		const last = tokens[tokens.length - 1];
		if (last && (last.kind === "string" && last.end === offset && !this.closed(last) || last.kind === "directive" && last.end === offset)) return [];
		if (this.inComment(offset)) return [];
		if (last && (last.kind === "id" || last.kind === "number") && last.end === offset) {
			if (last.kind === "number") return [];
			tokens.pop();
		}
		const before = tokens.length ? tokens[tokens.length - 1].value : "";
		if (before === ".") {
			const parts = chain(tokens.slice(0, -1)), type = parts && this.resolve(parts, offset);
			if (!type) return [];
			const inside = (this.context(offset).type || {name: ""}).name;
			return unique(this.symbols.members(type).filter(m => !["constructor", "destructor", "funcdef"].includes(m.kind) && !m.name.startsWith("op") && (!m.visibility || inside === m.owner || m.visibility === "protected" && inside)));
		}
		if (before === "::") {
			const parts = chain(tokens.slice(0, -1));
			return parts && parts.length === 1 ? unique(this.symbols.inNamespace((parts[0].scope ? parts[0].scope + "::" : "") + parts[0].name)) : [];
		}
		const {type} = this.context(offset);
		let result = this.locals(offset);
		if (type) result = result.concat(this.symbols.members(type.name).filter(m => m.kind !== "constructor" && m.kind !== "destructor"));
		result = result.concat(this.symbols.namespaces.get("") || []);
		for (const name of this.symbols.namespaces.keys()) if (name) result.push({kind: "namespace", name: name.split("::")[0], detail: "namespace " + name.split("::")[0]});
		return unique(result.concat(KEYWORDS.map(name => ({kind: "keyword", name, detail: "keyword"}))));
	}
	closed(token) { return token.value.length > 1 && token.value.endsWith(token.value[0]) && (!token.value.startsWith('"""') || token.value.length > 5); }
	inComment(offset) {
		const pattern = /"""[^]*?(?:"""|$)|"(?:\\[^\n]|[^"\\\n])*"?|'(?:\\[^\n]|[^'\\\n])*'?|\/\/[^\n]*|\/\*[^]*?(?:\*\/|$)/g;
		for (let m; (m = pattern.exec(this.text)) && m.index < offset;) {
			const end = m.index + m[0].length;
			if (m[0].startsWith("//") && offset <= end || m[0].startsWith("/*") && (offset < end || !m[0].endsWith("*/"))) return true;
		}
		return false;
	}
	// What the name at a position refers to.
	at(offset) {
		if (this.inComment(offset)) return [];
		const tokens = tokenize(this.text), i = tokens.findIndex(t => t.kind === "id" && t.start <= offset && offset <= t.end);
		if (i < 0) return [];
		const parts = chain(tokens.slice(Math.max(0, i - 200), i + 1));
		if (!parts) return [];
		const part = parts.pop(), owner = parts.length ? this.resolve(parts, offset) : null;
		return owner === "" ? [] : this.find(part, owner, tokens[i].end + 1);
	}
	// The functions that could be called at a position within their brackets, and which parameter is being written.
	signatures(offset) {
		const tokens = tokenize(this.text.slice(0, offset));
		let depth = 0, parameter = 0, i = tokens.length - 1;
		for (; i >= 0; i--) {
			const v = tokens[i].value;
			if (tokens[i].kind === "string") continue;
			if (")]}".includes(v)) depth++;
			else if ("([{".includes(v)) {
				if (depth === 0) {
					if (v === "(") break;
					if (v === "{") return null;
					parameter = 0;
				} else depth--;
			} else if (v === ";" && depth === 0) return null;
			else if (v === "," && depth === 0) parameter++;
		}
		if (i < 1 || this.inComment(offset)) return null;
		const parts = chain(tokens.slice(0, i));
		if (!parts) return null;
		const part = parts.pop(), owner = parts.length ? this.resolve(parts, offset) : null;
		if (owner === "") return null;
		let found = this.find(part, owner, tokens[i].start);
		const variable = found.find(m => m.kind === "variable"), type = found.find(m => m.kind === "class");
		if (variable) { // Either a variable with arguments for its constructor, or one that holds a function.
			const d = this.symbols.type(readType(variable.type).name);
			found = !d ? [] : d.kind === "funcdef" ? [d] : this.symbols.members(variable.type).filter(m => m.kind === "constructor");
		} else if (type) found = this.symbols.members(type.name).filter(m => m.kind === "constructor");
		found = found.filter(m => m.params);
		return found.length ? {functions: found, parameter} : null;
	}
}

function unique(list) { // Only the first with each name is kept.
	const names = new Map();
	for (const d of list) {
		if (d.hidden) continue; // The property that belongs to it is in the list as well.
		const known = names.get(d.name);
		if (!known) names.set(d.name, Object.assign({overloads: 0}, d));
		else if (d.kind === "function" && known.kind === "function") known.overloads++;
	}
	return [...names.values()];
}

module.exports = {Symbols, Document, readType, chain, unique};
