// AI generated test of src/message_box.cpp, which scripts can't reach. It shows nothing. Build and run it from the root of the repository, with the headers of SDL in the include path:
// g++ -std=c++20 -Isrc -Iwindev/include test/native/message_box.cpp src/message_box.cpp -o message_box_test
#include "message_box.h"
#include <cstdio>
#include <set>
#include <SDL3/SDL_messagebox.h>
using namespace std;
using V = vector<string>;
using B = vector<message_box_button>;

static int g_checks = 0, g_failures = 0;
static string show(const string& s) { return s; }
static string show(int i) { return to_string(i); }
static string show(const V& v) {
	string result;
	for (const string& s : v) result += "[" + s + "]";
	return result;
}
template <class T> void check(int line, const T& value, const T& expected) {
	g_checks++;
	if (value == expected) return;
	g_failures++;
	printf("line %d: %s instead of %s\n", line, show(value).c_str(), show(expected).c_str());
}
#define EQ(value, expected) check<decay_t<decltype(value)>>(__LINE__, value, expected)
static const int FAILED = -50;
static int zenity_result(int exit_code, const string& output, const B& buttons) {
	int result;
	return zenity_message_box_result(exit_code, output, buttons, result) ? result : FAILED;
}
static int kdialog_result(int exit_code, const string& output, const B& buttons) {
	int result;
	return kdialog_message_box_result(exit_code, output, buttons, result) ? result : FAILED;
}

