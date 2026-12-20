// The Worker only pairs sockets. TLS 1.3 inside WSS authenticates the
// ephemeral certificates exchanged through signalling and protects gameplay.
package main

import (
	"context"
	"crypto/ed25519"
	"crypto/rand"
	"crypto/tls"
	"crypto/x509"
	"encoding/base64"
	"encoding/binary"
	"errors"
	"fmt"
	"io"
	"math/big"
	"net"
	"strings"
	"time"

	"golang.org/x/net/websocket"
)

const relayMarker = "a=x-claw-relay:"

type relayIdentity struct {
	own  tls.Certificate
	peer *x509.Certificate
}

func newIdentity() (*relayIdentity, error) {
	pub, priv, err := ed25519.GenerateKey(rand.Reader)
	if err != nil {
		return nil, err
	}
	now := time.Now()
	cert := &x509.Certificate{SerialNumber: big.NewInt(1), DNSNames: []string{"partner.invalid"}, NotBefore: now.Add(-24 * time.Hour), NotAfter: now.Add(24 * time.Hour), KeyUsage: x509.KeyUsageDigitalSignature}
	der, err := x509.CreateCertificate(rand.Reader, cert, cert, pub, priv)
	if err != nil {
		return nil, err
	}
	return &relayIdentity{own: tls.Certificate{Certificate: [][]byte{der}, PrivateKey: priv}}, nil
}

// Strip the optional capability before giving the offer or answer to Pion.
func (id *relayIdentity) offer(sdp string) string {
	return sdp + relayMarker + base64.StdEncoding.EncodeToString(id.own.Certificate[0]) + "\r\n"
}
func (id *relayIdentity) parse(sdp *string) {
	before, encoded, ok := strings.Cut(*sdp, relayMarker)
	if !ok {
		return
	}
	*sdp = before
	der, e := base64.StdEncoding.DecodeString(strings.TrimSpace(encoded))
	if e == nil {
		id.peer, _ = x509.ParseCertificate(der)
	}
}

// The outer WebSocket carries TLS records only. One byte from the Worker
// tells both ends the other socket is present before TLS begins.
func (id *relayIdentity) connect(ctx context.Context, r room, host bool) (net.Conn, error) {
	cfg, e := websocket.NewConfig("ws"+strings.TrimPrefix(r.endpoint, "http")+"/relay", r.endpoint)
	if e != nil {
		return nil, e
	}
	cfg.Header.Set("X-Claw-Code", r.code)
	cfg.Header.Set("X-Claw-Token", r.token)
	dial, cancel := context.WithTimeout(ctx, 10*time.Second)
	defer cancel()
	ws, e := cfg.DialContext(dial)
	if e != nil {
		return nil, e
	}
	ws.PayloadType = websocket.BinaryFrame
	ws.MaxPayloadBytes = 32768
	ws.SetDeadline(time.Now().Add(20 * time.Second))
	stop := context.AfterFunc(ctx, func() { ws.Close() })
	defer stop()
	var start [1]byte
	if _, e = io.ReadFull(ws, start[:]); e != nil || start[0] != 1 {
		ws.Close()
		return nil, errors.New("pairing")
	}
	pool := x509.NewCertPool()
	pool.AddCert(id.peer)
	opts := &tls.Config{MinVersion: tls.VersionTLS13, Certificates: []tls.Certificate{id.own}, RootCAs: pool, ServerName: "partner.invalid"}
	var conn *tls.Conn
	if host {
		opts.ClientCAs = pool
		opts.ClientAuth = tls.RequireAndVerifyClientCert
		conn = tls.Server(ws, opts)
	} else {
		conn = tls.Client(ws, opts)
	}
	if e = conn.HandshakeContext(ctx); e != nil {
		ws.Close()
		return nil, e
	}
	ws.SetDeadline(time.Time{})
	return conn, nil
}

// Preserve the game datagram boundaries on a reliable stream. Group queued
// packets for up to 12 ms to limit WebSocket requests on Workers Free.
func (id *relayIdentity) forward(ctx context.Context, r room, host bool, udp *net.UDPConn, port int, status func(string)) error {
	status("INFO trying encrypted WebSocket relay")
	conn, e := id.connect(ctx, r, host)
	if e != nil {
		return errors.New("RELAY")
	}
	defer conn.Close()
	status("INFO route encrypted relay")
	status(fmt.Sprintf("READY %d", udp.LocalAddr().(*net.UDPAddr).Port))
	stopped := make(chan struct{}, 3)
	out := make(chan []byte, 64)
	target := make(chan int, 1)
	child, cancel := context.WithCancel(ctx)
	defer cancel()
	if host {
		target <- port
	}
	go func() {
		defer func() { stopped <- struct{}{} }()
		buf := make([]byte, 1201)
		for {
			n, src, err := udp.ReadFromUDP(buf)
			if err != nil {
				return
			}
			if n < 16 || n > 1200 || n%4 != 0 {
				continue
			}
			if port == 0 && n == 16 && buf[11] == 7 {
				port = src.Port
				target <- port
			}
			if src.Port != port {
				continue
			}
			select {
			case out <- append([]byte(nil), buf[:n]...):
			case <-child.Done():
				return
			default:
			}
		}
	}()
	go func() {
		defer func() { stopped <- struct{}{} }()
		ticker := time.NewTicker(12 * time.Millisecond)
		defer ticker.Stop()
		batch := make([]byte, 0, 14400)
		for {
			select {
			case <-child.Done():
				return
			case <-ticker.C:
				for len(out) > 0 && len(batch) < 13000 {
					packet := <-out
					batch = binary.BigEndian.AppendUint16(batch, uint16(len(packet)))
					batch = append(batch, packet...)
				}
				if len(batch) > 0 {
					conn.SetWriteDeadline(time.Now().Add(5 * time.Second))
					if _, err := conn.Write(batch); err != nil {
						return
					}
					batch = batch[:0]
				}
			}
		}
	}()
	go func() {
		defer func() { stopped <- struct{}{} }()
		dest := &net.UDPAddr{IP: net.IPv4(127, 0, 0, 1)}
		buf := make([]byte, 1200)
		for {
			if _, err := io.ReadFull(conn, buf[:2]); err != nil {
				return
			}
			n := int(binary.BigEndian.Uint16(buf))
			if n < 16 || n > 1200 || n%4 != 0 {
				return
			}
			if _, err := io.ReadFull(conn, buf[:n]); err != nil {
				return
			}
			if dest.Port == 0 {
				select {
				case dest.Port = <-target:
				default:
					continue
				}
			}
			if _, err := udp.WriteToUDP(buf[:n], dest); err != nil {
				return
			}
		}
	}()
	select {
	case <-stopped:
		return errors.New("LOST")
	case <-ctx.Done():
		return ctx.Err()
	}
}
