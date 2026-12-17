# Status Codes

Constants for querying SQLite runtime status information.

## Global Status Codes

```nvgt
int SQLITE_STATUS_MEMORY_USED = 0;        // Current memory in use
int SQLITE_STATUS_PAGECACHE_USED = 1;     // Page cache slots in use
int SQLITE_STATUS_PAGECACHE_OVERFLOW = 2; // Page cache bytes from malloc
int SQLITE_STATUS_SCRATCH_USED = 3;       // NOT USED
int SQLITE_STATUS_SCRATCH_OVERFLOW = 4;   // NOT USED
int SQLITE_STATUS_MALLOC_SIZE = 5;        // Largest malloc request
int SQLITE_STATUS_PARSER_STACK = 6;       // Deepest parser stack
int SQLITE_STATUS_PAGECACHE_SIZE = 7;     // Largest page cache allocation
int SQLITE_STATUS_SCRATCH_SIZE = 8;       // NOT USED
int SQLITE_STATUS_MALLOC_COUNT = 9;       // Number of malloc calls
```

## Database Connection Status Codes

```nvgt
int SQLITE_DBSTATUS_LOOKASIDE_USED = 0;      // Lookaside slots in use
int SQLITE_DBSTATUS_CACHE_USED = 1;          // Pager cache memory used
int SQLITE_DBSTATUS_SCHEMA_USED = 2;         // Schema memory used
int SQLITE_DBSTATUS_STMT_USED = 3;           // Statement memory used
int SQLITE_DBSTATUS_LOOKASIDE_HIT = 4;       // Lookaside hits
int SQLITE_DBSTATUS_LOOKASIDE_MISS_SIZE = 5; // Lookaside misses (too large)
int SQLITE_DBSTATUS_LOOKASIDE_MISS_FULL = 6; // Lookaside misses (full)
int SQLITE_DBSTATUS_CACHE_HIT = 7;           // Page cache hits
int SQLITE_DBSTATUS_CACHE_MISS = 8;          // Page cache misses
int SQLITE_DBSTATUS_CACHE_WRITE = 9;         // Pages written to cache
int SQLITE_DBSTATUS_DEFERRED_FKS = 10;       // Deferred foreign key count
int SQLITE_DBSTATUS_CACHE_USED_SHARED = 11;  // Shared cache memory
int SQLITE_DBSTATUS_CACHE_SPILL = 12;        // Cache spills to disk
int SQLITE_DBSTATUS_MAX = 12;                // Largest defined DBSTATUS
```

## Statement Status Codes

```nvgt
int SQLITE_STMTSTATUS_FULLSCAN_STEP = 1; // Full table scan steps
int SQLITE_STMTSTATUS_SORT = 2;          // Sort operations
int SQLITE_STMTSTATUS_AUTOINDEX = 3;     // Automatic index rows
int SQLITE_STMTSTATUS_VM_STEP = 4;       // Virtual machine steps
int SQLITE_STMTSTATUS_REPREPARE = 5;     // Statement re-preparations
int SQLITE_STMTSTATUS_RUN = 6;           // Statement runs
int SQLITE_STMTSTATUS_FILTER_MISS = 7;   // Bloom filter misses
int SQLITE_STMTSTATUS_FILTER_HIT = 8;    // Bloom filter hits
int SQLITE_STMTSTATUS_MEMUSED = 99;      // Memory used by statement
```

## Remarks

Status codes are used to query performance metrics and resource usage. This information is useful for profiling, debugging, and optimizing database operations.

Global status codes report on the entire SQLite library. Database connection status codes report on a specific connection. Statement status codes report on a specific prepared statement.

## Example

```nvgt
#include "sqlite3constants.nvgt"

void analyze_performance(int cache_hits, int cache_misses) {
    // These values would come from SQLITE_DBSTATUS_CACHE_HIT and CACHE_MISS
    int total = cache_hits + cache_misses;
    if (total > 0) {
        float hit_rate = float(cache_hits) / float(total) * 100.0;
        println("Cache hit rate: " + round(hit_rate, 1) + "%");
        
        if (hit_rate < 90) {
            println("Consider increasing cache size for better performance");
        }
    }
}
```
