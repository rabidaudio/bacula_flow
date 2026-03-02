package main

import (
	"fmt"
	"io"
	"log"
	"os"
	"strings"
	"time"

	"github.com/faiface/beep"
	"github.com/faiface/beep/speaker"
	"github.com/faiface/beep/wav"
	"github.com/manifoldco/promptui"
	"github.com/tarm/serial"
)

const NAME = "/dev/cu.usbmodem124139901"

func main() {
	cfg := serial.Config{Name: NAME, Baud: 115200, ReadTimeout: 100 * time.Millisecond}
	ser, err := serial.OpenPort(&cfg)
	if err != nil {
		log.Fatal(err)
	}
	defer ser.Close()

	path := "clips/pussy_musings/aliens.wav"

	fmt.Printf("Puppeting %v\n", path)
	p := promptui.Select{Label: "Ready?", Items: []string{"y"}}
	_, _, err = p.Run()
	if err != nil {
		log.Fatal(err)
	}

	err = Record(path, ser)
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
	defer wavstream.Close()

	err = speaker.Init(f.SampleRate, f.SampleRate.N(time.Second/10))
	if err != nil {
		return err
	}

	out, err := os.Create(path + ".raw3")
	if err != nil {
		return err
	}
	defer out.Close()

	done := make(chan bool)

	syncbuf := make([]byte, 3)
	n, err := ser.Write([]byte("go\n"))
	if err == io.EOF {
		log.Printf("write start EOF")
		return Record(path, ser) // try again
	}
	if err != nil {
		return err
	}
	if n != 3 {
		return fmt.Errorf("unable to write")
	}
SYNC:
	n, err = ser.Read(syncbuf)
	if err == io.EOF {
		goto SYNC
	}
	if err != nil {
		return err
	}
	if strings.Compare("ok\n", string(syncbuf)) != 0 {
		return fmt.Errorf("unable to sync: %v", syncbuf)
	}

	speaker.Play(beep.Seq(wavstream, beep.Callback(func() {
		done <- true
	})))

	buf := make([]byte, 3)
	for {
		select {
		case <-done:
			ser.Write([]byte("stop\n"))
			return nil
		default:
			_, err := ser.Read(buf)
			if err == io.EOF {
				continue
			}
			if err != nil {
				return err
			}

			if buf[2] != '\n' {
				return fmt.Errorf("invalid response: %v", buf)
			}
			out.Write(buf[0:2])
		}
	}
}
