/* Tests nvgt_library.h from C without any sound or window. usage: test_c path_to_the_repository
 * AI-generated.
 */
#define _CRT_SECURE_NO_WARNINGS
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <nvgt_library.h>
#ifdef _WIN32
	#include <windows.h>
#else
	#include <pthread.h>
#endif

static int checks = 0, failures = 0;
static void check_at(int line, int success, const char* text) {
	checks++;
	if (success) return;
	failures++;
	printf("line %d: %s (last error %d: %s)\n", line, text, (int)nvgt_get_last_error(), nvgt_get_last_error_text());
}
#define CHECK(x) check_at(__LINE__, (x) != 0, #x)
#define OK(x) CHECK((x) == NVGT_OK)
#define FAILS(code, x) CHECK((x) == code && nvgt_get_last_error() == code && *nvgt_get_last_error_text())

static int log_count = 0;
static char log_text[4096];
static void NVGT_CALL on_log(void* user_data, int32_t level, const char* text) {
	(void)level;
	CHECK(user_data == &log_count);
	log_count++;
	strncpy(log_text, text, sizeof(log_text) - 1);
}
static int is_string(nvgt_value* v, const char* text) { /* Also clears it. */
	const int result = v->type == NVGT_TYPE_STRING && v->length == strlen(text) && !strcmp(v->as.string, text);
	nvgt_value_clear(v);
	return result;
}

static nvgt_engine* engine;
static nvgt_script* script;

static nvgt_result NVGT_CALL host_add(void* user_data, nvgt_value* a, size_t n, nvgt_value* result) {
	CHECK(user_data == &checks && n == 2);
	*result = nvgt_int(a[0].as.integer + a[1].as.integer);
	return NVGT_OK;
}
static nvgt_result NVGT_CALL host_fail(void* user_data, nvgt_value* a, size_t n, nvgt_value* result) {
	(void)user_data; (void)a; (void)n; (void)result;
	nvgt_set_error(NVGT_ERROR_TIMEOUT, "too late");
	return NVGT_ERROR_TIMEOUT;
}
static nvgt_result NVGT_CALL host_wrong(void* user_data, nvgt_value* a, size_t n, nvgt_value* result) {
	(void)user_data; (void)a; (void)n;
	*result = nvgt_string("not a number");
	return NVGT_OK;
}
static nvgt_result NVGT_CALL host_join(void* user_data, nvgt_value* a, size_t n, nvgt_value* result) { /* string join(const string&in, string&inout, int&out) */
	char text[256];
	(void)user_data; (void)n;
	CHECK(a[2].type == NVGT_TYPE_NULL);
	snprintf(text, sizeof(text), "%s+%s", a[0].as.string, a[1].as.string);
	nvgt_value_clear(&a[1]);
	nvgt_value_set_string(&a[1], "changed", SIZE_MAX);
	a[2] = nvgt_int(5);
	return nvgt_value_set_string(result, text, SIZE_MAX);
}
static nvgt_object* kept = NULL;
static nvgt_result NVGT_CALL host_object(void* user_data, nvgt_value* a, size_t n, nvgt_value* result) { /* Returns its argument and keeps a reference. */
	nvgt_value copy;
	(void)user_data; (void)n;
	if (a[0].type == NVGT_TYPE_NULL) return NVGT_OK;
	nvgt_value_copy(&copy, &a[0]);
	kept = copy.as.object;
	*result = nvgt_handle(kept);
	return NVGT_OK;
}
static nvgt_result NVGT_CALL host_nested(void* user_data, nvgt_value* a, size_t n, nvgt_value* result) { /* Calls the script again. */
	(void)user_data; (void)n; (void)result;
	CHECK(nvgt_engine_destroy(engine) == NVGT_ERROR_INVALID_STATE);
	CHECK(nvgt_script_release(script) == NVGT_ERROR_IN_USE);
	CHECK(nvgt_script_run(script, NULL, 0, NULL) == NVGT_ERROR_INVALID_STATE);
	return nvgt_script_call(script, a[0].as.string, NULL, 0, NULL);
}

