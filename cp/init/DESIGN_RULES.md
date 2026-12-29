# QUY TẮC THIẾT KẾ THƯ VIỆN CP (DESIGN RULES FOR AI)

> Tài liệu này quy định các nguyên tắc kiến trúc, đặt tên, quản lý `#include`, chuẩn C++ và tối ưu bundle cho thư viện `cp/`. Mọi chỉnh sửa hoặc bổ sung code (đặc biệt khi AI thực hiện) **phải** tuân thủ các quy tắc dưới đây.

---

## 1. Tổ chức thư mục & Đặt tên

### 1.1. Quy tắc thuần nhánh / thuần lá
- Mỗi thư mục chỉ được chứa **toàn thư mục con** HOẶC **toàn file `.hpp`**.
- **Không** để lẫn file code và thư mục con trong cùng một cấp.
- Ví dụ chuẩn:
  ```text
  cp/alg/math/
  ├── arith/              # Adapter / overload theo từng kiểu DS (khớp 1-1 ds/math/arith/)
  │   ├── bigint.hpp
  │   ├── float128.hpp
  │   ├── fraction.hpp
  │   ├── int128.hpp
  │   └── real.hpp
  ├── mod/                # Thuật toán modulo & overload modint (khớp ds/math/mod/)
  │   ├── modint.hpp
  │   └── ...
  ├── builtin/            # Chỉ chứa các hàm nền cho kiểu built-in
  │   ├── arith.hpp
  │   ├── root.hpp
  │   ├── exp_log.hpp
  │   ├── trig.hpp
  │   ├── classify.hpp
  │   └── utils.hpp
  └── tools/              # Công cụ / thuật toán số học độc lập
      ├── div_to_decimal.hpp
      ├── expr_eval.hpp
      └── parse_int.hpp
  ```

### 1.2. Nguyên tắc đặt tên
- Ngắn gọn, chuyên nghiệp, đồng bộ với cấu trúc hiện có (`arith`, `num`, `mod`, `poly`, `linalg`, `sieve`, `builtin`, `types`, `tools`).
- Tên file/thư mục phải phản ánh **đúng phạm vi** (ví dụ dùng `builtin/` thay vì `core/` nếu chỉ phục vụ kiểu cơ bản).
- Không chia vụn quá mức các wrapper ngắn 1–2 dòng (ví dụ `sin/cos/tan/log/exp` của `real` và `fraction` gom chung trong 1 file `types/<type>.hpp`).

---

## 2. Phân tầng kiến trúc (`ds` / `alg` / `traits`)

- **`cp/ds/` (Pure Data Structures)**:
  - Chỉ chứa `struct` / `class`, các alias kiểu, và helper `private` nội bộ phục vụ chính class đó.
  - **Không** đặt free function toán học bên ngoài class.
  - **Không** đặt `namespace traits { ... }` specialization ở cuối file DS.
  - Không tạo method dư thừa nếu biểu đạt được gọn gàng từ trạng thái nội bộ (ví dụ: không cần `bigint::is_zero()`, dùng `d.empty()` nội bộ và `sign() == 0` bên ngoài).
- **`cp/alg/` (Algorithms & Type Adapters)**:
  - Chứa toàn bộ free function, thuật toán và overload theo kiểu dữ liệu (`cp::alg::math::...`).
  - Có thể `#include` ngược lại `cp/ds/...` khi cần.
  - Code generic trong thư viện nên gọi tường minh `alg::math::fn(x)` (tránh phụ thuộc ADL ngầm giữa `cp::ds` và `cp::alg::math`).
- **`cp/traits/` (Forward-Declared Traits)**:
  - Dùng **forward declaration** để specialize trait (`is_int128_v`, `is_uint128_v`, `is_fraction_v`, `make_unsigned`) ngay trong `cp/traits/`.
  - **Tuyệt đối không** `#include` file DS nặng (như `int128.hpp`, `fraction.hpp`) vào trong file traits.
  - Các trait nhóm kiểu dùng chung (`is_int_like_v`, `is_signed_int_like_v`, `is_unsigned_int_like_v`, `is_float_like_v` và các concept tương ứng) đặt ở `cp/traits/num_traits.hpp`; các file `is_<type>.hpp` chỉ khai báo trait nhận diện riêng kiểu đó.
