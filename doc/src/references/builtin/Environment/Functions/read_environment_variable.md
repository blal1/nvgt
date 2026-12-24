# read_environment_variable
Reads the value of an environment variable.

`string read_environment_variable(const string&in variable, const string&in default_value = "");`

## Arguments:
* const string&in variable: the name of the environment variable to read.
* const string&in default_value = "": the value to return if the variable does not exist.

## Returns:
string: the value of the environment variable, or the default value if not found.

## Remarks:
Environment variables are name-value pairs maintained by the operating system that can be used to configure program behavior. Common examples include PATH, HOME, TEMP, and USERNAME.

On Windows, uppercase and lowercase letters are the same in the names of variables. On other systems, they are different.

The user can change these variables, so treat their values like any other input.

## Example:
```NVGT
void main() {
	// Get the user's home directory
	string home = read_environment_variable("USERPROFILE", read_environment_variable("HOME", ""));
	alert("Home Directory", home);

	// Get processor information with a default fallback
	string processor = read_environment_variable("PROCESSOR_IDENTIFIER", "Unknown processor");
	alert("Processor", processor);
}
```