int main() {
	EQ(message_box_button_text("Save & &quit", '&'), "Save && &quit");
	EQ(message_box_button_text("&a &b", '&'), "&a &&b");
	EQ(message_box_button_text("C&", '&'), "C&&");
	EQ(message_box_button_text("&", 0), "&");
	EQ(message_box_button_text("&é", '&'), "&é");
	EQ(message_box_button_text("Rock && &roll", 0), "Rock & roll");
	EQ(message_box_button_text("a_b && &c", '_'), "a__b & _c");
	EQ(message_box_button_text("", '_'), "");
	for (const string label : {"Save & &quit", "&a &b", "C&", "&&&", "&&a", "a&&&b", "& &"}) { // Converting twice changes nothing.
		const string text = message_box_button_text(label, '&');
		EQ(message_box_button_text(text, '&'), text);
		EQ(message_box_button_text(text, 0), message_box_button_text(label, 0));
		EQ(message_box_button_text(text, '_'), message_box_button_text(label, '_'));
	}
	EQ(message_box_button_shortcut("a &éb"), "é");
	EQ(message_box_button_shortcut("a && b"), "");
	B q={{"Да", 1, 1, 0}, {"Нет", 2, 0, 0}, {"Отмена", 3, 0, 1}};
	message_box_add_shortcuts(q);
	EQ(q[0].text, "&Да");
	EQ(q[2].text, "&Отмена");
	B d={{"Non", 1, 0, 0}, {"No", 2, 0, 0}, {"&X", 3, 0, 0}, {"X", 4, 0, 0}, {"はい", 5, 0, 0}, {"", 6, 0, 0}};
	message_box_add_shortcuts(d);
	EQ(d[0].text, "&Non");
	EQ(d[1].text, "No");
	EQ(d[2].text, "&X");
	EQ(d[3].text, "X");
	EQ(d[4].text, "はい");
	EQ(message_box_translate_button("Yes", {"fr-FR", "en"}), "Oui");
	EQ(message_box_translate_button("Yes", {"xx", "de_DE"}), "Ja");
	EQ(message_box_translate_button("Yes", {"en-US", "de"}), "Yes");
	EQ(message_box_translate_button("Yes", {}), "Yes");
	EQ(message_box_translate_button("Foo", {"fr"}), "Foo");
	EQ(message_box_translate_button("Close", {"zh-CN"}), "关闭");
	EQ(message_box_translate_button("Close", {"zh-TW"}), "關閉");
	EQ(message_box_translate_button("Close", {"zh-Hant_HK"}), "關閉");
	EQ(message_box_translate_button("Close", {"zh-Hans_HK"}), "关闭");
	EQ(message_box_translate_button("No", {"nn-NO"}), "Nei");
	EQ(message_box_translate_button("No", {"iw"}), "לא");
	for (const string language : {"ar", "bg", "bs", "ca", "cs", "da", "de", "el", "es", "et", "fa", "fi", "fr", "he", "hi", "hr", "hu", "id", "it", "ja", "ko", "lt", "lv", "ms", "nb", "nl", "pl", "pt", "ro", "ru", "sk", "sl", "sr", "sv", "th", "tr", "uk", "vi", "zh", "zh-TW"}) { // Every language has five different names.
		set<string> names;
		for (const char* name : {"OK", "Cancel", "Yes", "No", "Close"}) names.insert(message_box_translate_button(name, {language}));
		EQ(int(names.size()), 5);
		EQ(int(names.count("Cancel") + names.count("Yes") + names.count("Close") + names.count("")), 0);
	}
	const string evil="a\"; $(touch x) `y` --error\n<b>\\n_";
	B yn={{"&Yes", 1, 1, 0}, {"&No", 2, 0, 0}}, ync={{"&Yes", 1, 1, 0}, {"&No", 2, 0, 0}, {"&Cancel", 3, 0, 1}}, ok={{"&OK", 1, 1, 1}}, okc={{"&OK", 1, 1, 0}, {"&Cancel", 2, 0, 1}}, abc={{"a", 1, 0, 0}, {"`", 2, 0, 0}, {"c", 4, 0, 0}}, four={{"&Easy", 1, 0, 0}, {"Nor&mal", 2, 1, 0}, {"a_b", 3, 0, 0}, {"~x", 4, 0, 1}}, dc={{"a", 1, 0, 0}, {"b", 2, 1, 1}};
	EQ(zenity_message_box_command("-t", evil, ok, SDL_MESSAGEBOX_ERROR, "--icon"), (V{"zenity", "--error", "--ok-label=OK", "--no-markup", "--title=-t", "--text="+evil}));
	EQ(zenity_message_box_command("t", "x", ync, 0, "--icon-name"), (V{"zenity", "--question", "--icon-name=dialog-information", "--ok-label=_Yes", "--cancel-label=_Cancel", "--extra-button=_No", "--no-markup", "--title=t", "--text=x"}));
	EQ(zenity_message_box_command("t", "x", four, SDL_MESSAGEBOX_WARNING, "--icon"), (V{"zenity", "--question", "--icon=dialog-warning", "--ok-label=Nor_mal", "--cancel-label=~x", "--extra-button=_Easy", "--extra-button=a__b", "--no-markup", "--title=t", "--text=x"}));
	EQ(zenity_message_box_command("t", "x", {}, 0, "--icon"), V{});
	EQ(zenity_result(10, "", ync), 1);
	EQ(zenity_result(11, "", ync), 3);
	EQ(zenity_result(12, "", ync), 3);
	EQ(zenity_result(12, "_No\n", ync), 2);
	EQ(zenity_result(1, "", ync), FAILED);
	EQ(zenity_result(255, "", ync), FAILED);
	EQ(zenity_result(-1, "", ync), FAILED);
	EQ(zenity_result(0, "", ync), FAILED);
	EQ(zenity_result(10, "", yn), 1);
	EQ(zenity_result(11, "", yn), 2);
	EQ(zenity_result(12, "", yn), -1);
	EQ(zenity_result(12, "", ok), 1);
	EQ(zenity_result(11, "", ok), FAILED);
	EQ(zenity_result(12, "", okc), 2);
	EQ(zenity_result(10, "", four), 2);
	EQ(zenity_result(12, "_Easy\n", four), 1);
	EQ(zenity_result(12, "a__b\n", four), 3);
	EQ(zenity_result(11, "", four), 4);
	EQ(zenity_result(12, "", abc), -1);
	EQ(zenity_result(11, "", abc), 4);
	EQ(zenity_result(12, "`\n", abc), 2);
	EQ(zenity_result(10, "", dc), 2);
	EQ(zenity_result(11, "", dc), 1);
	EQ(zenity_result(12, "", dc), 2);
	EQ(kdialog_message_box_command("", "x", ok, 0), (V{"kdialog", "--title= ", "--msgbox=x", "--ok-label=&OK"}));
	EQ(kdialog_message_box_command("t", "a\\n<b>&", yn, SDL_MESSAGEBOX_ERROR), (V{"kdialog", "--title=t", "--warningyesno=<qt>a\\\\n&lt;b&gt;&amp;</qt>", "--yes-label=&Yes", "--no-label=&No"}));
	EQ(escape_qt_text("a & b > c"), "a & b > c");
	EQ(escape_qt_text("a &lt; b"), "<qt>a &amp;lt; b</qt>"); // Qt also takes this for HTML.
	EQ(kdialog_message_box_command("t", "x", ync, 0), (V{"kdialog", "--title=t", "--yesnocancel=x", "--yes-label=&Yes", "--no-label=&No", "--cancel-label=&Cancel"}));
	EQ(kdialog_message_box_command("t", "x", four, 0), (V{"kdialog", "--title=t", "--menu=x", "--default=Normal", "--", "1", "Easy", "2", "Normal", "3", "a_b", "4", "~x"}));
	EQ(kdialog_message_box_command("t", "x", {{"a", 1, 0, 0}, {"-stylesheet=/x", 2, 0, 0}, {"c", 3, 0, 0}}, 0), V{});
	EQ(kdialog_result(0, "", ync), 1);
	EQ(kdialog_result(1, "", ync), 2);
	EQ(kdialog_result(2, "", ync), 3);
	EQ(kdialog_result(-1, "", ync), FAILED);
	EQ(kdialog_result(6, "", ync), FAILED);
	EQ(kdialog_result(1, "", yn), 2);
	EQ(kdialog_result(2, "", yn), -1);
	EQ(kdialog_result(2, "", okc), 2);
	EQ(kdialog_result(0, "", ok), 1);
	EQ(kdialog_result(1, "", ok), FAILED);
	EQ(kdialog_result(2, "", ok), 1);
	EQ(kdialog_result(0, "4\n", four), 4);
	EQ(kdialog_result(1, "", four), 4);
	EQ(kdialog_result(0, "2\n", abc), 2);
	EQ(kdialog_result(1, "", abc), -1);
	EQ(kdialog_result(0, "3", abc), -1);
	printf("%d checks, %d failures\n", g_checks, g_failures);
	return g_failures != 0;
}