- **`namespace cp::internal`**:
  - Helper nội bộ chỉ dùng cho **một** class/DS duy nhất (ví dụ `default_max_den<Tp>` của `fraction`) đặt trong `cp::internal` ngay trong file đó.
  - **Không** viết lại các hàm đã có trong `cp::alg::math` (`uabs`, `abs`, `is_negative`, `negate`, `to_long_double`, `to_string`, `max_positive`) trong `cp::internal`. Code generic gọi thẳng `alg::math::fn(...)` để tận dụng các overload từ `builtin/` và `types/<type>.hpp` đã được người dùng include trước.

### Chiều phụ thuộc chuẩn (không tạo vòng lặp)
```text
alg/math/arith/<type>.hpp  ──►  ds/math/arith/<type>.hpp  ──►  alg/math/builtin/*
                                                           ──►  alg/math/tools/*
                                                           ──►  traits/*
alg/math/mod/modint.hpp     ──►  alg/math/mod/sqrt_mod.hpp
                            ──►  traits/is_modint.hpp
```

---

## 3. Tối ưu cho Bundler

- Bundler gộp nguyên file theo `#include` và **không** tự cắt bỏ code thừa (no tree-shaking).
- Tách rõ `builtin/` (kiểu built-in), `types/` (từng kiểu DS), và `tools/` (tiện ích độc lập) để bài dùng kiểu nào chỉ kéo đúng code của kiểu đó.
- Cô lập các phụ thuộc nặng: ví dụ `sqrt_mod.hpp` chỉ được `#include` trong `types/modint.hpp`, không được kéo vào `builtin/root.hpp`.
- Chỉ giữ lại các file thực sự có giá trị sử dụng; nếu một file cũ không còn dùng tới (như `float128_io.hpp`) thì xóa bỏ, còn hàm còn dùng (như `stoi128` / `to_string(__int128)`) thì gộp vào file `types/<type>.hpp` tương ứng.

---

## 4. Ràng buộc Template & Tính tự đủ

- Các hàm template trong `builtin/` **bắt buộc** ràng buộc bằng `requires std::is_arithmetic_v<std::remove_cvref_t<Tp>>` (hoặc `traits::is_integral<...>::value`) để không tranh chấp overload với `bigint`, `fraction`, `real`, `int128`, `float128`, `modint`.
- Mọi kiểu dữ liệu và thuật toán nền (`fraction`, `euclid`, `div_to_decimal`) phải hoạt động đúng với **toàn bộ** kiểu số nguyên:
  - `int`, `long long`, `unsigned long long`
  - `__int128`, `unsigned __int128`
  - `cp::ds::int128`, `cp::ds::uint128`
  - `cp::ds::bigint`
- Khi người dùng muốn phối hợp nhiều kiểu DS (ví dụ `fraction<bigint>`, `fraction<int128>` kèm `sqrt`), họ sẽ chủ động `#include` file DS / `types/<type>.hpp` tương ứng trước. Không ép `ds/math/arith/fraction.hpp` hay `types/fraction.hpp` kéo theo các header DS khác (để compiler báo lỗi rõ nếu thiếu include và giữ bundle nhỏ gọn).
- **Luôn dùng `if constexpr`** khi nhánh code chỉ hợp lệ với một nhóm kiểu (ví dụ không dùng toán tử `?:` với `max_positive<Tp>()` vì sẽ vẫn instantiate cho `bigint`).
- Với template có non-type parameter như `cp::ds::real<EPS>`, overload phải match đúng `template <auto EPS>` (không nhầm sang `typename Tp`).

---

## 5. Quy tắc `#include` sạch & chuẩn hóa

- **Không** `#include` các header không sử dụng.
- **Không** `#include` lặp lại header đã có sẵn gián tiếp qua các header được include trong cùng file (ví dụ `<type_traits>` đã có qua `traits/type_traits.hpp`).
- Luôn đảm bảo từng header `.hpp` có thể biên dịch **độc lập** (`g++ -std=c++23 -fsyntax-only`).
- Luôn có include guard dạng `CP_<PATH>_<FILE>`.

---

## 6. Tuân thủ chuẩn C++ (không bẻ theo bài toán)

- **Không** sửa hành vi thư viện chỉ để chiều theo một bài toán hay một test case cụ thể.
- Quy tắc làm tròn phải theo đúng chuẩn C++:
  - **Định dạng / xuất số thập phân** (`div_to_decimal`, `fraction::operator<<`, `to_decimal`): **`round half to even`** (IEEE 754 `FE_TONEAREST` — khớp `std::cout`, `std::printf`, `std::format`).
  - **Hàm làm tròn số học** (`alg::math::round`): **`round half away from zero`** (khớp `std::round`).

