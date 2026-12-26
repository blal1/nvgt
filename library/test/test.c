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
static int is_int(const nvgt_value* v, int64_t x) {
	return v->type == NVGT_TYPE_INT && v->as.integer == x;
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

/* Parameters of any type */
static nvgt_result NVGT_CALL host_any(void* user_data, nvgt_value* a, size_t n, nvgt_value* result) { /* string any_value(const ?&in, const ?&in = 7) */
	char text[256];
	nvgt_value type;
	size_t i, length = 0;
	(void)user_data;
	text[0] = 0;
	for (i = 0; i < n; i++) {
		CHECK(nvgt_get_argument_type(i, &type) == NVGT_OK);
		length += snprintf(text + length, sizeof(text) - length, "%s=", type.as.string);
		nvgt_value_clear(&type);
		if (a[i].type == NVGT_TYPE_BOOL) length += snprintf(text + length, sizeof(text) - length, "%s;", a[i].as.boolean ? "true" : "false");
		else if (a[i].type == NVGT_TYPE_INT) length += snprintf(text + length, sizeof(text) - length, "%lld;", (long long)a[i].as.integer);
		else if (a[i].type == NVGT_TYPE_UINT) length += snprintf(text + length, sizeof(text) - length, "u%llu;", (unsigned long long)a[i].as.uinteger);
		else if (a[i].type == NVGT_TYPE_FLOAT) length += snprintf(text + length, sizeof(text) - length, "%g;", a[i].as.number);
		else if (a[i].type == NVGT_TYPE_STRING) length += snprintf(text + length, sizeof(text) - length, "%s;", a[i].as.string);
		else if (a[i].type == NVGT_TYPE_OBJECT) {
			nvgt_value x;
			if (nvgt_object_get(a[i].as.object, "x", &x) == NVGT_OK) length += snprintf(text + length, sizeof(text) - length, "x%g;", x.type == NVGT_TYPE_FLOAT ? x.as.number : (double)x.as.integer);
			else length += snprintf(text + length, sizeof(text) - length, "object;");
		} else length += snprintf(text + length, sizeof(text) - length, "null;");
	}
	CHECK(nvgt_get_argument_type(n, &type) == NVGT_ERROR_INVALID_ARGUMENT);
	return nvgt_value_set_string(result, text, SIZE_MAX);
}
static nvgt_value stored; /* What the next function stores. */
static nvgt_result NVGT_CALL host_any_out(void* user_data, nvgt_value* a, size_t n, nvgt_value* result) { /* string any_out(?&out) */
	(void)user_data;
	CHECK(n == 1 && a[0].type == NVGT_TYPE_NULL);
	CHECK(nvgt_get_argument_type(0, result) == NVGT_OK);
	return nvgt_value_copy(&a[0], &stored);
}
static const char* any_code =
	"class thing { int x = 1; thing() {} thing(int x) { this.x = x; } }\n"
	"enum color { RED, GREEN = 5 }\n"
	"void function_to_pass() {}\n"
	"string numbers() { uint8 a = 200; float b = 0.5; const int64 c = -9000000000; return any_value(a, b) + any_value(c, true) + any_value(1 + 1, GREEN); }\n"
	"string strings() { string s = 'a'; return any_value(s, 'b' + s) + any_value(\"\"); }\n"
	"string objects() { thing@ nothing; thing t(4); vector v(3, 0, 0); return any_value(t, @t) + any_value(v, thing(6)) + any_value(null, @nothing); }\n"
	"string function_handle() { return any_value(@function_to_pass); }\n"
	"string many(int n) { string r; for (int i = 0; i < n; i++) r = any_value(thing(i), string(i)); return r; }\n"
	"string out_int8() { int8 x = 1; string t = any_out(x); return t + '=' + x; }\n"
	"string out_double() { double x = 1; string t = any_out(x); return t + '=' + x; }\n"
	"string out_bool() { bool x = false; string t = any_out(x); return t + '=' + x; }\n"
	"string out_color() { color x = RED; string t = any_out(x); return t + '=' + int(x); }\n"
	"string out_string() { string x = 'old'; string t = any_out(x); return t + '=' + x; }\n"
	"string out_handle() { thing@ x; string t = any_out(@x); return t + '=' + (x is null ? 'null' : string(x.x)); }\n"
	"string out_object() { thing x; string t = any_out(x); return t + '=' + x.x; }\n"
	"string out_vector() { vector x(1, 1, 1); string t = any_out(x); return t + '=' + x.x; }\n"
	"string out_nothing() { return any_out(void); }\n"
	"thing@ make(int x) { return thing(x); }\n"
	"dictionary d = {{'number', 5}, {'text', 'hello'}, {'thing', @thing(9)}, {'ratio', 1.5}};\n";
static int call_is(nvgt_script* s, const char* function, const char* expected) { /* Calls a function without arguments that returns a string. */
	nvgt_value r;
	if (nvgt_script_call(s, function, NULL, 0, &r) != NVGT_OK) return 0;
	if (r.type == NVGT_TYPE_STRING && strcmp(r.as.string, expected)) printf("%s returned %s\n", function, r.as.string);
	return is_string(&r, expected);
}
static void test_any(void) {
	nvgt_script* s;
	nvgt_value r, v, args[3];
	nvgt_object* o;
	int i;
	FAILS(NVGT_ERROR_INVALID_STATE, nvgt_get_argument_type(0, &v));
	OK(nvgt_engine_register_function(engine, "string any_value(const ?&in a, const ?&in b = 7)", host_any, NULL));
	OK(nvgt_engine_register_function(engine, "string any_out(?&out a)", host_any_out, NULL));
	OK(nvgt_engine_register_function(engine, "int spaced::any_value(int a = 1 > 0 ? 3 : 4, const?&in b = \"a?,?\")", host_add, NULL));
	FAILS(NVGT_ERROR_ALREADY_EXISTS, nvgt_engine_register_function(engine, "void any_out(?&out other)", host_any_out, NULL));
	FAILS(NVGT_ERROR_NOT_SUPPORTED, nvgt_engine_register_function(engine, "void f(?&inout a)", host_any, NULL));
	FAILS(NVGT_ERROR_NOT_SUPPORTED, nvgt_engine_register_function(engine, "void f(?& a)", host_any, NULL));
	FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_engine_register_function(engine, "void f(? a)", host_any, NULL));
	FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_engine_register_function(engine, "void f(array<?>@ a)", host_any, NULL));
	FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_engine_register_function(engine, "void f(?[]&in a)", host_any, NULL));
	FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_engine_register_function(engine, "void f(?@&in a)", host_any, NULL));
	FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_engine_register_function(engine, "?&in f()", host_any, NULL));
	OK(nvgt_script_load_string(engine, "any.nvgt", any_code, SIZE_MAX, &s)); /* Nothing of the above has broken the compiler. */
	CHECK(call_is(s, "numbers", "uint8=u200;float=0.5;int64=-9000000000;bool=true;int=2;color=5;"));
	CHECK(call_is(s, "strings", "string=a;string=ba;string=;int=7;"));
	OK(nvgt_script_call(s, "objects", NULL, 0, &r));
	CHECK(!strncmp(r.as.string, "thing=x4;thing@=x4;", 19) && strstr(r.as.string, "vector=x3;") && strstr(r.as.string, "x6;"));
	CHECK(strstr(r.as.string, "=null;") != NULL); nvgt_value_clear(&r);
	OK(nvgt_script_call(s, "function_handle", NULL, 0, &r)); CHECK(strstr(r.as.string, "=object;") != NULL); nvgt_value_clear(&r);
	args[0] = nvgt_int(1000); OK(nvgt_script_call(s, "many", args, 1, &r)); CHECK(is_string(&r, "thing=x999;string=999;"));

	stored = nvgt_int(-3);
	CHECK(call_is(s, "out_int8", "int8=-3")); CHECK(call_is(s, "out_double", "double=-3")); CHECK(call_is(s, "out_nothing", "void"));
	FAILS(NVGT_ERROR_EXCEPTION, nvgt_script_call(s, "out_string", NULL, 0, &r)); CHECK(strstr(nvgt_get_last_error_text(), "any_out") && strstr(nvgt_get_last_error_text(), "string"));
	stored = nvgt_int(1000); FAILS(NVGT_ERROR_EXCEPTION, nvgt_script_call(s, "out_int8", NULL, 0, &r));
	stored = nvgt_int(5); CHECK(call_is(s, "out_color", "color=5"));
	stored = nvgt_bool(1); CHECK(call_is(s, "out_bool", "bool=true"));
	stored = nvgt_string("new"); CHECK(call_is(s, "out_string", "string=new"));
	stored = nvgt_null(); CHECK(call_is(s, "out_int8", "int8=0")); CHECK(call_is(s, "out_string", "string=")); CHECK(call_is(s, "out_handle", "thing@=null"));
	args[0] = nvgt_int(8); OK(nvgt_script_call(s, "make", args, 1, &stored)); CHECK(call_is(s, "out_handle", "thing@=8")); CHECK(call_is(s, "out_object", "thing=8"));
	FAILS(NVGT_ERROR_EXCEPTION, nvgt_script_call(s, "out_vector", NULL, 0, &r));
	nvgt_value_clear(&stored);
	for (i = 0; i < 3; i++) args[i] = nvgt_float(2);
	OK(nvgt_object_create(engine, NULL, "vector", args, 3, &o));
	stored = nvgt_handle(o); CHECK(call_is(s, "out_vector", "vector=2"));

	/* The same in the other direction: the type of the argument tells what is wanted. */
	OK(nvgt_script_get_global(s, "d", &v));
	args[0] = nvgt_string("number"); args[1] = nvgt_int(0); OK(nvgt_object_call(v.as.object, "get", args, 2, &r)); CHECK(r.as.boolean == 1 && args[1].type == NVGT_TYPE_INT && args[1].as.integer == 5);
	args[1] = nvgt_float(0); OK(nvgt_object_call(v.as.object, "get", args, 2, &r)); CHECK(args[1].type == NVGT_TYPE_FLOAT && args[1].as.number == 5);
	args[0] = nvgt_string("ratio"); OK(nvgt_object_call(v.as.object, "get", args, 2, &r)); CHECK(args[1].as.number == 1.5);
	args[0] = nvgt_string("text"); args[1] = nvgt_string("not used"); OK(nvgt_object_call(v.as.object, "get", args, 2, &r)); CHECK(r.as.boolean == 1 && is_string(&args[1], "hello"));
	args[1] = nvgt_null(); FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_object_call(v.as.object, "bool get(const string&in, ?&out) const", args, 2, &r));
	args[0] = nvgt_int(1); OK(nvgt_script_call(s, "make", args, 1, &r));
	args[0] = nvgt_string("thing"); args[1] = nvgt_handle(r.as.object); OK(nvgt_object_call(v.as.object, "get", args, 2, NULL));
	CHECK(args[1].type == NVGT_TYPE_OBJECT && args[1].as.object != r.as.object);
	OK(nvgt_object_get(args[1].as.object, "x", args)); CHECK(args[0].as.integer == 9); nvgt_value_clear(&args[1]);
	OK(nvgt_object_get(r.as.object, "x", args)); CHECK(args[0].as.integer == 1); nvgt_value_clear(&r);
	nvgt_value_clear(&v);
	args[0] = nvgt_uint(3); OK(nvgt_engine_call(engine, "any_value", args, 1, &r)); CHECK(is_string(&r, "uint64=u3;int64=7;"));
	stored = nvgt_int(77); args[0] = nvgt_int(0); OK(nvgt_engine_call(engine, "any_out", args, 1, &r)); CHECK(is_string(&r, "int64") && args[0].as.integer == 77);
	stored = nvgt_handle(o); args[0] = nvgt_handle(o); OK(nvgt_engine_call(engine, "any_out", args, 1, &r)); CHECK(is_string(&r, "vector") && args[0].as.object != o); nvgt_value_clear(&args[0]);
	OK(nvgt_object_release(o));
	OK(nvgt_script_release(s));
}

