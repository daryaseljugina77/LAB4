package main

import (
	"fmt"
	"sync"
)

type Banker struct {
	processCount, resourceCount int
	total, available            []int
	maximum, allocation, need   [][]int
	completed                   []bool
	mu                          sync.Mutex
}

func matrix(n, m int) [][]int {
	a := make([][]int, n)
	for i := range a {
		a[i] = make([]int, m)
	}
	return a
}
func newBanker(n, m int) *Banker {
	return &Banker{processCount: n, resourceCount: m, total: make([]int, m), available: make([]int, m), maximum: matrix(n, m), allocation: matrix(n, m), need: matrix(n, m), completed: make([]bool, n)}
}
func (b *Banker) readData() {
	fmt.Println("\nОбщее количество ресурсов:")
	for j := range b.total {
		b.total[j] = number(fmt.Sprintf("Ресурс R%d: ", j+1), 0, 1000000)
	}
	copy(b.available, b.total)
	fmt.Println("\nМаксимальные потребности процессов:")
	for i := range b.maximum {
		fmt.Printf("\nПроцесс P%d\n", i+1)
		for j := range b.total {
			b.maximum[i][j] = number(fmt.Sprintf("Ресурс R%d: ", j+1), 0, b.total[j])
		}
	}
	fmt.Println("\nВыделенные ресурсы:")
	for i := range b.allocation {
		fmt.Printf("\nПроцесс P%d\n", i+1)
		for j := range b.total {
			max := b.maximum[i][j]
			if b.available[j] < max {
				max = b.available[j]
			}
			v := number(fmt.Sprintf("Ресурс R%d: ", j+1), 0, max)
			b.allocation[i][j] = v
			b.available[j] -= v
			b.need[i][j] = b.maximum[i][j] - v
		}
	}
}

// Поиск безопасной последовательности
func (b *Banker) checkSafety() ([]int, bool) {
	work := append([]int(nil), b.available...)
	finish := append([]bool(nil), b.completed...)
	seq := []int{}
	for found := true; found; {
		found = false
		for i := range finish {
			if finish[i] {
				continue
			}
			ok := true
			for j := range work {
				if b.need[i][j] > work[j] {
					ok = false
					break
				}
			}
			if ok {
				for j := range work {
					work[j] += b.allocation[i][j]
				}
				finish[i] = true
				seq = append(seq, i)
				found = true
			}
		}
	}
	for _, v := range finish {
		if !v {
			return seq, false
		}
	}
	return seq, true
}
func printSequence(seq []int) {
	if len(seq) == 0 {
		fmt.Println("Все процессы завершены.")
		return
	}
	fmt.Print("Безопасная последовательность: ")
	for i, p := range seq {
		if i > 0 {
			fmt.Print(" -> ")
		}
		fmt.Printf("P%d", p+1)
	}
	fmt.Println()
}
func printVector(v []int) {
	for _, x := range v {
		fmt.Printf("%8d", x)
	}
	fmt.Println()
}
func (b *Banker) printMatrix(title string, m [][]int) {
	fmt.Println("\n" + title)
	fmt.Printf("%10s", "")
	for j := range b.total {
		fmt.Printf("%8s", fmt.Sprintf("R%d", j+1))
	}
	fmt.Println()
	for i, v := range m {
		fmt.Printf("%10s", fmt.Sprintf("P%d", i+1))
		printVector(v)
	}
}
func (b *Banker) printState() {
	b.mu.Lock()
	defer b.mu.Unlock()
	fmt.Println("\nТекущее состояние системы\n\nВсего ресурсов:")
	printVector(b.total)
	fmt.Println("\nДоступные ресурсы:")
	printVector(b.available)
	b.printMatrix("Максимальные потребности:", b.maximum)
	b.printMatrix("Выделенные ресурсы:", b.allocation)
	b.printMatrix("Оставшиеся потребности:", b.need)
	fmt.Println("\nСостояние процессов:")
	for i, v := range b.completed {
		s := "не завершён"
		if v {
			s = "завершён"
		}
		fmt.Printf("P%d: %s\n", i+1, s)
	}
}
func (b *Banker) printSafety() {
	b.mu.Lock()
	defer b.mu.Unlock()
	seq, ok := b.checkSafety()
	if ok {
		fmt.Println("Состояние системы безопасное.")
		printSequence(seq)
	} else {
		fmt.Println("Состояние системы небезопасное.\nБезопасная последовательность не найдена.")
	}
}

