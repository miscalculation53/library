このドキュメントには AI による作成・変更が含まれています。

## 概要

rollback 可能な Mo's algorithm

## 使用例

```cpp
#include "ds/mo/mo_rollback.hpp"

vc<ll> a{2, 5, 3};
vc<pair<int, int>> ranges{{0, 2}, {1, 3}};
vc<ll> answers(ranges.size());
ll sum = 0, saved = 0;
mo_rollback(a.size(), ranges,
            [&](int i, bool) { sum += a[i]; },
            [&] { saved = sum; },
            [&] { sum = saved; },
            [&] { sum = 0; },
            [&](int qid) { answers[qid] = sum; });
assert(answers == (vc<ll>{7, 8}));
```

## 詳細なドキュメント

#### mo_rollback

```cpp
(1) void mo_rollback(
      int n, const vc<pair<I, I>>& lrs,
      add_l, add_r, snapshot, rollback, reset, rem)
(2) void mo_rollback(
      int n, const vc<pair<I, I>>& lrs,
      add, snapshot, rollback, reset, rem)
```

削除が難しい静的列の区間クエリを、snapshot と rollback を使ってオフライン処理する。

- `add_l(l, r)`：現在の区間が $[l+1, r)$ のとき、添字 $l$ を左側に追加する。
- `add_r(l, r)`：現在の区間が $[l, r)$ のとき、添字 $r$ を右側に追加する。
- `snapshot()`：現在の状態を保存する。
- `rollback()`：直前の snapshot の状態へ戻す。
- `reset()`：空区間に対応する初期状態へ戻す。
- `rem(qid)`：現在の状態から `lrs[qid]` の答えを記録する。

(2) では `add(i, is_left)` を渡す。左からの追加では `is_left == true`、右からの追加では `false` になる。

##### 制約

- $n \geq 0$
- 各クエリ $[l, r)$ について $0 \leq l \leq r \leq n$

##### 計算量

$q = \lvert \mathrm{lrs} \rvert$ として

- $O((n+q)\sqrt{q})$ 回の `add` 呼び出し
- $O(q)$ 回の `snapshot`, `rollback`, `reset`, `rem` 呼び出し

#### 制約を緩めた区間操作

```cpp
mo_rollback_relaxed(n, lrs, ...)
```

通常版と同じ引数順で使う。区間の扱いは [共通仕様](../../utils/relaxed_range.md) に従い、保持範囲との共通部分を処理する。逆転区間は空として扱う。通常版の区間検査は維持する。

各入力区間を正規化し、空区間を含めて元のクエリ番号で `rem` を呼ぶ。現在の状態から正規化後の空区間へ移動する際にも、状態を更新するコールバックを呼ぶ場合がある。正規化に追加で $O(q)$ 時間・空間を使う。

##### 計算量

端点の正規化は $O(1)$。正規化後の処理は対応する通常版と同じ。複数区間をまとめて受け取る関数は各区間を正規化する。