/* Functions that return a reference */
static nvgt_result NVGT_CALL host_variable(void* user_data, nvgt_value* a, size_t n, nvgt_value* result) { /* user_data is the address of the variable. */
	(void)a; (void)n;
	*result = nvgt_handle(*(nvgt_object**)user_data);
	return NVGT_OK;
}
static nvgt_result NVGT_CALL host_int(void* user_data, nvgt_value* a, size_t n, nvgt_value* result) {
	(void)user_data; (void)a; (void)n;
	*result = nvgt_int(1);
	return NVGT_OK;
}
static nvgt_result NVGT_CALL host_temporary(void* user_data, nvgt_value* a, size_t n, nvgt_value* result) { /* string& temporary(int): a new variable that is released right away. */
	char text[64];
	nvgt_value v;
	nvgt_object* variable;
	(void)user_data; (void)n;
	snprintf(text, sizeof(text), "a temporary string, number %d", (int)a[0].as.integer);
	v = nvgt_string(text);
	CHECK(nvgt_variable_create(engine, "string", &v, &variable) == NVGT_OK);
	*result = nvgt_handle(variable);
	result->flags = NVGT_VALUE_OWNED;
	return NVGT_OK;
}
static nvgt_object* released = NULL;
static nvgt_result NVGT_CALL host_release(void* user_data, nvgt_value* a, size_t n, nvgt_value* result) {
	(void)user_data; (void)a; (void)n; (void)result;
	return nvgt_object_release(released);
}
static const char* reference_code =
	"int change() { score() += 5; score()++; score() = score() * 2; return score(); }\n"
	"string text() { name() += '!'; name().insert(name().length(), '?'); return name() + name().length(); }\n"
	"double move() { place().x = 4; place() += vector(1, 2, 0); return place().x + place().y; }\n"
	"string handle() { if (@current() !is null) return 'not null'; dictionary d; d['k'] = 3; @current() = @d; return string(int(current()['k'])); }\n"
	"void twice(int&inout x) { x *= 2; } int passed() { twice(score()); return score(); }\n"
	"int& forward() { return score(); } int forwarded() { forward() = 50; return score(); }\n"
	"string both(const string&in a, const string&in b) { return a + '|' + b; } string temporaries() { return both(temporary(1), temporary(2)); }\n"
	"void hold(string&inout s, string&out r) { release(); s += ' is still there'; r = s; } string released_early() { string r; hold(leaving(), r); return r; }\n"
	"void wrong_value() { not_a_variable(); } void wrong_type() { wrong_variable() = 1; } void missing() { released_variable() = 1; }\n"
	"int read_only() { return constant(); }\n";
