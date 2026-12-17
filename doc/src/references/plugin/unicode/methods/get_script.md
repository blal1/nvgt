# get_script
Returns the Unicode script of the first codepoint in a string.

`string string.get_script();`

## Return Value:
A four-letter ISO 15924 script code identifying the writing system of the character.

## Remarks:
Every Unicode character belongs to a script (writing system). This method returns the script as a four-letter code such as "Latn" (Latin), "Cyrl" (Cyrillic), "Grek" (Greek), "Arab" (Arabic), "Hans"/"Hant" (Chinese), "Jpan" (Japanese), etc.

Common script codes include:
* "Latn" - Latin (A-Z, a-z, and extended Latin)
* "Cyrl" - Cyrillic
* "Grek" - Greek
* "Arab" - Arabic
* "Hebr" - Hebrew
* "Deva" - Devanagari (Hindi, Sanskrit)
* "Zyyy" - Common (numbers, punctuation shared across scripts)
* "Zinh" - Inherited (combining marks that inherit the script of the base)

## Example:
```nvgt
#pragma plugin unicode
void main() {
	alert("A script", "A".get_script()); // "Latn"
	alert("Alpha script", "α".get_script()); // "Grek" (Greek alpha)
	alert("Cyrillic A", "А".get_script()); // "Cyrl"
	alert("Arabic Alef", "ا".get_script()); // "Arab"
	alert("Chinese", "中".get_script()); // CJK script code
	
	// Numbers and punctuation are "Common"
	alert("5 script", "5".get_script()); // "Zyyy" (Common)
	alert("! script", "!".get_script()); // "Zyyy" (Common)
}
```
