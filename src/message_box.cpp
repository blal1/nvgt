/* message_box.cpp - the parts of message boxes that don't depend on a system
 *
 * NVGT - NonVisual Gaming Toolkit
 * Copyright (c) 2022-2025 Sam Tupy
 * https://nvgt.dev
 * This software is provided "as-is", without any express or implied warranty. In no event will the authors be held liable for any damages arising from the use of this software.
 * Permission is granted to anyone to use this software for any purpose, including commercial applications, and to alter it and redistribute it freely, subject to the following restrictions:
 * 1. The origin of this software must not be misrepresented; you must not claim that you wrote the original software. If you use this software in a product, an acknowledgment in the product documentation would be appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
 */

#include "message_box.h"
#include <algorithm>
#include <cstdlib>
#include <iterator>
#include <SDL3/SDL_messagebox.h>

// Letters, digits and everything outside of ASCII can be shortcuts.
static bool can_be_shortcut(unsigned char c) { return c >= 128 || (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); }

// Finds the ampersand that makes the character behind it the shortcut.
static size_t find_shortcut(const std::string& label) {
	for (size_t i = 0; i + 1 < label.size(); i++) {
		if (label[i] != '&') continue;
		if (can_be_shortcut(label[i + 1])) return i;
		if (label[i + 1] == '&') i++;
	}
	return std::string::npos;
}

static std::string character_at(const std::string& text, size_t index) {
	size_t end = index + 1;
	while (end < text.size() && ((unsigned char)text[end] & 0xc0) == 0x80) end++;
	return text.substr(index, end - index);
}

// An ampersand before a letter or digit makes this character the shortcut of the button, && is one ampersand and any other ampersand stands for itself, so that "Save & quit" stays as it is. Only the first shortcut counts.
std::string message_box_button_text(const std::string& label, char marker) {
	std::string result;
	size_t shortcut = find_shortcut(label);
	for (size_t i = 0; i < label.size(); i++) {
		if (i == shortcut) {
			if (marker) result += marker;
			continue;
		}
		if (label[i] == '&' && i + 1 < label.size() && label[i + 1] == '&') i++;
		if (label[i] == marker && marker) result += marker;
		result += label[i];
	}
	return result;
}

std::string message_box_button_shortcut(const std::string& label) {
	size_t shortcut = find_shortcut(label);
	return shortcut == std::string::npos ? "" : character_at(label, shortcut + 1);
}

void message_box_add_shortcuts(std::vector<message_box_button>& buttons) {
	std::vector<std::string> used;
	for (const message_box_button& button : buttons) used.push_back(message_box_button_shortcut(button.text));
	for (message_box_button& button : buttons) {
		// Only alphabets that a keyboard types directly: Latin, Greek and Cyrillic.
		unsigned char first = button.text.empty() ? 0 : button.text[0];
		if (!message_box_button_shortcut(button.text).empty() || !((first >= 'A' && first <= 'Z') || (first >= 0xc3 && first <= 0xd3))) continue;
		std::string letter = character_at(button.text, 0);
		if (std::find(used.begin(), used.end(), letter) != used.end()) continue;
		used.push_back(letter);
		button.text.insert(0, "&");
	}
}

int message_box_cancel_result(const std::vector<message_box_button>& buttons) {
	for (const message_box_button& button : buttons) if (button.is_cancel) return button.id;
	return -1;
}

