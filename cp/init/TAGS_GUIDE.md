# CẨM NANG SỬ DỤNG CÁC LỆNH TAG `[...]` TRONG COMMENT (CP RUNNER)

> Tài liệu hướng dẫn chi tiết cách sử dụng các thẻ lệnh (tags) đặt trong comment của mã nguồn C++ khi chạy với **Runner**. Các thẻ tag này giúp bạn tự động hóa việc test bài, so sánh đáp án, stress test, kiểm tra bài tương tác và gộp code (bundler).

---

## 📌 BẢNG TRA CỨU NHANH TẤT CẢ CÁC TAG

| Tag | Ý nghĩa / Chức năng | Ví dụ cú pháp |
| :--- | :--- | :--- |
| **`[IN]`** / **`[IN: <file>]`** | Khối dữ liệu đầu vào (inline hoặc đọc từ file `.in`) | `// [IN]` hoặc `// [IN: 1.in]` |
| **`[OUT]`** / **`[OUT: <file>]`** | Khối dữ liệu đầu ra kỳ vọng (inline hoặc đọc từ file `.out`) | `// [OUT]` hoặc `// [OUT: 1.out]` |
| **`[TESTS_DIR: <dir>]`** | Tự động quét và chạy toàn bộ test trong thư mục (flat hoặc subfolder) | `// [TESTS_DIR: tests]` |
| **`[-IN]` / `[-OUT]`** | **Tắt (skip)** test case đó, runner sẽ bỏ qua không chạy | `// [-IN]` hoặc `// [-IN: 1.in]` |
| **`[GEN: <file> [n]]`** | Chỉ định file sinh test ngẫu nhiên (chạy `n` test) | `// [GEN: gen.cpp 100]` |
| **`[BRUTE: <file>]`** | Chỉ định file giải trâu (chuẩn) để so sánh đáp án | `// [BRUTE: brute.cpp]` |
| **`[CHECKER: <file>]`** | Chỉ định file checker (cho bài nhiều nghiệm, đồ thị, float) | `// [CHECKER: checker.cpp]` |
| **`[INTERACTIVE: <file> [n]]`** | Chạy chế độ bài toán tương tác 2 chiều với Interactor | `// [INTERACTIVE: interactor.cpp]` |
| **`[JUDGE: <file> [n]]`** | Chạy chế độ Custom Judge tự quản lý sinh test & chấm | `// [JUDGE: my_judge.cpp 50]` |
| **`[MANUAL]`** | Chạy thủ công: nhập dữ liệu trực tiếp từ bàn phím | `// [MANUAL]` hoặc `// [MODE: MANUAL]` |
| **`[RUN-ONLY]`** | Chạy qua các test `[IN]` nhưng không so sánh với `[OUT]` | `// [RUN-ONLY]` |
| **`[EVALUATE]` / `[EVAL]`** | Chạy đánh giá thời gian / tài nguyên | `// [EVALUATE]` |
| **`[TL: <giây>]`** | Thiết lập Time Limit (mặc định 3.0 giây) | `// [TL: 2.0]` hoặc `// [TL: 1.5]` |
| **`[EPS: <sai số>]`** | Thiết lập sai số so sánh số thực float | `// [EPS: 1e-6]` hoặc `// [EPS: 1e-9]` |
| **`[SAVE]` / `[SAVE: <dir>]`** | Tự động lưu test bị lỗi (WA, TLE, RTE) ra thư mục | `// [SAVE]` hoặc `// [SAVE: "wa_tests"]` |
| **`[NO-SAVE]`** | Tắt tính năng lưu test bị lỗi | `// [NO-SAVE]` |
| **`[BUNDLE-ONLY]`** | Chỉ gộp file `submit/submit.cpp`, không chạy test | `// [BUNDLE-ONLY]` |
| **`[NO-BUNDLE]`** | Tắt tính năng tự động tạo bundle | `// [NO-BUNDLE]` |
| **`[UNBUNDLE]`** / **`[UNBUNDLE: <file>]`** | Tách code đã bundle về `#include "cp/..."`, xóa std includes và tự xóa tag | `// [UNBUNDLE]` hoặc `// [UNBUNDLE: out.cpp]` |
| **`[NO-DEBUG]`** | Không hiển thị output từ kênh `std::cerr` / `debug(...)` (hỗ trợ mọi mode) | `// [NO-DEBUG]` |
| **`[SHOW-LOG]`** / **`[SHOW-LOG: <n>]`** | Bật log `< judge:` / `> sol:` (cả khi chạy nhiều test), không số = in hết hoặc giới hạn `n` tokens | `// [SHOW-LOG]` hoặc `// [SHOW-LOG: 100]` |
| **`[NO-LOG]`** | Không hiển thị log tương tác / judge chi tiết khi test | `// [NO-LOG]` |
| **`[TOKENS: <n>]`** | Giới hạn số token tối đa khi in preview input/output/expected (mặc định 40) | `// [TOKENS: 50]` |
| **`[TOKEN-LEN: <len>]`** | Giới hạn độ dài ký tự tối đa của 1 token (mặc định 100) | `// [TOKEN-LEN: 80]` |
| **`[PREVIEW: <tokens> [len]]`** | Cú pháp gộp cấu hình số lượng token và độ dài token tối đa | `// [PREVIEW: 50 80]` |
| **`[DEBUG-TOKENS: <n>]`** | Giới hạn số token tối đa khi in debug (mặc định 80) | `// [DEBUG-TOKENS: 100]` |
| **`[SHOW-IN]` / `[SHOW-IN: <n>]`** | Hiển thị toàn bộ input (không số) hoặc giới hạn đúng `n` tokens | `// [SHOW-IN]` hoặc `// [SHOW-IN: 100]` |
| **`[SHOW-OUT]` / `[SHOW-OUT: <n>]`** | Hiển thị toàn bộ expected (không số) hoặc giới hạn đúng `n` tokens | `// [SHOW-OUT]` hoặc `// [SHOW-OUT: 100]` |
| **`[SHOW-ACTUAL]` / `[SHOW-ACTUAL: <n>]`** | Hiển thị toàn bộ actual output (không số) hoặc giới hạn đúng `n` tokens | `// [SHOW-ACTUAL]` hoặc `// [SHOW-ACTUAL: 100]` |
| **`[SHOW-DEBUG]` / `[SHOW-DEBUG: <n>]`** | Hiển thị toàn bộ debug output (không số) hoặc giới hạn đúng `n` tokens | `// [SHOW-DEBUG]` hoặc `// [SHOW-DEBUG: 200]` |
| **`[SHOW-DIFF]` / `[SHOW-DIFF: <radius>]`** | Hiển thị thông tin và ngữ cảnh quanh vị trí sai đầu tiên khi WA | `// [SHOW-DIFF]` hoặc `// [SHOW-DIFF: 5]` |
| **`[NO-DIFF]`** | Tắt tính năng hiển thị ngữ cảnh sai khác chi tiết | `// [NO-DIFF]` |
| **`[FILE-IN: "<tên>"]`** | Chuyển hướng stdin đọc từ file (freopen) | `// [FILE-IN: "input.txt"]` |
| **`[FILE-OUT: "<tên>"]`** | Chuyển hướng stdout ghi vào file | `// [FILE-OUT: "output.txt"]` |
| **`[-TAG]`** | Bất kỳ tag nào có dấu `-` đằng trước đều sẽ bị **vô hiệu hóa** | `// [-GEN: gen.cpp]`, `// [-TL: 1.0]` |

