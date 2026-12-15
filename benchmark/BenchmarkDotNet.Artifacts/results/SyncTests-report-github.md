```

BenchmarkDotNet v0.15.8, Linux Ubuntu 26.04.1 LTS (Resolute Raccoon)
AMD Ryzen 5 7430U with Radeon Graphics, 1 CPU, 4 logical and 4 physical cores
.NET SDK 10.0.116
  [Host]     : .NET 10.0.16 (10.0.16, 10.0.1626.57010), X64 RyuJIT x86-64-v2
  DefaultJob : .NET 10.0.16 (10.0.16, 10.0.1626.57010), X64 RyuJIT x86-64-v2


```
| Method        | ThreadCount | SymbolCount | Mean           | Error         | StdDev        |
|-------------- |------------ |------------ |---------------:|--------------:|--------------:|
| **MutexTest**     | **2**           | **1000**        |    **23,932.9 μs** |     **474.95 μs** |     **508.20 μs** |
| SemaphoreTest | 2           | 1000        |     2,076.3 μs |      20.01 μs |      18.72 μs |
| BarrierTest   | 2           | 1000        |       485.9 μs |       6.15 μs |       5.45 μs |
| SpinLockTest  | 2           | 1000        |       435.6 μs |       6.29 μs |       5.88 μs |
| SpinWaitTest  | 2           | 1000        |    14,284.6 μs |   2,047.83 μs |   5,809.34 μs |
| MonitorTest   | 2           | 1000        |    25,441.4 μs |     272.37 μs |     254.78 μs |
| **MutexTest**     | **4**           | **1000**        |    **51,619.3 μs** |     **894.70 μs** |     **836.90 μs** |
| SemaphoreTest | 4           | 1000        |    25,344.7 μs |     504.52 μs |     638.06 μs |
| BarrierTest   | 4           | 1000        |     2,137.6 μs |      42.46 μs |     102.54 μs |
| SpinLockTest  | 4           | 1000        |       984.4 μs |      19.38 μs |      18.13 μs |
| SpinWaitTest  | 4           | 1000        |   557,070.7 μs | 133,202.37 μs | 390,659.53 μs |
| MonitorTest   | 4           | 1000        |    73,033.0 μs |   1,215.95 μs |     949.33 μs |
| **MutexTest**     | **8**           | **1000**        |   **107,922.8 μs** |   **1,605.84 μs** |   **1,423.54 μs** |
| SemaphoreTest | 8           | 1000        |    54,689.5 μs |     846.74 μs |     707.07 μs |
| BarrierTest   | 8           | 1000        |     9,974.4 μs |     195.09 μs |     239.59 μs |
| SpinLockTest  | 8           | 1000        |     2,005.4 μs |      27.83 μs |      26.03 μs |
| SpinWaitTest  | 8           | 1000        | 4,841,015.4 μs |  50,068.55 μs |  46,834.15 μs |
| MonitorTest   | 8           | 1000        |   303,646.8 μs |   2,441.76 μs |   2,284.03 μs |
