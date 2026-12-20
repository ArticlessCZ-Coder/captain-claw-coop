// claw-link runs beside the 32-bit game. Its only local endpoints are
// inherited pipes and an ephemeral loopback socket for the game's packets.
package main

import (
	"bufio"
	"bytes"
	"context"
	"crypto/rand"
	"encoding/hex"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"net"
	"net/http"
	"net/url"
	"os"
	"regexp"
	"strconv"
	"strings"
	"sync"
	"time"

	"github.com/pion/logging"
	rtc "github.com/pion/webrtc/v4"
)

const alphabet = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789"

// Signalling requests carry no room identifiers in the URL or logs.
type room struct{ endpoint, code, token string }
type result struct {
	SDP     string
	Servers []rtc.ICEServer
}

var httpClient = &http.Client{Timeout: 10 * time.Second, CheckRedirect: func(*http.Request, []*http.Request) error { return http.ErrUseLastResponse }}

func (r room) post(ctx context.Context, action, sdp string) (result, error) {
	var out result
	payload, _ := json.Marshal(map[string]any{"code": r.code, "token": r.token, "version": 1, "sdp": sdp})
	req, err := http.NewRequestWithContext(ctx, "POST", r.endpoint+"/"+action, bytes.NewReader(payload))
	if err != nil {
		return out, errors.New("SERVICE")
	}
	req.Header.Set("Content-Type", "application/json")
	res, err := httpClient.Do(req)
	if err != nil {
		return out, errors.New("SERVICE")
	}
	defer res.Body.Close()
	switch res.StatusCode {
	case 200:
		if json.NewDecoder(io.LimitReader(res.Body, 65536)).Decode(&out) == nil {
			return out, nil
		}
	case 404, 400:
		return out, errors.New("INVALID")
	case 409:
		return out, errors.New("FULL")
	case 426:
		return out, errors.New("VERSION")
	case 429:
		return out, errors.New("LIMIT")
	}
	return out, errors.New("SERVICE")
}

// Label the signalling envelope, removing the optional line before handing
// SDP to Pion. Developer builds without a marker can still join a playtest.
const buildMarker = "a=x-claw-build:"

var tagPattern = regexp.MustCompile("^v[0-9]{4}\\.[0-9]{2}\\.[0-9]{2}\\.[0-9]{3}$")

func localBuild() string {
	data, _ := os.ReadFile("version.txt")
	name := strings.TrimSpace(string(data))
	if tagPattern.MatchString(name) {
		return name
	}
	return "dev"
}

// Summarise candidate kinds for the game log. Counts only: addresses and
// ports stay out of log.txt, which players are asked to share.
func candidateKinds(sdp string) string {
	counts := map[string]int{}
	for _, line := range strings.Split(sdp, "\n") {
		if !strings.HasPrefix(line, "a=candidate:") {
			continue
		}
		fields := strings.Fields(line)
		for i := 0; i+1 < len(fields); i++ {
			if fields[i] == "typ" {
				counts[fields[i+1]]++
			}
		}
	}
	return fmt.Sprintf("host %d, srflx %d, relay %d", counts["host"], counts["srflx"], counts["relay"])
}

func mark(sdp, build string) string { return sdp + buildMarker + build + "\r\n" }
func compatible(sdp *string, local string) bool {
	before, other, found := strings.Cut(*sdp, buildMarker)
	if !found {
		return true
	}
	*sdp = before
	other = strings.TrimSpace(other)
	if other == "rejected" {
		return false
	}
	return other == "dev" || (tagPattern.MatchString(other) && (local == "dev" || local == other))
}

