// Compatibility shims for prebuilt Windows dependencies (such as windev.zip's phonon.lib)
// compiled against a newer MSVC STL whose vectorized min/max_element helpers dropped the
// trailing bool parameter (__std_min_element_4i, __std_min_element_f_, etc.) when linking
// with an MSVC toolset whose libcpmt.lib still exports the 3-parameter forms.
// NVGT - NonVisual Gaming Toolkit (https://nvgt.dev)
// license: zlib

#ifdef _MSC_VER
extern "C" {
const void* __stdcall __std_min_element_1(const void*, const void*, bool) noexcept;
const void* __stdcall __std_min_element_2(const void*, const void*, bool) noexcept;
const void* __stdcall __std_min_element_4(const void*, const void*, bool) noexcept;
const void* __stdcall __std_min_element_8(const void*, const void*, bool) noexcept;
const void* __stdcall __std_min_element_f(const void*, const void*, bool) noexcept;
const void* __stdcall __std_min_element_d(const void*, const void*, bool) noexcept;

const void* __stdcall __std_max_element_1(const void*, const void*, bool) noexcept;
const void* __stdcall __std_max_element_2(const void*, const void*, bool) noexcept;
const void* __stdcall __std_max_element_4(const void*, const void*, bool) noexcept;
const void* __stdcall __std_max_element_8(const void*, const void*, bool) noexcept;
const void* __stdcall __std_max_element_f(const void*, const void*, bool) noexcept;
const void* __stdcall __std_max_element_d(const void*, const void*, bool) noexcept;

const void* __stdcall __std_min_element_1i(const void* a, const void* b) noexcept { return __std_min_element_1(a, b, true); }
const void* __stdcall __std_min_element_1u(const void* a, const void* b) noexcept { return __std_min_element_1(a, b, false); }
const void* __stdcall __std_min_element_2i(const void* a, const void* b) noexcept { return __std_min_element_2(a, b, true); }
const void* __stdcall __std_min_element_2u(const void* a, const void* b) noexcept { return __std_min_element_2(a, b, false); }
const void* __stdcall __std_min_element_4i(const void* a, const void* b) noexcept { return __std_min_element_4(a, b, true); }
const void* __stdcall __std_min_element_4u(const void* a, const void* b) noexcept { return __std_min_element_4(a, b, false); }
const void* __stdcall __std_min_element_8i(const void* a, const void* b) noexcept { return __std_min_element_8(a, b, true); }
const void* __stdcall __std_min_element_8u(const void* a, const void* b) noexcept { return __std_min_element_8(a, b, false); }
const void* __stdcall __std_min_element_f_(const void* a, const void* b) noexcept { return __std_min_element_f(a, b, false); }
const void* __stdcall __std_min_element_d_(const void* a, const void* b) noexcept { return __std_min_element_d(a, b, false); }

const void* __stdcall __std_max_element_1i(const void* a, const void* b) noexcept { return __std_max_element_1(a, b, true); }
const void* __stdcall __std_max_element_1u(const void* a, const void* b) noexcept { return __std_max_element_1(a, b, false); }
const void* __stdcall __std_max_element_2i(const void* a, const void* b) noexcept { return __std_max_element_2(a, b, true); }
const void* __stdcall __std_max_element_2u(const void* a, const void* b) noexcept { return __std_max_element_2(a, b, false); }
const void* __stdcall __std_max_element_4i(const void* a, const void* b) noexcept { return __std_max_element_4(a, b, true); }
const void* __stdcall __std_max_element_4u(const void* a, const void* b) noexcept { return __std_max_element_4(a, b, false); }
const void* __stdcall __std_max_element_8i(const void* a, const void* b) noexcept { return __std_max_element_8(a, b, true); }
const void* __stdcall __std_max_element_8u(const void* a, const void* b) noexcept { return __std_max_element_8(a, b, false); }
const void* __stdcall __std_max_element_f_(const void* a, const void* b) noexcept { return __std_max_element_f(a, b, false); }
const void* __stdcall __std_max_element_d_(const void* a, const void* b) noexcept { return __std_max_element_d(a, b, false); }
}
#endif
