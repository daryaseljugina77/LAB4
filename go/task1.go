package main

import (
	"fmt"
	"math"
)

func task1() {
	names := []string{"", "Без защиты", "Mutex", "Semaphore", "Barrier", "SpinLock", "SpinWait", "Monitor"}
	for {
		for i := 1; i <= 7; i++ {
			fmt.Printf("%d. %s\n", i, names[i])
		}
		fmt.Print("8. Сравнение времени работы\n0. Назад\n")
		m := number("Выберите режим: ", 0, 8)
		if m == 0 {
			return
		}
		n := number("Количество потоков: ", 1, 64)
		k := number("Количество символов на поток: ", 1, 100000)
		d := generateSymbols(n, k)
		if m == 8 {
			rep := number("Количество повторений: ", 1, 30)
			fmt.Println("Режим | Среднее, мс | Минимум, мс | Максимум, мс | Верных запусков")
			for mode := 1; mode <= 7; mode++ {
				sum, lo, hi := 0.0, math.MaxFloat64, 0.0
				ok := 0
				for j := 0; j < rep; j++ {
					r := runRace(d, mode)
					sum += r.ms
					lo = math.Min(lo, r.ms)
					hi = math.Max(hi, r.ms)
					if checkResult(d, r) {
						ok++
					}
				}
				fmt.Printf("%-15s | %.4f | %.4f | %.4f | %d/%d\n", names[mode], sum/float64(rep), lo, hi, ok, rep)
			}
			continue
		}
		r := runRace(d, m)
		fmt.Println("Режим:", names[m])
		if n*k <= 500 {
			for i, s := range d {
				fmt.Printf("Поток %d: %s\n", i+1, s)
			}
			fmt.Println("Результат:", r.symbols)
		}
		fmt.Println("Порядок завершения потоков:", r.order)
		fmt.Printf("Ожидалось символов: %d\nЗаписано символов: %d\nПотеряно символов: %d\n", n*k, len(r.symbols), n*k-len(r.symbols))
		if checkResult(d, r) {
			fmt.Println("Проверка результата: пройдена")
		} else {
			fmt.Println("Проверка результата: не пройдена")
		}
		fmt.Printf("Время работы: %.4f мс\n", r.ms)
	}
}
