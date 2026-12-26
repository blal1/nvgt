// Connects NVGT to Visual Studio Code. Everything that can be tested without the editor is in the lib folder.
"use strict";
const vscode = require("vscode");
const childProcess = require("child_process");
const fs = require("fs");
const path = require("path");
const {parse} = require("./lib/parser");
const {Symbols, Document} = require("./lib/symbols");
const {description, kindOf} = require("./lib/describe");
const {findProgram, includeDirectories, optionDirectories, debugArguments, runArguments, checkArguments, compileArguments, readText, collectFiles, parseMessages, columnRange, describeMessages} = require("./lib/nvgt");

const LANGUAGE = {language: "nvgt", scheme: "file"};
const PROBLEMS = "workbench.actions.view.problems";
let storage = "", diagnostics = null, log = null;

function settings(resource) { return vscode.workspace.getConfiguration("nvgt", resource); }
const isScript = document => document.uri.scheme === "file" && /\.nvgt$/i.test(document.fileName);
const options = resource => (settings(resource).get("arguments") || []).map(String);

// Shows a message, which screen readers read, with buttons given as {title: function}. Nothing waits for the answer.
function tell(level, message, buttons = {}) {
	const show = {error: vscode.window.showErrorMessage, warning: vscode.window.showWarningMessage, information: vscode.window.showInformationMessage}[level];
	Promise.resolve(show(message, ...Object.keys(buttons))).then(choice => choice && buttons[choice]()).catch(error => log.appendLine(String(error)));
}

function program(resource) {
	const folder = resource && vscode.workspace.getWorkspaceFolder(resource) || (vscode.workspace.workspaceFolders || [])[0];
	return findProgram(settings(resource).get("path"), {folder: folder && folder.uri.scheme === "file" ? folder.uri.fsPath : ""});
}

// The path of NVGT if it may and can be started, otherwise the reason is shown.
function usableProgram(resource) {
	if (!vscode.workspace.isTrusted) {
		tell("error", "NVGT is not started in a folder that you don't trust, because scripts can do anything on this computer.", {"Manage trust": () => vscode.commands.executeCommand("workbench.trust.manage")});
		return "";
	}
	const found = program(resource);
	if (found && !/nvgtw\.exe$/i.test(found)) return found;
	const message = found ? "nvgtw.exe can't be used here. Set nvgt.path to nvgt.exe." : `NVGT was not found at ${settings(resource).get("path") || "nvgt"}. Set nvgt.path to the location of NVGT on this computer.`;
	tell("error", message, {"Open settings": () => vscode.commands.executeCommand("workbench.action.openSettings", "nvgt.path")});
	return "";
}

// Saves what is needed to start a script and returns {script, resource, program}, or undefined if that isn't possible.
async function prepare(uri) {
	const editor = vscode.window.activeTextEditor, document = uri ? await vscode.workspace.openTextDocument(uri) : editor && editor.document;
	if (!document || !isScript(document)) {
		tell("error", "Open the script that you want to use first. It must be a file on this computer that ends in .nvgt.");
		return undefined;
	}
	const found = usableProgram(document.uri);
	if (!found) return undefined;
	const changed = [document, ...vscode.workspace.textDocuments.filter(d => d !== document && isScript(d))].filter(d => d.isDirty); // It can include the others.
	for (const d of changed) {
		if (await d.save()) continue;
		tell("error", `${path.basename(d.fileName)} could not be saved, so nothing was started.`);
		return undefined;
	}
	return {script: document.fileName, resource: document.uri, program: found};
}

// Starts NVGT without a terminal and returns {code, output}, where code is null if it didn't end by itself.
function execute(file, parameters, directory, token) {
	return new Promise(resolve => {
		const child = childProcess.execFile(file, parameters, {cwd: directory, windowsHide: true, maxBuffer: 16 * 1024 * 1024}, (error, stdout, stderr) => {
			resolve({code: !error ? 0 : typeof error.code === "number" ? error.code : null, output: stdout + stderr + (error && typeof error.code === "string" ? error.message : "")});
		});
		if (child.stdin) child.stdin.end();
		if (token) token.onCancellationRequested(() => child.kill());
	});
}