static const char* code =
	"int counter = 3; const int fixed = 4; string text = \"abc\"; double ratio = 0.5; uint8 small = 1; thing@ shared_thing; thing whole;\n"
	"enum color { RED, GREEN = 5 }\n"
	"color paint = GREEN;\n"
	"class thing { int x = 1; private int secret = 2; string name; thing() {} thing(int x, const string&in name = \"default\") { this.x = x; this.name = name; }\n"
	" int twice() { return x * 2; } int get_y() property { return x + 1; } void set_y(int v) property { x = v - 1; } int get_only() property { return 7; } }\n"
	"class child : thing { int z = 9; }\n"
	"namespace space { int value = 11; int f(int a) { return a + value; } class inner { int v = 1; } }\n"
	"int add(int a, int b = fixed * 2) { return a + b; }\n"
	"string over(int x) { return \"int\"; } string over(double x) { return \"double\"; } string over(const string&in x) { return \"string\"; } string over(thing@ x) { return x is null ? \"null\" : \"thing\"; } string over(bool x) { return \"bool\"; }\n"
	"string twin(int x) { return \"\"; } string twin(int64 x) { return \"\"; }\n"
	"uint8 byte(uint8 x) { return x; } uint64 big(uint64 x) { return x; } float single(float x) { return x; } int64 negative(int64 x) { return -x; } color next(color c) { return c == RED ? GREEN : RED; }\n"
	"void outs(int&out a, string&out b, thing@&out c, double&inout d, string&inout e, thing&out f) { a = 6; b = \"out\"; @c = thing(8); d *= 2; e += \"!\"; f = thing(12); }\n"
	"void crash() { int z = 0; int y = 1 / z; }\n"
	"void thrower() { throw(\"my error\"); }\n"
	"void quit(int c) { exit(c); counter = -1; }\n"
	"void quit_now() { exit(33); }\n"
	"void quit_nested() { nested(\"quit_now\"); counter = -1; }\n"
	"void crash_nested() { nested(\"crash\"); }\n"
	"string host_tests() { string s = \"b\"; int o; string r = join(\"a\", s, o); return r + s + o + host::add(2, 3); }\n"
	"string host_error() { try { host_fail(); } catch { return get_exception_info() + get_last_error(); } return \"\"; }\n"
	"void host_wrong_test() { host_wrong(); }\n"
	"bool host_object_test() { sound@ s = sound(); return host_object(s) is s && host_object(null) is null; }\n"
	"void recurse() { recurse(); }\n"
	"array<int> numbers() { return {4, 5, 6}; }\n"
	"int sum(array<int>@ a) { int r = 0; for (uint i = 0; i < a.length(); i++) r += a[i]; return r; }\n"
	"thing@ make(int x) { return x < 0 ? null : thing(x); }\n"
	"int ticks_done = 0; void co(dictionary@ d) { for (int i = 0; i < 3; i++) { ticks_done++; yield(); } } void start_co() { create_coroutine(co, null); }\n"
	"void bad_co(dictionary@ d) { throw(\"lost\"); } void start_bad_co() { create_coroutine(bad_co, null); }\n"
	"void exit_co(dictionary@ d) { exit(12); } void start_exit_co() { create_coroutine(exit_co, null); }\n";