// Gather once so no candidate or address exchange is exposed to players.
func signal(ctx context.Context, id *relayIdentity, pc *rtc.PeerConnection, r room, host bool, build string, status func(string)) error {
	var desc rtc.SessionDescription
	var err error
	if host {
		desc, err = pc.CreateOffer(nil)
	} else {
		offer, e := r.post(ctx, "join", "")
		if e != nil {
			return e
		}
		if !compatible(&offer.SDP, build) {
			// Let the host leave the waiting screen immediately as well.
			r.post(ctx, "answer", mark("v=0\r\n", "rejected"))
			return errors.New("VERSION")
		}
		id.parse(&offer.SDP)
		if pc.SetRemoteDescription(rtc.SessionDescription{Type: rtc.SDPTypeOffer, SDP: offer.SDP}) != nil {
			return errors.New("VERSION")
		}
		status("INFO host candidates: " + candidateKinds(offer.SDP))
		desc, err = pc.CreateAnswer(nil)
	}
	if err != nil {
		return errors.New("CONNECT")
	}
	done := rtc.GatheringCompletePromise(pc)
	if pc.SetLocalDescription(desc) != nil {
		return errors.New("CONNECT")
	}
	select {
	case <-done:
	case <-time.After(18 * time.Second):
		status("INFO candidate gathering timed out")
		return errors.New("TIMEOUT")
	case <-ctx.Done():
		return ctx.Err()
	}
	status("INFO own candidates: " + candidateKinds(pc.LocalDescription().SDP))
	if !host {
		_, err = r.post(ctx, "answer", mark(id.offer(pc.LocalDescription().SDP), build))
		if err == nil {
			status("INFO answer sent")
		}
		return err
	}
	if _, err = r.post(ctx, "create", mark(id.offer(pc.LocalDescription().SDP), build)); err != nil {
		return err
	}
	status("CODE " + r.code)
	for {
		select {
		case <-ctx.Done():
			return ctx.Err()
		case <-time.After(time.Second):
		}
		answer, e := r.post(ctx, "poll", "")
		if e != nil {
			return e
		}
		if answer.SDP != "" {
			if !compatible(&answer.SDP, build) {
				return errors.New("VERSION")
			}
			id.parse(&answer.SDP)
			if pc.SetRemoteDescription(rtc.SessionDescription{Type: rtc.SDPTypeAnswer, SDP: answer.SDP}) != nil {
				return errors.New("VERSION")
			}
			status("INFO guest candidates: " + candidateKinds(answer.SDP))
			return nil
		}
	}
}