---

## 🎯 CHI TIẾT CÁCH SỬ DỤNG VÀ CODE MẪU

### 1. Test Case Cơ Bản (`[IN]` và `[OUT]`)

* Bạn có thể viết nhiều cặp `[IN]` và `[OUT]` trong cùng một file.
* Muốn tạm thời không chạy test case nào, chỉ cần đổi `[IN]` thành `[-IN]`.
* Khi test bị sai (WA/TLE), Runner sẽ tự động chèn test lỗi vào comment cuối file để bạn debug.

```cpp
#include <iostream>

// [IN]
// 3
// 1 2 3
// [OUT]
// 6

// [-IN] Test này sẽ bị bỏ qua không chạy
// 2
// 10 20
// [-OUT]
// 30

// [TL: 1.0] Giới hạn thời gian 1 giây

int main() {
    int n;
    if (!(std::cin >> n)) return 0;
    long long sum = 0;
    for (int i = 0; i < n; ++i) {
        long long x;
        std::cin >> x;
        sum += x;
    }
    std::cout << sum << "\n";
    return 0;
}
```

---

### 1.1. Đọc Test Từ File Rời (`[IN: file]` và `[OUT: file]`)

* Hỗ trợ đọc input / output từ file độc lập và kết hợp tự do (cross-matching):
  * `[IN: file.in]` kết hợp với `[OUT]` inline (viết trực tiếp trong comment).
  * `[IN]` inline kết hợp với `[OUT: file.out]`.
  * `[IN: file.in]` kết hợp với `[OUT: file.out]`.
