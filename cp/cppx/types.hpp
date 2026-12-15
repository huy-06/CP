#include <array>
#include <cstdint>
#include <deque>
#include <functional>
#include <limits>
#include <queue>
#include <string>
#include <utility>
#include <vector>
#include "../ds/tree/bst/set.hpp"
#include "../ds/hash/hash_map.hpp"

#ifndef CP_CPPX_TYPES
#define CP_CPPX_TYPES

namespace cp {

using std::pair;

using str = std::string;

using i64 = int64_t;
using u64 = uint64_t;
using f80 = long double;
using i128 = __int128;
using u128 = unsigned __int128;

using pii = std::pair<int64_t, int64_t>;

using vs = std::vector<str>;
using vb = std::vector<bool>;
using vi = std::vector<int64_t>;
using vf = std::vector<long double>;
using vii = std::vector<pii>;
using vvi = std::vector<vi>;
using vvs = std::vector<vs>;
using vvf = std::vector<vf>;
using vvb = std::vector<vb>;
using vvii = std::vector<vii>;
using vvvi = std::vector<vvi>;
using viii = std::vector<std::array<int64_t, 3>>;

using sei = ds::set<int64_t>;
using ses = ds::set<str>;

using mii = ds::hash_map<int64_t, int64_t>;
using mis = ds::hash_map<int64_t, str>;
using msi = ds::hash_map<str, int64_t>;
using mss = ds::hash_map<str, str>;

using qi = std::queue<int64_t>;
using qii = std::queue<pii>;

using dqi = std::deque<int64_t>;
using dqii = std::deque<pii>;

using pqminii = std::priority_queue<pii, vii, std::greater<pii>>;

using pvv = std::pair<vi, vi>;
using pmm = std::pair<mii, mii>;

constexpr int64_t inf = std::numeric_limits<int64_t>::max() >> 4;

template <typename Tp>
using vec = std::vector<Tp>;

template <typename Tp, std::size_t N>
using arr = std::array<Tp, N>;

} // namespace cp

#endif // CP_CPPX_TYPES