type ResourceRequest struct {
	process   int
	resources []int
}

func (b *Banker) requestResources(r ResourceRequest) {
	b.mu.Lock()
	defer b.mu.Unlock()
	p := r.process
	fmt.Printf("\nЗапрос процесса P%d\nЗапрашиваемые ресурсы:\n", p+1)
	printVector(r.resources)
	if b.completed[p] {
		fmt.Println("Отказ: процесс уже завершён.")
		return
	}
	for j, v := range r.resources {
		if v > b.need[p][j] {
			fmt.Println("Отказ: запрос превышает оставшуюся потребность.")
			return
		}
	}
	for j, v := range r.resources {
		if v > b.available[j] {
			fmt.Println("Отказ: недостаточно доступных ресурсов.")
			return
		}
	} // Предварительное выделение ресурсов
	for j, v := range r.resources {
		b.available[j] -= v
		b.allocation[p][j] += v
		b.need[p][j] -= v
	}
	seq, ok := b.checkSafety()
	if ok {
		fmt.Println("Запрос удовлетворён.\nСостояние системы безопасное.")
		printSequence(seq)
		return
	} // Возвращаем прежнее состояние
	for j, v := range r.resources {
		b.available[j] += v
		b.allocation[p][j] -= v
		b.need[p][j] += v
	}
	fmt.Println("Отказ: состояние стало бы небезопасным.\nВыделение ресурсов отменено.")
}
func (b *Banker) finishProcess(p int) {
	b.mu.Lock()
	defer b.mu.Unlock()
	if b.completed[p] {
		fmt.Println("Процесс уже завершён.")
		return
	}
	for _, v := range b.need[p] {
		if v != 0 {
			fmt.Println("Процесс не получил все необходимые ресурсы.")
			return
		}
	}
	for j := range b.total {
		b.available[j] += b.allocation[p][j]
		b.allocation[p][j] = 0
		b.maximum[p][j] = 0
		b.need[p][j] = 0
	}
	b.completed[p] = true
	fmt.Printf("Процесс P%d завершён.\nРесурсы возвращены системе.\n", p+1)
}
func (b *Banker) readRequest() ResourceRequest {
	r := ResourceRequest{number("Номер процесса: ", 1, b.processCount) - 1, make([]int, b.resourceCount)}
	for j := range r.resources {
		r.resources[j] = number(fmt.Sprintf("Количество ресурса R%d: ", j+1), 0, 1000000)
	}
	return r
}
func (b *Banker) processRequests(rs []ResourceRequest) {
	var wg sync.WaitGroup
	wg.Add(len(rs))
	for _, r := range rs {
		go func(r ResourceRequest) { defer wg.Done(); b.requestResources(r) }(r)
	}
	wg.Wait()
	fmt.Println("\nВсе запросы обработаны.")
}
func task3() {
	fmt.Println("\nАлгоритм банкира")
	n := number("Количество процессов: ", 1, 100)
	m := number("Количество типов ресурсов: ", 1, 20)
	b := newBanker(n, m)
	b.readData()
	b.printState()
	b.printSafety()
	for {
		fmt.Print("\n1. Вывести состояние системы\n2. Проверить безопасность системы\n3. Запросить ресурсы\n4. Обработать запросы в нескольких потоках\n5. Завершить процесс\n0. Назад\n")
		switch number("Выберите действие: ", 0, 5) {
		case 0:
			return
		case 1:
			b.printState()
		case 2:
			b.printSafety()
		case 3:
			b.requestResources(b.readRequest())
		case 4:
			k := number("Количество запросов: ", 1, 100)
			rs := make([]ResourceRequest, k)
			for i := range rs {
				fmt.Printf("\nЗапрос %d\n", i+1)
				rs[i] = b.readRequest()
			}
			b.processRequests(rs)
		case 5:
			b.finishProcess(number("Номер процесса: ", 1, n) - 1)
		}
	}
}