* Tự động kiểm tra file tồn tại; nếu file không tồn tại sẽ báo lỗi đỏ trực quan ngay từ đầu.
* Khi chấm, tên file test được hiển thị rõ ràng trên từng dòng kết quả và phần diff.

```cpp
/*
[IN: custom.in]
[OUT]
6

[IN]
4
1 2 3 4
[OUT: custom.out]

[IN: 1.in]
[OUT: 1.out]
*/
```

---

### 1.2. Tự Động Quét Toàn Bộ Thư Mục Test (`[TESTS_DIR: folder]`)

* Tự động duyệt và ghép cặp toàn bộ test trong một thư mục chỉ với 1 dòng: `[TESTS_DIR: tests]`.
* **Hỗ trợ 2 kiểu cấu trúc phổ biến**:
  1. **Subfolder-per-test (Dạng đề thi HSG, Themis, Dmoj)**:
     `tests/test01/data.in` và `tests/test01/data.out` (hoặc `.ans`).
  2. **Flat files (Dạng Codeforces, CSES, HackerRank)**:
     `tests/1.in` và `tests/1.out` (hoặc `.ans`).
* **Sắp xếp tự nhiên (Natural Sorting)**: Test được sắp xếp theo đúng thứ tự số thực tế: `1, 2, ..., 9, 10, 11` (không bị đảo thứ tự chuỗi `1, 10, 2`).
* Có thể tùy biến đuôi file nếu cần: `[TESTS_DIR: tests (*.inp, *.out)]`.

```cpp
/*
[TESTS_DIR: tests]
*/
```

---

### 2. Stress Test & Chấm Với `[BRUTE]` (`[GEN]` và `[BRUTE]`)

* **`[BRUTE]` trên `[IN]` / `[TESTS_DIR]` (không cần `[GEN]`)**: Nếu test `[IN]` nào đã có sẵn `[OUT]`, Runner sẽ dùng `[OUT]` đó; còn test `[IN]` nào **chưa có `[OUT]`**, Runner sẽ tự chạy `brute.cpp` để lấy đáp án đối chiếu với solution (hỗ trợ cả `[CHECKER]`).
* **`[GEN]` + `[BRUTE]`**: Tự động sinh test ngẫu nhiên từ file `gen.cpp` và so khớp output của code hiện tại với file `brute.cpp`.
* Thêm số lượng test muốn chạy sau tên file: `[GEN: gen.cpp 200]`.

#### File chính (`sol.cpp`):
```cpp
#include <iostream>
#include <vector>
#include <algorithm>

// [GEN: gen.cpp 100]    Chạy 100 test ngẫu nhiên
// [BRUTE: brute.cpp]    So với code trâu
// [TL: 1.0]

int main() {
    int n;
    if (!(std::cin >> n)) return 0;
    std::vector<int> a(n);
    for (int i = 0; i < n; ++i) std::cin >> a[i];
    std::sort(a.begin(), a.end());
    std::cout << a.back() << "\n";
    return 0;
}
```

