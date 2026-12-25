// Connects NVGT to Visual Studio Code. Everything that can be tested without the editor is in the lib folder.
"use strict";
const vscode = require("vscode");
const childProcess = require("child_process");
const fs = require("fs");
const path = require("path");
const {parse} = require("./lib/parser");
const {Symbols, Document} = require("./lib/symbols");
const {findProgram, debugArguments, runArguments, collectFiles} = require("./lib/nvgt");

const LANGUAGE = {language: "nvgt", scheme: "file"};
let storage = "";

function settings(resource) { return vscode.workspace.getConfiguration("nvgt", resource); }

async function nvgtPath(resource) {
	const name = settings(resource).get("path") || "nvgt", found = findProgram(name);
	if (found && !/nvgtw\.exe$/i.test(found)) return found;
	const message = found ? "nvgtw.exe can't be used here. Set nvgt.path to nvgt.exe in the same folder." : `NVGT was not found at ${name}. Set nvgt.path to the location of NVGT on this computer.`;
	const choice = await vscode.window.showErrorMessage(message, "Open settings");
	if (choice) vscode.commands.executeCommand("workbench.action.openSettings", "nvgt.path");
	return "";
}

async function scriptToRun(uri) {
	const document = uri ? await vscode.workspace.openTextDocument(uri) : vscode.window.activeTextEditor && vscode.window.activeTextEditor.document;
	if (!document || !/\.nvgt$/i.test(document.fileName)) {
		vscode.window.showErrorMessage("Open the script that you want to start first.");
		return "";
	}
	if (document.isDirty && !await document.save()) return "";
	return document.fileName;
}

async function run(uri) {
	const script = await scriptToRun(uri), program = script && await nvgtPath(vscode.Uri.file(script));
	if (!program) return;
	const resource = vscode.Uri.file(script);
	const execution = new vscode.ProcessExecution(program, runArguments(settings(resource).get("arguments"), script), {cwd: path.dirname(script)});
	const task = new vscode.Task({type: "process"}, vscode.workspace.getWorkspaceFolder(resource) || vscode.TaskScope.Workspace, "Run " + path.basename(script), "NVGT", execution, "$nvgt");
	task.presentationOptions = {reveal: vscode.TaskRevealKind.Always, panel: vscode.TaskPanelKind.Dedicated, clear: true, focus: false};
	await vscode.tasks.executeTask(task);
}

async function debug(uri) {
	const script = await scriptToRun(uri);
	if (script) await vscode.debug.startDebugging(vscode.workspace.getWorkspaceFolder(vscode.Uri.file(script)), {type: "nvgt", request: "launch", name: "Debug " + path.basename(script), program: script});
}

const configurationProvider = {
	resolveDebugConfiguration(folder, configuration) {
		if (configuration.type || configuration.request || configuration.name) return configuration;
		const editor = vscode.window.activeTextEditor; // There is no launch.json.
		if (!editor || !/\.nvgt$/i.test(editor.document.fileName)) return configuration;
		return {type: "nvgt", request: "launch", name: "Debug the current script", program: editor.document.fileName};
	},
	async resolveDebugConfigurationWithSubstitutedVariables(folder, configuration) {
		if (configuration.request === "attach") return configuration;
		if (!configuration.program) {
			vscode.window.showErrorMessage("The debug configuration needs program, the path of the script.");
			return undefined;
		}
		if (folder && !path.isAbsolute(configuration.program)) configuration.program = path.join(folder.uri.fsPath, configuration.program);
		return await nvgtPath(vscode.Uri.file(configuration.program)) ? configuration : undefined;
	}
};
const adapterFactory = {
	createDebugAdapterDescriptor(session) {
		const configuration = session.configuration;
		if (configuration.request === "attach") return new vscode.DebugAdapterServer(configuration.port, "127.0.0.1");
		const s = settings(vscode.Uri.file(configuration.program));
		return new vscode.DebugAdapterExecutable(findProgram(s.get("path") || "nvgt"), debugArguments(configuration.nvgtArguments || s.get("arguments")), {cwd: path.dirname(configuration.program)});
	}
};

