package main

import (
	"fmt"
	"reflect"
	"strconv"
	"strings"
	"sync"
	"time"
)

type Date struct{ day, month, year int }
type Abonement struct {
	fullName       string
	purchaseDate   Date
	validityMonths int
}

func daysInMonth(m, y int) int { return time.Date(y, time.Month(m+1), 0, 0, 0, 0, 0, time.UTC).Day() }
func (d Date) valid() bool {
	return d.year >= 1 && d.year <= 9999 && d.month >= 1 && d.month <= 12 && d.day >= 1 && d.day <= daysInMonth(d.month, d.year)
}
func (d Date) key() int       { return d.year*10000 + d.month*100 + d.day }
func (d Date) String() string { return fmt.Sprintf("%02d.%02d.%04d", d.day, d.month, d.year) }
func addMonths(d Date, m int) (Date, bool) {
	v := (d.year-1)*12 + d.month - 1
	if !d.valid() || m <= 0 || m > 9999*12-1-v {
		return Date{}, false
	}
	v += m
	y, mo := v/12+1, v%12+1
	day := d.day
	if day > daysInMonth(mo, y) {
		day = daysInMonth(mo, y)
	}
	return Date{day, mo, y}, true
}
func readDate(prompt string) Date {
	for {
		f := strings.Fields(line(prompt))
		if len(f) == 3 {
			a, e := strconv.Atoi(f[0])
			b, e2 := strconv.Atoi(f[1])
			c, e3 := strconv.Atoi(f[2])
			d := Date{a, b, c}
			if e == nil && e2 == nil && e3 == nil && d.valid() {
				return d
			}
		}
		fmt.Println("Некорректная дата. Повторите ввод.")
	}
}
func processData(d []Abonement, a, b, now Date) []Abonement {
	r := []Abonement{}
	for _, v := range d {
		end, ok := addMonths(v.purchaseDate, v.validityMonths)
		if ok && v.purchaseDate.key() >= a.key() && v.purchaseDate.key() <= b.key() && end.key() < now.key() {
			r = append(r, v)
		}
	}
	return r
}
func processParallel(d []Abonement, n int, a, b, now Date) []Abonement {
	parts := make([][]Abonement, n)
	var wg sync.WaitGroup
	wg.Add(n)
	begin := 0
	for i := 0; i < n; i++ {
		size := len(d) / n
		if i < len(d)%n {
			size++
		}
		end := begin + size
		go func(i, l, r int) { defer wg.Done(); parts[i] = processData(d[l:r], a, b, now) }(i, begin, end)
		begin = end
	}
	wg.Wait()
	r := []Abonement{}
	for _, p := range parts {
		r = append(r, p...)
	}
	return r
}
func task2() {
	fmt.Println("\nМногопоточная обработка данных")
	n := number("Размер массива: ", 1, 1000000)
	max := n
	if max > 256 {
		max = 256
	}
	k := number("Количество потоков: ", 1, max)
	a := readDate("Начало периода (день месяц год): ")
	b := readDate("Конец периода (день месяц год): ")
	for b.key() < a.key() {
		fmt.Println("Начало периода не может быть позже его окончания.")
		b = readDate("Конец периода (день месяц год): ")
	}
	d := make([]Abonement, n)
	for i := range d {
		fmt.Printf("\nАбонемент %d\n", i+1)
		for d[i].fullName == "" {
			d[i].fullName = line("ФИО обладателя: ")
			if d[i].fullName == "" {
				fmt.Println("ФИО не должно быть пустым.")
			}
		}
		d[i].purchaseDate = readDate("Дата покупки (день месяц год): ")
		for {
			d[i].validityMonths = number("Срок действия (месяцев): ", 1, 119987)
			if _, ok := addMonths(d[i].purchaseDate, d[i].validityMonths); ok {
				break
			}
			fmt.Println("Слишком большой срок действия для этой даты.")
		}
	}
	t := time.Now()
	now := Date{t.Day(), int(t.Month()), t.Year()}
	fmt.Println("Текущая дата:", now)
	t = time.Now()
	r := processData(d, a, b, now)
	s := time.Since(t)
	t = time.Now()
	p := processParallel(d, k, a, b, now)
	q := time.Since(t)
	fmt.Printf("Последовательная обработка: %.4f мс\nМногопоточная обработка: %.4f мс\nКоличество потоков: %d\n", float64(s)/1e6, float64(q)/1e6, k)
	if reflect.DeepEqual(r, p) {
		fmt.Println("Проверка результатов: результаты совпадают.")
	} else {
		fmt.Println("Проверка результатов: обнаружено несовпадение результатов!")
	}
	fmt.Println("Найденные абонементы:")
	if len(r) == 0 {
		fmt.Println("Подходящих абонементов не найдено.")
	}
	for i, v := range r {
		end, _ := addMonths(v.purchaseDate, v.validityMonths)
		fmt.Printf("\n%d. %s\nДата покупки: %s\nСрок действия: %d мес.\nДата окончания: %s\n", i+1, v.fullName, v.purchaseDate, v.validityMonths, end)
	}
	fmt.Println("Количество найденных абонементов:", len(r))
}