#### File sinh test (`gen.cpp`):
```cpp
#include <iostream>
#include <random>
#include <chrono>

int main() {
    std::mt19937_64 rng(std::chrono::steady_clock::now().time_since_epoch().count());
    int n = rng() % 10 + 1;
    std::cout << n << "\n";
    for (int i = 0; i < n; ++i) {
        std::cout << (rng() % 100 + 1) << (i + 1 == n ? "" : " ");
    }
    std::cout << "\n";
    return 0;
}
```

#### File giải trâu (`brute.cpp`):
```cpp
#include <iostream>

int main() {
    int n;
    if (!(std::cin >> n)) return 0;
    int mx = -1e9;
    for (int i = 0; i < n; ++i) {
        int x;
        std::cin >> x;
        if (x > mx) mx = x;
    }
    std::cout << mx << "\n";
    return 0;
}
```

---

### 3. Custom Checker / So Sánh Số Thực (`[CHECKER]`)

* Dùng cho bài toán **nhiều đáp án đúng** (Special Judge), bài đồ thị hoặc so sánh số thực với sai số `[EPS: ...]`.
* Không cần khai báo `argc, argv[]` — chỉ cần `using judge = cp::init::judge;` và đọc trực tiếp bằng `std::cin` (mặc định trỏ sẵn vào `out` của solution, có thể chuyển bằng `judge::use_in()`, `judge::use_out()`, `judge::use_ans()`, hoặc đọc trực tiếp qua `judge::in`, `judge::out`, `judge::ans`).
* Cấu hình mặc định nằm trong `cp/init/runner_modules/config.hpp` (`judge_auto_stdio`, `checker_default_stream`).

#### File bài làm (`sol.cpp`):
```cpp
#include <iostream>

// [IN]
// 5
// [OUT]
// 2.2360679775

// [CHECKER: checker.cpp]
// [EPS: 1e-6]

int main() {
    double n;
    std::cin >> n;
    // In căn bậc 2
    std::cout << __builtin_sqrt(n) << "\n";
    return 0;
}
```

#### File kiểm tra (`checker.cpp`):
```cpp
#include <iostream>
#include <string>
#include "cp/init/judge.hpp"

using judge = cp::init::judge;

int main() {
    // Mặc định std::cin đang trỏ vào output của solution (out)
    std::string user_tok, ans_tok;
    if (!(std::cin >> user_tok)) {
        judge::wa("Khong doc duoc output cua thi sinh!");
    }

    // Chuyển std::cin sang [OUT] / brute (hoặc đọc trực tiếp từ judge::ans)
    judge::use_ans();
    std::cin >> ans_tok;

    // Nếu cần đọc đề bài: judge::use_in(); hoặc dùng trực tiếp judge::in >> ...
    // So sánh sai số theo [EPS] (tự lấy từ tag [EPS] / config.hpp)
    judge::ensure(judge::equal_tokens(user_tok, ans_tok), "Sai so vuot qua EPS cho phep!");
    judge::ac();
}
```

---

### 4. Bài Toán Tương Tác (`[INTERACTIVE]`)

* Dùng cho các bài toán tương tác (Interactive Problems).
* Solution và Interactor sẽ kết nối trực tiếp với nhau qua đường ống 2 chiều (Pipes).
* Khi solution in câu hỏi `std::cout << ... << std::endl;`, Interactor sẽ đọc từ `std::cin` và trả lời lại qua `std::cout`.

#### File bài làm (`sol.cpp`):
```cpp
#include <iostream>
#include <string>

// [INTERACTIVE: interactor.cpp]
// [TL: 2.0]

int main() {
    int low = 1, high = 100;
    while (low <= high) {
        int mid = (low + high) / 2;
        std::cout << mid << std::endl; // Bắt buộc phải flush hoặc dùng std::endl

        std::string response;
        if (!(std::cin >> response)) break;

        if (response == "CORRECT") {
            break;
        } else if (response == "GREATER") {
            low = mid + 1;
        } else if (response == "LESS") {
            high = mid - 1;
        }
    }
    return 0;
}
```

