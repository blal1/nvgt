// Runs within Visual Studio Code, started by run.js.
"use strict";
const vscode = require("vscode");
const assert = require("assert");
const fs = require("fs");
const path = require("path");

const folder = process.env.NVGT_TEST_FOLDER, mode = process.env.NVGT_TEST_MODE, trusted = mode !== "untrusted", lines = [];
const uri = name => vscode.Uri.file(path.join(folder, name));
const execute = (...v) => vscode.commands.executeCommand(...v);
async function until(what, find, time = 20000) {
	for (const end = Date.now() + time; Date.now() < end; await new Promise(r => setTimeout(r, 50))) {
		const found = await find();
		if (found) return found;
	}
	throw new Error("Waited in vain for " + what);
}
async function open(name) {
	const editor = await vscode.window.showTextDocument(uri(name));
	const at = (text, offset = 0) => editor.document.positionAt(editor.document.getText().indexOf(text) + offset);
	return {editor, document: editor.document, at};
}
const problems = name => vscode.languages.getDiagnostics(uri(name));
const ended = () => new Promise(resolve => { const d = vscode.tasks.onDidEndTaskProcess(e => { if (e.exitCode !== undefined) { d.dispose(); resolve(e.exitCode); } }); });

const tests = {
	async "the commands exist and the language is known"() {
		const {document} = await open("good.nvgt"), extension = vscode.extensions.all.find(e => e.packageJSON.name === "nvgt");
		assert.equal(document.languageId, "nvgt");
		await extension.activate();
		const commands = await vscode.commands.getCommands();
		for (const c of extension.packageJSON.contributes.commands) assert.ok(commands.includes(c.command), c.command);
		assert.equal(vscode.workspace.isTrusted, trusted);
	},
	async "definitions, hovers and the outline"() {
		const {document, at} = await open("good.nvgt");
		const [definition] = await execute("vscode.executeDefinitionProvider", document.uri, at("double_it", 2));
		assert.equal(definition.uri.fsPath, uri("part é.nvgt").fsPath);
		assert.deepEqual([definition.range.start.line, definition.range.start.character], [0, 4]);
		const [hover] = await execute("vscode.executeHoverProvider", document.uri, at("greet(\"", 1));
		assert.match(hover.contents.map(c => c.value).join(" ").replace(/&nbsp;/g, " "), /void greet\(string name\)[^]*Function\\?\. Says hello to somebody/);
		const symbols = await execute("vscode.executeDocumentSymbolProvider", document.uri);
		assert.deepEqual(symbols.map(s => s.name), ["greet", "main"]);
	}
};
if (trusted) Object.assign(tests, {
	async "completion and parameters with NVGT's own list"() {
		await execute("nvgt.updateReference");
		const {document, at} = await open("good.nvgt");
		const list = await until("completion", async () => { const l = await execute("vscode.executeCompletionItemProvider", document.uri, at("s.pan", 2), ".", 500); return l.items.some(i => i.label === "load") && l; });
		assert.match(String(list.items.find(i => i.label === "pan").documentation.value || list.items.find(i => i.label === "pan").documentation), /\.$/);
		const help = await execute("vscode.executeSignatureHelpProvider", document.uri, at("greet(\"", 6), "(");
		assert.deepEqual([help.signatures[0].label, help.activeParameter], ["void greet(string name)", 0]);
	},
	async "checking a script fills the Problems view and is undone by a script without errors"() {
		await open("bad.nvgt");
		await execute("nvgt.check");
		const found = problems("bad.nvgt");
		assert.deepEqual(found.map(d => [d.message, d.source, d.range.start.line, d.range.start.character, d.range.end.character]), [["No matching symbol 'missing'", "nvgt", 3, 14, 21]]);
		await open("part é.nvgt");
		await execute("nvgt.check");
		assert.deepEqual([problems("bad.nvgt").length, problems("part é.nvgt").length], [0, 0]);
	},
	async "running a script"() {
		await open("good.nvgt");
		let end = ended();
		await execute("nvgt.run");
		assert.equal(await end, 0);
		await open("bad.nvgt");
		end = ended();
		await execute("nvgt.run");
		assert.equal(await end, 65);
		await until("the errors", () => problems("bad.nvgt").length === 1);
		await open("exception.nvgt");
		end = ended();
		await execute("nvgt.run");
		assert.equal(await end, 70);
		if (mode === "single") return; // The editor only applies problem matchers if a folder is open.
		const [found] = await until("the exception", () => problems("exception.nvgt").length && problems("exception.nvgt"));
		assert.deepEqual([found.message, found.range.start.line, found.source], ["Index out of bounds", 3, "nvgt exception"]);
	},
	async "compiling a script"() {
		await open("good.nvgt");
		const done = execute("nvgt.compile");
		await new Promise(r => setTimeout(r, 1500));
		await execute("workbench.action.acceptSelectedQuickOpenItem");
		await done;
		const files = fs.readdirSync(folder).filter(f => /^good/.test(f) && f !== "good.nvgt");
		assert.ok(files.length, "Nothing was created");
		lines.push("  created " + files.join(", "));
	},
	async "debugging a script"() {
		const {document, at} = await open("good.nvgt"), messages = [];
		const tracker = vscode.debug.registerDebugAdapterTrackerFactory("nvgt", {createDebugAdapterTracker: () => ({onDidSendMessage: m => { messages.push(m); }})});
		vscode.debug.addBreakpoints([new vscode.SourceBreakpoint(new vscode.Location(document.uri, at("double_it")))]);
		await execute("nvgt.debug");
		await until("the breakpoint", () => messages.some(m => m.event === "stopped"));
		const session = vscode.debug.activeDebugSession, thread = messages.find(m => m.event === "stopped").body.threadId;
		const {stackFrames} = await session.customRequest("stackTrace", {threadId: thread});
		assert.deepEqual([stackFrames[0].line, path.basename(stackFrames[0].source.path)], [8, "good.nvgt"]);
		assert.equal((await session.customRequest("evaluate", {expression: "lives", frameId: stackFrames[0].id, context: "watch"})).result, "3");
		const end = new Promise(r => vscode.debug.onDidTerminateDebugSession(r));
		await session.customRequest("continue", {threadId: thread});
		await end;
		assert.ok(messages.some(m => m.event === "output" && m.body.output.includes("hello é")));
		tracker.dispose();
	},
	async "debugging a script with errors"() {
		await open("bad.nvgt");
		vscode.debug.startDebugging(vscode.workspace.workspaceFolders[0], {type: "nvgt", request: "launch", name: "x", program: uri("bad.nvgt").fsPath}).then(() => {}, () => {});
		await until("the errors", () => problems("bad.nvgt").some(d => /missing/.test(d.message)));
	}
});
else Object.assign(tests, {
	async "NVGT is not started and the settings of the folder are ignored"() {
		await open("good.nvgt");
		const settings = vscode.workspace.getConfiguration("nvgt", uri("good.nvgt"));
		assert.deepEqual([settings.get("path"), settings.get("arguments")], ["missing-nvgt", []]);
		let started = 0;
		const listeners = [vscode.tasks.onDidStartTask(() => { started++; }), vscode.debug.onDidStartDebugSession(() => { started++; })];
		for (const c of ["run", "debug", "check", "compile", "updateReference"]) await execute("nvgt." + c);
		await new Promise(r => setTimeout(r, 1000));
		assert.equal(started, 0);
		assert.equal(problems("good.nvgt").length, 0);
		listeners.forEach(l => l.dispose());
	}
});

exports.run = async () => {
	let failed = 0;
	for (const [name, test] of Object.entries(tests)) {
		if (mode === "single" && !/exist|checking|running/.test(name)) continue;
		try {
			await test();
			lines.push("passed: " + name);
		} catch (error) {
			failed++;
			lines.push("failed: " + name + "\n" + error.stack);
		}
	}
	fs.writeFileSync(process.env.NVGT_TEST_RESULT, lines.join("\n") + (failed ? "\nfailed\n" : "\nok\n"));
	if (failed) throw new Error(failed + " tests failed");
};