// Symbols

const cache = new Map(); // Parsed files with the time of their last change.
function parsedFile(file, predefined) {
	try {
		const changed = fs.statSync(file).mtimeMs, known = cache.get(file);
		if (known && known.changed === changed) return known;
		const text = fs.readFileSync(file, "utf8"), entry = {changed, text, declarations: parse(text, predefined)};
		cache.set(file, entry);
		return entry;
	} catch {
		return undefined;
	}
}

let updating = null;
// Lets NVGT write what it contains into a file, unless this was already done with the same version.
function updateReference(resource, force) {
	const program = findProgram(settings(resource).get("path") || "nvgt");
	if (!program || !vscode.workspace.isTrusted) return Promise.resolve(false);
	const file = path.join(storage, "as.predefined"), stamp = file + ".json", identity = JSON.stringify([program, fs.statSync(program).mtimeMs]);
	try {
		if (!force && fs.existsSync(file) && fs.readFileSync(stamp, "utf8") === identity) return Promise.resolve(true);
	} catch {}
	if (!updating) updating = new Promise(resolve => {
		fs.mkdirSync(storage, {recursive: true});
		childProcess.execFile(program, ["--quiet", "--generate-predefined=" + file], {windowsHide: true, timeout: 60000}, error => {
			updating = null;
			if (!error) fs.writeFileSync(stamp, identity);
			resolve(!error);
		});
	});
	return updating;
}

const documents = new WeakMap();
function analyze(document) {
	const known = documents.get(document);
	if (known && known.version === document.version && Date.now() - known.time < 5000) return known.result;
	const text = document.getText(), program = findProgram(settings(document.uri).get("path") || "nvgt"), declarations = parse(text);
	const directories = program ? [path.join(path.dirname(program), "include"), path.join(path.dirname(program), "..", "Resources", "include")] : [];
	const files = [...collectFiles(document.fileName, text, directories, file => { const f = parsedFile(file); return f && f.text; }).keys()].slice(1);
	const folder = vscode.workspace.getWorkspaceFolder(document.uri);
	const places = [path.join(path.dirname(document.fileName), "as.predefined"), folder && path.join(folder.uri.fsPath, "as.predefined"), path.join(storage, "as.predefined")];
	const reference = places.filter(p => p).map(p => parsedFile(p, true)).find(f => f);
	const locate = (list, file) => list.map(d => Object.assign({}, d, {file}, d.members ? {members: locate(d.members, file)} : {}));
	const lists = [locate(declarations, document.fileName), ...files.map(f => locate(parsedFile(f).declarations, f)), reference ? reference.declarations : []];
	const result = new Document(text, declarations, new Symbols(...lists));
	documents.set(document, {version: document.version, time: Date.now(), result});
	return result;
}

const enabled = document => settings(document.uri).get("completion");
const completionKinds = () => ({function: vscode.CompletionItemKind.Function, class: vscode.CompletionItemKind.Class, interface: vscode.CompletionItemKind.Interface, enum: vscode.CompletionItemKind.Enum, enumValue: vscode.CompletionItemKind.EnumMember, variable: vscode.CompletionItemKind.Variable, property: vscode.CompletionItemKind.Property, namespace: vscode.CompletionItemKind.Module, keyword: vscode.CompletionItemKind.Keyword, funcdef: vscode.CompletionItemKind.Interface, typedef: vscode.CompletionItemKind.Class});
const symbolKinds = () => ({function: vscode.SymbolKind.Function, constructor: vscode.SymbolKind.Constructor, destructor: vscode.SymbolKind.Method, class: vscode.SymbolKind.Class, interface: vscode.SymbolKind.Interface, enum: vscode.SymbolKind.Enum, enumValue: vscode.SymbolKind.EnumMember, variable: vscode.SymbolKind.Variable, property: vscode.SymbolKind.Property, funcdef: vscode.SymbolKind.Interface, typedef: vscode.SymbolKind.Class});