static void test_references(void) {
	nvgt_script* s;
	nvgt_value v, r, args[1];
	nvgt_object* score, *name, *place, *current, *flag, *gone, *o;
	v = nvgt_int(10); OK(nvgt_variable_create(engine, "int", &v, &score));
	v = nvgt_string("start"); OK(nvgt_variable_create(engine, "string", &v, &name));
	OK(nvgt_variable_create(engine, "vector", NULL, &place));
	OK(nvgt_variable_create(engine, "dictionary@", NULL, &current));
	OK(nvgt_variable_create(engine, "bool", NULL, &flag));
	v = nvgt_string("this string"); OK(nvgt_variable_create(engine, "string", &v, &released));
	OK(nvgt_variable_create(engine, "int", NULL, &gone));
	FAILS(NVGT_ERROR_NOT_FOUND, nvgt_variable_create(engine, "missing", NULL, &o)); CHECK(!o);
	FAILS(NVGT_ERROR_NOT_FOUND, nvgt_variable_create(engine, "void", NULL, &o));
	FAILS(NVGT_ERROR_NOT_SUPPORTED, nvgt_variable_create(engine, "dictionary", NULL, &o)); CHECK(strstr(nvgt_get_last_error_text(), "dictionary@") != NULL);
	v = nvgt_int(300); FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_variable_create(engine, "uint8", &v, &o));

	OK(nvgt_engine_register_function(engine, "int& score()", host_variable, &score));
	OK(nvgt_engine_register_function(engine, "const int& constant()", host_variable, &score));
	OK(nvgt_engine_register_function(engine, "string &name()", host_variable, &name));
	OK(nvgt_engine_register_function(engine, "vector& place()", host_variable, &place));
	OK(nvgt_engine_register_function(engine, "dictionary@& current()", host_variable, &current));
	OK(nvgt_engine_register_function(engine, "string& leaving()", host_variable, &released));
	OK(nvgt_engine_register_function(engine, "void release()", host_release, NULL));
	OK(nvgt_engine_register_function(engine, "string& temporary(int n)", host_temporary, NULL));
	OK(nvgt_engine_register_function(engine, "int& not_a_variable()", host_int, NULL));
	OK(nvgt_engine_register_function(engine, "int& wrong_variable()", host_variable, &flag));
	OK(nvgt_engine_register_function(engine, "int& released_variable()", host_variable, &gone));
	FAILS(NVGT_ERROR_NOT_SUPPORTED, nvgt_engine_register_function(engine, "dictionary& f()", host_variable, &current)); CHECK(strstr(nvgt_get_last_error_text(), "dictionary@") != NULL);
	FAILS(NVGT_ERROR_NOT_SUPPORTED, nvgt_engine_register_function(engine, "sound& f()", host_variable, &current));
	OK(nvgt_script_load_string(engine, "references.nvgt", reference_code, SIZE_MAX, &s));

	OK(nvgt_script_call(s, "change", NULL, 0, &r)); CHECK(r.as.integer == 32);
	OK(nvgt_variable_get(score, &v)); CHECK(v.type == NVGT_TYPE_INT && v.as.integer == 32);
	v = nvgt_int(7); OK(nvgt_variable_set(score, &v));
	OK(nvgt_script_call(s, "read_only", NULL, 0, &r)); CHECK(r.as.integer == 7);
	OK(nvgt_script_call(s, "passed", NULL, 0, &r)); CHECK(r.as.integer == 14);
	OK(nvgt_script_call(s, "forwarded", NULL, 0, &r)); CHECK(r.as.integer == 50);
	OK(nvgt_script_call(s, "forward", NULL, 0, &r)); CHECK(r.as.integer == 50);
	OK(nvgt_engine_call(engine, "score", NULL, 0, &r)); CHECK(r.as.integer == 50);
	v = nvgt_string("no number"); FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_variable_set(score, &v));
	CHECK(call_is(s, "text", "start!?7"));
	OK(nvgt_variable_get(name, &v)); CHECK(is_string(&v, "start!?"));
	OK(nvgt_script_call(s, "move", NULL, 0, &r)); CHECK(r.as.number == 7);
	OK(nvgt_variable_get(place, &v)); OK(nvgt_object_get(v.as.object, "x", &r)); CHECK(r.as.number == 5); nvgt_value_clear(&v);
	OK(nvgt_variable_get(current, &v)); CHECK(v.type == NVGT_TYPE_NULL);
	CHECK(call_is(s, "handle", "3"));
	OK(nvgt_variable_get(current, &v)); args[0] = nvgt_string("k"); OK(nvgt_object_call(v.as.object, "exists", args, 1, &r)); CHECK(r.as.boolean == 1); nvgt_value_clear(&v);
	CHECK(call_is(s, "temporaries", "a temporary string, number 1|a temporary string, number 2"));
	CHECK(call_is(s, "released_early", "this string is still there"));
	FAILS(NVGT_ERROR_INVALID_HANDLE, nvgt_variable_get(released, &v));

	FAILS(NVGT_ERROR_EXCEPTION, nvgt_script_call(s, "wrong_value", NULL, 0, NULL)); CHECK(strstr(nvgt_get_last_error_text(), "nvgt_variable_create") != NULL);
	FAILS(NVGT_ERROR_EXCEPTION, nvgt_script_call(s, "wrong_type", NULL, 0, NULL)); CHECK(strstr(nvgt_get_last_error_text(), "bool") != NULL);
	OK(nvgt_object_release(gone)); FAILS(NVGT_ERROR_EXCEPTION, nvgt_script_call(s, "missing", NULL, 0, NULL));

	/* A variable isn't an object, but can be copied and released like one. */
	args[0] = nvgt_handle(score); FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_script_call(script, "over", args, 1, &r));
	FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_object_get_type(score, &v));
	OK(nvgt_script_get_global(script, "whole", &v)); FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_variable_get(v.as.object, &r)); nvgt_value_clear(&v);
	OK(nvgt_value_copy(&v, &args[0])); OK(nvgt_object_release(score)); FAILS(NVGT_ERROR_INVALID_HANDLE, nvgt_variable_get(score, &r));
	OK(nvgt_variable_get(v.as.object, &r)); CHECK(r.as.integer == 50); nvgt_value_clear(&v);
	OK(nvgt_script_release(s));
	/* The others are left for nvgt_engine_destroy. */
}

