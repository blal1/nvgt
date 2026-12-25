/* random_interface.h - object-oriented random number generator interface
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

#pragma once

#include <rnd.h>

#include <cstdint>
#include <memory>
#include <string>

// Type definitions

class CScriptArray;
class asIScriptObject;

class asIScriptFunction;
class asIScriptContext;

// Base interface for random number generators
class random_interface {
public:
	virtual ~random_interface() = default;
	virtual uint32_t next() = 0;
	virtual int64_t next64() {
		return static_cast<int64_t>(next());
	}
	virtual float nextf() = 0;
	virtual int32_t range(int32_t min, int32_t max) = 0;

	virtual int64_t range64(int64_t min, int64_t max) {
		return static_cast<int64_t>(range(static_cast<int32_t>(min), static_cast<int32_t>(max)));
	}
	
	virtual void seed(uint32_t s) = 0;
	virtual void seed64(uint64_t s) { seed(static_cast<uint32_t>(s)); }
	virtual std::string get_state() const = 0;
	virtual bool set_state(const std::string& state) = 0;
	virtual void add_ref() = 0;
	virtual void release() = 0;

	// Utility functions (with default implementations)
	virtual bool next_bool(int32_t percent = 50);
	virtual std::string next_character(const std::string& min, const std::string& max);
};

class script_random_wrapper;

// C++ RNG implementations
class random_pcg : public random_interface {
private:
	rnd_pcg_t gen;
	int32_t ref_count;

public:
	random_pcg();
	random_pcg(uint32_t s);
	uint32_t next() override;
	float nextf() override;
	int32_t range(int32_t min, int32_t max) override;
	void seed(uint32_t s) override;
	std::string get_state() const override;
	bool set_state(const std::string& state) override;
	void add_ref() override;
	void release() override;
};

class random_well : public random_interface {
private:
	rnd_well_t gen;
	int32_t ref_count;

public:
	random_well();
	random_well(uint32_t s);
	uint32_t next() override;
	float nextf() override;
	int32_t range(int32_t min, int32_t max) override;
	void seed(uint32_t s) override;
	std::string get_state() const override;
	bool set_state(const std::string& state) override;
	void add_ref() override;
	void release() override;
};

class random_gamerand : public random_interface {
private:
	rnd_gamerand_t gen;
	int32_t ref_count;

public:
	random_gamerand();
	random_gamerand(uint32_t s);
	uint32_t next() override;
	float nextf() override;
	int32_t range(int32_t min, int32_t max) override;
	void seed(uint32_t s) override;
	std::string get_state() const override;
	bool set_state(const std::string& state) override;
	void add_ref() override;
	void release() override;
};

class random_xorshift : public random_interface {
private:
	rnd_xorshift_t gen;
	int32_t ref_count;

public:
	random_xorshift();
	random_xorshift(uint64_t s);
	uint32_t next() override;
	int64_t next64() override;
	float nextf() override;
	int32_t range(int32_t min, int32_t max) override;
	int64_t range64(int64_t min, int64_t max) override;
	void seed(uint32_t s) override;
	void seed64(uint64_t s) override;
	std::string get_state() const override;
	bool set_state(const std::string& state) override;
	void add_ref() override;
	void release() override;
};

extern random_xorshift* g_random_xorshift;
extern random_interface* g_default_random;
void set_default_random(random_interface* rng);
void set_default_random_script(asIScriptObject* scriptObj);
random_interface* get_default_random();
random_interface* get_default_random_script();
void cleanup_default_random();
void init_default_random(random_interface* rng);

random_pcg* random_pcg_factory();
random_pcg* random_pcg_factory_seed(uint32_t seed);
random_well* random_well_factory();
random_well* random_well_factory_seed(uint32_t seed);
random_gamerand* random_gamerand_factory();
random_gamerand* random_gamerand_factory_seed(uint32_t seed);
random_xorshift* random_xorshift_factory();
random_xorshift* random_xorshift_factory_seed_uint(uint32_t seed);
random_xorshift* random_xorshift_factory_seed(uint64_t seed);

void* random_array_choice(CScriptArray* array, random_interface* rng);
void random_array_shuffle(CScriptArray* array, random_interface* rng);
void* random_script_array_choice(CScriptArray* array, asIScriptObject* scriptRng);
void random_script_array_shuffle(CScriptArray* array, asIScriptObject* scriptRng);

class asIScriptGeneric;
void random_array_choice_wrapper(asIScriptGeneric* gen);
void random_script_array_choice_wrapper(asIScriptGeneric* gen);