function record(title, output) {
	log.appendLine(title);
	const text = output.replace(/\r*\n/g, "\n").trim();
	if (text) log.appendLine(text);
}
const showLog = {"Show output": () => log.show(false)};

// Problems

function showMessages(messages, directory) {
	const files = new Map(), severities = {error: vscode.DiagnosticSeverity.Error, warning: vscode.DiagnosticSeverity.Warning, info: vscode.DiagnosticSeverity.Information};
	for (const m of messages) {
		m.file = path.resolve(directory, m.file);
		const line = Math.max(0, m.line - 1), text = ((sourceOf(m.file) || {text: ""}).text.split(/\r?\n/)[line]) || "";
		m.position = [line, ...columnRange(text, m.column)];
		const diagnostic = new vscode.Diagnostic(new vscode.Range(line, m.position[1], line, m.position[2]), m.message, severities[m.severity]);
		diagnostic.source = "nvgt";
		files.set(m.file, [...files.get(m.file) || [], diagnostic]);
	}
	diagnostics.clear();
	for (const [file, list] of files) diagnostics.set(vscode.Uri.file(file), list);
}

async function goTo(file, line, column) {
	const position = new vscode.Position(line, column);
	await vscode.window.showTextDocument(vscode.Uri.file(file), {selection: new vscode.Range(position, position)});
}

// Reads out the first problem and offers to go there. The others are in the Problems view.
function tellMessages(messages, start = "") {
	const errors = messages.filter(m => m.severity === "error"), first = errors[0] || messages.find(m => m.severity === "warning");
	if (!first) return false;
	const buttons = {[errors.length ? "Go to error" : "Go to warning"]: () => goTo(first.file, first.position[0], first.position[1])};
	if (messages.length > 1) buttons["Show problems"] = () => vscode.commands.executeCommand(PROBLEMS);
	tell(errors.length ? "error" : "warning", start + describeMessages(messages), buttons);
	return true;
}

// Compiles a script without starting it, and puts what NVGT says into the Problems view.
async function compileForMessages({script, resource, program}, token) {
	await fs.promises.mkdir(storage, {recursive: true});
	const output = path.join(storage, `check-${process.pid}.predefined`), directory = path.dirname(script);
	const result = await execute(program, checkArguments(options(resource), script, output), directory, token);
	fs.promises.unlink(output).catch(() => {});
	// A file that others include has no function to start with, which is only an error if somebody starts it.
	const messages = parseMessages(result.output).filter(m => m.line || !/^No entry point found/.test(m.message));
	const complete = result.code === 0 || result.code === 65 && !messages.some(m => m.severity === "error") && /No entry point found/.test(result.output);
	return Object.assign(result, {messages, complete});
}

async function check(uri) {
	const target = await prepare(uri);
	if (!target) return;
	const name = path.basename(target.script);
	const result = await vscode.window.withProgress({location: vscode.ProgressLocation.Window, title: `Checking ${name}`}, () => compileForMessages(target));
	record(`Checked ${target.script}`, result.output);
	showMessages(result.messages, path.dirname(target.script));
	if (tellMessages(result.messages)) return;
	if (result.complete) tell("information", `No errors in ${name}.`);
	else tell("error", `${name} could not be checked.`, showLog);
}

// Commands

async function run(uri) {
	const target = await prepare(uri);
	if (!target) return;
	const {script, resource} = target, name = path.basename(script);
	diagnostics.clear();
	const execution = new vscode.ProcessExecution(target.program, runArguments(options(resource), script), {cwd: path.dirname(script)});
	const scope = vscode.workspace.getWorkspaceFolder(resource) || vscode.TaskScope.Workspace;
	const task = new vscode.Task({type: "process", script}, scope, "Run " + name, "NVGT", execution, "$nvgt-exception");
	task.presentationOptions = {reveal: vscode.TaskRevealKind.Always, panel: vscode.TaskPanelKind.Dedicated, clear: true, focus: false, echo: false, showReuseMessage: false};
	try {
		let {started, code} = await runTask(task);
		// If only a file is open, the first terminal of a window can end before its program was started.
		if (!started && code === undefined) ({started, code} = await runTask(task));
		if (!started && code === undefined) tell("error", `${name} could not be started.`, SHOW_TERMINAL);
		else if (code) await explainFailure(target, code);
	} catch (error) {
		tell("error", `${name} could not be started: ${error.message}`);
	}
}