std::string message_box_translate_button(const std::string& name, const std::vector<std::string>& locales) {
	static const char* const names[] = {"OK", "Cancel", "Yes", "No", "Close"};
	static const struct { const char* language; const char* names[5]; } translations[] = {
		{"en", {"OK", "Cancel", "Yes", "No", "Close"}},
		{"ar", {"موافق", "إلغاء", "نعم", "لا", "إغلاق"}},
		{"bg", {"OK", "Отказ", "Да", "Не", "Затваряне"}},
		{"bs", {"U redu", "Otkaži", "Da", "Ne", "Zatvori"}},
		{"ca", {"D'acord", "Cancel·la", "Sí", "No", "Tanca"}},
		{"cs", {"OK", "Zrušit", "Ano", "Ne", "Zavřít"}},
		{"da", {"OK", "Annuller", "Ja", "Nej", "Luk"}},
		{"de", {"OK", "Abbrechen", "Ja", "Nein", "Schließen"}},
		{"el", {"OK", "Άκυρο", "Ναι", "Όχι", "Κλείσιμο"}},
		{"es", {"Aceptar", "Cancelar", "Sí", "No", "Cerrar"}},
		{"et", {"OK", "Loobu", "Jah", "Ei", "Sule"}},
		{"fa", {"تأیید", "لغو", "بله", "خیر", "بستن"}},
		{"fi", {"OK", "Peruuta", "Kyllä", "Ei", "Sulje"}},
		{"fr", {"OK", "Annuler", "Oui", "Non", "Fermer"}},
		{"he", {"אישור", "ביטול", "כן", "לא", "סגור"}},
		{"hi", {"ठीक है", "रद्द करें", "हाँ", "नहीं", "बंद करें"}},
		{"hr", {"U redu", "Odustani", "Da", "Ne", "Zatvori"}},
		{"hu", {"OK", "Mégse", "Igen", "Nem", "Bezárás"}},
		{"id", {"OK", "Batal", "Ya", "Tidak", "Tutup"}},
		{"it", {"OK", "Annulla", "Sì", "No", "Chiudi"}},
		{"ja", {"OK", "キャンセル", "はい", "いいえ", "閉じる"}},
		{"ko", {"확인", "취소", "예", "아니요", "닫기"}},
		{"lt", {"Gerai", "Atšaukti", "Taip", "Ne", "Uždaryti"}},
		{"lv", {"Labi", "Atcelt", "Jā", "Nē", "Aizvērt"}},
		{"ms", {"OK", "Batal", "Ya", "Tidak", "Tutup"}},
		{"nb", {"OK", "Avbryt", "Ja", "Nei", "Lukk"}},
		{"nl", {"OK", "Annuleren", "Ja", "Nee", "Sluiten"}},
		{"pl", {"OK", "Anuluj", "Tak", "Nie", "Zamknij"}},
		{"pt", {"OK", "Cancelar", "Sim", "Não", "Fechar"}},
		{"ro", {"OK", "Anulare", "Da", "Nu", "Închidere"}},
		{"ru", {"OK", "Отмена", "Да", "Нет", "Закрыть"}},
		{"sk", {"OK", "Zrušiť", "Áno", "Nie", "Zavrieť"}},
		{"sl", {"V redu", "Prekliči", "Da", "Ne", "Zapri"}},
		{"sr", {"У реду", "Откажи", "Да", "Не", "Затвори"}},
		{"sv", {"OK", "Avbryt", "Ja", "Nej", "Stäng"}},
		{"th", {"ตกลง", "ยกเลิก", "ใช่", "ไม่ใช่", "ปิด"}},
		{"tr", {"Tamam", "İptal", "Evet", "Hayır", "Kapat"}},
		{"uk", {"OK", "Скасувати", "Так", "Ні", "Закрити"}},
		{"vi", {"OK", "Hủy", "Có", "Không", "Đóng"}},
		{"zh", {"确定", "取消", "是", "否", "关闭"}},
		{"zh-Hant", {"確定", "取消", "是", "否", "關閉"}}
	};
	const size_t index = std::find(std::begin(names), std::end(names), name) - std::begin(names);
	if (index == std::size(names)) return name;
	for (const std::string& locale : locales) {
		std::string language = locale.substr(0, locale.find_first_of("-_"));
		if (language == "no" || language == "nn") language = "nb";
		else if (language == "in") language = "id"; // The codes that Java used to give Indonesian and Hebrew.
		else if (language == "iw") language = "he";
		else if (language == "zh" && locale.find("Hans") == std::string::npos) {
			for (const char* traditional : {"Hant", "TW", "HK", "MO"}) if (locale.find(traditional) != std::string::npos) language = "zh-Hant";
		}
		for (const auto& translation : translations) if (language == translation.language) return translation.names[index];
	}
	return name;
}