---

## 7. Quy ước viết hoa / viết thường & Định dạng file code

### 7.1. Bảng quy ước đặt tên (Naming Convention)

| Thành phần | Kiểu viết | Ví dụ đúng trong repo |
| :--- | :--- | :--- |
| **Thư mục / file `.hpp`** | `snake_case` (chữ thường) | `div_to_decimal.hpp`, `expr_eval.hpp`, `make_unsigned.hpp` |
| **Namespace** | `snake_case` (chữ thường, ngắn) | `cp`, `ds`, `alg`, `math`, `traits`, `internal` |
| **Class / struct** | `snake_case` (chữ thường, theo phong cách STL) | `bigint`, `fraction`, `real`, `int128`, `float128`, `base128` |
| **Hàm / method** | `snake_case` | `div_mod`, `to_decimal`, `limit_denominator`, `from_float` |
| **Biến thường / biến thành viên / tham số** | `snake_case` (tiếng Anh, chữ thường) | `num`, `den`, `max_den`, `int_part`, `sgn`, `d`, `pick_best` |
| **Hằng số `constexpr` trong class / namespace** | `snake_case` | `base`, `base_digits`, `is_fraction_v` |
| **Type alias nội bộ / công khai** | `snake_case` + hậu tố `_t` hoặc `_type` (không dùng 1 chữ hoa như `T`) | `value_type`, `base_t`, `uint_t`, `wide_t`, `make_unsigned_t` |
| **Trait variable** | `snake_case` + hậu tố `_v` | `is_bigint_v`, `is_fraction_v`, `is_int128_v`, `has_wider_type_v` |
| **Concept** | `snake_case` | `modint`, `bigint`, `fraction`, `real`, `int128`, `uint128` |
| **Template type parameter** | `PascalCase` (ngắn gọn) | `Tp`, `Int`, `UInt`, `Exp`, `T1`, `T2`, `U`, `N`, `D`, `F` |
| **Template non-type parameter** | `UPPER_SNAKE_CASE` | `EPS`, `MOD` (hoặc `bool Add` cho cờ bool) |
| **Include guard / Macro** | `UPPER_SNAKE_CASE` | `CP_DS_MATH_ARITH_FRACTION`, `CP_ALG_MATH_ARITH_BUILTIN_ARITH` |

> Lưu ý: Không dùng `camelCase` cho hàm/biến và không dùng `PascalCase` cho class/struct trong thư viện `cp/` để đồng bộ 100% với STL và toàn bộ repo hiện tại.

### 7.2. Cấu trúc chuẩn của một file header `.hpp`
1. **Standard library includes** (sắp xếp theo alphabet: `<algorithm>`, `<cmath>`, ...).
2. **Project includes** (đường dẫn tương đối, không trùng lặp, không thừa).
3. **Include guard** (`#ifndef CP_<PATH>_<FILE>` / `#define CP_<PATH>_<FILE>`).
4. **Namespace lồng tường minh** (`namespace cp { namespace ds { ... } }`), đóng có comment `// namespace ...`.
   - Helper nội bộ dùng chung giữa nhiều class/hàm đặt trong `namespace cp::internal`.
   - Bên trong `class`: thứ tự `public:` (`using` aliases → `static constexpr` → constructors → factory `static` → getters/casts → methods → operators → `friend` operators) → `private:` (static helpers → data members → private methods).
5. **Comment / tài liệu**:
   - Dùng Doxygen ngắn gọn (`/** @brief ... */`) tiếng Việt rõ nghĩa cho API công khai.
   - Không viết comment thừa lặp lại tên hàm.
6. **Định dạng**:
   - Thụt lề **4 spaces**, không dùng tab.
   - Dấu `{` mở cùng dòng với khai báo (`class`, `if`, `for`, hàm).
   - Ưu tiên `constexpr` / `noexcept` bất cứ khi nào hàm đủ điều kiện.
   - Đóng file bằng `#endif` ở cuối cùng (kết thúc bằng 1 dòng trống chuẩn).

---

## 8. Nguyên tắc làm việc & Phản biện

- Đánh giá khách quan, thẳng thắn; **không** chiều theo ý tưởng chưa tối ưu nếu có rủi ro kỹ thuật (thứ tự `#include`, two-phase lookup, phình bundle, trùng lặp code).
- Mọi thay đổi đều phải kiểm tra thực tế bằng compiler (`g++ -std=c++23`) và test case đại diện cho nhiều kiểu dữ liệu trước khi kết thúc.
