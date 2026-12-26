// Tests the extension in a real Visual Studio Code with a real NVGT: node editor-test/run.js <Code executable> <nvgt executable> [folder of the extension]
// This opens windows that close by themselves. Use xvfb-run on Linux if they should not be visible.
"use strict";
const {spawnSync} = require("child_process");
const fs = require("fs");
const os = require("os");
const path = require("path");

const [code, nvgt, extension = path.join(__dirname, "..")] = process.argv.slice(2).map(p => path.resolve(p));
if (!nvgt) {
	console.error("Usage: node editor-test/run.js <Code executable> <nvgt executable> [folder of the extension]");
	process.exit(2);
}
const root = fs.mkdtempSync(path.join(os.tmpdir(), "nvgt-editor-"));
let failed = false;
for (const mode of ["trusted", "untrusted", "single"]) {
	const folder = path.join(root, mode, "jeu d'été 游戏"), user = path.join(root, mode, "user"), result = path.join(root, mode, "result.txt");
	const write = (name, text) => { fs.mkdirSync(path.dirname(path.join(folder, name)), {recursive: true}); fs.writeFileSync(path.join(folder, name), text); };
	write("good.nvgt", "#pragma console\n#include \"part é.nvgt\"\n// Says hello to somebody.\nvoid greet(string name) { println(\"hello \" + name); }\nvoid main() {\n\tint lives = 3;\n\tgreet(\"é\");\n\tdouble_it(lives);\n\tsound s;\n\ts.pan = 0;\n}\n");
	write("part é.nvgt", "\ufeffint double_it(int number) { return number * 2; }\n");
	write("bad.nvgt", "#pragma console\n#include \"part é.nvgt\"\nvoid main() {\n\tprintln(\"é\", missing);\n}\n");
	write("exception.nvgt", "#pragma console\nvoid main() {\n\tint[] a;\n\ta[5] = 1;\n}\n");
	// Restricted mode must ignore what a folder sets.
	write(".vscode/settings.json", JSON.stringify(mode === "untrusted" ? {"nvgt.path": nvgt, "nvgt.arguments": ["--warnings=1"]} : {"nvgt.arguments": ["--warnings=1"]}));
	fs.mkdirSync(path.join(user, "User"), {recursive: true});
	fs.writeFileSync(path.join(user, "User", "settings.json"), JSON.stringify({"nvgt.path": mode === "untrusted" ? "missing-nvgt" : nvgt, "security.workspace.trust.enabled": mode === "untrusted", "security.workspace.trust.startupPrompt": "never", "telemetry.telemetryLevel": "off", "update.mode": "none", "extensions.autoCheckUpdates": false, "workbench.startupEditor": "none", "editor.accessibilitySupport": "off", "accessibility.signalOptions.volume": 0, "accessibility.signals.taskCompleted": {"sound": "off", "announcement": "off"}, "accessibility.signals.taskFailed": {"sound": "off", "announcement": "off"}, "files.autoSave": "off"}));
	const parameters = [mode === "single" ? path.join(folder, "good.nvgt") : folder, "--user-data-dir=" + user, "--extensions-dir=" + path.join(root, "extensions"), "--extensionDevelopmentPath=" + extension, "--extensionTestsPath=" + path.join(__dirname, "suite.js"), "--disable-gpu", "--disable-updates", "--skip-welcome", "--skip-release-notes", "--mute-audio", "--no-sandbox"];
	const environment = Object.assign({}, process.env, {NVGT_TEST_MODE: mode, NVGT_TEST_RESULT: result, NVGT_TEST_FOLDER: folder});
	delete environment.ELECTRON_RUN_AS_NODE;
	const ended = spawnSync(code, parameters, {env: environment, encoding: "utf8", timeout: 180000});
	const text = fs.existsSync(result) ? fs.readFileSync(result, "utf8") : "No test was run.\n" + ended.stdout + ended.stderr;
	console.log(`${{trusted: "In a folder", untrusted: "In a folder that isn't trusted", single: "With a file and no folder"}[mode]}:\n${text}`);
	if (ended.status !== 0 || !text.endsWith("ok\n")) failed = true;
}
if (failed) console.log(`The files of the test are in ${root}`);
else fs.rmSync(root, {recursive: true, maxRetries: 10, retryDelay: 200});
process.exitCode = failed ? 1 : 0;
