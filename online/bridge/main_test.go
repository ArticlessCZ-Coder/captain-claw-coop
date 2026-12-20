package main

import (
	"bytes"
	"context"
	"net"
	"os"
	"strconv"
	"strings"
	"testing"
	"time"
)

// The game-side sockets exercise real ICE/DTLS/SCTP and both packet directions.
func TestBridge(t *testing.T) {
	endpoint := os.Getenv("CLAW_TEST_URL")
	if endpoint == "" {
		t.Skip("run node test.mjs --bridge")
	}
	ctx, cancel := context.WithTimeout(context.Background(), 20*time.Second)
	defer cancel()
	listen := func() *net.UDPConn {
		s, e := net.ListenUDP("udp4", &net.UDPAddr{IP: net.IPv4(127, 0, 0, 1)})
		if e != nil {
			t.Fatal(e)
		}
		t.Cleanup(func() { s.Close() })
		return s
	}
	h, v := listen(), listen()
	start := func(command string) chan string {
		lines := make(chan string, 4)
		go func() {
			err := link(ctx, endpoint, command, func(s string) { lines <- s })
			if err != nil {
				lines <- err.Error()
			}
		}()
		return lines
	}
	read := func(ch chan string, prefix string) string {
		select {
		case line := <-ch:
			if !strings.HasPrefix(line, prefix) {
				t.Fatal("failed at " + prefix)
			}
			return strings.TrimPrefix(line, prefix)
		case <-ctx.Done():
			t.Fatal("timeout")
		}
		return ""
	}
	a := start("host " + strconv.Itoa(h.LocalAddr().(*net.UDPAddr).Port))
	code := read(a, "CODE ")
	b := start("join " + strings.ToLower(code[:4]+"-"+code[4:]))
	read(a, "READY ")
	port, _ := strconv.Atoi(read(b, "READY "))
	ping := make([]byte, 16)
	ping[11] = 7
	pong := bytes.Repeat([]byte{22}, 1168)
	target := &net.UDPAddr{IP: net.IPv4(127, 0, 0, 1), Port: port}
	buf := make([]byte, 1200)
	for i := 0; i < 10; i++ {
		v.WriteToUDP(ping, target)
		h.SetReadDeadline(time.Now().Add(250 * time.Millisecond))
		n, src, e := h.ReadFromUDP(buf)
		if e != nil {
			continue
		}
		if !bytes.Equal(buf[:n], ping) {
			t.Fatal("bad input")
		}
		h.WriteToUDP(pong, src)
		v.SetReadDeadline(time.Now().Add(250 * time.Millisecond))
		n, _, e = v.ReadFromUDP(buf)
		if e == nil && bytes.Equal(buf[:n], pong) {
			return
		}
	}
	t.Fatal("no round trip")
}