#### File tương tác (`interactor.cpp`):
```cpp
#include <iostream>
#include <string>
#include <cstdlib>

int main() {
    int secret = 42; // Số bí mật cần đoán
    int queries = 0;
    const int max_queries = 10;

    int guess;
    while (std::cin >> guess) {
        ++queries;
        if (queries > max_queries) {
            std::cerr << "Qua so lan hoi cho phep!\n";
            return 1; // Báo WA
        }

        if (guess == secret) {
            std::cout << "CORRECT" << std::endl;
            return 0; // Báo AC
        } else if (guess < secret) {
            std::cout << "GREATER" << std::endl;
        } else {
            std::cout << "LESS" << std::endl;
        }
    }
    return 1;
}
```

---

### 5. Chế Độ Custom Judge Toàn Diện (`[JUDGE]`)

* File judge dùng `using judge = cp::init::judge;`, sinh test bằng **`std::cout`** (hoặc `judge::io << ...`), gọi **`judge::run()`** để chạy solution, rồi đọc output bằng **`std::cin`** (hoặc `judge::io >> ...`).
* **Tự động nối tiếp (Auto-pipe)**: Nếu gọi `judge::run()` lần tiếp theo mà không ghi input mới vào `std::cout` / `judge::io`, `judge` sẽ tự động lấy output của lần chạy trước làm input cho lần chạy mới (hoặc dùng `judge::pipe()` để đẩy thủ công rồi ghi thêm dữ liệu).
* **Đặc tính tự động**: Nếu solution bị **TLE** hoặc **RTE**, `judge::run()` sẽ **tự động exit ngay với mã lỗi tương ứng**, đồng thời lưu input/output gần nhất để Runner hiển thị và `[SAVE]` nếu lỗi.

#### File bài làm (`sol.cpp`):
```cpp
#include <iostream>

// [JUDGE: my_judge.cpp 50] Chạy 50 test case
// [TL: 1.0]

int main() {
    int a, b;
    if (std::cin >> a >> b) {
        std::cout << (a + b) << "\n";
    }
    return 0;
}
```

#### File Judge (`my_judge.cpp`):
```cpp
#include <iostream>
#include <random>
#include <chrono>
#include "cp/init/judge.hpp"

using judge = cp::init::judge;

int main() {
    std::mt19937 rng(std::chrono::steady_clock::now().time_since_epoch().count() + judge::test_id());

    // 1. Sinh test trực tiếp bằng std::cout
    int a = rng() % 1000;
    int b = rng() % 1000;
    std::cout << a << " " << b << "\n";

    // 2. Chạy solution (tự động exit nếu TLE/RTE, output tự chuyển vào std::cin)
    judge::run();

    // 3. Đọc output từ std::cin (tương thích nint(), nvi() của cppx)
    int actual;
    if (!(std::cin >> actual)) {
        judge::wa("Thieu output!");
    }
    judge::ensure(actual == a + b, "Sai tong!");

    judge::ac();
}
```

---

### 6. Tùy Biến Token Hiển Thị & Giới Hạn Debug (`[SHOW-...]`, `[TOKENS]`)

* **Giới hạn mặc định:** Mặc định runner hiển thị tối đa `40` tokens cho input/expected/actual và `80` tokens cho debug output để terminal luôn gọn gàng, không bị tràn màn hình.
* **Cấu hình chung:**
  * `// [TOKENS: 50]`: Đổi số lượng token tối đa khi in preview thành 50.
  * `// [TOKEN-LEN: 80]`: Đổi độ dài ký tự tối đa của một token thành 80 (vượt quá sẽ hiện `...`).
  * `// [PREVIEW: 60 100]`: Gộp 60 tokens, mỗi token tối đa 100 ký tự.
  * `// [DEBUG-TOKENS: 120]`: Đổi giới hạn token cho phần debug output thành 120.