// The buttons in the order that dialogs with fixed roles need: the default button, the one that cancels, and the others.
struct button_roles {
	const message_box_button* accept;
	const message_box_button* cancel; // Null if there is no other button. Otherwise the cancel button, or the last one if none has this role or if it is also the default button.
	std::vector<const message_box_button*> others;
	bool escape_is_cancel; // Whether the escape key and the button in cancel have the same result.
};
static button_roles find_roles(const std::vector<message_box_button>& buttons) {
	button_roles roles = {&buttons[0], nullptr, {}, false};
	for (const message_box_button& button : buttons) if (button.is_default) {
		roles.accept = &button;
		break;
	}
	const int cancel_result = message_box_cancel_result(buttons);
	for (const message_box_button& button : buttons) {
		if (&button == roles.accept || roles.escape_is_cancel) continue;
		roles.cancel = &button;
		roles.escape_is_cancel = button.id == cancel_result;
	}
	for (const message_box_button& button : buttons) if (&button != roles.accept && &button != roles.cancel) roles.others.push_back(&button);
	return roles;
}

// By default, zenity ends with 1 for a cancel button, the escape key, other buttons and some errors, so it is told to use codes that nothing else has.
const std::vector<std::pair<std::string, std::string>> g_zenity_environment = {{"ZENITY_OK", "10"}, {"ZENITY_CANCEL", "11"}, {"ZENITY_ESC", "12"}, {"ZENITY_EXTRA", "12"}};

// The option for the icon is --icon-name before zenity 3.90 and since 4.0.1, and --icon since 3.90.
std::vector<std::string> zenity_message_box_command(const std::string& title, const std::string& text, const std::vector<message_box_button>& buttons, unsigned int flags, const std::string& icon_option) {
	if (buttons.empty()) return {};
	const std::string type = flags & SDL_MESSAGEBOX_ERROR ? "error" : flags & SDL_MESSAGEBOX_WARNING ? "warning" : "info";
	button_roles roles = find_roles(buttons);
	std::vector<std::string> args = {"zenity"};
	// Script provided text is always joined to its option so that it can't be mistaken for another one.
	if (!roles.cancel) args.insert(args.end(), {"--" + type, "--ok-label=" + message_box_button_text(roles.accept->text, 0)}); // Zenity 3 has no shortcuts here.
	else {
		args.insert(args.end(), {"--question", icon_option + "=dialog-" + (type == "info" ? "information" : type), "--ok-label=" + message_box_button_text(roles.accept->text, '_'), "--cancel-label=" + message_box_button_text(roles.cancel->text, '_')});
		for (const message_box_button* button : roles.others) args.push_back("--extra-button=" + message_box_button_text(button->text, '_'));
	}
	args.insert(args.end(), {"--no-markup", "--title=" + title, "--text=" + text});
	return args;
}

bool zenity_message_box_result(int exit_code, std::string output, const std::vector<message_box_button>& buttons, int& result) {
	if (buttons.empty()) return false;
	button_roles roles = find_roles(buttons);
	if (exit_code == 10) result = roles.accept->id;
	else if (exit_code == 11 && roles.cancel) result = roles.cancel->id;
	else if (exit_code == 12) {
		result = message_box_cancel_result(buttons);
		if (output.empty()) return true; // The dialog was closed.
		if (output.back() == '\n') output.pop_back();
		for (const message_box_button* button : roles.others) if (message_box_button_text(button->text, '_') == output) {
			result = button->id;
			break;
		}
	} else return false;
	return true;
}