static void test_scripts(void) {
	nvgt_value v, r, args[6];
	nvgt_script* other = (nvgt_script*)1;
	nvgt_object* o, *o2;
	int32_t count, i;
	OK(nvgt_engine_register_function(engine, "int host::add(int a, int b)", host_add, &checks));
	OK(nvgt_engine_register_function(engine, "int host::add(int a, int b, int c)", host_add, &checks)); /* An overload. */
	OK(nvgt_engine_register_function(engine, "void host_fail()", host_fail, NULL));
	OK(nvgt_engine_register_function(engine, "int host_wrong()", host_wrong, NULL));
	OK(nvgt_engine_register_function(engine, "string join(const string&in a, string&inout b, int&out c)", host_join, NULL));
	OK(nvgt_engine_register_function(engine, "sound@ host_object(sound@ s)", host_object, NULL));
	OK(nvgt_engine_register_function(engine, "void nested(const string&in name)", host_nested, NULL));
	FAILS(NVGT_ERROR_ALREADY_EXISTS, nvgt_engine_register_function(engine, "void host_fail()", host_fail, NULL));
	FAILS(NVGT_ERROR_ALREADY_EXISTS, nvgt_engine_register_function(engine, "uint64 ticks(bool secure = false)", host_fail, NULL));
	FAILS(NVGT_ERROR_ALREADY_EXISTS, nvgt_engine_register_function(engine, "void dictionary()", host_fail, NULL));
	FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_engine_register_function(engine, "nonsense", host_fail, NULL));
	FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_engine_register_function(engine, "missing_type f()", host_fail, NULL));
	FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_engine_register_function(engine, "void f() {} void g()", host_fail, NULL));
	FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_engine_register_function(engine, "void out()", host_fail, NULL));
	FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_engine_register_function(engine, "void f()", NULL, NULL));

	FAILS(NVGT_ERROR_COMPILATION, nvgt_script_load_string(engine, "broken.nvgt", "int f() { return undefined_name; }", SIZE_MAX, &other));
	CHECK(other == NULL && strstr(nvgt_get_last_error_text(), "undefined_name") && strstr(nvgt_get_last_error_text(), "broken.nvgt"));
	FAILS(NVGT_ERROR_EXCEPTION, nvgt_script_load_string(engine, "a", "int zero = 0; int a = 1 / zero;", SIZE_MAX, &other));
	CHECK(strstr(nvgt_get_last_error_text(), "zero"));
	FAILS(NVGT_ERROR_EXITED, nvgt_script_load_string(engine, "a", "int f() { exit(4); return 1; } int a = f();", SIZE_MAX, &other));
	CHECK(nvgt_get_exit_code() == 4);
	FAILS(NVGT_ERROR_CANCELED, nvgt_script_load_string(engine, "a", "bool preglobals() { return false; }", SIZE_MAX, &other));
	FAILS(NVGT_ERROR_NOT_FOUND, nvgt_script_load_file(engine, "this file doesn't exist.nvgt", &other));
	FAILS(NVGT_ERROR_COMPILATION, nvgt_script_load_string(engine, "a", "#include \"missing.nvgt\"", SIZE_MAX, &other));
	FAILS(NVGT_ERROR_COMPILATION, nvgt_script_load_string(engine, "a", "#pragma plugin missing_plugin\nvoid f() {}", SIZE_MAX, &other));
	OK(nvgt_script_load_string(engine, "test.nvgt", code, SIZE_MAX, &script));

	/* Calls */
	args[0] = nvgt_int(1); args[1] = nvgt_int(2);
	OK(nvgt_script_call(script, "add", args, 2, &r)); CHECK(r.type == NVGT_TYPE_INT && r.as.integer == 3);
	OK(nvgt_script_call(script, "add", args, 1, &r)); CHECK(r.as.integer == 9);
	OK(nvgt_script_call(script, "int add(int, int)", args, 2, &r)); CHECK(r.as.integer == 3);
	OK(nvgt_script_call(script, "add", args, 2, NULL));
	OK(nvgt_script_call(script, "space::f", args, 1, &r)); CHECK(r.as.integer == 12);
	OK(nvgt_script_call(script, "int space::f(int)", args, 1, &r)); CHECK(r.as.integer == 12);
	FAILS(NVGT_ERROR_NOT_FOUND, nvgt_script_call(script, "missing", NULL, 0, &r)); CHECK(r.type == NVGT_TYPE_NULL);
	FAILS(NVGT_ERROR_NOT_FOUND, nvgt_script_call(script, "void add()", NULL, 0, &r));
	FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_script_call(script, "add", NULL, 0, &r));
	FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_script_call(script, "add", args, 3, &r));
	FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_script_call(script, "add", NULL, 1, &r));
	FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_script_call(script, NULL, NULL, 0, &r));
	args[0] = nvgt_string("x"); FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_script_call(script, "add", args, 2, &r));
	args[0] = nvgt_float(1.5); FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_script_call(script, "add", args, 2, &r));
	args[0] = nvgt_int(1LL << 40); FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_script_call(script, "add", args, 2, &r));
	args[0] = nvgt_null(); args[0].type = 99; FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_script_call(script, "add", args, 2, &r));
	args[0] = nvgt_int(1); OK(nvgt_script_call(script, "over", args, 1, &r)); CHECK(is_string(&r, "int"));
	args[0] = nvgt_float(1); OK(nvgt_script_call(script, "over", args, 1, &r)); CHECK(is_string(&r, "double"));
	args[0] = nvgt_string("1"); OK(nvgt_script_call(script, "over", args, 1, &r)); CHECK(is_string(&r, "string"));
	args[0] = nvgt_bool(1); OK(nvgt_script_call(script, "over", args, 1, &r)); CHECK(is_string(&r, "bool"));
	args[0] = nvgt_null(); OK(nvgt_script_call(script, "over", args, 1, &r)); CHECK(is_string(&r, "null"));
	args[0] = nvgt_int(1); FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_script_call(script, "twin", args, 1, &r));
	OK(nvgt_script_call(script, "string twin(int64)", args, 1, &r)); CHECK(is_string(&r, ""));
	args[0] = nvgt_uint(255); OK(nvgt_script_call(script, "byte", args, 1, &r)); CHECK(r.type == NVGT_TYPE_UINT && r.as.uinteger == 255);
	args[0] = nvgt_uint(256); FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_script_call(script, "byte", args, 1, &r));
	args[0] = nvgt_int(-1); FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_script_call(script, "byte", args, 1, &r));
	args[0] = nvgt_uint(UINT64_MAX); OK(nvgt_script_call(script, "big", args, 1, &r)); CHECK(r.as.uinteger == UINT64_MAX);
	args[0] = nvgt_float(0.25); OK(nvgt_script_call(script, "single", args, 1, &r)); CHECK(r.type == NVGT_TYPE_FLOAT && r.as.number == 0.25);
	args[0] = nvgt_float(1e300); FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_script_call(script, "single", args, 1, &r));
	args[0] = nvgt_int(INT64_MAX); OK(nvgt_script_call(script, "negative", args, 1, &r)); CHECK(r.as.integer == -INT64_MAX);
	args[0] = nvgt_int(0); OK(nvgt_script_call(script, "next", args, 1, &r)); CHECK(r.type == NVGT_TYPE_INT && r.as.integer == 5);
	for (i = 0; i < 6; i++) args[i] = nvgt_null();
	args[3] = nvgt_float(1.5); args[4] = nvgt_string("in");
	OK(nvgt_script_call(script, "outs", args, 6, NULL));
	CHECK(args[0].as.integer == 6 && args[3].as.number == 3);
	CHECK(is_string(&args[1], "out"));
	CHECK(is_string(&args[4], "in!"));
	CHECK(args[2].type == NVGT_TYPE_OBJECT && args[5].type == NVGT_TYPE_OBJECT);
	OK(nvgt_object_get(args[2].as.object, "x", &v)); CHECK(v.as.integer == 8);
	OK(nvgt_object_get(args[5].as.object, "x", &v)); CHECK(v.as.integer == 12);
	nvgt_value_clear(&args[2]); nvgt_value_clear(&args[5]);

	/* Errors, and the engine still works after them */
	FAILS(NVGT_ERROR_EXCEPTION, nvgt_script_call(script, "crash", NULL, 0, NULL));
	CHECK(strstr(nvgt_get_last_error_text(), "crash") != NULL);
	FAILS(NVGT_ERROR_EXCEPTION, nvgt_script_call(script, "thrower", NULL, 0, NULL));
	CHECK(strstr(nvgt_get_last_error_text(), "my error") != NULL);
	FAILS(NVGT_ERROR_EXCEPTION, nvgt_script_call(script, "crash_nested", NULL, 0, NULL));
	FAILS(NVGT_ERROR_EXCEPTION, nvgt_script_call(script, "recurse", NULL, 0, NULL));
	args[0] = nvgt_int(21);
	FAILS(NVGT_ERROR_EXITED, nvgt_script_call(script, "quit", args, 1, NULL)); CHECK(nvgt_get_exit_code() == 21);
	FAILS(NVGT_ERROR_EXITED, nvgt_script_call(script, "quit_nested", NULL, 0, NULL)); CHECK(nvgt_get_exit_code() == 33);
	OK(nvgt_script_get_global(script, "counter", &v)); CHECK(v.as.integer == 3);
	OK(nvgt_script_call(script, "host_tests", NULL, 0, &r)); CHECK(is_string(&r, "a+bchanged55"));
	OK(nvgt_script_call(script, "host_error", NULL, 0, &r)); CHECK(strstr(r.as.string, "too late") && strstr(r.as.string, "17")); nvgt_value_clear(&r);
	FAILS(NVGT_ERROR_EXCEPTION, nvgt_script_call(script, "host_wrong_test", NULL, 0, NULL));
	CHECK(strstr(nvgt_get_last_error_text(), "host_wrong") != NULL);

	/* Variables */
	OK(nvgt_script_get_global(script, "text", &v)); CHECK(is_string(&v, "abc"));
	v = nvgt_string("new"); OK(nvgt_script_set_global(script, "text", &v));
	OK(nvgt_script_get_global(script, "text", &v)); CHECK(is_string(&v, "new"));
	OK(nvgt_script_get_global(script, "space::value", &v)); CHECK(v.as.integer == 11);
	OK(nvgt_script_get_global(script, "paint", &v)); CHECK(v.as.integer == 5);
	OK(nvgt_script_get_global(script, "shared_thing", &v)); CHECK(v.type == NVGT_TYPE_NULL);
	v = nvgt_int(300); FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_script_set_global(script, "small", &v));
	v = nvgt_int(3); OK(nvgt_script_set_global(script, "ratio", &v));
	FAILS(NVGT_ERROR_ACCESS_DENIED, nvgt_script_set_global(script, "fixed", &v));
	FAILS(NVGT_ERROR_NOT_FOUND, nvgt_script_set_global(script, "missing", &v));
	FAILS(NVGT_ERROR_NOT_FOUND, nvgt_script_get_global(script, "missing", &v));
	OK(nvgt_engine_get_global(engine, "TIME_SYSTEM_RUNNING_MILLISECONDS", &v));
	FAILS(NVGT_ERROR_ACCESS_DENIED, nvgt_engine_set_global(engine, "SCRIPT_COMPILED", &v));
	OK(nvgt_engine_get_global(engine, "SCRIPT_COMPILED", &v)); CHECK(v.type == NVGT_TYPE_BOOL && !v.as.boolean);

	/* Objects */
	args[0] = nvgt_int(5);
	OK(nvgt_object_create(engine, script, "thing", args, 1, &o));
	OK(nvgt_object_call(o, "twice", NULL, 0, &r)); CHECK(r.as.integer == 10);
	OK(nvgt_object_get(o, "name", &v)); CHECK(is_string(&v, "default"));
	OK(nvgt_object_get(o, "y", &v)); CHECK(v.as.integer == 6);
	v = nvgt_int(21); OK(nvgt_object_set(o, "y", &v)); OK(nvgt_object_get(o, "x", &v)); CHECK(v.as.integer == 20);
	FAILS(NVGT_ERROR_ACCESS_DENIED, nvgt_object_get(o, "secret", &v));
	v = nvgt_int(1); FAILS(NVGT_ERROR_ACCESS_DENIED, nvgt_object_set(o, "only", &v));
	FAILS(NVGT_ERROR_NOT_FOUND, nvgt_object_get(o, "missing", &v));
	FAILS(NVGT_ERROR_NOT_FOUND, nvgt_object_call(o, "missing", NULL, 0, NULL));
	OK(nvgt_object_get_type(o, &v)); CHECK(is_string(&v, "thing"));
	v = nvgt_handle(o); OK(nvgt_script_set_global(script, "shared_thing", &v)); OK(nvgt_script_set_global(script, "whole", &v));
	OK(nvgt_script_call(script, "over", &v, 1, &r)); CHECK(is_string(&r, "thing"));
	OK(nvgt_object_create(engine, script, "child", NULL, 0, &o2));
	v = nvgt_handle(o2); OK(nvgt_script_call(script, "over", &v, 1, &r)); CHECK(is_string(&r, "thing"));
	OK(nvgt_object_get(o2, "z", &v)); CHECK(v.as.integer == 9);
	OK(nvgt_object_release(o2)); FAILS(NVGT_ERROR_INVALID_HANDLE, nvgt_object_release(o2));
	OK(nvgt_script_get_global(script, "shared_thing", &v)); OK(nvgt_object_get(v.as.object, "x", &r)); CHECK(r.as.integer == 20); nvgt_value_clear(&v);
	v = nvgt_null(); OK(nvgt_script_set_global(script, "shared_thing", &v)); FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_script_set_global(script, "whole", &v));
	OK(nvgt_object_release(o));
	OK(nvgt_object_create(engine, script, "space::inner", NULL, 0, &o)); OK(nvgt_object_release(o));
	FAILS(NVGT_ERROR_NOT_FOUND, nvgt_object_create(engine, script, "missing", NULL, 0, &o)); CHECK(o == NULL);
	FAILS(NVGT_ERROR_NOT_FOUND, nvgt_object_create(engine, NULL, "thing", NULL, 0, &o));
	args[0] = nvgt_int(-1); OK(nvgt_script_call(script, "make", args, 1, &r)); CHECK(r.type == NVGT_TYPE_NULL);
	OK(nvgt_script_call(script, "numbers", NULL, 0, &r)); CHECK(r.type == NVGT_TYPE_OBJECT);
	args[0] = nvgt_uint(1); OK(nvgt_object_call(r.as.object, "opIndex", args, 1, &v)); CHECK(v.as.integer == 5);
	args[0] = nvgt_uint(10); FAILS(NVGT_ERROR_EXCEPTION, nvgt_object_call(r.as.object, "opIndex", args, 1, &v));
	args[0] = r; OK(nvgt_script_call(script, "sum", args, 1, &v)); CHECK(v.as.integer == 15); nvgt_value_clear(&r);
	args[0] = nvgt_float(1); args[1] = nvgt_float(2); args[2] = nvgt_int(3);
	OK(nvgt_object_create(engine, NULL, "vector", args, 3, &o)); OK(nvgt_object_call(o, "length", NULL, 0, &r)); CHECK(fabs(r.as.number - sqrt(14)) < 0.001);
	OK(nvgt_object_get(o, "z", &v)); CHECK(v.as.number == 3); OK(nvgt_object_release(o));
	OK(nvgt_object_create(engine, NULL, "dictionary", NULL, 0, &o));
	args[0] = nvgt_string("k"); args[1] = nvgt_int(4); OK(nvgt_object_call(o, "set", args, 2, NULL));
	args[1] = nvgt_string("text"); OK(nvgt_object_call(o, "set", args, 2, NULL));
	OK(nvgt_object_call(o, "exists", args, 1, &r)); CHECK(r.as.boolean == 1); OK(nvgt_object_release(o));

	/* Functions of the engine, with a default argument */
	args[0] = nvgt_string("hello"); for (i = 0; i < 2; i++) { OK(nvgt_engine_call(engine, "string_base64_encode", args, 1, &r)); CHECK(r.length == 8 && !strncmp(r.as.string, "aGVsbG8", 7)); nvgt_value_clear(&r); }

	/* Statements */
	OK(nvgt_script_execute(script, "counter += 4; return counter * 2;", "int", &r)); CHECK(r.as.integer == 14);
	OK(nvgt_script_execute(script, "counter = 3;", NULL, NULL));
	FAILS(NVGT_ERROR_COMPILATION, nvgt_script_execute(script, "nonsense here;", NULL, NULL));
	FAILS(NVGT_ERROR_EXCEPTION, nvgt_script_execute(script, "crash();", NULL, NULL));

	/* Coroutines */
	OK(nvgt_script_call(script, "start_co", NULL, 0, NULL));
	for (count = 1, i = 0; count && i < 10; i++) OK(nvgt_engine_update(engine, &count));
	OK(nvgt_script_get_global(script, "ticks_done", &v)); CHECK(v.as.integer == 3 && count == 0);
	log_count = 0;
	OK(nvgt_script_call(script, "start_bad_co", NULL, 0, NULL)); OK(nvgt_engine_update(engine, NULL)); CHECK(log_count == 1 && strstr(log_text, "lost"));
	OK(nvgt_script_call(script, "start_exit_co", NULL, 0, NULL)); FAILS(NVGT_ERROR_EXITED, nvgt_engine_update(engine, NULL)); CHECK(nvgt_get_exit_code() == 12);

	/* A second script at the same time, that can be released */
	OK(nvgt_script_load_string(engine, "other.nvgt", "int counter = 100; class thing { int x = 77; }", SIZE_MAX, &other));
	OK(nvgt_script_get_global(other, "counter", &v)); CHECK(v.as.integer == 100);
	OK(nvgt_object_create(engine, other, "thing", NULL, 0, &o));
	OK(nvgt_script_release(other)); FAILS(NVGT_ERROR_INVALID_HANDLE, nvgt_script_get_global(other, "counter", &v));
	OK(nvgt_object_get(o, "x", &v)); CHECK(v.as.integer == 77); OK(nvgt_object_release(o));
	FAILS(NVGT_ERROR_INVALID_HANDLE, nvgt_script_call((nvgt_script*)engine, "add", NULL, 0, NULL));
	FAILS(NVGT_ERROR_INVALID_HANDLE, nvgt_script_call(NULL, "add", NULL, 0, NULL));
}