* **In linh hoạt cho từng phần với tiền tố `[SHOW-...]`:**
  * Nếu không đi kèm số: **in toàn bộ (ALL)** token của phần đó.
  * Nếu có số đi kèm: **in đúng số token** chỉ định.
  * `// [SHOW-IN]`: In toàn bộ tokens input (không cắt bớt).
  * `// [SHOW-IN: 100]`: In tối đa 100 tokens input.
  * `// [SHOW-OUT]`: In toàn bộ tokens expected output.
  * `// [SHOW-OUT: 50]`: In tối đa 50 tokens expected.
  * `// [SHOW-ACTUAL]`: In toàn bộ tokens actual output của bài làm.
  * `// [SHOW-ACTUAL: 50]`: In tối đa 50 tokens actual.
  * `// [SHOW-DEBUG]`: In toàn bộ debug output từ `std::cerr` / `debug(...)`.
  * `// [SHOW-DEBUG: 200]`: In tối đa 200 tokens debug.
  * `// [SHOW-LOG]`: Bật log cho chế độ `judge` / `interactive` (kể cả khi chạy nhiều test) và in toàn bộ tokens.
  * `// [SHOW-LOG: 100]`: Bật log và giới hạn tối đa 100 tokens mỗi lượt `< judge:` / `> sol:`.
  * *(Mặc định trong `config.hpp`: `auto_disable_log_multi = true` tự tắt log khi chạy `> 1` test nếu không gắn `[SHOW-LOG]`.)*

---

### 7. So Sánh Sai Khác Thông Minh (`[SHOW-DIFF]`)

* Khi kết quả bị **WA (Wrong Answer)**, Runner tự động định vị vị trí sai đầu tiên (**First Mismatch**), ngay cả khi vị trí sai nằm ngoài phạm vi 40 token preview đầu tiên.
* Hiển thị thông tin định vị chính xác: số thứ tự token (`#k`), giá trị mong đợi (`expected`) và giá trị thực tế sinh ra (`actual`).
* Hiển thị một **cửa sổ ngữ cảnh (Context Window)** nhỏ gọn với các token xung quanh vị trí sai, giúp bạn biết ngay sai ở đoạn nào mà terminal không bao giờ bị tràn lan:
  ```text
  first mismatch: token #10 [expected: 999, actual: 10]
    expected: ... 7 8 9 [999] 11 12 13 ...
    actual:   ... 7 8 9 [10] 11 12 13 ...
  ```
* **Tùy chỉnh:**
  * `// [SHOW-DIFF: 5]`: Hiển thị bán kính 5 token trước và sau vị trí sai (mặc định là 4).
  * `// [-SHOW-DIFF]` hoặc `// [NO-DIFF]`: Tắt tính năng hiển thị chi tiết mismatch.

---

## 💡 MẸO SỬ DỤNG HỮU ÍCH

1. **Vô hiệu hóa nhanh một cấu hình**:
   * Đang stress test muốn chuyển sang chạy test tay: đổi `// [GEN: ...]` thành `// [-GEN: ...]`.
   * Muốn đổi Time Limit tạm thời: `// [TL: 0.5]`.
2. **Lưu test sai để nộp bài hoặc tạo testcase**:
   * Thêm tag `// [SAVE: "wa_tests"]`. Khi có test bị WA, file input và output sẽ được lưu ngay vào folder `wa_tests/`.
3. **Chỉ gộp code (Bundle Only)**:
   * Khi code xong và muốn xuất file nộp lên Codeforces / VNOI: thêm tag `// [BUNDLE-ONLY]`. Runner sẽ tạo ngay file `submit/submit.cpp` đã inline đầy đủ thư viện, xóa comment thừa, xóa lời gọi `debug(...)` và thay thế emoji.
4. **Phục hồi code đã gộp (Unbundle)**:
   * Dán code đã nộp (hoặc code từ `submit.cpp`) vào file làm việc, thêm `// [UNBUNDLE]` rồi chạy Runner. Runner sẽ tự đối chiếu `#ifndef CP_...` để khôi phục lại bộ `#include "cp/..."` tối giản (thay `<bits/stdc++.h>` và các std header bằng `"cp/init/library.hpp"`), rồi tự xóa tag `[UNBUNDLE]` đi luôn. Muốn xuất ra file khác thì ghi `// [UNBUNDLE: restored.cpp]`.