function registerLanguage(context) {
	const add = disposable => context.subscriptions.push(disposable);
	add(vscode.languages.registerCompletionItemProvider(LANGUAGE, {
		provideCompletionItems(document, position) {
			if (!enabled(document)) return [];
			const kinds = completionKinds();
			return analyze(document).complete(document.offsetAt(position)).map(d => {
				const item = new vscode.CompletionItem(d.name, kinds[d.kind]);
				if (d.kind !== "keyword") item.detail = d.detail + (d.overloads ? `, and ${d.overloads} more` : "");
				return item;
			});
		}
	}, ".", ":"));
	add(vscode.languages.registerHoverProvider(LANGUAGE, {
		provideHover(document, position) {
			if (!enabled(document)) return undefined;
			const found = [...new Set(analyze(document).at(document.offsetAt(position)).map(d => (d.owner && d.kind !== "enumValue" ? d.owner + ": " : "") + d.detail))];
			return found.length ? new vscode.Hover(new vscode.MarkdownString().appendCodeblock(found.slice(0, 20).join("\n"), "nvgt")) : undefined;
		}
	}));
	add(vscode.languages.registerSignatureHelpProvider(LANGUAGE, {
		provideSignatureHelp(document, position) {
			const found = enabled(document) && analyze(document).signatures(document.offsetAt(position));
			if (!found) return undefined;
			const help = new vscode.SignatureHelp();
			help.signatures = found.functions.map(f => {
				const signature = new vscode.SignatureInformation(f.detail);
				signature.parameters = f.params.map(p => new vscode.ParameterInformation(p));
				return signature;
			});
			help.activeSignature = Math.max(0, found.functions.findIndex(f => f.params.length > found.parameter));
			help.activeParameter = found.parameter;
			return help;
		}
	}, "(", ","));
	add(vscode.languages.registerDefinitionProvider(LANGUAGE, {
		async provideDefinition(document, position) {
			if (!enabled(document)) return [];
			const found = analyze(document).at(document.offsetAt(position)).filter(d => d.file);
			return Promise.all(found.map(async d => {
				const target = await vscode.workspace.openTextDocument(d.file);
				return new vscode.Location(target.uri, target.positionAt(d.nameStart));
			}));
		}
	}));
	add(vscode.languages.registerDocumentSymbolProvider(LANGUAGE, {
		provideDocumentSymbols(document) {
			const kinds = symbolKinds();
			const convert = d => {
				const start = document.positionAt(d.nameStart), range = new vscode.Range(document.positionAt(d.start), document.positionAt(d.end));
				const symbol = new vscode.DocumentSymbol(d.name, d.params ? d.params.join(", ") : "", kinds[d.kind], range, new vscode.Range(start, document.positionAt(Math.min(d.nameStart + d.name.length, d.end))));
				symbol.children = (d.members || []).map(convert);
				return symbol;
			};
			return parse(document.getText()).map(convert);
		}
	}));
}

function activate(context) {
	storage = context.globalStorageUri.fsPath;
	const add = disposable => context.subscriptions.push(disposable);
	add(vscode.commands.registerCommand("nvgt.run", run));
	add(vscode.commands.registerCommand("nvgt.debug", debug));
	add(vscode.commands.registerCommand("nvgt.updateReference", async () => {
		const editor = vscode.window.activeTextEditor, resource = editor && editor.document.uri;
		if (!await nvgtPath(resource)) return;
		if (await updateReference(resource, true)) vscode.window.showInformationMessage("The list of functions and classes is up to date.");
		else vscode.window.showErrorMessage("NVGT could not write the list of its functions and classes.");
	}));
	add(vscode.debug.registerDebugConfigurationProvider("nvgt", configurationProvider));
	add(vscode.debug.registerDebugAdapterDescriptorFactory("nvgt", adapterFactory));
	registerLanguage(context);
	add(vscode.workspace.onDidChangeConfiguration(e => { if (e.affectsConfiguration("nvgt.path")) updateReference(undefined, false); }));
	updateReference(undefined, false).catch(() => {});
}

module.exports = {activate, deactivate() {}};
