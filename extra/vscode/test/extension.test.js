"use strict";
// Runs extension.js with a small imitation of the parts of Visual Studio Code that it uses.
const {test} = require("node:test");
const assert = require("node:assert");
const fs = require("fs");
const os = require("os");
const path = require("path");
const Module = require("module");

const registered = {}, messages = [], tasks = [], sessions = [], configuration = {path: "no such program", arguments: ["--warnings=1"], completion: true};
const file = path.join(__dirname, "sample.nvgt");
class Range { constructor(start, end) { Object.assign(this, {start, end}); } }
class Holder { constructor(...values) { this.values = values; } }
const uri = p => ({fsPath: p, scheme: "file"});
function openDocument(name, text) {
	return {fileName: name, uri: uri(name), version: 1, isDirty: false, getText: () => text, positionAt: o => o, offsetAt: p => p};
}
const kinds = new Proxy({}, {get: (target, name) => name});
const register = name => (selector, provider) => { registered[name] = provider || selector; return {dispose() {}}; };
const vscode = {
	CompletionItem: class { constructor(label, kind) { Object.assign(this, {label, kind}); } },
	CompletionItemKind: kinds, SymbolKind: kinds, TaskScope: kinds, TaskRevealKind: kinds, TaskPanelKind: kinds,
	Hover: class { constructor(contents) { this.contents = contents; } },
	MarkdownString: class { appendCodeblock(text) { this.value = text; return this; } },
	SignatureHelp: class {}, SignatureInformation: class { constructor(label) { this.label = label; } }, ParameterInformation: class { constructor(label) { this.label = label; } },
	Location: Holder, Range, DebugAdapterServer: Holder, DebugAdapterExecutable: Holder, ProcessExecution: Holder, Task: Holder,
	DocumentSymbol: class { constructor(name, detail, kind) { Object.assign(this, {name, detail, kind}); } },
	Uri: {file: uri},
	window: {showErrorMessage: async m => { messages.push(m); }, showInformationMessage: async m => { messages.push(m); }},
	workspace: {isTrusted: true, getConfiguration: () => ({get: name => configuration[name]}), getWorkspaceFolder: () => undefined, onDidChangeConfiguration: () => ({}), openTextDocument: async f => openDocument(f.fsPath || f, "void main() {}")},
	languages: {registerCompletionItemProvider: register("completion"), registerHoverProvider: register("hover"), registerSignatureHelpProvider: register("signature"), registerDefinitionProvider: register("definition"), registerDocumentSymbolProvider: register("symbols")},
	debug: {registerDebugConfigurationProvider: register("configuration"), registerDebugAdapterDescriptorFactory: register("adapter"), startDebugging: async (folder, c) => { sessions.push(c); }},
	commands: {registerCommand: register("command"), executeCommand() {}},
	tasks: {executeTask: async t => { tasks.push(t); }}
};
const commands = {};
vscode.commands.registerCommand = (name, f) => { commands[name] = f; return {}; };
const load = Module._load;
Module._load = function(name, ...rest) { return name === "vscode" ? vscode : load.call(this, name, ...rest); };
const extension = require("../extension.js");

const storage = fs.mkdtempSync(path.join(os.tmpdir(), "nvgt-vscode-"));
fs.writeFileSync(path.join(storage, "as.predefined"), "void wait(int ms);\nclass sound { bool load(const string&in filename); }\n");
extension.activate({subscriptions: [], globalStorageUri: uri(storage)});

test("completion, hovers, parameters, definitions and the outline", async () => {
	const text = fs.readFileSync(file, "utf8").replace("/*0*/", "t.snd.load(1); wait(2);"), document = openDocument(file, text);
	const items = registered.completion.provideCompletionItems(document, text.indexOf("load(1") + 2);
	assert.deepEqual(items.map(i => [i.label, i.detail]), [["load", "bool load(const string &in filename)"]]);
	assert.equal(registered.hover.provideHover(document, text.indexOf("wait(2") + 1).contents.value, "void wait(int ms)");
	const help = registered.signature.provideSignatureHelp(document, text.indexOf("wait(2") + 5);
	assert.deepEqual([help.signatures[0].label, help.signatures[0].parameters[0].label, help.activeParameter], ["void wait(int ms)", "int ms", 0]);
	const found = await registered.definition.provideDefinition(document, text.indexOf("thing t(") + 1);
	assert.equal(found[0].values[0].fsPath, file);
	assert.equal(found[0].values[1], text.indexOf("thing : base"));
	assert.ok(registered.symbols.provideDocumentSymbols(document).find(s => s.name === "thing").children.length > 5);
	configuration.completion = false;
	assert.deepEqual(registered.completion.provideCompletionItems(document, 5), []);
	configuration.completion = true;
});

test("running and debugging", async () => {
	const {adapter, configuration: provider} = registered;
	await commands["nvgt.run"](uri(file));
	assert.ok(messages.pop().includes("NVGT was not found") && !tasks.length);
	assert.equal(await provider.resolveDebugConfigurationWithSubstitutedVariables(undefined, {request: "launch", program: file}), undefined);
	const program = path.join(storage, process.platform === "win32" ? "nvgt.exe" : "nvgt");
	fs.writeFileSync(program, "");
	configuration.path = program;
	await commands["nvgt.run"](uri(file));
	assert.deepEqual(tasks[0].values[4].values.slice(0, 2), [program, ["--warnings=1", file]]);
	await commands["nvgt.debug"](uri(file));
	assert.equal(sessions[0].program, file);
	const resolved = await provider.resolveDebugConfigurationWithSubstitutedVariables(undefined, sessions[0]);
	assert.deepEqual(adapter.createDebugAdapterDescriptor({configuration: resolved}).values.slice(0, 2), [program, ["--dap", "--warnings=1"]]);
	assert.deepEqual(adapter.createDebugAdapterDescriptor({configuration: {request: "attach", port: 4711}}).values, [4711, "127.0.0.1"]);
	vscode.window.activeTextEditor = {document: openDocument(file, "")};
	assert.equal(provider.resolveDebugConfiguration(undefined, {}).program, file);
	fs.unlinkSync(program);
	fs.unlinkSync(path.join(storage, "as.predefined"));
	fs.rmdirSync(storage);
});