/* Scripts with app_iterate */
static nvgt_script* app;
static int app_calls = 0;
static nvgt_result NVGT_CALL host_during_app(void* user_data, nvgt_value* a, size_t n, nvgt_value* result) {
	(void)user_data; (void)a; (void)n; (void)result;
	app_calls++;
	CHECK(nvgt_script_iterate(app, NULL, NULL) == NVGT_ERROR_INVALID_STATE);
	CHECK(nvgt_script_stop(app, NULL) == NVGT_ERROR_INVALID_STATE);
	CHECK(nvgt_script_start(app, NULL, 0, NULL, NULL) == NVGT_ERROR_INVALID_STATE);
	CHECK(nvgt_script_run(app, NULL, 0, NULL) == NVGT_ERROR_INVALID_STATE);
	CHECK(nvgt_script_release(app) == NVGT_ERROR_IN_USE);
	CHECK(nvgt_engine_destroy(engine) == NVGT_ERROR_INVALID_STATE);
	return nvgt_script_call(app, "note", NULL, 0, NULL);
}
static const char* app_code =
	"string trace; bool mode = APP_CALLBACK_MODE; int frames = 0; int end_at = 3; int end_how = 0; int note_count = 0; int in_quit = 0;\n"
	"void note() { note_count++; }\n"
	"void co(dictionary@ d) { while (true) { trace += 'c'; yield(); } }\n"
	"void bad_co(dictionary@ d) { yield(); throw('co failed'); }\n"
	"void bad_thread(dictionary@ d) { throw('thread failed'); }\n"
	"app_result app_init() { trace += 'i' + ARGS.length(); create_coroutine(co, null); during(); if (end_how == 1) return APP_SUCCESS; if (end_how == 2) return APP_FAILURE; if (end_how == 3) throw('init failed'); return APP_CONTINUE; }\n"
	"app_result app_iterate() { trace += 'f'; frames++; during(); if (frames < end_at) return APP_CONTINUE;\n"
	" if (end_how == 4) return APP_FAILURE; if (end_how == 5) exit(21); if (end_how == 6) throw('iterate failed'); if (end_how == 7) { create_coroutine(bad_co, null); end_at = 1000; return APP_CONTINUE; } if (end_how == 8) { create_coroutine(exit_co, null); end_at = 1000; return APP_CONTINUE; }\n"
	" if (end_how == 9) { thread t; t.start(bad_thread, null); wait(5000); return APP_CONTINUE; } return APP_SUCCESS; }\n"
	"void exit_co(dictionary@ d) { exit(22); }\n"
	"app_result app_event(uint32 type) { if (type == 256) { trace += 'q'; return APP_SUCCESS; } return APP_CONTINUE; }\n"
	"void app_quit(app_result r) { trace += 'e' + int(r); if (in_quit == 1) throw('quit failed'); if (in_quit == 2) exit(30); }\n"
	"void on_exit() { trace += 'x'; }\n"
	"string reset(int how, int quit) { string t = trace; trace = ''; frames = 0; end_at = 3; end_how = how; in_quit = quit; return t; }\n"
	"void send_quit() { SDL_QUIT }\n"
	"void leave() { exit(40); } void start_bad() { thread t; t.start(bad_thread, null); wait(5000); }\n";
