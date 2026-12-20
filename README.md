# mini-matcher · C++17 单标的限价撮合引擎

mini-matcher 用 C++17 模拟单一交易标的的连续竞价。引擎按**价格优先、同价先到先成交**的规则处理限价委托和撤单。一张主动单可以连续匹配多个价格档，每笔成交都会生成一条独立的成交记录。

当前版本提供单线程撮合库和逐行 CSV 解析器。单生产者、单消费者（SPSC）环形队列已独立实现，目前传递整数。文件回放、双线程接入和性能基准仍在开发计划中。

## 一张买单如何产生三笔成交

按下列顺序提交四条指令。价格使用整数表示，单位为最小报价单位（tick）。

```csv
ADD,SELL,103,101,5
ADD,SELL,101,100,3
ADD,SELL,102,100,4
ADD,BUY,201,102,9
```

买单 201 愿意以最高 102 的价格买入 9 个单位。卖单 103 最早到达，但报价更高，所以先撮合价格为 100 的两张卖单。同价的 101 比 102 先到，优先成交。

| 簿内挂单（Maker） | 主动单（Taker） | 成交价 | 成交量 | 买单剩余量 |
|---:|---:|---:|---:|---:|
| 101 | 201 | 100 | 3 | 6 |
| 102 | 201 | 100 | 4 | 2 |
| 103 | 201 | 101 | 2 | 0 |

每笔成交都按簿内挂单的价格执行。买单全部成交后，卖单 103 仍排在 101 价格档的队首，剩余数量为 3。此时提交 `CANCEL,103` 即可清空订单簿。

## 构建与测试

在仓库根目录执行。项目要求 CMake 3.16 及以上版本和支持 C++17 的编译器。验证环境为 WSL2、Ubuntu 24.04、GCC 13.3 和 CMake 3.28。

```bash
cmake -S . -B build/debug -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_STANDARD=17
cmake --build build/debug --parallel
(cd build/debug && ctest --output-on-failure)
```

当前注册了 5 个 CTest 测试，覆盖价格判断、槽位池、订单池、订单簿和 SPSC 队列。下面的示例可以单独验证 CSV 解析和撮合输出。

### 运行上面的成交示例

在同一目录的 Bash 终端执行以下命令。这里直接链接静态库，生成的示例程序位于构建目录内。

```bash
g++ -std=c++17 -Iinclude -x c++ - -x none -Lbuild/debug \
  -lcsv_parser -lmatching_engine -lorder_book -lorder_pool -lslot_pool -lmatching_rule \
  -o build/debug/match_example <<'CPP'
#include "csv_parser.hpp"
#include "matching_engine.hpp"
#include <iostream>
#include <vector>

int main() {
    MatchingEngine engine(3);
    std::vector<TradeEvent> trades;
    const char* lines[] = {
        "ADD,SELL,103,101,5",
        "ADD,SELL,101,100,3",
        "ADD,SELL,102,100,4",
        "ADD,BUY,201,102,9"
    };
    std::cout << "maker_id,taker_id,price,quantity\n";
    for (const auto* line : lines) {
        const auto cmd = parse_command(line);
        if (!cmd || !engine.process(*cmd, trades)) {
            std::cerr << "Failed to process " << line << '\n';
            return 1;
        }
        for (const auto& t : trades) {
            std::cout << t.maker_id << ',' << t.taker_id << ','
                      << t.price_ticks << ',' << t.quantity << '\n';
        }
    }
}
CPP
./build/debug/match_example
```

预期输出

```csv
maker_id,taker_id,price,quantity
101,201,100,3
102,201,100,4
103,201,101,2
```

## 指令格式与失败行为

| 操作 | 格式 | 示例 |
|---|---|---|
| 新增限价单 | `ADD,方向,订单号,价格,数量` | `ADD,BUY,201,102,9` |
| 撤单 | `CANCEL,订单号` | `CANCEL,103` |