static void test_run(void) {
	nvgt_script* s;
	int32_t code_ = 0;
	const char* arguments[] = {"one", "two"};
	nvgt_value v;
	OK(nvgt_script_load_string(engine, "run.nvgt", "int n = 0; bool left = false; void co(dictionary@ d) { n += 10; yield(); n += 10; } int main() { create_coroutine(co, null); yield(); yield(); yield(); if (ARGS.length() == 3) n += ARGS[2].length(); return n; } void on_exit() { left = true; }", SIZE_MAX, &s));
	OK(nvgt_script_run(s, arguments, 2, &code_)); CHECK(code_ == 23);
	OK(nvgt_script_get_global(s, "left", &v)); CHECK(v.as.boolean == 1);
	OK(nvgt_script_run(s, NULL, 0, &code_)); CHECK(code_ == 43); /* Globals keep their values. */
	OK(nvgt_script_release(s));
	OK(nvgt_script_load_string(engine, "run.nvgt", "void main() { while (true) { wait(1); if (ticks() > 0) exit(7); } }", SIZE_MAX, &s));
	OK(nvgt_script_run(s, NULL, 0, &code_)); CHECK(code_ == 7);
	OK(nvgt_script_release(s));
	OK(nvgt_script_load_string(engine, "run.nvgt", "void main() { throw(\"main failed\"); }", SIZE_MAX, &s));
	FAILS(NVGT_ERROR_EXCEPTION, nvgt_script_run(s, NULL, 0, &code_)); CHECK(strstr(nvgt_get_last_error_text(), "main failed") != NULL);
	OK(nvgt_script_release(s));
	OK(nvgt_script_load_string(engine, "run.nvgt", "void f(dictionary@ d) { throw(\"thread failed\"); } void main() { thread t; t.start(f, null); for (int i = 0; i < 5000; i++) wait(1); }", SIZE_MAX, &s));
	FAILS(NVGT_ERROR_EXCEPTION, nvgt_script_run(s, NULL, 0, &code_));
	CHECK(strstr(nvgt_get_last_error_text(), "thread failed") != NULL);
	OK(nvgt_script_release(s));
	OK(nvgt_script_load_string(engine, "run.nvgt", "int x;", SIZE_MAX, &s));
	FAILS(NVGT_ERROR_NOT_FOUND, nvgt_script_run(s, NULL, 0, &code_));
	OK(nvgt_script_release(s));
}