// Waits for the end of a task and returns {started, code}, where code is undefined if the terminal was closed.
function runTask(task) {
	return new Promise((resolve, reject) => {
		let started = false;
		const same = e => e.execution.task.name === task.name && e.execution.task.source === task.source;
		const listeners = [vscode.tasks.onDidStartTaskProcess(e => { if (same(e) && e.processId !== undefined) started = true; }), vscode.tasks.onDidEndTaskProcess(e => { if (same(e)) finish(resolve, {started, code: e.exitCode}); })];
		const finish = (f, value) => { listeners.forEach(l => l.dispose()); f(value); };
		vscode.tasks.executeTask(task).then(undefined, error => finish(reject, error));
	});
}
const SHOW_TERMINAL = {"Show terminal": () => vscode.commands.executeCommand("workbench.action.terminal.focus")};

const DATA_ERROR = 65, SOFTWARE_ERROR = 70; // What NVGT returns if a script can't be compiled and after an exception.
// The terminal shows why a script ended, but nothing reads it out by itself.
async function explainFailure(target, code) {
	const name = path.basename(target.script);
	if (code === DATA_ERROR) {
		const result = await compileForMessages(target);
		showMessages(result.messages, path.dirname(target.script));
		if (tellMessages(result.messages)) return;
	} else if (code === SOFTWARE_ERROR) {
		for (let i = 0; i < 10; i++) { // The problem matcher reads the terminal, which can be a little behind.
			for (const [uri, list] of vscode.languages.getDiagnostics()) {
				const found = list.find(d => d.source === "nvgt exception");
				if (!found) continue;
				const {line, character} = found.range.start;
				return tell("error", `${name} was stopped by an exception. ${path.basename(uri.fsPath)}, line ${line + 1}: ${found.message}`, Object.assign({"Go to line": () => goTo(uri.fsPath, line, character)}, SHOW_TERMINAL));
			}
			await new Promise(resolve => setTimeout(resolve, 100));
		}
		return tell("error", `${name} was stopped by an error. The terminal shows the reason.`, SHOW_TERMINAL); // The editor only applies problem matchers if a folder is open.
	}
	tell("warning", `${name} ended with the exit code ${code}.`, SHOW_TERMINAL);
}

const PLATFORMS = [["This computer", "auto"], ["Windows", "windows"], ["Windows on ARM", "windows_arm64"], ["macOS", "mac"], ["Linux", "linux"], ["Linux on ARM", "linux_arm64"], ["Android", "android"], ["iOS", "ios"]];
async function compile(uri) {
	const target = await prepare(uri);
	if (!target) return;
	const items = [...PLATFORMS.map(([label, platform]) => ({label, platform})), {label: "This computer, with debug information", platform: "auto", debug: true}];
	const choice = await vscode.window.showQuickPick(items, {title: "Compile script", placeHolder: "Choose the system that the program is for"});
	if (!choice) return;
	const {script, resource} = target, name = path.basename(script), directory = path.dirname(script);
	let canceled = false;
	const result = await vscode.window.withProgress({location: vscode.ProgressLocation.Notification, title: `Compiling ${name}`, cancellable: true}, (progress, token) => {
		token.onCancellationRequested(() => { canceled = true; });
		return execute(target.program, compileArguments(options(resource), script, choice.platform, choice.debug), directory, token);
	});
	record(`Compiled ${script}`, result.output);
	if (canceled) return tell("information", `Compiling ${name} was canceled.`);
	const messages = parseMessages(result.output);
	showMessages(messages, directory);
	if (messages.some(m => m.severity === "error")) return tellMessages(messages, "Not compiled. ");
	if (result.code !== 0) return tell("error", `${name} could not be compiled.`, showLog);
	const file = /saved to (.+?)\s*$/m.exec(result.output), warnings = messages.length ? ` ${describeMessages(messages)}` : "";
	tell(warnings ? "warning" : "information", `${name} was compiled${file ? ` to ${path.basename(file[1])}` : ""}.${warnings}`, file ? {"Show in folder": () => vscode.commands.executeCommand("revealFileInOS", vscode.Uri.file(file[1]))} : showLog);
}