static void reset_app(int how, int quit) {
	nvgt_value args[2], r;
	args[0] = nvgt_int(how); args[1] = nvgt_int(quit);
	OK(nvgt_script_call(app, "reset", args, 2, &r)); nvgt_value_clear(&r);
}
static int drive_app(int how, int quit, nvgt_result expected, int expected_code, const char* trace) { /* Runs it from this loop. */
	int32_t running = 1, code_ = -99;
	nvgt_value v;
	nvgt_result result;
	int count = 0, success;
	reset_app(how, quit);
	result = nvgt_script_start(app, NULL, 0, &running, &code_);
	while (result == NVGT_OK && running && count++ < 100) result = nvgt_script_iterate(app, &running, &code_);
	nvgt_script_get_global(app, "trace", &v);
	success = result == expected && !running && code_ == expected_code && !strcmp(v.as.string, trace);
	if (!success) printf("way %d: result %d, code %d, trace %s\n", how, (int)result, (int)code_, v.as.string);
	nvgt_value_clear(&v);
	CHECK(nvgt_script_iterate(app, &running, &code_) == NVGT_ERROR_INVALID_STATE);
	return success;
}
static void test_callbacks(void) {
	nvgt_script* s, *other;
	nvgt_value v;
	int32_t running, code_;
	int i;
	const char* arguments[] = {"one"};
	char* text, *place;
	OK(nvgt_engine_register_function(engine, "void during()", host_during_app, NULL));
	text = (char*)malloc(strlen(app_code) + 1); strcpy(text, app_code);
	place = strstr(text, "SDL_QUIT"); memcpy(place, "note(); ", 8);
	OK(nvgt_script_load_string(engine, "app.nvgt", text, SIZE_MAX, &app)); free(text);
	OK(nvgt_script_get_global(app, "mode", &v)); CHECK(v.as.boolean == 1);
	OK(nvgt_script_get_global(script, "counter", &v));
	FAILS(NVGT_ERROR_INVALID_STATE, nvgt_script_iterate(app, NULL, NULL)); FAILS(NVGT_ERROR_INVALID_STATE, nvgt_script_stop(app, NULL));
	FAILS(NVGT_ERROR_NOT_FOUND, nvgt_script_start(script, NULL, 0, NULL, NULL));
	FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_script_start(app, NULL, 1, NULL, NULL));

	CHECK(drive_app(0, 0, NVGT_OK, 0, "i1cfcfcfe1x"));
	CHECK(drive_app(1, 0, NVGT_OK, 0, "i1e1x"));
	CHECK(drive_app(2, 0, NVGT_OK, 1, "i1e2x"));
	CHECK(drive_app(3, 0, NVGT_ERROR_EXCEPTION, -1, "i1e2x"));
	CHECK(drive_app(4, 0, NVGT_OK, 1, "i1cfcfcfe2x"));
	CHECK(drive_app(5, 0, NVGT_OK, 21, "i1cfcfcfe2x"));
	CHECK(drive_app(6, 0, NVGT_ERROR_EXCEPTION, -1, "i1cfcfcfe2x"));
	CHECK(drive_app(8, 0, NVGT_OK, 22, "i1cfcfcfce2x"));
	CHECK(drive_app(9, 0, NVGT_ERROR_EXCEPTION, -1, "i1cfcfcfe2x"));
	CHECK(drive_app(0, 1, NVGT_ERROR_EXCEPTION, -1, "i1cfcfcfe1x"));
	CHECK(drive_app(0, 2, NVGT_OK, 30, "i1cfcfcfe1x"));

	/* With nvgt_script_run */
	reset_app(0, 0); OK(nvgt_script_run(app, arguments, 1, &code_)); CHECK(code_ == 0);
	OK(nvgt_script_get_global(app, "trace", &v)); CHECK(is_string(&v, "i2cfcfcfe1x"));
	reset_app(5, 0); OK(nvgt_script_run(app, NULL, 0, &code_)); CHECK(code_ == 21);
	reset_app(7, 0); FAILS(NVGT_ERROR_EXCEPTION, nvgt_script_run(app, NULL, 0, &code_)); CHECK(code_ == -1 && strstr(nvgt_get_last_error_text(), "co failed"));
	OK(nvgt_engine_update(engine, &running)); CHECK(running == 0); /* No coroutine is left. */
	OK(nvgt_script_call(app, "note", NULL, 0, NULL));

	/* What the program can do between iterations */
	reset_app(0, 0); OK(nvgt_script_start(app, NULL, 0, &running, NULL)); CHECK(running == 1);
	OK(nvgt_script_iterate(app, &running, NULL)); CHECK(running == 1);
	FAILS(NVGT_ERROR_INVALID_STATE, nvgt_engine_update(engine, NULL));
	FAILS(NVGT_ERROR_IN_USE, nvgt_script_release(app));
	FAILS(NVGT_ERROR_INVALID_STATE, nvgt_script_run(app, NULL, 0, NULL)); FAILS(NVGT_ERROR_INVALID_STATE, nvgt_script_start(app, NULL, 0, NULL, NULL));
	OK(nvgt_script_load_string(engine, "main.nvgt", "bool mode = APP_CALLBACK_MODE; bool now() { return APP_CALLBACK_MODE; } int main() { return 5; } bool app_iterate() { return false; }", SIZE_MAX, &other));
	OK(nvgt_script_get_global(other, "mode", &v)); CHECK(v.as.boolean == 0);
	OK(nvgt_script_call(other, "now", NULL, 0, &v)); CHECK(v.as.boolean == 1);
	FAILS(NVGT_ERROR_INVALID_STATE, nvgt_script_run(other, NULL, 0, NULL)); FAILS(NVGT_ERROR_INVALID_STATE, nvgt_script_iterate(other, NULL, NULL));
	FAILS(NVGT_ERROR_EXITED, nvgt_script_call(app, "leave", NULL, 0, NULL)); CHECK(nvgt_get_exit_code() == 40); /* Only ends the call. */
	OK(nvgt_script_iterate(app, &running, NULL)); CHECK(running == 1);
	OK(nvgt_script_stop(app, &code_)); CHECK(code_ == 0);
	OK(nvgt_script_get_global(app, "trace", &v)); CHECK(is_string(&v, "i1cffe1x")); /* exit() has ended the coroutine. */
	FAILS(NVGT_ERROR_INVALID_STATE, nvgt_script_stop(app, NULL));
	reset_app(0, 0); OK(nvgt_script_start(app, NULL, 0, NULL, NULL));
	CHECK(nvgt_script_call(app, "start_bad", NULL, 0, NULL) != NVGT_OK);
	FAILS(NVGT_ERROR_EXCEPTION, nvgt_script_iterate(app, &running, &code_)); CHECK(!running && code_ == -1 && strstr(nvgt_get_last_error_text(), "thread failed"));

	/* main() is preferred, unless an option says otherwise. */
	OK(nvgt_script_run(other, NULL, 0, &code_)); CHECK(code_ == 5);
	OK(nvgt_script_start(other, NULL, 0, &running, &code_)); CHECK(running == 1);
	OK(nvgt_script_iterate(other, &running, &code_)); CHECK(running == 0 && code_ == 0);
	OK(nvgt_engine_set_option(engine, "app.callback_mode", "true"));
	OK(nvgt_script_run(other, NULL, 0, &code_)); CHECK(code_ == 0);
	OK(nvgt_engine_set_option(engine, "app.callback_mode", "false"));
	OK(nvgt_script_run(other, NULL, 0, &code_)); CHECK(code_ == 5);
	FAILS(NVGT_ERROR_NOT_FOUND, nvgt_script_run(app, NULL, 0, &code_));
	OK(nvgt_script_release(other));

	/* The rate, for which nvgt_script_run waits but nvgt_script_iterate doesn't */
	OK(nvgt_script_load_string(engine, "rate.nvgt", "int n = 0; uint64 begin; uint64 time; void app_init() { n = 0; begin = ticks(); } bool app_iterate() { time = ticks() - begin; return ++n < 11; } void rate(const string&in x) { sdl_set_hint(\"SDL_MAIN_CALLBACK_RATE\", x); }", SIZE_MAX, &s));
	v = nvgt_string("50"); OK(nvgt_script_call(s, "rate", &v, 1, NULL));
	OK(nvgt_engine_set_option(engine, "app.callback_mode", "true")); OK(nvgt_script_run(s, NULL, 0, NULL));
	OK(nvgt_script_get_global(s, "time", &v)); CHECK(v.as.uinteger >= 150);
	OK(nvgt_script_start(s, NULL, 0, &running, NULL)); for (i = 0; running; i++) OK(nvgt_script_iterate(s, &running, NULL)); CHECK(i == 11);
	OK(nvgt_script_get_global(s, "time", &v)); CHECK(v.as.uinteger < 150);
	v = nvgt_string("0"); OK(nvgt_script_call(s, "rate", &v, 1, NULL));
	OK(nvgt_script_release(s));
	CHECK(app_calls > 0);
	reset_app(0, 0); OK(nvgt_script_start(app, NULL, 0, NULL, NULL)); /* Is still running when the engine is destroyed. */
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