static double loudness(const float* frames, uint64_t count, int channel) {
	double sum = 0;
	uint64_t i;
	for (i = 0; i < count; i++) sum += fabs(frames[i * 2 + channel]);
	return sum / (double)count;
}
static void test_audio(const char* root) {
	static float tone[44100], out[44100 * 2];
	nvgt_object* audio, *sound, *sound2, *mixer, *pack;
	nvgt_value v, r, args[2];
	uint64_t frames, position, length;
	int32_t playing;
	char path[1024];
	const float listener[3] = {0, 0, 0};
	FILE* f;
	void* data;
	size_t size;
	int i;
	for (i = 0; i < 44100; i++) tone[i] = (float)sin(i * 440 * 6.283185307 / 44100) * 0.5f;
	OK(nvgt_audio_create(engine, NVGT_AUDIO_NO_DEVICE, 44100, 2, &audio));
	OK(nvgt_audio_set_default(audio)); /* So that no sound device is opened by anything here. */
	FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_audio_create(engine, 1000, 0, 0, &sound));
	OK(nvgt_sound_create(engine, audio, &sound));
	FAILS(NVGT_ERROR_INVALID_STATE, nvgt_sound_play(sound, 0));
	FAILS(NVGT_ERROR_INVALID_STATE, nvgt_mixer_set_volume(sound, 1));
	OK(nvgt_sound_get_playing(sound, &playing)); CHECK(!playing);
	FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_sound_load_pcm(sound, tone, 5, NVGT_PCM_FLOAT32, 44100, 1));
	OK(nvgt_sound_load_pcm(sound, tone, sizeof(tone), NVGT_PCM_FLOAT32, 44100, 1));
	OK(nvgt_sound_play(sound, 0));
	OK(nvgt_sound_get_playing(sound, &playing)); CHECK(playing);
	OK(nvgt_audio_read(audio, out, 11025, &frames)); CHECK(frames == 11025 && loudness(out, frames, 0) > 0.1);
	OK(nvgt_sound_get_time(sound, &position, &length)); CHECK(length == 1000 && position >= 240 && position <= 300);
	OK(nvgt_mixer_set_position(sound, -5, 0, 0)); OK(nvgt_audio_set_listener(audio, 0, listener, NULL, NULL));
	OK(nvgt_audio_read(audio, out, 4096, NULL)); OK(nvgt_audio_read(audio, out, 4096, NULL)); CHECK(loudness(out, 4096, 0) > loudness(out, 4096, 1) * 1.5);
	OK(nvgt_mixer_set_position(sound, 5, 0, 0));
	OK(nvgt_audio_read(audio, out, 4096, NULL)); OK(nvgt_audio_read(audio, out, 4096, NULL)); CHECK(loudness(out, 4096, 1) > loudness(out, 4096, 0) * 1.5);
	OK(nvgt_sound_pause(sound)); OK(nvgt_audio_read(audio, out, 4096, NULL)); OK(nvgt_audio_read(audio, out, 4096, NULL)); CHECK(loudness(out, 4096, 1) < 0.0001);
	OK(nvgt_sound_seek(sound, 500)); OK(nvgt_sound_play(sound, 1));
	OK(nvgt_audio_read(audio, out, 44100, NULL)); OK(nvgt_sound_get_playing(sound, &playing)); CHECK(playing);
	OK(nvgt_mixer_create(engine, audio, &mixer));
	OK(nvgt_mixer_set_parent(sound, mixer)); OK(nvgt_mixer_set_parent(sound, mixer)); OK(nvgt_mixer_set_volume(mixer, 0));
	OK(nvgt_audio_read(audio, out, 4096, NULL)); OK(nvgt_audio_read(audio, out, 4096, NULL)); CHECK(loudness(out, 4096, 1) < 0.0001);
	FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_mixer_set_parent(mixer, sound)); FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_mixer_set_parent(mixer, mixer));
	OK(nvgt_mixer_set_parent(sound, NULL)); OK(nvgt_mixer_set_pan(sound, 0)); OK(nvgt_mixer_set_pitch(sound, 2));
	FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_mixer_set_volume(mixer, (float)HUGE_VAL));
	OK(nvgt_sound_stop(sound));
	FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_sound_play(mixer, 0)); FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_audio_read(sound, out, 1, NULL));

	/* Files, memory and packs */
	OK(nvgt_sound_create(engine, NULL, &sound2));
	FAILS(NVGT_ERROR_NOT_FOUND, nvgt_sound_load(sound2, "missing.ogg", NULL));
	snprintf(path, sizeof(path), "%s/test/data/audio/carpet_step1.ogg", root);
	OK(nvgt_sound_load(sound2, path, NULL)); OK(nvgt_sound_play(sound2, 0)); OK(nvgt_audio_read(audio, out, 4096, NULL)); CHECK(loudness(out, 4096, 0) > 0);
	OK(nvgt_sound_stream(sound2, path, NULL));
	f = fopen(path, "rb"); CHECK(f != NULL); if (!f) return;
	data = malloc(1 << 20); size = fread(data, 1, 1 << 20, f); fclose(f);
	OK(nvgt_sound_load_memory(sound2, data, size)); memset(data, 0, size); free(data);
	OK(nvgt_sound_play(sound2, 0)); OK(nvgt_audio_read(audio, out, 4096, NULL)); CHECK(loudness(out, 4096, 0) > 0);
	OK(nvgt_sound_get_time(sound2, NULL, &length)); CHECK(length > 50);
	CHECK(nvgt_sound_load_memory(sound2, "not a sound", 11) != NVGT_OK);
	OK(nvgt_pack_create(engine, "test_c.dat", "key", &pack));
	OK(nvgt_pack_add_file(pack, path, "step.ogg")); OK(nvgt_pack_add_memory(pack, "text", "a\0b", 3));
	CHECK(nvgt_pack_add_file(pack, "missing", "x") == NVGT_ERROR_NOT_FOUND);
	OK(nvgt_pack_close(pack)); FAILS(NVGT_ERROR_INVALID_STATE, nvgt_pack_close(pack)); OK(nvgt_object_release(pack));
	OK(nvgt_pack_open(engine, "test_c.dat", "key", &pack));
	OK(nvgt_pack_read(pack, "text", &v)); CHECK(v.length == 3 && !memcmp(v.as.string, "a\0b", 3)); nvgt_value_clear(&v);
	FAILS(NVGT_ERROR_NOT_FOUND, nvgt_pack_read(pack, "missing", &v));
	CHECK(nvgt_pack_add_memory(pack, "x", "x", 1) != NVGT_OK);
	OK(nvgt_sound_load(sound2, "step.ogg", pack)); OK(nvgt_sound_play(sound2, 0)); OK(nvgt_audio_read(audio, out, 4096, NULL)); CHECK(loudness(out, 4096, 0) > 0);
	FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_sound_load(sound2, "step.ogg", sound));
	OK(nvgt_object_release(pack));
	CHECK(nvgt_pack_open(engine, "missing.dat", NULL, &pack) == NVGT_ERROR_NOT_FOUND && !pack);
	CHECK(nvgt_pack_open(engine, "test_c.dat", "wrong", &pack) != NVGT_OK && !pack);
	remove("test_c.dat");

	/* The same objects in scripts */
	OK(nvgt_object_get(sound, "playing", &v)); CHECK(v.type == NVGT_TYPE_BOOL);
	args[0] = nvgt_float(0.5); OK(nvgt_object_set(sound, "volume", args)); OK(nvgt_object_get(sound, "volume", &v)); CHECK(fabs(v.as.number - 0.5) < 0.01);
	OK(nvgt_script_call(script, "host_object_test", NULL, 0, &r)); CHECK(r.as.boolean == 1);
	OK(nvgt_object_release(kept));
	OK(nvgt_object_release(sound2));
	/* The others are left for nvgt_engine_destroy. */
}