// Debugging

async function debug(uri) {
	const target = await prepare(uri);
	if (target) await vscode.debug.startDebugging(vscode.workspace.getWorkspaceFolder(target.resource), {type: "nvgt", request: "launch", name: "Debug " + path.basename(target.script), program: target.script});
}

const configurationProvider = {
	resolveDebugConfiguration(folder, configuration) {
		if (configuration.type || configuration.request || configuration.name) return configuration;
		const editor = vscode.window.activeTextEditor; // There is no launch.json.
		if (!editor || !isScript(editor.document)) {
			tell("error", "Open the script that you want to debug first.");
			return undefined;
		}
		return {type: "nvgt", request: "launch", name: "Debug the current script", program: editor.document.fileName};
	},
	async resolveDebugConfigurationWithSubstitutedVariables(folder, configuration) {
		if (configuration.request === "attach") {
			if (Number.isInteger(configuration.port) && configuration.port > 0 && configuration.port < 65536) return configuration;
			tell("error", "The debug configuration needs port, the number that NVGT was started with.");
			return undefined;
		}
		if (!configuration.program) {
			tell("error", "The debug configuration needs program, the path of the script.");
			return undefined;
		}
		if (folder && !path.isAbsolute(configuration.program)) configuration.program = path.join(folder.uri.fsPath, configuration.program);
		if (!fs.existsSync(configuration.program)) {
			tell("error", `The script ${configuration.program} was not found.`);
			return undefined;
		}
		return usableProgram(vscode.Uri.file(configuration.program)) ? configuration : undefined;
	}
};
const adapterFactory = {
	createDebugAdapterDescriptor(session) {
		const configuration = session.configuration;
		if (configuration.request === "attach") return new vscode.DebugAdapterServer(configuration.port, "127.0.0.1");
		const resource = vscode.Uri.file(configuration.program), found = usableProgram(resource);
		return found ? new vscode.DebugAdapterExecutable(found, debugArguments(configuration.nvgtArguments || options(resource)), {cwd: path.dirname(configuration.program)}) : undefined;
	}
};
const trackerFactory = {
	createDebugAdapterTracker(session) {
		const {request, program: script} = session.configuration;
		if (request === "attach") return undefined;
		diagnostics.clear();
		return {
			// The editor reads out the message itself, so only the Problems view is missing.
			onDidSendMessage(message) {
				if (message.type !== "response" || message.command !== "launch" || message.success || !vscode.workspace.isTrusted) return;
				const resource = vscode.Uri.file(script), found = program(resource);
				if (found) compileForMessages({script, resource, program: found}).then(result => showMessages(result.messages, path.dirname(script))).catch(error => log.appendLine(String(error)));
			}
		};
	}
};

// Symbols

const cache = new Map(); // Parsed files with the time of their last change.
// What is in a file, also if it was changed in the editor and not saved.
function sourceOf(file) {
	const open = vscode.workspace.textDocuments.find(d => d.uri.scheme === "file" && d.isDirty && path.relative(d.fileName, file) === "");
	if (open) return {changed: "version " + open.version, text: open.getText()};
	try {
		const changed = fs.statSync(file).mtimeMs, known = cache.get(file);
		if (known && known.changed === changed) return known;
		const text = readText(file);
		return text === undefined ? undefined : {changed, text};
	} catch {
		return undefined;
	}
}
function parsedFile(file, predefined) {
	const known = cache.get(file), source = sourceOf(file);
	if (!source || known && known.changed === source.changed) return source && known;
	const entry = Object.assign({}, source, {declarations: parse(source.text, predefined)});
	cache.set(file, entry);
	return entry;
}