static nvgt_result thread_results[9];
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
	for (i = 0; i < 500; i++) if (nvgt_script_call(script, "add", args, 1, &r) != NVGT_OK) thread_results[8] = NVGT_ERROR_UNKNOWN; /* While other threads compile as well. */
	return 0;
}
static void compile_beside_threads(void) {
	nvgt_script* s;
	int i, failed = 0;
	for (i = 0; i < 200; i++) {
		if (nvgt_script_load_string(engine, "beside.nvgt", "void a() {} int b() { a(); return 1; } int c() { a(); return b(); }", SIZE_MAX, &s) != NVGT_OK || nvgt_script_release(s) != NVGT_OK) failed++;
	}
	CHECK(!failed);
}
static void test_threads(void) {
#ifdef _WIN32
	HANDLE threads[4];
	int i;
	for (i = 0; i < 4; i++) threads[i] = CreateThread(NULL, 0, other_thread, NULL, 0, NULL);
	compile_beside_threads();
	WaitForMultipleObjects(4, threads, TRUE, INFINITE);
	for (i = 0; i < 4; i++) CloseHandle(threads[i]);
#else
	pthread_t threads[4];
	int i;
	for (i = 0; i < 4; i++) pthread_create(&threads[i], NULL, other_thread, NULL);
	compile_beside_threads();
	for (i = 0; i < 4; i++) pthread_join(threads[i], NULL);
#endif
	CHECK(thread_results[0] == NVGT_OK);
	CHECK(thread_results[1] == NVGT_ERROR_EXCEPTION);
	CHECK(thread_results[2] == NVGT_ERROR_EXITED && thread_exit_code == 55);
	CHECK(thread_results[3] == NVGT_OK);
	CHECK(thread_results[4] == NVGT_ERROR_INVALID_STATE && thread_results[5] == NVGT_ERROR_INVALID_STATE);
	CHECK(thread_results[6] == NVGT_OK && thread_results[8] == NVGT_OK);
}