static nvgt_result thread_results[8];
static int thread_exit_code;
#ifdef _WIN32
static DWORD WINAPI other_thread(void* unused) {
#else
static void* other_thread(void* unused) {
#endif
	nvgt_value args[2], r;
	int i;
	(void)unused;
	args[0] = nvgt_int(1); args[1] = nvgt_int(2);
	for (i = 0; i < 1000; i++) if (nvgt_script_call(script, "add", args, 2, &r) != NVGT_OK || r.as.integer != 3) thread_results[0] = NVGT_ERROR_UNKNOWN;
	thread_results[1] = nvgt_script_call(script, "thrower", NULL, 0, NULL);
	args[0] = nvgt_int(55);
	thread_results[2] = nvgt_script_call(script, "quit", args, 1, NULL);
	thread_exit_code = nvgt_get_exit_code();
	thread_results[3] = nvgt_script_call(script, "host_tests", NULL, 0, &r);
	nvgt_value_clear(&r);
	thread_results[4] = nvgt_engine_destroy(engine);
	thread_results[5] = nvgt_script_run(script, NULL, 0, NULL);
	thread_results[6] = nvgt_script_call(script, "add", args, 1, &r); /* Default arguments have to be compiled. */
	return 0;
}
static void test_threads(void) {
#ifdef _WIN32
	HANDLE threads[4];
	int i;
	for (i = 0; i < 4; i++) threads[i] = CreateThread(NULL, 0, other_thread, NULL, 0, NULL);
	WaitForMultipleObjects(4, threads, TRUE, INFINITE);
	for (i = 0; i < 4; i++) CloseHandle(threads[i]);
#else
	pthread_t threads[4];
	int i;
	for (i = 0; i < 4; i++) pthread_create(&threads[i], NULL, other_thread, NULL);
	for (i = 0; i < 4; i++) pthread_join(threads[i], NULL);
#endif
	CHECK(thread_results[0] == NVGT_OK);
	CHECK(thread_results[1] == NVGT_ERROR_EXCEPTION);
	CHECK(thread_results[2] == NVGT_ERROR_EXITED && thread_exit_code == 55);
	CHECK(thread_results[3] == NVGT_OK);
	CHECK(thread_results[4] == NVGT_ERROR_INVALID_STATE && thread_results[5] == NVGT_ERROR_INVALID_STATE);
	CHECK(thread_results[6] == NVGT_OK);
}

int main(int argc, char** argv) {
	nvgt_options options = {sizeof(nvgt_options), 0, on_log, &log_count};
	struct { nvgt_options o; int newer; } newer;
	nvgt_engine* second;
	nvgt_value v, copy;
	int round;
	if (argc < 2) return 2;
	setvbuf(stdout, NULL, _IONBF, 0);
	CHECK(sizeof(nvgt_value) == 24 && nvgt_get_api_version() == NVGT_LIBRARY_API_VERSION && *nvgt_get_version());
	FAILS(NVGT_ERROR_INVALID_HANDLE, nvgt_engine_destroy(NULL));
	FAILS(NVGT_ERROR_INVALID_HANDLE, nvgt_script_load_string(NULL, "a", "", 0, &script));
	FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_engine_create(NULL, NULL));
	memset(&newer, 0, sizeof(newer)); newer.o.struct_size = sizeof(newer); newer.newer = 1;
	FAILS(NVGT_ERROR_NOT_SUPPORTED, nvgt_engine_create(&newer.o, &engine));
	OK(nvgt_value_set_string(&v, "text", SIZE_MAX)); OK(nvgt_value_copy(&copy, &v)); CHECK(copy.as.string != v.as.string); CHECK(is_string(&v, "text")); CHECK(is_string(&copy, "text"));
	for (round = 0; round < 2; round++) {
		OK(nvgt_engine_create(&options, &engine));
		FAILS(NVGT_ERROR_ALREADY_EXISTS, nvgt_engine_create(NULL, &second)); CHECK(!second);
		test_scripts();
		test_run();
		test_audio(argv[1]);
		test_threads();
		OK(nvgt_script_get_global(script, "whole", &v));
		OK(nvgt_engine_destroy(engine));
		nvgt_value_clear(&v); CHECK(v.type == NVGT_TYPE_NULL);
		FAILS(NVGT_ERROR_INVALID_HANDLE, nvgt_engine_destroy(engine));
		FAILS(NVGT_ERROR_INVALID_HANDLE, nvgt_script_call(script, "add", NULL, 0, NULL));
	}
	printf("%d checks, %d failed\n", checks, failures);
	return failures ? 1 : 0;
}