// Forward one datagram per DataChannel message. A guest learns the local
// game port from its first ViewHello; a host knows the port from launch.
func link(ctx context.Context, endpoint, command, build string, status func(string)) error {
	u, err := url.Parse(endpoint)
	if err != nil || u.Host == "" || (u.Scheme != "https" && !(u.Scheme == "http" && u.Hostname() == "127.0.0.1")) || u.User != nil || u.RawQuery != "" || u.Fragment != "" {
		return errors.New("SERVICE")
	}
	host := strings.HasPrefix(command, "host ")
	var token [32]byte
	rand.Read(token[:])
	r := room{endpoint: strings.TrimRight(endpoint, "/"), token: hex.EncodeToString(token[:])}
	gamePort := 0
	if host {
		gamePort, err = strconv.Atoi(strings.TrimPrefix(command, "host "))
		if err != nil || gamePort < 1 || gamePort > 65535 {
			return errors.New("CONNECT")
		}
		var code [8]byte
		rand.Read(code[:])
		for i, b := range code {
			code[i] = alphabet[int(b)&31]
		}
		r.code = string(code[:])
	} else {
		r.code = strings.ToUpper(strings.NewReplacer("-", "", " ", "").Replace(strings.TrimPrefix(command, "join ")))
		if len(r.code) != 8 || strings.Trim(r.code, alphabet) != "" {
			return errors.New("INVALID")
		}
	}
	var config rtc.Configuration
	if u.Scheme == "https" {
		ice, e := r.post(ctx, "ice", "")
		if e != nil {
			return e
		}
		config.ICEServers = ice.Servers
		stun, turn := 0, 0
		for _, s := range ice.Servers {
			for _, u := range s.URLs {
				if strings.HasPrefix(u, "turn") {
					turn++
				} else {
					stun++
				}
			}
		}
		status(fmt.Sprintf("INFO ICE servers: %d STUN, %d TURN", stun, turn))
	}
	udp, err := net.ListenUDP("udp4", &net.UDPAddr{IP: net.IPv4(127, 0, 0, 1)})
	if err != nil {
		return errors.New("CONNECT")
	}
	defer udp.Close()
	var settings rtc.SettingEngine
	logs := logging.NewDefaultLoggerFactory()
	logs.DefaultLogLevel = logging.LogLevelDisabled
	settings.LoggerFactory = logs
	// Integration tests remove direct candidates and exercise the real timeout.
	if os.Getenv("CLAW_FORCE_RELAY") == "1" {
		settings.SetIPFilter(func(net.IP) bool { return false })
	}
	settings.SetIncludeLoopbackCandidate(u.Scheme == "http")
	pc, err := rtc.NewAPI(rtc.WithSettingEngine(settings)).NewPeerConnection(config)
	if err != nil {
		return errors.New("CONNECT")
	}
	defer pc.Close()
	ready := make(chan *rtc.DataChannel, 1)
	closed := make(chan struct{}, 1)
	fail := func() {
		select {
		case closed <- struct{}{}:
		default:
		}
	}
	pc.OnICEConnectionStateChange(func(state rtc.ICEConnectionState) {
		status("INFO ICE " + state.String())
	})
	pc.OnConnectionStateChange(func(state rtc.PeerConnectionState) {
		status("INFO peer " + state.String())
		if state == rtc.PeerConnectionStateConnected {
			// Candidate kinds of the chosen route tell a LAN, a direct
			// internet path and a relay apart without exposing addresses.
			if sctp := pc.SCTP(); sctp != nil {
				if pair, e := sctp.Transport().ICETransport().GetSelectedCandidatePair(); e == nil && pair != nil {
					status("INFO route " + pair.Local.Typ.String() + " -> " + pair.Remote.Typ.String() + " over " + pair.Local.Protocol.String())
				}
			}
		}
		if state == rtc.PeerConnectionStateFailed {
			fail()
		}
	})
	var firstIn, firstOut sync.Once
	var mu sync.Mutex
	var once sync.Once
	bind := func(dc *rtc.DataChannel) {
		if dc.Label() != "claw-v1" {
			dc.Close()
			return
		}
		once.Do(func() {
			dc.OnOpen(func() { ready <- dc })
			dc.OnClose(func() {
				status("INFO data channel closed")
				fail()
			})
			dc.OnMessage(func(m rtc.DataChannelMessage) {
				if m.IsString || len(m.Data) < 16 || len(m.Data) > 1200 || len(m.Data)%4 != 0 {
					return
				}
				mu.Lock()
				port := gamePort
				mu.Unlock()
				firstIn.Do(func() { status("INFO first packet from the partner") })
				if port != 0 {
					udp.WriteToUDP(m.Data, &net.UDPAddr{IP: net.IPv4(127, 0, 0, 1), Port: port})
				}
			})
		})
	}
	if host {
		ordered := false
		retries := uint16(0)
		dc, e := pc.CreateDataChannel("claw-v1", &rtc.DataChannelInit{Ordered: &ordered, MaxRetransmits: &retries})
		if e != nil {
			return errors.New("CONNECT")
		}
		bind(dc)
	} else {
		pc.OnDataChannel(bind)
	}
	id, e := newIdentity()
	if e != nil {
		return errors.New("CONNECT")
	}
	if host {
		defer func() {
			c, cancel := context.WithTimeout(context.Background(), 2*time.Second)
			defer cancel()
			r.post(c, "close", "")
		}()
	}
	if err = signal(ctx, id, pc, r, host, build, status); err != nil {
		return err
	}
	var dc *rtc.DataChannel
	wait := 30 * time.Second
	if id.peer != nil {
		wait = 9 * time.Second
	}
	select {
	case dc = <-ready:
	case <-closed:
	case <-ctx.Done():
		return ctx.Err()
	case <-time.After(wait):
		status("INFO direct connection timeout")
	}
	if dc == nil {
		if id.peer == nil {
			return errors.New("DIRECT")
		}
		// Peer callbacks may still be draining when the fallback starts.
		pc.Close()
		mu.Lock()
		localPort := gamePort
		mu.Unlock()
		return id.forward(ctx, r, host, udp, localPort, status)
	}
	status(fmt.Sprintf("READY %d", udp.LocalAddr().(*net.UDPAddr).Port))
	go func() {
		buf := make([]byte, 1201)
		for {
			n, src, e := udp.ReadFromUDP(buf)
			if e != nil {
				return
			}
			if n < 16 || n > 1200 || n%4 != 0 {
				continue
			}
			mu.Lock()
			if gamePort == 0 && n == 16 && buf[11] == 7 {
				gamePort = src.Port
				status("INFO game attached to the link")
			}
			local := src.Port == gamePort
			mu.Unlock()
			// Discard stale frames rather than buffering seconds of input on congestion.
			if local && dc.BufferedAmount() < 65536 {
				firstOut.Do(func() { status("INFO first packet to the partner") })
				if dc.Send(buf[:n]) != nil {
					fail()
					return
				}
			}
		}
	}()
	select {
	case <-closed:
		return errors.New("LOST")
	case <-ctx.Done():
		return ctx.Err()
	}
}

func main() {
	endpoint, e := os.ReadFile("online-service.txt")
	if e != nil {
		fmt.Println("ERROR SERVICE")
		return
	}
	input := bufio.NewScanner(os.Stdin)
	if !input.Scan() {
		return
	}
	cmd := input.Text()
	ctx, cancel := context.WithCancel(context.Background())
	defer cancel()
	go func() { input.Scan(); cancel() }()
	// Pion reports state changes from its own goroutines; one line per write.
	var out sync.Mutex
	say := func(s string) {
		out.Lock()
		fmt.Println(s)
		out.Unlock()
	}
	if e = link(ctx, strings.TrimSpace(string(endpoint)), cmd, localBuild(), say); e != nil && ctx.Err() == nil {
		say("ERROR " + e.Error())
	}
}
