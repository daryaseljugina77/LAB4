package main

import (
	"bufio"
	"fmt"
	"os"
	"strconv"
	"strings"
)

var input = bufio.NewScanner(os.Stdin)

func line(prompt string) string {
	fmt.Print(prompt)
	if !input.Scan() {
		os.Exit(0)
	}
	return strings.TrimSpace(input.Text())
}
func number(prompt string, min, max int) int {
	for {
		n, e := strconv.Atoi(line(prompt))
		if e == nil && n >= min && n <= max {
			return n
		}
		fmt.Printf("Введите целое число от %d до %d.\n", min, max)
	}
}
func main() {
	for {
		fmt.Print("\n1. Примитивы синхронизации\n2. Многопоточная обработка данных\n3. Алгоритм банкира\n0. Выход\n")
		switch number("Выберите задание: ", 0, 3) {
		case 0:
			return
		case 1:
			task1()
		case 2:
			task2()
		case 3:
			task3()
		}
	}
}
