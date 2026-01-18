package main

import (
	"fmt"
	"log"
	"math/cmplx"
	"os"

	"github.com/faiface/beep/wav"
	"github.com/mjibson/go-dsp/fft"
)

// 2+4+1.5 = ~8m
// 44100 kHz * 2 channels * 8m =
// 44100*2*(8*60)*2/1024/1024 = 80 MB

const N = 256

const A = 5600
const B = 14900

func main() {
	f, err := os.Open("testtones2.wav")
	if err != nil {
		panic(err)
	}

	stream, ft, err := wav.Decode(f)
	if err != nil {
		panic(err)
	}
	log.Printf("ft: %v\n", ft)

	// 3:43 = 223 seconds
	// resolution: 100ms by 100
	len := stream.Len()
	w := stream.Len() / N
	h := 250
	log.Printf("len: %v, w: %v, h: %v\n", len, w, h)

	// dc := gg.NewContext(w, h)

	chunk := make([][2]float64, N)
	samples := make([]float64, N)

	for {
		n, ok := stream.Stream(chunk)
		if !ok && n == 0 {
			break
		} else if !ok {
			panic(stream.Err())
		}

		// mono
		for i := range chunk {
			samples[i] = chunk[i][0]
		}

		cfreq := fft.FFTReal(samples)

		// frequencies selected such that they are in quadrants 1 and 2,
		// without being integer multiples of each other

		var a float64
		var b float64

		// step := N / 4
		// for i := range step {
		// 	a += cmplx.Abs(cfreq[i])
		// 	b += cmplx.Abs(cfreq[i+step])
		// }
		// a /= N
		// b /= N

		s := float64(ft.SampleRate) / float64(N)
		w := 1
		x := int(float64(A) / s)
		y := int(float64(B) / s)
		for i := range w * w {
			j := x + i - (w / 2)
			k := y + i - (w / 2)
			a += cmplx.Abs(cfreq[j])
			b += cmplx.Abs(cfreq[k])
		}

		fmt.Printf("%v\t%v\n", a, b)
	}
}