let updating = null;
// Lets NVGT write what it contains into a file, unless this was already done with the same version.
async function updateReference(resource, force) {
	const found = vscode.workspace.isTrusted && program(resource);
	if (!found) return false;
	if (!updating) updating = writeReference(found, force).finally(() => { updating = null; });
	return updating;
}
async function writeReference(found, force) {
	const file = path.join(storage, "as.predefined"), stamp = file + ".json", identity = JSON.stringify([found, fs.statSync(found).mtimeMs]);
	try {
		if (!force && fs.existsSync(file) && fs.readFileSync(stamp, "utf8") === identity) return true;
	} catch {}
	await fs.promises.mkdir(storage, {recursive: true});
	const temporary = `${file}.${process.pid}`; // So that nothing reads an unfinished file, or keeps one if NVGT fails.
	const result = await execute(found, ["--quiet", "--generate-predefined=" + temporary], storage);
	if (result.code !== 0 || !fs.existsSync(temporary)) {
		record("The list of functions and classes could not be written.", result.output);
		return false;
	}
	await fs.promises.rename(temporary, file);
	await fs.promises.writeFile(stamp, identity);
	return true;
}

let documents = new WeakMap();
function analyze(document) {
	const known = documents.get(document);
	if (known && known.version === document.version && Date.now() - known.time < 5000) return known.result;
	const text = document.getText(), declarations = parse(text), script = document.fileName;
	const directories = [...optionDirectories(options(document.uri), path.dirname(script)), ...includeDirectories(program(document.uri))];
	const files = [...collectFiles(script, text, directories, file => { const f = parsedFile(file); return f && f.text; }).keys()].slice(1);
	const folder = vscode.workspace.getWorkspaceFolder(document.uri);
	const places = [path.join(path.dirname(script), "as.predefined"), folder && path.join(folder.uri.fsPath, "as.predefined"), path.join(storage, "as.predefined")];
	const reference = places.filter(p => p).map(p => parsedFile(p, true)).find(f => f);
	const locate = (list, file, source) => list.map(d => Object.assign({}, d, {file, source}, d.members ? {members: locate(d.members, file, source)} : {}));
	const lists = [locate(declarations, script, text), ...files.map(f => parsedFile(f)).map((f, i) => locate(f.declarations, files[i], f.text)), reference ? reference.declarations : []];
	const result = new Document(text, declarations, new Symbols(...lists));
	documents.set(document, {version: document.version, time: Date.now(), result});
	return result;
}

