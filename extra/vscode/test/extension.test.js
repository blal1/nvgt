"use strict";
// Runs extension.js with a small imitation of the parts of Visual Studio Code that it uses.
const {test} = require("node:test");
const assert = require("node:assert");
const fs = require("fs");
const os = require("os");
const path = require("path");
const Module = require("module");

const registered = {}, messages = [], buttons = [], executed = [], tasks = [], sessions = [], configuration = {path: "no such program", arguments: ["--warnings=1"], completion: true};
const file = path.join(__dirname, "sample.nvgt");
class Holder { constructor(...values) { this.values = values; } }
class Range { constructor(...v) { [this.start, this.end] = v.length === 4 ? [new Position(v[0], v[1]), new Position(v[2], v[3])] : v; } }
class Position { constructor(line, character) { Object.assign(this, {line, character}); } }
const uri = p => ({fsPath: p, scheme: "file"}), problems = new Map(), taskListeners = new Set(), taskResults = [], startListeners = new Set();
const show = async (m, ...choices) => { messages.push(m); buttons.push(choices); };
function openDocument(name, text) {
	return {fileName: name, uri: uri(name), version: 1, isDirty: false, getText: () => text, positionAt: o => o, offsetAt: p => p};
}
const kinds = new Proxy({}, {get: (target, name) => name});
const register = name => (selector, provider) => { registered[name] = provider || selector; return {dispose() {}}; };
const vscode = {
	CompletionItem: class { constructor(label, kind) { Object.assign(this, {label, kind}); } },
	CompletionItemKind: kinds, SymbolKind: kinds, TaskScope: kinds, TaskRevealKind: kinds, TaskPanelKind: kinds,
	Hover: class { constructor(contents) { this.contents = contents; } },
	MarkdownString: class { appendCodeblock(text) { this.value = text; return this; } appendText(text) { this.words = text; return this; } },
	SignatureHelp: class {}, SignatureInformation: class { constructor(label) { this.label = label; } }, ParameterInformation: class { constructor(label) { this.label = label; } },
	Location: Holder, Range, Position, Diagnostic: class { constructor(range, message, severity) { Object.assign(this, {range, message, severity}); } }, DiagnosticSeverity: kinds, ProgressLocation: kinds, DebugAdapterServer: Holder, DebugAdapterExecutable: Holder, ProcessExecution: Holder, Task: class { constructor(...values) { this.values = values; [, , this.name, this.source] = values; } },
	DocumentSymbol: class { constructor(name, detail, kind) { Object.assign(this, {name, detail, kind}); } },
	Uri: {file: uri},
	window: {showErrorMessage: show, showInformationMessage: show, showWarningMessage: show, createOutputChannel: () => ({appendLine() {}, show() {}, dispose() {}}), withProgress: (o, f) => f({}, {onCancellationRequested() {}}), showQuickPick: async items => items[0]},
	workspace: {isTrusted: true, textDocuments: [], onDidGrantWorkspaceTrust: () => ({}), getConfiguration: () => ({get: name => configuration[name]}), workspaceFolders: undefined, getWorkspaceFolder: () => undefined, onDidChangeConfiguration: () => ({}), openTextDocument: async f => openDocument(f.fsPath || f, "void main() {}")},
	languages: {createDiagnosticCollection: () => problems, getDiagnostics: () => [],registerCompletionItemProvider: register("completion"), registerHoverProvider: register("hover"), registerSignatureHelpProvider: register("signature"), registerDefinitionProvider: register("definition"), registerDocumentSymbolProvider: register("symbols")},
	debug: {registerDebugAdapterTrackerFactory: register("tracker"), registerDebugConfigurationProvider: register("configuration"), registerDebugAdapterDescriptorFactory: register("adapter"), startDebugging: async (folder, c) => { sessions.push(c); }},
	commands: {registerCommand: register("command"), executeCommand(...v) { executed.push(v); }},
	tasks: {executeTask: async t => {
		tasks.push(t);
		const {processId, exitCode} = taskResults.shift(), events = [[startListeners, {processId}], [taskListeners, {exitCode}]];
		for (const [listeners, e] of events) for (const f of [...listeners]) {
			f(Object.assign({execution: {task: {name: "Something else", source: "x"}}}, {processId: 1, exitCode: 9}));
			f(Object.assign({execution: {task: t}}, e));
		}
	}, onDidStartTaskProcess: f => { startListeners.add(f); return {dispose: () => startListeners.delete(f)}; }, onDidEndTaskProcess: f => { taskListeners.add(f); return {dispose: () => taskListeners.delete(f)}; }}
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
	const hover = registered.hover.provideHover(document, text.indexOf("wait(2") + 1).contents;
	assert.equal(hover.value, "void wait(int ms)");
	assert.match(hover.words, /^Function\. [A-Z].*\.$/);
	assert.match(registered.completion.resolveCompletionItem(items[0]).documentation, /sound/);
	const help = registered.signature.provideSignatureHelp(document, text.indexOf("wait(2") + 5);
	assert.deepEqual([help.signatures[0].label, help.signatures[0].parameters[0].label, help.activeParameter], ["void wait(int ms)", [10, 16], 0]);
	const found = await registered.definition.provideDefinition(document, text.indexOf("thing t(") + 1);
	assert.equal(found[0].values[0].fsPath, file);
	const lines = text.slice(0, text.indexOf("thing : base")).split(/\r?\n/);
	assert.deepEqual(found[0].values[1], new Position(lines.length - 1, 6));
	const outline = registered.symbols.provideDocumentSymbols(openDocument(file, text + "int get_speed() property { return 1; }"));
	assert.ok(outline.find(s => s.name === "thing").children.some(s => s.name === "~thing"));
	assert.ok(outline.some(s => s.name === "get_speed") && !outline.some(s => s.name === "speed"));
	configuration.completion = false;
	assert.deepEqual(registered.completion.provideCompletionItems(document, 5), []);
	configuration.completion = true;
});

