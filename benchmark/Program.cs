using System;
using System.Diagnostics;
using System.Threading;
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;

public class SyncTests
{
    [Params(2, 4, 8)]
    public int ThreadCount { get; set; } = 4;

    [Params(1000)]
    public int SymbolCount { get; set; } = 1000;

    private char[][] data = null!;

    [GlobalSetup]
    public void Setup()
    {
        Random random = new Random(42);

        data = new char[ThreadCount][];

        for (int i = 0; i < ThreadCount; i++)
        {
            data[i] = new char[SymbolCount];

            for (int j = 0; j < SymbolCount; j++)
            {
                data[i][j] = (char)random.Next(33, 127);
            }
        }
    }

    private void Run(int mode)
    {
        int total = ThreadCount * SymbolCount;
        char[] buffer = new char[total];

        int position = 0;
        int turn = 0;

        using Mutex mutex = new Mutex();
        using Semaphore semaphore = new Semaphore(2, 2);
        using Barrier barrier = new Barrier(ThreadCount);
        using Barrier start = new Barrier(ThreadCount + 1);

        SpinLock spinLock = new SpinLock();
        object monitor = new object();

        Thread[] threads = new Thread[ThreadCount];

        for (int i = 0; i < ThreadCount; i++)
        {
            int id = i;

            threads[i] = new Thread(() =>
            {
                start.SignalAndWait();

                for (int j = 0; j < SymbolCount; j++)
                {
                    char symbol = data[id][j];

                    switch (mode)
                    {
                        case 1:
                            mutex.WaitOne();

                            try
                            {
                                buffer[position++] = symbol;
                            }
                            finally
                            {
                                mutex.ReleaseMutex();
                            }

                            break;

                        case 2:
                            semaphore.WaitOne();

                            try
                            {
                                int index =
                                    Interlocked.Increment(
                                        ref position) - 1;

                                buffer[index] = symbol;
                            }
                            finally
                            {
                                semaphore.Release();
                            }

                            break;

                        case 3:
                            barrier.SignalAndWait();

                            int place =
                                Interlocked.Increment(
                                    ref position) - 1;

                            buffer[place] = symbol;
                            break;

                        case 4:
                            bool taken = false;

                            try
                            {
                                spinLock.Enter(ref taken);
                                buffer[position++] = symbol;
                            }
                            finally
                            {
                                if (taken)
                                    spinLock.Exit();
                            }

                            break;

                        case 5:
                            SpinWait wait = new SpinWait();

                            while (Volatile.Read(ref turn) != id)
                            {
                                wait.SpinOnce();
                            }

                            buffer[position++] = symbol;

                            Volatile.Write(
                                ref turn,
                                (id + 1) % ThreadCount);

                            break;

                        case 6:
			    lock (monitor)
                            {
                                while (turn != id)
                                {
                                    Monitor.Wait(monitor);
                                }

                                buffer[position++] = symbol;

                                turn = (turn + 1) % ThreadCount;

                                Monitor.PulseAll(monitor);
                            }

                            break;
                    }
                }
            });

            threads[i].Start();
        }

        start.SignalAndWait();

        foreach (Thread thread in threads)
        {
            thread.Join();
        }

        // Проверка записанных символов
        int[] expected = new int[128];
        int[] actual = new int[128];

        foreach (char[] symbols in data)
        {
            foreach (char symbol in symbols)
            {
                expected[symbol]++;
            }
        }

        foreach (char symbol in buffer)
        {
            actual[symbol]++;
        }

        for (int i = 0; i < 128; i++)
        {
            if (expected[i] != actual[i])
            {
                throw new Exception("Ошибка записи символов");
            }
        }

        if (position != total)
        {
            throw new Exception("Неверное количество символов");
        }
    }

    [Benchmark]
    public void MutexTest()
    {
        Run(1);
    }

    [Benchmark]
    public void SemaphoreTest()
    {
        Run(2);
    }

    [Benchmark]
    public void BarrierTest()
    {
        Run(3);
    }

    [Benchmark]
    public void SpinLockTest()
    {
        Run(4);
    }

    [Benchmark]
    public void SpinWaitTest()
    {
        Run(5);
    }

    [Benchmark]
    public void MonitorTest()
    {
        Run(6);
    }

    public void StopwatchTest(int repeats)
    {
        string[] names =
        {
            "Mutex",
            "Semaphore",
            "Barrier",
            "SpinLock",
            "SpinWait",
            "Monitor"
        };

        Console.WriteLine($"Потоков: {ThreadCount}");
        Console.WriteLine($"Символов на поток: {SymbolCount}");
        Console.WriteLine($"Повторений: {repeats}");

        Console.WriteLine();

        Console.WriteLine(
            "Режим      | Среднее, мс | Минимум, мс | Максимум, мс");

        Console.WriteLine(new string('-', 60));

        for (int mode = 1; mode <= 6; mode++)
        {
            double sum = 0;
            double min = double.MaxValue;
            double max = 0;

            Run(mode);

            for (int i = 0; i < repeats; i++)
            {
                Stopwatch timer = Stopwatch.StartNew();

                Run(mode);

                timer.Stop();

                double time = timer.Elapsed.TotalMilliseconds;

                sum += time;
                min = Math.Min(min, time);
                max = Math.Max(max, time);
            }

            Console.WriteLine(
                $"{names[mode - 1],-10} | " +
                $"{sum / repeats,11:F4} | " +
                $"{min,11:F4} | " +
                $"{max,12:F4}");
        }
    }
}

public class Program
{
    public static void Main(string[] args)
    {
        if (args.Length > 0 && args[0] == "stopwatch")
        {
            int[] counts = { 2, 4, 8 };

            foreach (int count in counts)
            {
                SyncTests tests = new SyncTests();

                tests.ThreadCount = count;
                tests.SymbolCount = 1000;

                tests.Setup();
                tests.StopwatchTest(5);

                Console.WriteLine();
            }
        }
        else
        {
            BenchmarkRunner.Run<SyncTests>();
        }
    }
}