static nvgt_script* loaded[2]; /* What the next function compares its caller with. */
static nvgt_result NVGT_CALL host_who(void* user_data, nvgt_value* a, size_t n, nvgt_value* result) { /* int who(): 0 or 1 for a script in loaded, 2 for another one, -1 for none. */
	nvgt_script* caller = (nvgt_script*)1;
	const nvgt_result r = nvgt_get_calling_script(&caller);
	if (r != NVGT_OK) {
		CHECK(r == NVGT_ERROR_NOT_FOUND && !caller);
		*result = nvgt_int(-1);
	} else *result = nvgt_int(caller == loaded[0] ? 0 : caller == loaded[1] ? 1 : 2);
	FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_get_calling_script(NULL));
	return NVGT_OK;
}
static nvgt_result NVGT_CALL host_ask_other(void* user_data, nvgt_value* a, size_t n, nvgt_value* result) { /* int ask_other(): calls the other script, which calls who(). */
	nvgt_script* caller;
	OK(nvgt_get_calling_script(&caller));
	return nvgt_script_call(loaded[caller == loaded[0]], "ask", NULL, 0, result);
}
static nvgt_result NVGT_CALL host_release_caller(void* user_data, nvgt_value* a, size_t n, nvgt_value* result) { /* int release_caller(): must fail, also while the script is still being loaded. */
	nvgt_script* caller;
	OK(nvgt_get_calling_script(&caller));
	*result = nvgt_int(nvgt_script_release(caller));
	return NVGT_OK;
}
static void test_calling_script(void) {
	static const char* code = "int early = who(); int released = release_caller(); int ask() { return who(); } int given(int x = who()) { return x; } int other() { return ask_other(); } int both() { return other() * 10 + who(); } int from_async() { async<int> a(ask); return a.value; }"
		"int direct() { async<int> a(who); return a.value; } bool less(const int&in a, const int&in b) { order = who(); return a < b; } int order = 9; int sorted() { array<int> a = {2, 1}; a.sort(less); return order; }";
	nvgt_script* failed = (nvgt_script*)1;
	nvgt_value v;
	int i;
	loaded[0] = loaded[1] = NULL;
	OK(nvgt_engine_register_function(engine, "int who()", host_who, NULL));
	OK(nvgt_engine_register_function(engine, "int ask_other()", host_ask_other, NULL));
	OK(nvgt_engine_register_function(engine, "int release_caller()", host_release_caller, NULL));
	for (i = 0; i < 2; i++) {
		OK(nvgt_script_load_string(engine, "caller", code, SIZE_MAX, &loaded[i]));
		OK(nvgt_script_get_global(loaded[i], "early", &v)); CHECK(is_int(&v, i)); /* The handle was already stored. */
		OK(nvgt_script_get_global(loaded[i], "released", &v)); CHECK(is_int(&v, NVGT_ERROR_IN_USE));
	}
	for (i = 0; i < 2; i++) {
		OK(nvgt_script_call(loaded[i], "ask", NULL, 0, &v)); CHECK(is_int(&v, i));
		OK(nvgt_script_call(loaded[i], "given", NULL, 0, &v)); CHECK(is_int(&v, i)); /* The default argument belongs to the script too. */
		OK(nvgt_script_call(loaded[i], "other", NULL, 0, &v)); CHECK(is_int(&v, 1 - i));
		OK(nvgt_script_call(loaded[i], "both", NULL, 0, &v)); CHECK(is_int(&v, (1 - i) * 10 + i));
		OK(nvgt_script_call(loaded[i], "from_async", NULL, 0, &v)); CHECK(is_int(&v, i));
		OK(nvgt_script_call(loaded[i], "direct", NULL, 0, &v)); CHECK(is_int(&v, -1));
		OK(nvgt_script_call(loaded[i], "sorted", NULL, 0, &v)); CHECK(is_int(&v, i));
		OK(nvgt_script_execute(loaded[i], "return who();", "int", &v)); CHECK(is_int(&v, i));
	}
	OK(nvgt_engine_call(engine, "who", NULL, 0, &v)); CHECK(is_int(&v, -1));
	for (i = 0; i < 2; i++) OK(nvgt_script_release(loaded[i]));
	for (i = 0; i < 2; i++) OK(nvgt_script_load_string(engine, "caller", "shared int common() { return who(); } int ask() { return common(); }", SIZE_MAX, &loaded[i]));
	OK(nvgt_script_call(loaded[1], "ask", NULL, 0, &v)); CHECK(is_int(&v, 0)); /* As the documentation says. */
	FAILS(NVGT_ERROR_INVALID_STATE, nvgt_get_calling_script(&failed)); CHECK(!failed);
	failed = (nvgt_script*)1;
	FAILS(NVGT_ERROR_EXCEPTION, nvgt_script_load_string(engine, "a", "int a = who(); int zero = 0; int b = 1 / zero;", SIZE_MAX, &failed)); CHECK(!failed);
	for (i = 0; i < 2; i++) OK(nvgt_script_release(loaded[i]));
}
static nvgt_result load_code(const char* code) {
	nvgt_script* s;
	const nvgt_result r = nvgt_script_load_string(engine, "limited", code, SIZE_MAX, &s);
	if (r == NVGT_OK) OK(nvgt_script_release(s));
	else CHECK(!s);
	return r;
}
static nvgt_result NVGT_CALL host_secret(void* user_data, nvgt_value* a, size_t n, nvgt_value* result) {
	*result = nvgt_int(77);
	return NVGT_OK;
}
static void test_permissions(const char* root) {
	/* Each of these is possible without permissions, which proves that they are the reason why it fails. */
	static const char* refused[] = {"int f() { return secret(); }", "int a = secret();", "bool f() { return file_exists(\"a\"); }", "void f() { file x; }", "class c { file@ x; } bool f() { c d; return d.x.open(\"a\", \"rb\"); }", "void f() { array<file@> a; }", "funcdef int g(); g@ f() { return secret; }",
		"class c { int x = secret(); }", "string f() { return read_environment_variable(\"PATH\"); }", "void f(int a = secret()) {} void g() { f(); }", "script_module@ f() { return script_get_module(\"a\"); }", "#pragma config test.option = 1\nvoid f() {}", "#include \"size.nvgt\"\nvoid f() {}"};
	static const char* rules[] = {"group:core", "allowed"};
	static const char* everything[] = {"*", "-group:filesystem", "-secret"};
	static const char* unknown[] = {"group:core", "no_such_thing"};
	static const char* unsafe[] = {"script_module"};
	static const char* hole[] = {"*", NULL};
	const char* none = NULL;
	nvgt_script* limited;
	nvgt_script* before;
	nvgt_value v;
	size_t i;
	char path[1024];
	snprintf(path, sizeof(path), "%s/release/include", root);
	OK(nvgt_engine_add_include_directory(engine, path));
	OK(nvgt_engine_register_function(engine, "int secret()", host_secret, NULL));
	OK(nvgt_engine_register_function(engine, "int allowed()", host_secret, NULL));
	for (i = 0; i < sizeof(refused) / sizeof(*refused); i++) OK(load_code(refused[i]));
	OK(nvgt_script_load_string(engine, "before", "int f() { return secret(); }", SIZE_MAX, &before));
	OK(nvgt_engine_set_script_permissions(engine, rules, 2));
	for (i = 0; i < sizeof(refused) / sizeof(*refused); i++) {
		FAILS(NVGT_ERROR_ACCESS_DENIED, load_code(refused[i]));
		CHECK(*nvgt_get_last_error_text());
	}
	FAILS(NVGT_ERROR_ACCESS_DENIED, load_code("int f() { return secret(); }")); CHECK(strstr(nvgt_get_last_error_text(), "secret") != NULL);
	FAILS(NVGT_ERROR_COMPILATION, load_code("int f() { return undefined_name; }"));
	OK(nvgt_script_call(before, "f", NULL, 0, &v)); CHECK(is_int(&v, 77)); /* Not affected. */
	OK(nvgt_script_execute(before, "return secret();", "int", &v)); CHECK(is_int(&v, 77));
	OK(nvgt_script_load_string(engine, "limited", "int f() { string s = \"abc\"; return allowed() + s.length(); }", SIZE_MAX, &limited));
	OK(nvgt_script_call(limited, "f", NULL, 0, &v)); CHECK(is_int(&v, 80));
	OK(nvgt_script_execute(limited, "return allowed();", "int", &v)); CHECK(is_int(&v, 77));
	FAILS(NVGT_ERROR_ACCESS_DENIED, nvgt_script_execute(limited, "return secret();", "int", &v)); CHECK(strstr(nvgt_get_last_error_text(), "secret") != NULL);
	/* A mistake keeps what was set before. */
	FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_engine_set_script_permissions(engine, unknown, 2)); CHECK(strstr(nvgt_get_last_error_text(), "no_such_thing") != NULL);
	FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_engine_set_script_permissions(engine, unsafe, 1));
	FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_engine_set_script_permissions(engine, hole, 2));
	FAILS(NVGT_ERROR_INVALID_ARGUMENT, nvgt_engine_set_script_permissions(engine, NULL, 1));
	FAILS(NVGT_ERROR_ACCESS_DENIED, load_code("int f() { return secret(); }"));
	OK(load_code("int f() { return allowed(); }"));
	OK(nvgt_engine_set_script_permissions(engine, everything, 3));
	OK(load_code("int f() { timer t; return allowed() + random(1, 2); }"));
	FAILS(NVGT_ERROR_ACCESS_DENIED, load_code("int f() { return secret(); }"));
	FAILS(NVGT_ERROR_ACCESS_DENIED, load_code("bool f() { return file_exists(\"a\"); }"));
	OK(nvgt_engine_set_script_permissions(engine, &none, 0));
	OK(load_code("int f(int x) { return x * 2; }"));
	FAILS(NVGT_ERROR_ACCESS_DENIED, load_code("int f() { return allowed(); }"));
	OK(nvgt_engine_set_script_permissions(engine, NULL, 0));
	for (i = 0; i < sizeof(refused) / sizeof(*refused); i++) OK(load_code(refused[i]));
	FAILS(NVGT_ERROR_ACCESS_DENIED, nvgt_script_execute(limited, "return secret();", "int", &v)); /* Stays limited. */
	OK(nvgt_script_release(limited));
	OK(nvgt_script_release(before));
	OK(nvgt_engine_set_script_permissions(engine, rules, 1)); /* Must not remain for the next engine. */
	FAILS(NVGT_ERROR_ACCESS_DENIED, load_code("int f() { return allowed(); }"));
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
		test_any();
		test_references();
		test_audio(argv[1]);
		test_threads();
		test_callbacks();
		test_calling_script();
		test_permissions(argv[1]);
		OK(nvgt_script_get_global(script, "whole", &v));
		OK(nvgt_engine_destroy(engine));
		nvgt_value_clear(&v); CHECK(v.type == NVGT_TYPE_NULL);
		FAILS(NVGT_ERROR_INVALID_HANDLE, nvgt_engine_destroy(engine));
		FAILS(NVGT_ERROR_INVALID_HANDLE, nvgt_script_call(script, "add", NULL, 0, NULL));
	}
	printf("%d checks, %d failed\n", checks, failures);
	return failures ? 1 : 0;
}