// Where an offset is in a text. The document isn't opened for this, as the editor could count its lines differently.
function positionIn(text, offset) {
	const before = text.slice(0, offset).split(/\r\n|\r|\n/);
	return new vscode.Position(before.length - 1, before[before.length - 1].length);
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
				item.declaration = d;
				return item;
			});
		},
		resolveCompletionItem(item) {
			if (item.declaration) item.documentation = description(item.declaration, item.declaration.source) || undefined;
			return item;
		}
	}, ".", ":"));
	add(vscode.languages.registerHoverProvider(LANGUAGE, {
		provideHover(document, position) {
			if (!enabled(document)) return undefined;
			const found = analyze(document).at(document.offsetAt(position)), details = [...new Set(found.map(d => d.detail))];
			if (!details.length) return undefined;
			const sentences = [kindOf(found[0]), description(found[0], found[0].source), details.length > 10 ? `There are ${details.length - 10} more forms.` : ""].filter(s => s).join(" ");
			const text = new vscode.MarkdownString().appendCodeblock(details.slice(0, 10).join("\n"), "nvgt");
			return new vscode.Hover(sentences ? text.appendText(sentences) : text);
		}
	}));
	add(vscode.languages.registerSignatureHelpProvider(LANGUAGE, {
		provideSignatureHelp(document, position) {
			const found = enabled(document) && analyze(document).signatures(document.offsetAt(position));
			if (!found) return undefined;
			const help = new vscode.SignatureHelp();
			help.signatures = found.functions.map(f => {
				const signature = new vscode.SignatureInformation(f.detail);
				signature.documentation = description(f, f.source) || undefined;
				let end = f.detail.indexOf("(") + 1;
				signature.parameters = f.params.map(p => { // By position, as a short parameter can also be a part of another.
					const start = f.detail.indexOf(p, end);
					end = start + p.length;
					return new vscode.ParameterInformation(start < 0 ? p : [start, end]);
				});
				return signature;
			});
			help.activeSignature = Math.max(0, found.functions.findIndex(f => f.params.length > found.parameter));
			help.activeParameter = found.parameter;
			return help;
		}
	}, "(", ","));
	add(vscode.languages.registerDefinitionProvider(LANGUAGE, {
		provideDefinition(document, position) {
			if (!enabled(document)) return [];
			return analyze(document).at(document.offsetAt(position)).filter(d => d.file).map(d => new vscode.Location(vscode.Uri.file(d.file), positionIn(d.source, d.nameStart)));
		}
	}));
	add(vscode.languages.registerDocumentSymbolProvider(LANGUAGE, {
		provideDocumentSymbols(document) {
			const kinds = symbolKinds();
			const convert = d => {
				const start = document.positionAt(d.nameStart), range = new vscode.Range(document.positionAt(Math.min(d.start, d.nameStart)), document.positionAt(d.end));
				const symbol = new vscode.DocumentSymbol((d.kind === "destructor" ? "~" : "") + d.name, d.params ? "(" + d.params.join(", ") + ")" : d.type || "", kinds[d.kind], range, new vscode.Range(start, document.positionAt(Math.max(d.nameStart, Math.min(d.nameStart + d.name.length, d.end)))));
				symbol.children = list(d.members || []);
				return symbol;
			};
			const list = all => all.filter(d => !d.accessor).map(convert); // A function such as get_name() property is in the list with its own name.
			return list(parse(document.getText()));
		}
	}));
}

function activate(context) {
	storage = context.globalStorageUri.fsPath;
	const add = disposable => { context.subscriptions.push(disposable); return disposable; };
	log = add(vscode.window.createOutputChannel("NVGT"));
	diagnostics = add(vscode.languages.createDiagnosticCollection("nvgt"));
	add(vscode.commands.registerCommand("nvgt.run", run));
	add(vscode.commands.registerCommand("nvgt.debug", debug));
	add(vscode.commands.registerCommand("nvgt.check", check));
	add(vscode.commands.registerCommand("nvgt.compile", compile));
	add(vscode.commands.registerCommand("nvgt.showOutput", () => log.show(false)));
	add(vscode.commands.registerCommand("nvgt.updateReference", async () => {
		const editor = vscode.window.activeTextEditor, resource = editor && editor.document.uri;
		if (!usableProgram(resource)) return;
		const done = await vscode.window.withProgress({location: vscode.ProgressLocation.Window, title: "Updating the list of functions and classes"}, () => updateReference(resource, true).catch(error => record("The list of functions and classes could not be written.", String(error))));
		documents = new WeakMap();
		if (done) tell("information", "The list of functions and classes is up to date.");
		else tell("error", "NVGT could not write the list of its functions and classes.", showLog);
	}));
	add(vscode.debug.registerDebugConfigurationProvider("nvgt", configurationProvider));
	add(vscode.debug.registerDebugAdapterDescriptorFactory("nvgt", adapterFactory));
	add(vscode.debug.registerDebugAdapterTrackerFactory("nvgt", trackerFactory));
	registerLanguage(context);
	const update = () => updateReference(undefined, false).catch(error => log.appendLine(String(error)));
	add(vscode.workspace.onDidChangeConfiguration(e => { if (e.affectsConfiguration("nvgt.path")) update(); }));
	add(vscode.workspace.onDidGrantWorkspaceTrust(update));
	update();
}

module.exports = {activate, deactivate() {}};
