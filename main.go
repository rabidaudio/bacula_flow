package main

import (
	"fmt"
	"io"
	"log"
	"os"
	"path/filepath"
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
	RecordPuppetry()
}

func RecordPuppetry() {
	cfg := serial.Config{Name: NAME, Baud: 115200, ReadTimeout: 100 * time.Millisecond}
	ser, err := serial.OpenPort(&cfg)
	if err != nil {
		log.Fatal(err)
	}
	defer ser.Close()

	matches, err := filepath.Glob("clips/*/*.wav")
	if err != nil {
		log.Fatal(err)
	}

	for _, path := range matches {

		// if !strings.Contains(path, "smoking_on_various_things") {
		// 	continue
		// }

		fmt.Printf("Puppeting %v\n", path)
		p := promptui.Select{Label: "Ready?", Items: []string{"record", "skip"}}
		_, v, err := p.Run()
		if err != nil {
			log.Fatal(err)
		}
		if v == "skip" {
			continue
		}
	REDO:
		err = Record(path, ser)
		if err != nil {
			log.Printf("failed to record: %v", err)
			goto REDO
		}

		fmt.Printf("written\n")

		ps := promptui.Select{Label: "Happy?", Items: []string{"redo", "continue"}}
		_, res, err := ps.Run()
		if err != nil {
			log.Fatal(err)
		}
		if res == "redo" {
			goto REDO
		}
	}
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

	out, err := os.Create(path + ".tail")
	if err != nil {
		return err
	}
	defer out.Close()

	done := make(chan bool)

	err = ser.Flush()
	if err != nil {
		return err
	}

	syncbuf := make([]byte, 3)
	n, err := ser.Write([]byte("go\n"))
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

	buf := make([]byte, 2)
	for {
		select {
		case <-done:
			ser.Write([]byte("stop\n"))
			return ser.Flush()
		default:
			_, err := ser.Read(buf)
			if err == io.EOF {
				continue
			}
			if err != nil {
				return err
			}

			if buf[1] != '\n' {
				return fmt.Errorf("invalid response: %v", buf)
			}
			out.Write(buf[0:1])
		}
	}
}
