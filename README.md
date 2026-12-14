# mini-redis

An in-memory key-value store in C++11 with a Redis-like command set, plus a weighted-graph type. All data structures are written from scratch, without STL containers or `std::string`.

## Data structures
| Used for | Structure |
|---|---|
| Keyspace | Hash table with separate chaining and resizing (djb2) |
| Lists | Doubly linked list |
| Sorted sets | Skip list with span counts for ranking, plus a hash map for scores (expected O(log n)) |
| Graphs | Link-cut tree (splay-based) maintaining a minimum spanning forest online (amortized O(log n)) |

## Commands
| Type | Commands |
|---|---|
| Keys and strings | `SET GET DEL EXISTS EXPIRE TTL` |
| Lists | `LPUSH RPUSH LPOP RPOP LRANGE` |
| Sorted sets | `ZADD ZREM ZSCORE ZRANK` |
| Graphs | `GCREATE GADDNODE GADDEDGE GCONNECTED GMST` |
| Exit | `EXIT QUIT` |

## Build and run
```bash
make
./mini_redis
```

## Example
```
> ZADD board 50 alice
1
> ZADD board 30 bob
1
> ZRANK board alice
1
> GCREATE g
> GADDEDGE g a b 4
> GADDEDGE g b c 2
> GADDEDGE g a c 1
> GMST g
3
```
(`>` marks input; the program prints no prompt.)

## Limitations
- Reads commands from standard input; there is no network server or persistence
- Keys and values cannot contain spaces
- `LRANGE` does not support negative indexes
- `GMST` returns -1 if the graph is not connected