// Both programs expand backslash escapes in label text, and zenity also treats an underscore as the marker of an access key.
std::string escape_dialog_label(const std::string& text, bool escape_underscores) {
	std::string result;
	for (char c : text) {
		if (c == '\\' || (c == '_' && escape_underscores)) result += c;
		result += c;
	}
	return result;
}

// Qt shows a text as HTML if it looks like it, so such a text becomes HTML that looks like the original.
std::string escape_qt_text(const std::string& text) {
	if (text.find('<') == std::string::npos && text.find("&lt;") == std::string::npos) return text;
	std::string result = "<qt>";
	for (char c : text) {
		if (c == '<') result += "&lt;";
		else if (c == '>') result += "&gt;";
		else if (c == '&') result += "&amp;";
		else if (c == '\n') result += "<br>";
		else result += c;
	}
	return result + "</qt>";
}

// The dialogs of kdialog have at most three buttons, and with three, it doesn't tell the escape key from the third one. Anything else is a list to choose from.
static bool kdialog_needs_list(const std::vector<message_box_button>& buttons, const button_roles& roles) { return buttons.size() > 3 || (buttons.size() == 3 && !roles.escape_is_cancel); }

std::vector<std::string> kdialog_message_box_command(const std::string& title, const std::string& text, const std::vector<message_box_button>& buttons, unsigned int flags) {
	if (buttons.empty()) return {};
	button_roles roles = find_roles(buttons);
	const bool warning = flags & (SDL_MESSAGEBOX_ERROR | SDL_MESSAGEBOX_WARNING);
	const std::string content = escape_dialog_label(escape_qt_text(text), false);
	std::vector<std::string> args = {"kdialog", "--title=" + (title.empty() ? " " : title)}; // It shows its own name instead of an empty title.
	if (kdialog_needs_list(buttons, roles)) {
		args.insert(args.end(), {"--menu=" + content, "--default=" + message_box_button_text(roles.accept->text, 0), "--"});
		for (const message_box_button& button : buttons) {
			std::string name = message_box_button_text(button.text, 0);
			if (name.empty() || name[0] == '-') return {}; // Qt looks for its own options such as -stylesheet=file even after --.
			args.insert(args.end(), {std::to_string(button.id), name});
		}
	} else if (!roles.cancel) args.insert(args.end(), {(flags & SDL_MESSAGEBOX_ERROR ? "--error=" : flags & SDL_MESSAGEBOX_WARNING ? "--sorry=" : "--msgbox=") + content, "--ok-label=" + message_box_button_text(roles.accept->text, '&')});
	else {
		const message_box_button* second = roles.others.empty() ? roles.cancel : roles.others[0];
		args.insert(args.end(), {std::string(warning ? "--warningyesno" : "--yesno") + (roles.others.empty() ? "=" : "cancel=") + content, "--yes-label=" + message_box_button_text(roles.accept->text, '&'), "--no-label=" + message_box_button_text(second->text, '&')});
		if (!roles.others.empty()) args.push_back("--cancel-label=" + message_box_button_text(roles.cancel->text, '&'));
	}
	return args;
}

bool kdialog_message_box_result(int exit_code, const std::string& output, const std::vector<message_box_button>& buttons, int& result) {
	if (buttons.empty() || exit_code < 0 || exit_code > 2) return false;
	button_roles roles = find_roles(buttons);
	if (exit_code == 1 && !roles.cancel) return false;
	result = message_box_cancel_result(buttons);
	if (kdialog_needs_list(buttons, roles)) {
		const int id = std::atoi(output.c_str());
		for (const message_box_button& button : buttons) if (exit_code == 0 && button.id == id) result = id;
	} else if (exit_code == 0) result = roles.accept->id;
	else if (exit_code == 1 && roles.cancel) result = roles.others.empty() ? roles.cancel->id : roles.others[0]->id;
	return true;
}
