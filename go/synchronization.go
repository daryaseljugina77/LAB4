package main

import (
	"math/rand"
	"runtime"
	"sync"
	"sync/atomic"
	"time"
)

type Barrier struct {
	mu                   sync.Mutex
	cv                   *sync.Cond
	n, count, generation int
}

func newBarrier(n int) *Barrier { b := &Barrier{n: n}; b.cv = sync.NewCond(&b.mu); return b }
func (b *Barrier) wait() {
	b.mu.Lock()
	defer b.mu.Unlock()
	g := b.generation
	b.count++
	if b.count == b.n {
		b.count = 0
		b.generation++
		b.cv.Broadcast()
		return
	}
	for g == b.generation {
		b.cv.Wait()
	}
}

type SpinLock struct{ flag atomic.Bool }

func (s *SpinLock) lock() {
	for !s.flag.CompareAndSwap(false, true) {
		runtime.Gosched()
	}
}
func (s *SpinLock) unlock() { s.flag.Store(false) }

type RaceResult struct {
	symbols string
	order   []int
	ms      float64
}

func generateSymbols(n, k int) []string {
	d := make([]string, n)
	for i := range d {
		b := make([]byte, k)
		for j := range b {
			b[j] = byte(33 + rand.Intn(94))
		}
		d[i] = string(b)
	}
	return d
}
func runRace(d []string, mode int) RaceResult {
	n, k := len(d), len(d[0])
	buf := make([]atomic.Int32, n*k)
	order := make([]int, n)
	var pos, finished, turn atomic.Int32
	var mu, mon sync.Mutex
	cv := sync.NewCond(&mon)
	var spin SpinLock
	sem := make(chan struct{}, 2)
	bar := newBarrier(n)
	start := newBarrier(n + 1)
	var wg sync.WaitGroup
	wg.Add(n)
	t := time.Now()
	for i := range d {
		go func(i int) {
			defer wg.Done()
			start.wait()
			for j := 0; j < k; j++ {
				c := int32(d[i][j])
				write := func() { buf[pos.Add(1)-1].Store(c) }
				switch mode {
				case 1:
					p := pos.Load()
					runtime.Gosched()
					buf[p].Store(c)
					pos.Store(p + 1)
				case 2:
					mu.Lock()
					write()
					mu.Unlock()
				case 3:
					sem <- struct{}{}
					write()
					<-sem
				case 4:
					bar.wait()
					write()
				case 5:
					spin.lock()
					write()
					spin.unlock()
				case 6:
					for turn.Load() != int32(i) {
						runtime.Gosched()
					}
					write()
					turn.Store(int32((i + 1) % n))
				case 7:
					mon.Lock()
					for turn.Load() != int32(i) {
						cv.Wait()
					}
					write()
					turn.Store(int32((i + 1) % n))
					cv.Broadcast()
					mon.Unlock()
				}
			}
			order[finished.Add(1)-1] = i + 1
		}(i)
	}
	start.wait()
	wg.Wait()
	ms := float64(time.Since(t)) / float64(time.Millisecond)
	out := make([]byte, 0, n*k)
	for i := range buf {
		if c := buf[i].Load(); c != 0 {
			out = append(out, byte(c))
		}
	}
	return RaceResult{string(out), order, ms}
}
func checkResult(d []string, r RaceResult) bool {
	var counts [128]int
	for _, s := range d {
		for _, c := range s {
			counts[c]++
		}
	}
	for _, c := range r.symbols {
		counts[c]--
	}
	for _, v := range counts {
		if v != 0 {
			return false
		}
	}
	return true
}
