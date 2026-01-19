package main

import (
	"encoding/binary"
	"fmt"
	"io"
	"log"
	"os"
	"time"

	"github.com/faiface/beep"
	"github.com/faiface/beep/speaker"
	"github.com/faiface/beep/wav"
	"github.com/tarm/serial"
)

const NAME = "/dev/cu.usbmodem124139901"

const RESOLUTION = 44100 / 10 // every 100ms

const CHUNK_SIZE = 128 // From the Teensy Audio library, AUDIO_BLOCK_SAMPLES

func main() {
	cfg := serial.Config{Name: NAME, Baud: 115200, ReadTimeout: 100 * time.Millisecond}
	ser, err := serial.OpenPort(&cfg)
	if err != nil {
		log.Fatal(err)
	}
	defer ser.Close()

	err = Record("clips/pussy_musings/aliens.wav", ser)
	if err != nil {
		log.Fatal(err)
	}
	fmt.Printf("written\n")
}

func Record(path string, ser *serial.Port) error {
	in, err := os.Open(path)
	if err != nil {
		return err
	}
	defer in.Close()

	wavstream, f, err := wav.Decode(in)
	if err != nil {
		return err
	}
	if f.SampleRate != 44100 {
		return fmt.Errorf("invalid sample rate: %v", f.SampleRate)
	}

	err = speaker.Init(f.SampleRate, f.SampleRate.N(time.Second/10))
	if err != nil {
		return err
	}

	out, err := os.Create(path + ".raw3")
	if err != nil {
		return err
	}
	sw := SliderWriter{
		Ser: ser,
		Out: out,
		In:  wavstream,
	}
	defer sw.Close()

	done := make(chan bool)
	speaker.Play(beep.Seq(&sw, beep.Callback(func() {
		done <- true
	})))

	<-done
	return nil
}

type SliderWriter struct {
	Ser  *serial.Port
	Out  io.WriteCloser
	In   beep.StreamSeekCloser
	A, B uint16
	err  error
	// headersWritten bool
	buf [][2]float64
	n   int
}

func (sw *SliderWriter) Stream(samples [][2]float64) (n int, ok bool) {
	n, ok = sw.In.Stream(samples)
	if !ok {
		sw.err = sw.In.Err()
		return n, ok
	}
	sw.A, sw.B, sw.err = ReadPositions(sw.Ser)
	if sw.err != nil {
		return 0, false
	}

	// if !sw.headersWritten {
	// 	sw.Out.Write("RIFF")
	// 	sw.headersWritten = true
	// }
	sw.buf = append(sw.buf, samples...)
	for len(sw.buf) >= CHUNK_SIZE {
		nums := make([]byte, 2)
		for j := range CHUNK_SIZE {
			v := int16(sw.buf[j][0] * 32768)
			binary.LittleEndian.PutUint16(nums, uint16(v))
			sw.Out.Write(nums)
		}

		na := int16(int32(sw.A)*(65536/1024) - 32768)
		binary.LittleEndian.PutUint16(nums, uint16(na))
		for range CHUNK_SIZE {
			sw.Out.Write(nums)
		}
		nb := int16(int32(sw.B)*(65536/1024) - 32768)
		binary.LittleEndian.PutUint16(nums, uint16(nb))
		for range CHUNK_SIZE {
			sw.Out.Write(nums)
		}

		sw.buf = sw.buf[CHUNK_SIZE:]
	}

	return n, ok
}

func (sw *SliderWriter) Len() int {
	return sw.In.Len()
}

func (sw *SliderWriter) Position() int {
	return sw.In.Position()
}

func (sw *SliderWriter) Err() error {
	return sw.err
}

func (sw *SliderWriter) Seek(p int) error {
	return fmt.Errorf("seek not supported")
}

func (sw *SliderWriter) Close() error {
	sw.In.Close()
	return sw.Out.Close()
}

func ReadPositions(ser *serial.Port) (a, b uint16, err error) {
	buf := make([]byte, 6)
	n, err := ser.Write([]byte{' '})
	if err != nil {
		return 0, 0, err
	}
	if n != 1 {
		return 0, 0, fmt.Errorf("unable to write")
	}
	n, err = ser.Read(buf)
	if err == io.EOF {
		return ReadPositions(ser) // try again
	}
	if err != nil {
		return 0, 0, err
	}
	if buf[2] != '\t' || buf[5] != '\n' {
		return 0, 0, fmt.Errorf("invalid response: %v", buf)
	}
	a = binary.BigEndian.Uint16(buf[0:2])
	b = binary.BigEndian.Uint16(buf[3:5])

	return a, b, nil
}
