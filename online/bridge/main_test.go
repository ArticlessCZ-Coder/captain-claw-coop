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
	ctx, cancel := context.WithTimeout(context.Background(), 45*time.Second)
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
	start := func(command, build string) chan string {
		lines := make(chan string, 4)
		go func() {
			// Diagnostics go to the game log; the protocol lines are what we check.
			err := link(ctx, endpoint, command, build, func(s string) {
				if !strings.HasPrefix(s, "INFO ") {
					lines <- s
				}
			})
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
				t.Fatalf("failed at %s (got %s)", prefix, strings.Fields(line)[0])
			}
			return strings.TrimPrefix(line, prefix)
		case <-ctx.Done():
			t.Fatal("timeout")
		}
		return ""
	}
	const version = "v2026.12.20.002"
	hostCmd := "host " + strconv.Itoa(h.LocalAddr().(*net.UDPAddr).Port)
	first := start(hostCmd, version)
	mismatch := start("join "+read(first, "CODE "), "v2026.12.20.001")
	read(mismatch, "VERSION")
	read(first, "VERSION")
	t.Log("Both participants rejected different packaged versions")
	a := start(hostCmd, version)
	code := read(a, "CODE ")
	b := start("join "+strings.ToLower(code[:4]+"-"+code[4:]), version)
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

func TestCandidateKindsHidesAddresses(t *testing.T) {
	sdp := "v=0\r\n" +
		"a=candidate:1 1 udp 2130706431 192.168.1.5 50000 typ host\r\n" +
		"a=candidate:2 1 udp 1694498815 203.0.113.7 40000 typ srflx raddr 0.0.0.0 rport 0\r\n" +
		"a=candidate:3 1 udp 2130706431 10.0.0.2 50001 typ host\r\n"
	got := candidateKinds(sdp)
	if got != "host 2, srflx 1, relay 0" {
		t.Fatal(got)
	}
	if strings.Contains(got, "192.168") || strings.Contains(got, "203.0") {
		t.Fatal("address leaked")
	}
}