test("running and debugging", async () => {
	const {adapter, configuration: provider} = registered;
	configuration.path = path.join(storage, "no such program");
	await commands["nvgt.run"](uri(file));
	assert.ok(messages.pop().includes("NVGT was not found") && !tasks.length);
	assert.equal(await provider.resolveDebugConfigurationWithSubstitutedVariables(undefined, {request: "launch", program: file}), undefined);
	const program = path.join(storage, process.platform === "win32" ? "nvgt.exe" : "nvgt");
	fs.writeFileSync(program, "");
	configuration.path = program;
	const start = async (...results) => {
		taskResults.push(...results);
		const before = messages.length;
		await commands["nvgt.run"](uri(file));
		assert.deepEqual([taskResults.length, taskListeners.size, startListeners.size], [0, 0, 0]);
		return messages.splice(before);
	};
	assert.deepEqual(await start({processId: 5, exitCode: 0}), []);
	assert.deepEqual(tasks[0].values[4].values.slice(0, 2), [program, ["--warnings=1", file]]);
	assert.deepEqual(await start({processId: 5, exitCode: 3}), ["sample.nvgt ended with the exit code 3."]);
	assert.deepEqual(await start({processId: 5, exitCode: undefined}), []); // The user closed the terminal.
	assert.deepEqual(await start({}, {processId: 5, exitCode: 0}), []);
	assert.deepEqual(await start({}, {}), ["sample.nvgt could not be started."]);
	await commands["nvgt.debug"](uri(file));
	assert.equal(sessions[0].program, file);
	const resolved = await provider.resolveDebugConfigurationWithSubstitutedVariables(undefined, sessions[0]);
	assert.deepEqual(adapter.createDebugAdapterDescriptor({configuration: resolved}).values.slice(0, 2), [program, ["--dap", "--warnings=1"]]);
	assert.deepEqual(adapter.createDebugAdapterDescriptor({configuration: {request: "attach", port: 4711}}).values, [4711, "127.0.0.1"]);
	vscode.window.activeTextEditor = {document: openDocument(file, "")};
	assert.equal(provider.resolveDebugConfiguration(undefined, {}).program, file);
	assert.equal(await provider.resolveDebugConfigurationWithSubstitutedVariables(undefined, {request: "launch", program: file + "x"}), undefined);
	assert.equal(await provider.resolveDebugConfigurationWithSubstitutedVariables(undefined, {request: "attach"}), undefined);
	assert.match(messages.pop(), /needs port/);
	// A script that isn't a file, such as the old version in a comparison, can't be started.
	vscode.window.activeTextEditor = {document: Object.assign(openDocument(file, ""), {uri: {scheme: "git", fsPath: file}})};
	const count = tasks.length;
	await commands["nvgt.run"]();
	assert.equal(provider.resolveDebugConfiguration(undefined, {}), undefined);
	assert.equal(tasks.length, count);
	fs.unlinkSync(program);
});

test("nothing is started in a folder that isn't trusted", async () => {
	const program = path.join(storage, process.platform === "win32" ? "nvgt.exe" : "nvgt"), count = [tasks.length, sessions.length];
	fs.writeFileSync(program, "");
	configuration.path = program;
	vscode.workspace.isTrusted = false;
	for (const name of ["nvgt.run", "nvgt.debug", "nvgt.check", "nvgt.compile", "nvgt.updateReference"]) {
		const before = messages.length;
		await commands[name](uri(file));
		assert.equal(messages.length, before + 1, name);
		assert.match(messages.pop(), /trust/, name);
	}
	assert.equal(await registered.configuration.resolveDebugConfigurationWithSubstitutedVariables(undefined, {request: "launch", program: file}), undefined);
	assert.equal(registered.adapter.createDebugAdapterDescriptor({configuration: {request: "launch", program: file}}), undefined);
	assert.deepEqual([tasks.length, sessions.length], count);
	const text = fs.readFileSync(file, "utf8").replace("/*0*/", "t."), items = registered.completion.provideCompletionItems(openDocument(file, text), text.indexOf("t.\n") + 2);
	assert.ok(items);
	vscode.workspace.isTrusted = true;
	fs.unlinkSync(program);
});

test("unsaved changes in another file are used", async () => {
	const main = path.join(storage, "main é.nvgt"), part = path.join(storage, "part.nvgt"), text = "#include \"part.nvgt\"\nvoid main() { new_name(); }";
	fs.writeFileSync(part, "\ufeffvoid old_name() {}");
	const complete = () => registered.completion.provideCompletionItems(openDocument(main, text), text.indexOf("new_name")).map(i => i.label);
	assert.ok(complete().includes("old_name"));
	vscode.workspace.textDocuments = [Object.assign(openDocument(part, "\r\n\r\nvoid new_name() {}"), {isDirty: true})];
	assert.ok(complete().includes("new_name"));
	const [found] = await registered.definition.provideDefinition(openDocument(main, text), text.indexOf("new_name") + 1);
	assert.deepEqual([found.values[0].fsPath, found.values[1]], [part, new Position(2, 5)]);
	vscode.workspace.textDocuments = [];
	fs.unlinkSync(part);
	fs.unlinkSync(path.join(storage, "as.predefined"));
	fs.rmdirSync(storage);
});