解析器接受大写的 `BUY` 和 `SELL`。订单号和数量使用 `std::uint64_t`，价格使用 `int`。一行只表示一条指令，字段用英文逗号分隔。支持 LF 和 CRLF 行尾，不支持带引号或内嵌逗号的字段。

- **格式错误**会使 `parse_command()` 返回 `std::nullopt`。例如 `ADD,BUY,201,102,9x` 的数量字段含有多余字符。
- **业务拒绝**会使 `process()` 返回 `false`。例如价格为零的新增委托可以通过解析，但撮合引擎会拒绝。其他拒绝原因包括负价、零数量、在簿编号重复、撤销未知订单，以及无法为剩余挂单分配槽位。
- **成功处理**时，`process()` 返回 `true`。成交记录可以为空，例如未成交的限价单或成功的撤单。每次调用都会先清空输出向量，调用者应在下一条指令前读取本次成交记录。

## 模块与数据流

```text
CSV 行 → parse_command() → OrderCommand → MatchingEngine::process()
                                              ├── 输出 TradeEvent 序列
                                              └── 维护 OrderBook
                                                   ├── 买卖价格档与同价队列
                                                   └── OrderPool → SlotPool
```

| 模块 | 设计与职责 |
|---|---|
| `csv_parser` | 用 `std::string_view` 切分字段，使用 `std::from_chars` 解析整数并检查溢出和未消费的字符。 |
| `matching_engine` | 在撮合前检查新增委托，逐笔消费对手方最优挂单，按双方剩余量的较小值成交。未成交的余量按原限价入簿。 |
| `order_book` | 买卖双方分别用 `std::map` 维护价格档。每档的 `std::deque` 按到达顺序保存槽位编号。部分成交保留队首位置，全部成交后移除订单并清理空档。 |
| `order_pool` 与 `slot_pool` | 预分配固定数量的订单槽位，用空闲槽位栈完成分配与回收。外部订单编号与可复用的内部槽位编号相互独立。 |
| `spsc_ring_buffer` | 独立的环形队列。生产者写完元素后发布写下标，消费者读完元素后发布读下标。两次交接均使用 release/acquire 同步。 |

### 容量和复杂度

订单池容量限制同时在簿的挂单数。示例中的容量只有 3，前三张卖单已经占满订单池，第四张买单仍可成交。主动单只在需要挂单时申请槽位。

设在簿订单数为 N，价格档数为 P。

| 操作 | 当前时间复杂度 |
|---|---|
| 查询最优挂单 | O(1) |
| 申请或归还订单槽位 | O(1) |
| 查找或插入价格档 | O(log P) |
| 同价队尾插入、队首弹出 | O(1) |
| 按订单号查重或撤单 | 最坏 O(N) |

当前 `process()` 和 `add_resting()` 都会检查重复编号。连续插入 N 张互不成交的订单时，累计查重成本可达 O(N²)。订单池预分配了订单存储，价格档、同价队列和成交向量仍可能动态分配内存。

## 验证范围与后续计划

开发期间使用固定随机种子 42 的朴素参考实现做过差分验证。在容量为 1、4、16、64 的订单簿上共执行 10,000 条随机指令，逐条比对接受状态、成交序列和买卖双方最优挂单。另有 38 个 CSV 解析专项用例。这些检查使用临时脚本，尚未纳入仓库的 CTest，也未逐条比较全部价格档。

1. **文件回放**。从文件逐行读取指令，输出成交明细和统计数据，格式错误时报告实际行号。
2. **双线程接入**。让 SPSC 传递 `OrderCommand`，由撮合线程独占订单簿。用同一批输入对照单线程和双线程的成交记录与最终订单簿。
3. **性能测量**。固定输入分布、随机种子和编译配置，分别测量撮合核心与排队在内的端到端延迟，报告吞吐量、P50、P99 和多轮波动。根据测量结果决定是否增加订单编号索引。

当前尚无正式性能基准数据。
